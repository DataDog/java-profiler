// Copyright 2026, Datadog, Inc.
import type { ExtensionAPI } from "@earendil-works/pi-coding-agent";
import { spawnSync } from "node:child_process";
import { existsSync } from "node:fs";
import { homedir } from "node:os";
import { basename, join } from "node:path";
import { pathToFileURL } from "node:url";

const TRUSTED_REF = "refs/remotes/origin/main";
const DENY_RULE = /^Bash\((.+):\*\)$/;
// Launcher options: `values`/"value" take an argument (attached or the next word),
// `optional` only an attached one. An option missing from the table makes every later
// literal word a candidate, so an unmodeled option cannot hide a denied command.
type Launcher = {
  flags: string; values: string; optional?: string; positionals?: number;
  long?: Record<string, "flag" | "value" | "optional">;
};
const LAUNCHERS: Record<string, Launcher> = {
  env: { flags: "0iv", values: "uCS", long: { "ignore-environment": "flag", null: "flag",
    debug: "flag", unset: "value", chdir: "value", "split-string": "value" } },
  exec: { flags: "cl", values: "a" },
  export: { flags: "fnp", values: "" },
  nohup: { flags: "", values: "" },
  command: { flags: "pvV", values: "" },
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
  watch: { flags: "bcCegprtwx", values: "nq", optional: "d", long: { interval: "value",
    differences: "optional", beep: "flag", color: "flag", chgexit: "flag", errexit: "flag",
    exec: "flag", "no-title": "flag", precise: "flag", equexit: "value" } },
  // the duration operand precedes the command
  timeout: { flags: "v", values: "ks", positionals: 1, long: { "kill-after": "value",
    signal: "value", "preserve-status": "flag", foreground: "flag", verbose: "flag" } },
};
const deniedCommandsCache = new Map<string, Set<string>>();

function deniedCommands(cwd: string): Set<string> {
  const cached = deniedCommandsCache.get(cwd);
  if (cached !== undefined) return cached;
  // Read the remote-tracking ref, never settings from the branch under inspection.
  const res = spawnSync("git", ["show", `${TRUSTED_REF}:.claude/settings.json`], {
    cwd, encoding: "utf8", timeout: 10_000,
  });
  if (res.status !== 0) {
    console.error(`permissions floor: failed to read ${TRUSTED_REF}:.claude/settings.json; deny rules are inactive`);
    return new Set();
  }
  try {
    const deny: unknown[] = JSON.parse(res.stdout)?.permissions?.deny ?? [];
    const rules = new Set(deny.map((r) => DENY_RULE.exec(String(r))?.[1]).filter((c): c is string => !!c));
    deniedCommandsCache.set(cwd, rules);
    return rules;
  } catch {
    console.error(`permissions floor: invalid deny rules in ${TRUSTED_REF}:.claude/settings.json`);
    return new Set();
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

const litWord = (value: string): Word => ({ parts: [{ type: "Lit", value }] });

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
  for (let c = 1; c < word.length; c++) {
    const ch = word[c]!;
    if (spec.values.includes(ch)) {
      return c + 1 < word.length ? { words: 1, key: ch, attached: word.slice(c + 1) } : { words: 2, key: ch };
    }
    if (spec.optional?.includes(ch)) return { words: 1 };
    if (!spec.flags.includes(ch)) return null;
  }
  return { words: 1 };
}

function deniedCall(args: Word[], denied: Set<string>): string | undefined {
  for (let i = 0; i < args.length;) {
    const raw = literal(args[i++]!.parts);
    if (raw === null) break;
    const command = basename(raw);
    if (denied.has(raw)) return raw;
    if (denied.has(command)) return command;
    const spec = Object.hasOwn(LAUNCHERS, command) ? LAUNCHERS[command]! : undefined;
    if (!spec) break;
    let positionals = spec.positionals ?? 0;
    while (i < args.length) {
      if (/^[A-Za-z_][A-Za-z0-9_]*=/.test(args[i]!.parts[0]?.value ?? "")) {
        i++;
        continue;
      }
      const word = literal(args[i]!.parts);
      if (word === "--") {
        i++;
        break;
      }
      if (word === null || !word.startsWith("-")) {
        if (positionals === 0) break;
        positionals--;
        i++;
        continue;
      }
      const option = launcherOption(spec, word);
      if (!option) {
        for (const later of args.slice(i + 1)) {
          const hit = deniedWord(later, denied);
          if (hit) return hit;
        }
        return undefined;
      }
      if (command === "env" && (option.key === "S" || option.key === "split-string")) {
        // env re-splits this string into its own command line, options included
        const value = option.attached ?? (args[i + 1] ? literal(args[i + 1]!.parts) : null);
        const rest = args.slice(i + option.words);
        if (value === null) return rest.map((w) => deniedWord(w, denied)).find((hit) => hit);
        const split = value.split(/[ \t\n]+/).filter((w) => w).map(litWord);
        return deniedCall([litWord("env"), ...split, ...rest], denied);
      }
      i += option.words;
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
    const denied = deniedCommands(ctx.cwd);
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
      return { block: true, reason: `Blocked \`${segment}\`: .claude/settings.json denies Bash(${hit.rule}:*) in agent sessions.` };
    }
    return undefined;
  });
}
