// Copyright 2026, Datadog, Inc.
import type { ExtensionAPI } from "@earendil-works/pi-coding-agent";
import { spawnSync } from "node:child_process";
import { mkdtempSync, openSync, readFileSync, readlinkSync, readSync, realpathSync, rmSync, writeFileSync,
  closeSync, fstatSync } from "node:fs";
import { createHash } from "node:crypto";
import { tmpdir } from "node:os";
import { basename, dirname, isAbsolute, join, relative, resolve, sep } from "node:path";
import { O_NONBLOCK, O_RDONLY } from "node:constants";
import { fileURLToPath } from "node:url";
import { homedir } from "node:os";

// The checker subprocess is digest-pinned: an untrusted branch must not gain code
// execution through the guard (a session on a fork could otherwise turn any markdown
// write into execution of that branch's checker). The worktree copy runs only when it
// matches this digest; otherwise origin/main's blob runs if it matches; otherwise the
// check is skipped with a diagnostic. Update the digest whenever check-doc-links.py
// changes (test_doc_links_guard.sh fails on drift).
const CHECKER_SHA256 = "301049edcf9fb2710a381ec1cd7bc918c83ca2cbf6f9c897d1b6b9815467a9c4";
// A violation verdict always carries doc:line diagnostics; a bare exit 1 without them
// is a checker failure, never a reason to block.
const VIOLATION_MARKERS = [": broken link ", ": unclosed code fence"];
// The checker scripts stay orders of magnitude below this; a larger candidate is a
// mismatch, not a full read into memory.
const CHECKER_SIZE_LIMIT = 4 << 20;
const PREVIEW_LIMIT = 8 << 20;

// pi's edit tool matches against LF-normalized content and falls back to fuzzy matching
// (edit-diff.ts): trailing whitespace, smart quotes, Unicode dashes and spaces compare
// equal, all edits match the same original text, and when any edit needed the fuzzy
// fallback the touched lines are rewritten from the normalized text while every other
// line keeps its original bytes. previewEdits() reproduces that result so the checker
// sees the document pi would write; null means pi's own edit would fail (allow).
const toLF = (t: string) => t.replace(/\r\n/g, "\n").replace(/\r/g, "\n");
const fuzzyNorm = (t: string) =>
  t.normalize("NFKC").split("\n").map((l) => l.trimEnd()).join("\n")
    .replace(/[\u2018\u2019\u201A\u201B]/g, "'")
    .replace(/[\u201C\u201D\u201E\u201F]/g, '"')
    .replace(/[\u2010\u2011\u2012\u2013\u2014\u2015\u2212]/g, "-")
    .replace(/[\u00A0\u2002-\u200A\u202F\u205F\u3000]/g, " ");
