// Copyright 2026, Datadog, Inc.
import type { ExtensionAPI } from "@earendil-works/pi-coding-agent";
import { spawnSync } from "node:child_process";
import { existsSync } from "node:fs";
import { homedir } from "node:os";
import { basename, join } from "node:path";
import { pathToFileURL } from "node:url";

// The policy source follows utils/review-marker.py's convention: the dedicated
// refs/ddprof-policy/main first, otherwise main of a remote whose URL matches the
// canonical DataDog/java-profiler. A fork's origin/main is never policy.
const POLICY_REF = "refs/ddprof-policy/main";
const CANONICAL_ORIGIN_FALLBACK = "https://github.com/DataDog/java-profiler.git";
const DENY_RULE = /^Bash\((.+):\*\)$/;
// Launcher options: `values`/"value" take an argument (attached or the next word),
// `optional` only an attached one. An option missing from the table makes every later
// literal word a candidate, so an unmodeled option cannot hide a denied command.
// Tables are minimal on purpose: an unknown wrapper option fails closed through that
// same fallback scan, so only options whose misreading could SKIP a word need entries
// — and a value-taking option misread as a flag is safe (the value word is then
// evaluated as a command candidate), never the reverse.
type Launcher = {
  flags: string; values: string; optional?: string; positionals?: number;
  // option letters whose value is a shell command string env/flock/su run later
  shell?: string;
  // long option names with the same shell-command-string value
  shellLong?: string[];
  // the launcher recognizes NAME=VALUE operands before the command (env, sudo)
  assigns?: boolean;
  // after its positional operands the launcher runs the remaining words as a
  // fresh command line (su, chroot, taskset, flock, nsenter, busybox)
  thenCommand?: boolean;
  // options that switch the operand from shell source to a direct argument
  // vector (watch --exec)
  execOptions?: string[];
  // the launcher's operand is shell source: watch passes its command to `sh -c`
  operandShell?: boolean;
  long?: Record<string, "flag" | "value" | "optional">;
};
const LAUNCHERS: Record<string, Launcher> = {
  env: { flags: "0iv", values: "uCS", assigns: true, long: { "ignore-environment": "flag", null: "flag",
    debug: "flag", unset: "value", chdir: "value", "split-string": "value" } },
  exec: { flags: "cl", values: "a" },
  nohup: { flags: "", values: "" },
  command: { flags: "pvV", values: "" },
  // `builtin` dispatches only shell builtins; as a known launcher the scan keeps
  // running over the dispatched builtin (`builtin eval 'rm y'`), while an unknown
  // word would break the scan and leave the rest unchecked
  builtin: { flags: "", values: "" },
  stdbuf: { flags: "", values: "ioe", long: { input: "value", output: "value", error: "value" } },
  time: { flags: "apqvV", values: "fo", long: { format: "value", output: "value", append: "flag",
    portability: "flag", verbose: "flag", quiet: "flag" } },
  xargs: { flags: "0prtx", values: "adEILnPs", optional: "eil", long: { null: "flag",
    "arg-file": "value", delimiter: "value", eof: "optional", replace: "optional",
    "max-lines": "optional", "max-args": "value", "max-procs": "value", "max-chars": "value",
    "process-slot-var": "value", interactive: "flag", "no-run-if-empty": "flag",
    verbose: "flag", exit: "flag", "open-tty": "flag" } },
  nice: { flags: "0123456789", values: "n", long: { adjustment: "value" } },
  setsid: { flags: "cfw", values: "", long: { ctty: "flag", fork: "flag", wait: "flag" } },
  strace: { flags: "cCdDfFhikqrtTvVwxyYzZ", values: "abeEIoOpPsSuUX" },
  watch: { flags: "bcCegprtwx", values: "nq", optional: "d", operandShell: true,
    execOptions: ["x", "exec"], long: { interval: "value",
    differences: "optional", beep: "flag", color: "flag", chgexit: "flag", errexit: "flag",
    exec: "flag", "no-title": "flag", precise: "flag", equexit: "value" } },
  // the duration operand precedes the command
  timeout: { flags: "v", values: "ks", positionals: 1, long: { "kill-after": "value",
    signal: "value", "preserve-status": "flag", foreground: "flag", verbose: "flag" } },
  // wrappers that execute their operands as a command. `export` is deliberately not
  // one: it marks names for export and never runs them. The interpreters matter most:
  // bash/sh/zsh -c and eval re-parse their operand as shell, so a static denied
  // command inside them is as real as a bare one.
  // login (-l) and zsh's -s are flags: an optional-value misreading ends the
  // short-group scan and hides a later -c
  // -O takes the NEXT argv word as the shopt name (bash's own parser, not getopt:
  // `bash -O globstar -c cmd` works, the attached `-Oglobstar` is a parse error),
  // so the value word is consumed here. `bash -O -c cmd` then errors out on the
  // invalid shopt name and runs nothing, which matches consuming -c as the value.
  bash: { flags: "eirsuvxBl", values: "cO", shell: "c",
    long: { norc: "flag", noprofile: "flag", rcfile: "value", posix: "flag" } },
  sh: { flags: "eirsuvx", values: "c", shell: "c" },
  zsh: { flags: "efikrsvxCGs", values: "co", shell: "c" },
  dash: { flags: "eirsuvx", values: "c", shell: "c" },
  ksh: { flags: "eirsuvx", values: "c", shell: "c" },
  mksh: { flags: "eirsuvx", values: "c", shell: "c" },
  ash: { flags: "eirsuvx", values: "c", shell: "c" },
  yash: { flags: "eefgilnrsuvx", values: "c", shell: "c" },
  fish: { flags: "ghiNnqvV", values: "cCdp", shell: "cC",
    shellLong: ["command", "init-command"],
    long: { command: "value", "init-command": "value", private: "flag",
      debug: "value", profile: "value" } },
  sudo: { flags: "bEHiKknsSvVA", values: "gpurtTu", assigns: true, optional: "lhD",
    long: { login: "flag", shell: "flag", "preserve-env": "optional", edit: "flag",
      "reset-timestamp": "flag", validate: "flag", stdin: "flag", "non-interactive": "flag",
      host: "optional", "command-timeout": "optional", chdir: "optional", type: "value",
      role: "value", user: "value", group: "value", "other-user": "value",
      "preserve-listing": "flag", list: "optional" } },
  doas: { flags: "Lns", values: "Cua", long: { config: "value", nolog: "flag",
    persist: "flag", stdin: "flag", user: "value", authstyle: "value" } },
  su: { flags: "flmp", values: "cs", shell: "c", positionals: 1, thenCommand: true,
    shellLong: ["command", "session-command"],
    long: { login: "flag", command: "value", "session-command": "value",
      fast: "flag", "preserve-environment": "flag", shell: "value" } },
  busybox: { flags: "", values: "", thenCommand: true },
  chroot: { flags: "", values: "uG", positionals: 1, thenCommand: true, long: { userspec: "value",
    groups: "value", "skip-chdir": "flag" } },
  ionice: { flags: "t", values: "cnp" },
  taskset: { flags: "acp", values: "", positionals: 1, thenCommand: true,
    long: { "all-tasks": "flag", pid: "flag", "cpu-list": "flag" } },
  flock: { flags: "sxuneF", values: "wEc", shell: "c", positionals: 1, thenCommand: true,
    long: { shared: "flag",
    exclusive: "flag", unlock: "flag", "nonblock": "flag", close: "flag",
    wait: "value", "conflict-exit-code": "value", fd: "value" } },
  setpriv: { flags: "", values: "", long: {} },
  unshare: { flags: "filmporuwbncdC", values: "wZ", long: { fork: "flag", mount: "flag",
      pid: "flag", uts: "flag", ipc: "flag", net: "flag", user: "flag", map: "optional",
      "map-root-user": "flag", "map-auto": "flag", cgroup: "flag", time: "flag",
      "kill-child": "optional", wd: "value", root: "value", propagation: "value",
      "setuid": "value", "setgid": "value", "mount-proc": "optional", rgb: "optional" } },
  // the namespace options take optional arguments that getopt accepts only
  // attached (nsenter -w rm runs rm as the program), while -t/-S/-G require one
  nsenter: { flags: "Ff", values: "tgMSG", optional: "CimnprTuwU", thenCommand: true,
    long: { target: "value",
    user: "optional", mount: "optional", pid: "optional", uts: "optional", ipc: "optional",
    net: "optional", cgroup: "optional", time: "optional", "preserve-credentials": "flag",
    root: "optional", wd: "optional", "no-fork": "flag" } },
};
// The remote URL patterns mirror canonical_url() in utils/review-marker.py: a remote
// is policy-worthy only when every fetch URL names the canonical repository.
const CANONICAL_ORIGIN = /^(?:https:\/\/github\.com\/|ssh:\/\/git@github\.com\/|git@github\.com:)(datadog\/java-profiler)(?:\.git)?\/?$/i;
const SANDBOX_ORIGIN = /^https:\/\/code-gen-sandbox\.datadog\.com\/github\.com\/datadog\/java-profiler(?:\.git)?\/?$/i;
const SANDBOX_ROUTE = /^https:\/\/code-gen-sandbox\.datadog\.com\/githttp\/(\d+)\/([A-Za-z0-9_-]+)\/?$/;
const SANDBOX_REPO_IDS = new Set([
  // base64url of github.com/datadog/java-profiler and its uppercase-host spelling
  "Z2l0aHViLmNvbS9kYXRhZG9nL2phdmEtcHJvZmlsZXI", "Z2l0aHViLmNvbS9EYXRhRG9nL2phdmEtcHJvZmlsZXI",
]);