const lineSpans = (t: string) => {
  let o = 0;
  const spans = (t.match(/[^\n]*\n|[^\n]+/g) ?? []).map((l) => ({ start: o, end: (o += l.length) }));
  // the logical line after a trailing newline (or in an empty text) has no span in the
  // regex output; without it a fuzzy-normalized final line would shift every later
  // line index and discard the whole preview
  if (t === "" || t.endsWith("\n")) spans.push({ start: o, end: o });
  return spans;
};
type Repl = { index: number; length: number; text: string };
const applyRepls = (content: string, repls: Repl[], offset = 0) => {
  let out = content;
  for (const r of [...repls].sort((a, b) => b.index - a.index)) {
    out = out.slice(0, r.index - offset) + r.text + out.slice(r.index - offset + r.length);
  }
  return out;
};
export function previewEdits(original: string, edits: Record<string, unknown>[]): string | null {
  const content = toLF(original);
  const olds: string[] = [];
  const news: string[] = [];
  for (const e of edits) {
    if (typeof e?.oldText !== "string" || e.oldText === "") return null;
    olds.push(toLF(e.oldText));
    news.push(typeof e.newText === "string" ? toLF(e.newText) : "");
  }
  if (olds.length === 0) return null;
  const fuzzy = !olds.every((o) => content.includes(o));
  const base = fuzzy ? fuzzyNorm(content) : content;
  // Uniqueness is judged on normalized text; computing it once per preview instead of
  // per edit keeps a many-edit batch linear in the document size.
  const normalized = fuzzy ? base : fuzzyNorm(base);
  const repls: Repl[] = [];
  for (let n = 0; n < olds.length; n++) {
    let needle = olds[n]!;
    let index = base.indexOf(needle);
    if (index === -1) {
      needle = fuzzyNorm(needle);
      index = base.indexOf(needle);
    }
    if (index === -1) return null;
    // Count occurrences the way pi's edit tool does (split semantics: non-overlapping,
    // on the normalized text). An index-based second search can re-count overlapping
    // regions of one match and discard a replacement pi would apply.
    const normalizedNeedle = fuzzy ? needle : fuzzyNorm(needle);
    if (normalizedNeedle === "") {
      // a needle that normalizes to empty matches between characters: pi's split
      // counts one occurrence only while the document is a single character
      if (normalized.length > 2) return null;
    } else {
      const first = normalized.indexOf(normalizedNeedle);
      if (first !== -1 && normalized.indexOf(normalizedNeedle, first + normalizedNeedle.length) !== -1) {
        return null; // not unique
      }
    }
    repls.push({ index, length: needle.length, text: news[n]! });
  }
  repls.sort((a, b) => a.index - b.index);
  for (let n = 1; n < repls.length; n++) {
    if (repls[n - 1]!.index + repls[n - 1]!.length > repls[n]!.index) return null; // overlap
  }
  if (!fuzzy) return applyRepls(base, repls);
  // widen each replacement to the lines it touches and rewrite those from the normalized
  // text; every other line keeps its original text
  const ol = lineSpans(content);
  const bl = lineSpans(base);
  if (ol.length !== bl.length) return null;
  const groups: { start: number; end: number; repls: Repl[] }[] = [];
  for (const r of repls) {
    const start = bl.findIndex((l) => r.index >= l.start && r.index < l.end);
    if (start === -1) return null;
    let end = start;
    while (end < bl.length && bl[end]!.end < r.index + r.length) end++;
    if (end >= bl.length) return null;
    const last = groups[groups.length - 1];
    if (last && start < last.end) {
      last.end = Math.max(last.end, end + 1);
      last.repls.push(r);
    } else {
      groups.push({ start, end: end + 1, repls: [r] });
    }
  }
  let out = "";
  let pos = 0;
  for (const g of groups) {
    out += content.slice(pos, ol[g.start]!.start);
    out += applyRepls(base.slice(bl[g.start]!.start, bl[g.end - 1]!.end), g.repls, bl[g.start]!.start);
    pos = ol[g.end - 1]!.end;
  }
  return out + content.slice(pos);
}

// In-loop floor for the doc-reference constraint that utils/check-doc-links.py enforces
// repo-wide: markdown an agent writes may not contain a link to a path the repository
// does not have. The pi adapter runs the checker itself on the document the call would
// produce (--check-file), so the two can never disagree; the Claude Code adapter lives
// in .claude/hooks/doc-links-guard.py. A floor, not a sandbox: other write paths (bash
// sed -i) bypass it, and a checker that yields no verdict must not wedge the agent.
const CHECKER_TIMEOUT_MS = 15_000;

// Follow symlinks on the final component chain, bounded like the kernel's ELOOP limit;
// stops at the first non-link so the caller can anchor at the file a write creates.
function resolveSymlinkComponents(p: string): string {
  for (let n = 0; n < 16; n++) {
    let link: string;
    try {
      link = readlinkSync(p);
    } catch {
      return p; // not a symlink (or already gone)
    }
    p = isAbsolute(link) ? link : join(dirname(p), link);
  }
  return p;
}

// Why a finished checker run produced no verdict (status 0 or 1), or null when it did.
// The write is still allowed; the caller reports this bounded reason.
function noVerdict(res: {
  error?: Error; signal?: string | null; status: number | null; stderr?: unknown;
}): string | null {
  let reason: string;
  if (res.error) {
    reason = (res.error as { code?: string }).code === "ETIMEDOUT"
      ? `checker timed out after ${CHECKER_TIMEOUT_MS / 1000}s`
      : `checker did not run: ${res.error.message}`;
  } else if (res.signal) {
    reason = `checker terminated by ${res.signal}`;
  } else if (res.status === 0 || res.status === 1) {
    return null;
  } else {
    const stderr = String(res.stderr ?? "").trim();
    reason = res.status === 2 ? stderr : `checker exited with status ${res.status}: ${stderr}`;
  }
  return reason.slice(0, 2048);
}

export default function (pi: ExtensionAPI) {
  // cwd → repository root. The checker lives at the root's utils/, so a session whose
  // cwd is a subdirectory resolves the root once and reuses it.
  const rootCache = new Map<string, string>(); // failures are never stored
  // null: confirmed non-checkout (fail open, silent). string: an operational lookup
  // failure — the check is unavailable and the reason is reported, not swallowed.
  function repoRoot(cwd: string): string | null | { unavailable: string } {
    const cached = rootCache.get(cwd);
    if (cached !== undefined) return cached;
    const res = spawnSync("git", ["rev-parse", "--show-toplevel"], {
      cwd, encoding: "utf8", timeout: 10_000,
    });
    // git reports the symlink-resolved root (macOS /var → /private/var); the tool's
    // cwd may be the symlinked form, so both sides go through realpathSync before the
    // containment comparison. A failed lookup is never cached: a transient git error
    // must disable the guard for one call, not for the session.
    if (res.error) return { unavailable: `git lookup failed: ${res.error.message}` };
    if (res.status !== 0) {
      const stderr = String(res.stderr ?? "").trim();
      if (res.status === 128 && stderr.includes("not a git repository")) return null;
      return { unavailable: `git lookup failed: exit ${res.status}: ${stderr.slice(0, 256)}` };
    }
    // Only git's terminating line ending is stripped: a checkout directory whose name
    // ends in whitespace is a valid checkout, and trimming more would answer a
    // different path than the one the tool writes to.
    const reported = String(res.stdout).replace(/\r?\n$/, "");
    let root: string;
    try {
      root = realpathSync(reported);
    } catch (error) {
      return { unavailable: `checkout root is not resolvable: ${(error as Error).message}` };
    }
    rootCache.set(cwd, root);
    return root;
  }

  // Read at most limit+1 bytes of a regular file, opened nonblocking so a swapped-in
  // named pipe cannot hang the tool call beyond the checker timeout's reach; null when
  // the entry is not a regular file.
  function readRegular(path: string, limit: number): Buffer | null {
    let fd: number;
    try {
      fd = openSync(path, O_RDONLY | O_NONBLOCK);
    } catch {
      return null;
    }
    try {
      if (!fstatSync(fd).isFile()) return null;
      const chunks: Buffer[] = [];
      let remaining = limit + 1;
      while (remaining > 0) {
        const buf = Buffer.alloc(Math.min(1 << 16, remaining));
        const read = readSync(fd, buf);
        if (read === 0) break;
        chunks.push(read === buf.length ? buf : buf.subarray(0, read));
        remaining -= read;
      }
      return Buffer.concat(chunks);
    } catch {
      return null;
    } finally {
      closeSync(fd);
    }
  }

    // Path to a staged python file whose bytes hash to the pinned digest, or null when
    // neither the worktree copy nor origin/main's blob matches. The verified bytes are
    // staged and executed from the staging copy, never from the worktree path: hashing
    // a path and executing that path leaves a window where a concurrent writer swaps
    // the file between the two.
    function checkerFile(root: string): { file: string; dir: string } | null {
      let bytes: Buffer;
      let dir: string;
      try {
        bytes = readRegular(join(root, "utils/check-doc-links.py"), CHECKER_SIZE_LIMIT)
          ?? Buffer.alloc(0);
        dir = mkdtempSync(join(tmpdir(), "doc-links-checker-"));
      } catch (error) {
        // mkdtemp failure is a staging failure like any other: skip, never throw out
        // of the tool_call handler
        console.error(`doc-links guard: checker staging failed (${(error as Error).message}); doc-link check skipped`);
        return null;
      }
      if (bytes.length === 0 || bytes.length > CHECKER_SIZE_LIMIT ||
          createHash("sha256").update(bytes).digest("hex") !== CHECKER_SHA256) {
        const res = spawnSync("git", ["show", "refs/remotes/origin/main:utils/check-doc-links.py"],
          { cwd: root, encoding: "buffer", timeout: 10_000, maxBuffer: CHECKER_SIZE_LIMIT + 1 });
        bytes = res.status === 0 ? res.stdout : Buffer.alloc(0);
        if (bytes.length === 0 || bytes.length > CHECKER_SIZE_LIMIT ||
            createHash("sha256").update(bytes).digest("hex") !== CHECKER_SHA256) {
          rmSync(dir, { force: true, recursive: true });
          console.error("doc-links guard: no checker matching the pinned digest; doc-link check skipped");
          return null;
        }
      }
      try {
        const file = join(dir, "check-doc-links.py");
        writeFileSync(file, bytes);
        return { file, dir };
      } catch (error) {
        rmSync(dir, { force: true, recursive: true });
        console.error(`doc-links guard: checker staging failed (${(error as Error).message}); doc-link check skipped`);
        return null;
      }
    }

  pi.on("tool_call", async (event, ctx) => {
    const tool = String(event.toolName);
    if (tool !== "write" && tool !== "edit") return undefined;
    const input = event.input as Record<string, unknown>;
    // Pi's file tools accept `@path` mentions; the guard must see the same path. Pi's
    // normalizePath resolves exactly the /^file:\/\// forms through fileURLToPath and
    // does not catch its throw, so the guard mirrors that: an unresolvable URL fails
    // pi's own path resolution and the tool writes nothing — allowing is sound. A raw
    // file:// path left unnormalized anchors relative links against a garbage document
    // path instead of the one the tool writes.
    let p = String(input.path ?? input.file_path ?? "").replace(/^@/, "");
    if (/^file:\/\//.test(p)) {
      try {
        p = fileURLToPath(p);
      } catch {
        return undefined; // pi's normalizePath throws the same way: the tool call fails
      }
    }
    // pi's normalizePath expands ~ and ~/ against the home directory; the guard must
    // resolve the same target or its containment decision answers a different path
    if (p === "~" || p.startsWith("~/")) {
      p = join(homedir(), p.slice(1));
    }
    // Check the document the call would produce, never just the introduced fragment:
    // a fragment's code fences balance against the surrounding file, so fragment-only
    // checking false-blocks valid edits and misses breaks formed by the combination.
    let cwd: string;
    try {
      cwd = realpathSync(ctx.cwd);
    } catch {
      return undefined; // vanished cwd: allow, the tool call itself will fail
    }
    const root = repoRoot(cwd);
    if (root === null) return undefined; // not a checkout: nothing to check against
    if (typeof root === "object") {
      // A failed git lookup is operational, not a confirmed non-checkout: keep the
      // fail-open behavior but report the bounded reason instead of disabling silently.
      console.error(`doc-links guard: check unavailable: ${root.unavailable.slice(0, 2048)}`);
      return undefined;
    }
    let abs = isAbsolute(p) ? p : resolve(cwd, p);
    try {
      abs = realpathSync(abs); // pi may pass the symlinked path (macOS /var)
    } catch {
      // pi's EDIT lookup falls back to the NFKC-normalized spelling when the exact
      // path is missing (a nonbreaking space in the request, plain space on disk);
      // mirror that order so the guard validates the file pi would actually edit.
      // A write never looks a path up — it creates the exact requested spelling —
      // so the folded lookup would validate a different file than the one pi writes
      let found = false;
      if (tool === "edit") {
        const normalized = (isAbsolute(p) ? p : resolve(cwd, p))
          .split(sep).map((c) => c.replace(/[\u00A0\u2002-\u200A\u202F\u205F\u3000]/g, " ")).join(sep);
        if (normalized !== abs) {
          try {
            abs = realpathSync(normalized);
            found = true;
          } catch {
            // fall through to the existing-ancestor walk on the requested spelling
          }
        }
      }
      if (!found) {
        // not on disk yet: pi's write creates missing parent directories, so resolve
        // through the deepest existing ancestor instead of skipping the check
        const tail: string[] = [];
        let probe = abs;
        for (;;) {
          // pi's write follows symlinks: a dangling link names the file the write
          // creates, so its components resolve before the document path is derived
          probe = resolveSymlinkComponents(probe);
          try {
            // tail holds the components below the existing ancestor, deepest first
            abs = join(realpathSync(dirname(probe)), basename(probe), ...tail);
            break;
          } catch {
            const parent = dirname(probe);
            if (parent === probe) return undefined; // no existing ancestor: allow
            tail.unshift(basename(probe));
            probe = parent;
          }
        }
      }
    }
    // The Markdown test applies to the canonical path as well as the name pi passed:
    // an edit through a suffixless alias to a Markdown file is an edit of Markdown.
    if (!/\.(md|markdown)$/i.test(p) && !/\.(md|markdown)$/i.test(abs)) return undefined;
    const rel = relative(root, abs);
    // "..notes" is a file whose name starts with dots, not an outside path
    if (rel === ".." || rel.startsWith(`..${sep}`) || isAbsolute(rel) || rel === "") {
      return undefined; // outside the checkout
    }
    let doc: string | null = null;
    if (tool === "write") {
      if (typeof input.content === "string") doc = input.content;
    } else {
      // Bounded regular-file read, like the Claude adapter: a named pipe or an
      // oversized target must not hang or balloon the tool_call handler.
      const blob = readRegular(abs, PREVIEW_LIMIT);
      if (blob === null || blob.length > PREVIEW_LIMIT) {
        console.error(`doc-links guard: check unavailable: edit target is not a readable regular file within ${PREVIEW_LIMIT} bytes: ${abs}`);
        return undefined; // allow; the edit call itself will fail on such a target
      }
      // pi's edit tool carries {edits: [{oldText, newText}]}; other harnesses use a
      // single old/new pair. previewEdits() applies pi's matching semantics (LF
      // normalization, fuzzy fallback), so a call pi would accept is checked too.
      const edits = Array.isArray(input.edits)
        ? (input.edits as Record<string, unknown>[])
        : [{ oldText: input.oldText ?? input.old_string, newText: input.newText ?? input.new_string }];
      doc = previewEdits(blob.toString("utf8"), edits); // null: pi's edit would fail, so allow
    }
    if (doc === null) return undefined;
    const checker = checkerFile(root);
    if (!checker) return undefined; // untrusted checker: skip rather than execute
    // "./" keeps a root-level "-notes.md" from being parsed as an option
    const relArg = rel.startsWith("-") ? `./${rel}` : rel;
    let res;
    try {
      res = spawnSync(
        // -I: no PYTHON* variables, user site or script directory on sys.path, so a
        // PYTHONPATH naming an untrusted checkout cannot shadow a stdlib module
        "python3", ["-I", checker.file, "--root", root, "--check-file", relArg],
        { cwd: root, input: doc, encoding: "utf8", timeout: CHECKER_TIMEOUT_MS },
      );
      // spawnSync kills only the checker on timeout; its git children are bounded by
      // the checker's own 10s deadline, so they cannot outlive it by more than that
    } finally {
      // Best-effort cleanup in one recursive pass: a cleanup error is reported on its
      // own and must never override the checker's verdict.
      try {
        rmSync(checker.dir, { force: true, recursive: true });
      } catch (error) {
        console.error(`doc-links guard: checker staging cleanup failed: ${(error as Error).message}`);
      }
    }
    const unavailable = noVerdict(res);
    if (unavailable !== null) {
      console.error(`doc-links guard: check unavailable: ${unavailable}`);
      return undefined;
    }
    if (res.status === 1) {
      const stdout = String(res.stdout);
      if (!VIOLATION_MARKERS.some((marker) => stdout.includes(marker))) {
        console.error("doc-links guard: check unavailable: checker reported a violation status without a violation diagnostic");
        return undefined;
      }
      // --check-file reports every violation in the whole document, pre-existing ones too
      return {
        block: true,
        reason: `Blocked: the resulting document contains doc-link violations.\n${stdout.trim()}`,
      };
    }
    return undefined;
  });
}