function remoteIsCanonical(remote: string, cwd: string): boolean {
  const res = spawnSync("git", ["remote", "get-url", "--all", remote],
    { cwd, encoding: "utf8", timeout: 10_000 });
  if (res.status !== 0) return false;
  const urls = String(res.stdout).split("\n").filter((u) => u.trim());
  if (!urls.length) return false;
  return urls.every((url) => {
    const trimmed = url.trim();
    if (CANONICAL_ORIGIN.test(trimmed)) return true;
    if (process.env.SANDBOX_IDENTITY) {
      if (SANDBOX_ORIGIN.test(trimmed)) return true;
      const route = SANDBOX_ROUTE.exec(trimmed);
      // /githttp/<orgID>/<base64url(repoID)>: trust binds to the encoded repo ID
      if (route && /^\d+$/.test(route[1]!) && SANDBOX_REPO_IDS.has(route[2]!)) return true;
    }
    return false;
  });
}

function policyRef(cwd: string): { ref?: string; hint: string } {
  const dedicated = spawnSync("git", ["show-ref", "--verify", "--hash", POLICY_REF],
    { cwd, encoding: "utf8", timeout: 10_000 });
  if (dedicated.status === 0) return { ref: POLICY_REF, hint: "" };
  const remotes = spawnSync("git", ["remote"], { cwd, encoding: "utf8", timeout: 10_000 });
  if (remotes.status === 0) {
    const names = String(remotes.stdout).split("\n").filter((n) => n.trim()).sort();
    // origin first, then the rest alphabetically: the first canonical remote wins
    for (const remote of [...names.filter((n) => n === "origin"), ...names.filter((n) => n !== "origin")]) {
      if (!remoteIsCanonical(remote, cwd)) continue;
      const ref = `refs/remotes/${remote}/main`;
      const verify = spawnSync("git", ["show-ref", "--verify", "--hash", ref],
        { cwd, encoding: "utf8", timeout: 10_000 });
      if (verify.status === 0) return { ref, hint: "" };
    }
  }
  return { hint: `git fetch ${CANONICAL_ORIGIN_FALLBACK} main:${POLICY_REF}` };
}

function deniedCommands(cwd: string): { rules: Set<string>; inactiveReason?: string } {
  // Re-read on every check: the policy ref may be fetched to a different commit
  // between calls, and a cached list would keep applying the first rules seen.
  const source = policyRef(cwd);
  if (!source.ref) {
    return { rules: new Set(),
      inactiveReason: `no canonical policy source; deny rules are inactive. Fetch it first: ${source.hint}` };
  }
  const res = spawnSync("git", ["show", `${source.ref}:.claude/settings.json`], {
    cwd, encoding: "utf8", timeout: 10_000,
  });
  if (res.status !== 0) {
    return { rules: new Set(),
      inactiveReason: `failed to read ${source.ref}:.claude/settings.json; deny rules are inactive` };
  }
  try {
    const deny: unknown[] = JSON.parse(res.stdout)?.permissions?.deny ?? [];
    const rules = new Set(deny.map((r) => DENY_RULE.exec(String(r))?.[1]).filter((c): c is string => !!c));
    return { rules };
  } catch {
    return { rules: new Set(),
      inactiveReason: `invalid deny rules in ${source.ref}:.claude/settings.json` };
  }
}

type Part = { type: string; dollar?: boolean; value?: string; parts?: Part[] };
type Word = { parts: Part[] };
type Node = { type: string; start: number; end: number; args?: Word[] };
type ShellParser = {
  LangVariant: { LangBash: number };
  parse(input: string, options: { variant: number; keepComments: boolean }): Promise<Node>;
  walk(tree: Node, visit: { enter(node: Node): boolean | void; exit(): boolean | void }): void;
};

const SETUP_HINT = "From a trusted checkout, you can enable the optional checks with `python3 -I utils/install-guard-parsers.py`.";
const MARKDOWN_WHEELS = ["markdown_it_py-4.4.0-py3-none-any.whl", "mdurl-0.1.2-py3-none-any.whl"];

function parserRoot(): string {
  return join(homedir(), ".local/share/ddprof/guard-parsers");
}

function shellPackage(): string {
  return join(parserRoot(), "sh-syntax-0.8.7");
}

async function loadParser(): Promise<ShellParser> {
  return import(pathToFileURL(join(shellPackage(), "lib/index.js")).href) as Promise<ShellParser>;
}

// Use only static quote removal; interpreting expansions would execute or depend on
// the user's shell environment. Computed command names remain outside this floor.
function literal(parts: Part[], quoted = false): string | null {
  let out = "";
  for (const part of parts) {
    if (part.type === "Lit" && part.value !== undefined) {
      out += part.value.replace(quoted ? /\\([$`"\\\n])/g : /\\([\s\S])/g,
        (_, char: string) => char === "\n" ? "" : char);
    } else if (part.type === "SglQuoted" && !part.dollar) {
      out += part.value;
    } else if (part.type === "SglQuoted" && part.dollar) {
      const decoded = decodeAnsiC(part.value ?? "");
      if (decoded === null) return null;
      out += decoded;
    } else if (part.type === "DblQuoted" && !part.dollar && part.parts) {
      const value = literal(part.parts, true);
      if (value === null) return null;
      out += value;
    } else {
      return null;
    }
  }
  return out;
}

// Bash ANSI-C quoting ($'...') is static: every documented escape resolves without
// running anything. An escape outside the documented set fails closed (null) rather
// than guessing what Bash would produce.
function decodeAnsiC(value: string): string | null {
  let out = "";
  for (let i = 0; i < value.length; i++) {
    // Bash uses the value only up to the first decoded NUL; escapes beyond it
    // are never part of the word, and an undocumented one must not fail the
    // decode of the prefix Bash would still run
    if (out.endsWith("\0")) break;
    const ch = value[i]!;
    if (ch !== "\\") {
      out += ch;
      continue;
    }
    const next = value[++i];
    if (next === undefined) return null;
    if (next === "c") {
      const target = value[++i];
      if (target === undefined) return null;
      const code = target.toUpperCase().charCodeAt(0);
      if (code < 0x40 || code > 0x5f) return null;
      out += String.fromCharCode(code & 0x1f);
      continue;
    }
    if (next === "x" || next === "u" || next === "U") {
      const width = next === "x" ? 2 : next === "u" ? 4 : 8;
      let hex = "";
      for (let n = 0; n < width; n++) {
        const digit = value[i + 1 + n];
        if (!/^[0-9a-fA-F]$/.test(digit ?? "")) break;
        hex += digit;
      }
      if (!hex.length) return null;
      i += hex.length;
      const code = parseInt(hex, 16);
      // fromCodePoint keeps astral code points (\U0001xxxx) intact where
      // fromCharCode would truncate them; beyond Unicode fails closed
      if (code > 0x10ffff || Number.isNaN(code)) return null;
      out += String.fromCodePoint(code);
      continue;
    }
    if (next >= "0" && next <= "7") {
      let oct = next;
      for (let n = 0; n < 2; n++) {
        const digit = value[i + 1];
        if (digit === undefined || digit < "0" || digit > "7") break;
        oct += digit;
        i++;
      }
      // \nnn is "the eight-bit character whose value is the octal value nnn":
      // Bash masks the value to eight bits, so \400 decodes to NUL and truncates
      // the value through the NUL rule below
      out += String.fromCharCode(parseInt(oct, 8) & 0xff);
      continue;
    }
    const simple: Record<string, string> = { a: "\x07", b: "\b", e: "\x1b", E: "\x1b",
      f: "\f", n: "\n", r: "\r", t: "\t", v: "\v", "\\": "\\", "'": "'", '"': '"', "?": "?" };
    const mapped = simple[next];
    if (mapped === undefined) return null;
    out += mapped;
  }
  // Bash terminates the quoted value at a decoded NUL: keep comparing the same
  // word Bash would run, never the bytes past it
  const nul = out.indexOf("\0");
  return nul === -1 ? out : out.slice(0, nul);
}

// GNU env -S splitting (coreutils manual, "Modified command invocation"): whitespace
// separates outside quotes; single quotes are literal except \\ and \'; double quotes
// honor the documented backslash escapes; \_ separates outside quotes and is a space
// inside double quotes; \c discards the rest. An undocumented escape makes env error
// out; returning null falls back to the conservative raw scan instead of guessing.
function splitEnvString(value: string): string[] | null {
  const words: string[] = [];
  let current = "";
  let quote: "'" | '"' | null = null;
  let discard = false;
  const separators = (ch: string) => {
    if (current) words.push(current);
    current = "";
    void ch;
  };
  for (let i = 0; i < value.length && !discard; i++) {
    const ch = value[i]!;
    if (quote === "'") {
      if (ch === "'") {
        quote = null;
      } else if (ch === "\\" && (value[i + 1] === "\\" || value[i + 1] === "'")) {
        current += value[++i];
      } else {
        current += ch;
      }
      continue;
    }
    if (quote === '"') {
      if (ch === '"') {
        quote = null;
      } else if (ch === "\\") {
        const next = value[++i];
        if (next === undefined) return null;
        if (next === "_") current += " ";
        else if (next === "c") return null; // env errors on \c inside double quotes
        else if ("\\\"'#\$fnrtv".includes(next)) current += unescapeChar(next);
        else return null;
      } else {
        current += ch;
      }
      continue;
    }
    if (/\s/.test(ch)) {
      separators(ch);
      continue;
    }
    if (ch === "'" || ch === '"') {
      quote = ch;
      continue;
    }
    if (ch === "\\") {
      const next = value[++i];
      if (next === undefined) return null;
      if (next === "_") separators(" ");
      else if (next === "c") discard = true;
      else if ("\\\"'#\$fnrtv".includes(next)) current += unescapeChar(next);
      else return null;
      continue;
    }
    current += ch;
  }
  if (quote !== null) return null;
  if (current || words.length) words.push(current);
  return words;
}

function unescapeChar(ch: string): string {
  switch (ch) {
    case "f": return "\f";
    case "n": return "\n";
    case "r": return "\r";
    case "t": return "\t";
    case "v": return "\v";
    default: return ch;
  }
}

const litWord = (value: string): Word => ({ parts: [{ type: "Lit", value }] });

// An operand is an env/sudo NAME=VALUE assignment when a '=' is provably in the
// static text: expansions only extend the value, never remove the separator.
function isAssignment(word: Word): boolean {
  const raw = literal(word.parts);
  if (raw !== null) return raw.includes("=");
  let text = "";
  for (const part of word.parts) {
    const piece = part.type === "Lit" && part.value !== undefined ? part.value
      : part.type === "SglQuoted" ? part.value ?? "" : null;
    if (piece === null) break;
    text += piece;
    if (text.includes("=")) return true;
  }
  return false;
}

function deniedWord(word: Word, denied: Set<string>): string | undefined {
  const raw = literal(word.parts);
  if (raw === null) return undefined;
  if (denied.has(raw)) return raw;
  return denied.has(basename(raw)) ? basename(raw) : undefined;
}

// The words a launcher option consumes and the argument it carries (`attached`, or the
// next word when words is 2); null when the launcher's table does not know the option.
function launcherOption(spec: Launcher, word: string): { words: number; key?: string; attached?: string } | null {
  if (word.startsWith("--")) {
    const eq = word.indexOf("=");
    const name = word.slice(2, eq < 0 ? undefined : eq);
    const kind = spec.long && Object.hasOwn(spec.long, name) ? spec.long[name] : undefined;
    if (!kind || (eq >= 0 && kind === "flag")) return null;
    if (eq >= 0) return { words: 1, key: name, attached: word.slice(eq + 1) };
    return kind === "value" ? { words: 2, key: name } : { words: 1 };
  }
  // the last flag char is reported as the key so exec-style flag switches (watch
  // -x) are detectable; no shell-command-value char is also a flag in any table
  let flag: string | undefined;
  for (let c = 1; c < word.length; c++) {
    const ch = word[c]!;
    if (spec.values.includes(ch)) {
      return c + 1 < word.length ? { words: 1, key: ch, attached: word.slice(c + 1) } : { words: 2, key: ch };
    }
    if (spec.optional?.includes(ch)) return { words: 1 };
    if (!spec.flags.includes(ch)) return null;
    flag = ch;
  }
  return { words: 1, key: flag };
}

// A shell command string (sh/bash/zsh/dash/ksh/mksh/ash/yash/fish -c/-C, su -c,
// flock -c, eval operands) is shell source, and full shell grammar cannot be
// parsed statically here. The floor therefore fails closed: every word after
// per-word quote removal and backslash unescaping is checked, so separators,
// subshells and grammar cannot hide a denied command. The deliberate cost is an
// over-block when an argument merely names a denied command (grep rm file); a
// missed command name is a bypass, so the trade is one-sided.
// A `$'...'` segment the outer shell passes through as literal text (e.g. inside a
// double-quoted or escaped operand) is decoded by the INNER shell before it runs, so
// the nested scan must decode it before the word split. An undecodable escape stays
// literal, mirroring Bash's own behavior for invalid ANSI-C escapes.
function decodeNestedAnsiC(value: string): string {
  let out = "";
  for (let i = 0; i < value.length;) {
    if (value[i] !== "$" || value[i + 1] !== "'") {
      out += value[i++]!;
      continue;
    }
    let j = i + 2;
    let inner = "";
    let closed = false;
    while (j < value.length) {
      if (value[j] === "\\" && j + 1 < value.length) {
        inner += value[j] + value[j + 1]!;
        j += 2;
        continue;
      }
      if (value[j] === "'") {
        closed = true;
        j++;
        break;
      }
      inner += value[j++]!;
    }
    if (!closed) {
      out += value.slice(i);
      break;
    }
    out += decodeAnsiC(inner) ?? `$'${inner}'`;
    i = j;
  }
  return out;
}

function deniedShellString(value: string, denied: Set<string>): string | undefined {
  // a backslash-newline joins its line to the next before any split sees it
  const joined = decodeNestedAnsiC(value.replace(/\\\r?\n/g, ""));
  let word = "";
  let quote: "'" | '"' | null = null;
  let comment = false;
  const check = (): string | undefined => {
    if (!word) return undefined;
    const command = basename(word);
    return denied.has(word) ? word : denied.has(command) ? command : undefined;
  };
  for (let i = 0; i < joined.length; i++) {
    const ch = joined[i]!;
    const prev = i > 0 ? joined[i - 1]! : "";
    if (comment) {
      // a Bash comment runs to the end of its line and cannot contain quotes,
      // so an apostrophe in one must not carry quote state to the next line
      if (ch === "\n") comment = false;
      continue;
    }
    // Separators (including `$` and backticks, whose substitutions stay opaque)
    // always split, quoted or not — the conservative side is the over-block. Quote
    // removal and backslash unescaping happen during the scan instead of after the
    // split, so an escaped separator joins the one word Bash would run.
    if (/[\s;&|<>(){}$`]/.test(ch)) {
      const hit = check();
      if (hit) return hit;
      word = "";
      continue;
    }
    // '#' opens a comment only at the start of an unquoted word that Bash also
    // treats as a word start — after whitespace, a command separator, or at the
    // string start. After '$', '{', a backtick, ')' or a redirect it is part of
    // the word ($#, ${#x}, `x`#y, )#x, >#f), and treating it as a comment would
    // hide the rest of the line.
    if (quote === null && !word && ch === "#" &&
        (prev === "" || /[\s;&|(]/.test(prev))) {
      comment = true;
      continue;
    }
    if (ch === "\\") {
      // single quotes keep backslashes literal; anywhere else the escaped
      // character joins the word, even when it is a separator or a quote
      if (quote === "'") {
        word += "\\";
        continue;
      }
      const next = joined[i + 1];
      if (next === undefined) {
        word += "\\";
        continue;
      }
      word += next;
      i++;
      continue;
    }
    if (quote === "'") {
      if (ch === "'") quote = null;
      else word += ch;
      continue;
    }
    if (quote === '"') {
      if (ch === '"') quote = null;
      else word += ch;
      continue;
    }
    if (ch === "'" || ch === '"') {
      quote = ch;
      continue;
    }
    word += ch;
  }
  return check();
}

function deniedCall(args: Word[], denied: Set<string>): string | undefined {
  for (let i = 0; i < args.length;) {
    const raw = literal(args[i++]!.parts);
    if (raw === null) break;
    const command = basename(raw);
    if (denied.has(raw)) return raw;
    if (denied.has(command)) return command;
    // `command -v/-V` reports what Bash would resolve and runs nothing; only the
    // execution forms (bare, -p) reach the launcher table below.
    if (command === "command") {
      let lookup = false;
      let sawEnd = false;
      while (i < args.length) {
        const word = literal(args[i]!.parts);
        if (word === null) break; // computed option: assume the execution form
        if (!sawEnd && word === "--") { sawEnd = true; i++; continue; }
        if (!sawEnd && word.startsWith("-")) {
          if (word.slice(1).includes("v") || word.slice(1).includes("V")) lookup = true;
          i++;
          continue;
        }
        break;
      }
      if (lookup) return undefined;
      continue;
    }
    // eval re-parses its operands as a command line: every static operand is a shell
    // string under the same rule as the interpreters' -c options
    if (command === "eval") {
      for (const arg of args.slice(i)) {
        const operand = literal(arg.parts);
        if (operand === null) continue; // computed operand outside the floor; later ones are not
        const hit = deniedShellString(operand, denied);
        if (hit) return hit;
      }
      return undefined;
    }
    const spec = Object.hasOwn(LAUNCHERS, command) ? LAUNCHERS[command]! : undefined;
    if (!spec) break;
    let positionals = spec.positionals ?? 0;
    let endOfOptions = false;
    let execMode = false;
    while (i < args.length) {
      const word = literal(args[i]!.parts);
      if (!endOfOptions && word === "--") {
        // -- ends option handling, not operand handling: the configured duration and
        // the command word still follow
        endOfOptions = true;
        i++;
        continue;
      }
      // plus-prefixed options are option words too: bash +m -c 'rm y' still runs
      // the command string, so a leading + must not end option handling
      if (!endOfOptions && word !== null && (word.startsWith("-") || word.startsWith("+"))) {
        const option = launcherOption(spec, word);
        if (!option) {
          const later = args.slice(i + 1);
          for (const w of later) {
            const hit = deniedWord(w, denied);
            if (hit) return hit;
          }
          // an unknown option ends confident parsing; the remaining words are
          // re-parsed as a command line so a nested interpreter's shell source
          // (sh -c 'rm y' behind a misspelled sudo option) is still scanned
          const nested = deniedCall(later, denied);
          if (nested) return nested;
          // a launcher that runs shell source executes the remaining words itself
          // even with its option rules lost (bash --debug -c 'rm y', watch --x):
          // every later word is shell source under the same rule as the -c options
          if (spec.shell || spec.shellLong || (spec.operandShell && !execMode)) {
            for (const w of later) {
              const raw = literal(w.parts);
              if (raw === null) continue; // computed operand outside the floor
              const hit = deniedShellString(raw, denied);
              if (hit) return hit;
            }
          }
          return undefined;
        }
        if (command === "env" && (option.key === "S" || option.key === "split-string")) {
          // env re-splits this string into its own command line, options included
          const value = option.attached ?? (args[i + 1] ? literal(args[i + 1]!.parts) : null);
          const rest = args.slice(i + option.words);
          if (value === null) return rest.map((w) => deniedWord(w, denied)).find((hit) => hit);
          const split = splitEnvString(value);
          if (split === null) {
            // env would reject the escape; conservatively scan the raw words
            return deniedCall([...value.split(/\s+/).filter((w) => w).map(litWord), ...rest], denied);
          }
          return deniedCall([litWord("env"), ...split.map(litWord), ...rest], denied);
        }
        if (spec.execOptions) {
          // watch -x, -xt and --exec all switch the operand to a direct argument
          // vector; the flag char is lost from group keys, and the long name must
          // match exactly rather than as a character run (--exact is not --exec).
          // A value-taking char ends the cluster: its operand is a value, not a
          // flag (-nx sets -n to "x" and still runs the operand through the shell)
          const cluster = word.startsWith("--") ? "" : word.slice(1).split("=", 1)[0]!;
          const longName = word.startsWith("--") ? word.slice(2).split("=", 1)[0]! : "";
          let execFlag = false;
          for (const c of cluster) {
            if (spec.values.includes(c) || spec.optional?.includes(c)) break;
            if (spec.execOptions!.includes(c)) execFlag = true;
          }
          if (execFlag || (longName !== "" && spec.execOptions.includes(longName))) {
            execMode = true;
          }
        }
        if ((spec.shell?.includes(option.key ?? "") ||
             (spec.shellLong?.includes(option.key ?? "") ?? false)) && option.key) {
          const value = option.attached ?? (args[i + 1] ? literal(args[i + 1]!.parts) : null);
          if (value !== null) {
            const hit = deniedShellString(value, denied);
            if (hit) return hit;
          }
        }
        i += option.words;
        continue;
      }
      // assignments are operands: an option-looking word (--split-string=...) must be
      // parsed as an option above before the '=' rule can claim it
      if (spec.assigns && isAssignment(args[i]!)) {
        i++;
        continue;
      }
      if (positionals === 0) {
        // these launchers run the remaining words as a fresh command line; the
        // recursion parses it through the same launcher table (strictly smaller
        // argument list, so it terminates)
        if (spec.thenCommand || execMode) return deniedCall(args.slice(i), denied);
        // watch runs its operand through sh -c unless --exec switched it to a
        // direct argument vector, which the recursion above parses instead
        if (spec.operandShell && !execMode) {
          for (const w of args.slice(i)) {
            const raw = literal(w.parts);
            if (raw === null) continue; // computed operand outside the floor
            const hit = deniedShellString(raw, denied);
            if (hit) return hit;
          }
        }
        break;
      }
      // the positional itself can name the command (busybox rm): check it as a word
      const pw = literal(args[i]!.parts);
      if (pw !== null) {
        if (denied.has(pw)) return pw;
        const pc = basename(pw);
        if (denied.has(pc)) return pc;
      }
      positionals--;
      i++;
    }
  }
}

export default function (pi: ExtensionAPI) {
  let parser: ShellParser | undefined;
  let shellHintShown = false;
  function reportUnavailable(notify: (message: string) => void) {
    if (shellHintShown) return;
    notify(`Optional java-profiler Bash check inactive: shell parser unavailable. ${SETUP_HINT}`);
    shellHintShown = true;
  }
  pi.on("session_start", (_event, ctx) => {
    shellHintShown = false;
    const missing = [];
    const missingShell = !["lib/index.js", "main.wasm"].every((file) => existsSync(join(shellPackage(), file)));
    if (!MARKDOWN_WHEELS.every((wheel) => existsSync(join(parserRoot(), wheel)))) missing.push("Markdown");
    if (missingShell) missing.push("Bash");
    if (missing.length && ctx.hasUI) {
      ctx.ui.notify(`Optional java-profiler checks not installed: ${missing.join(", ")}. ${SETUP_HINT}`, "info");
      shellHintShown = missingShell;
    }
  });
  pi.on("tool_call", async (event, ctx) => {
    if (event.toolName !== "bash") return undefined;
    const { rules: denied, inactiveReason } = deniedCommands(ctx.cwd);
    if (inactiveReason) {
      console.error(`permissions floor: ${inactiveReason}`);
    }
    if (!denied.size) return undefined;
    const text = String(event.input.command ?? "");
    let tree: Node;
    try {
      parser ??= await loadParser();
      tree = await parser.parse(text, { variant: parser.LangVariant.LangBash, keepComments: false });
    } catch (error) {
      // Syntax errors come from the loaded parser; import and WASM startup errors do not.
      if ((error as { code?: string } | null)?.code === "SH_SYNTAX_PARSE") {
        return { block: true, reason: "Could not parse this command as Bash; use syntax supported by the shell guard." };
      }
      reportUnavailable((message) => {
        if (ctx.hasUI) ctx.ui.notify(message, "info");
        else console.error(message);
      });
      return undefined;
    }
    let hit: { rule: string; node: Node } | undefined;
    parser.walk(tree, {
      enter(node) {
        if (hit) return false;
        const rule = node.type === "CallExpr" ? deniedCall(node.args ?? [], denied)
          : node.type === "TimeClause" && denied.has("time") ? "time" : undefined;
        if (rule) hit = { rule, node };
      },
      exit() { if (hit) return false; },
    });
    if (hit) {
      // The AST stores byte offsets, not JavaScript string indices.
      const segment = Buffer.from(text).subarray(hit.node.start, Math.min(hit.node.end, hit.node.start + 256)).toString("utf8");
      return { block: true, reason: `Blocked \`${segment}\`: the canonical policy denies Bash(${hit.rule}:*) in agent sessions.` };
    }
    return undefined;
  });
}
