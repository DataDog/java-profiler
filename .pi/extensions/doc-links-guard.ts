// Copyright 2026, Datadog, Inc.
import type { ExtensionAPI } from "@earendil-works/pi-coding-agent";
import { spawnSync } from "node:child_process";
import { mkdtempSync, readFileSync, realpathSync, rmSync, writeFileSync } from "node:fs";
import { createHash } from "node:crypto";
import { tmpdir } from "node:os";
import { basename, dirname, isAbsolute, join, relative, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";
import { homedir } from "node:os";

// The checker subprocess is digest-pinned: an untrusted branch must not gain code
// execution through the guard (a session on a fork could otherwise turn any markdown
// write into execution of that branch's checker). The worktree copy runs only when it
// matches this digest; otherwise origin/main's blob runs if it matches; otherwise the
// check is skipped with a diagnostic. Update the digest whenever check-doc-links.py
// changes (test_doc_links_guard.sh fails on drift).
const CHECKER_SHA256 = "a5554e4e1bcd048fd791189ee8cac957d028ce5ff2c1e6fa191667bf36586330";

// In-loop floor for the doc-reference constraint that utils/check-doc-links.py enforces
// repo-wide: markdown an agent writes may not introduce a link to a path the repository
// does not have. The pi adapter runs the checker itself on the document the call would
// produce (--check-file), so the two can never disagree; the Claude Code adapter lives
// in .claude/hooks/doc-links-guard.py. A floor, not a sandbox: other write paths (bash
// sed -i) bypass it, and exit 2 (environment error) must not wedge the agent.
export default function (pi: ExtensionAPI) {
  // cwd → repository root. The checker lives at the root's utils/, so a session whose
  // cwd is a subdirectory resolves the root once and reuses it.
  const rootCache = new Map<string, string>(); // failures are never stored
  function repoRoot(cwd: string): string | null {
    const cached = rootCache.get(cwd);
    if (cached !== undefined) return cached;
    const res = spawnSync("git", ["rev-parse", "--show-toplevel"], {
      cwd, encoding: "utf8", timeout: 10_000,
    });
    // git reports the symlink-resolved root (macOS /var → /private/var); the tool's
    // cwd may be the symlinked form, so both sides go through realpathSync before the
    // containment comparison. A failed lookup is never cached: a transient git error
    // must disable the guard for one call, not for the session.
    if (res.status !== 0) return null; // a failed lookup is never cached
    const root = realpathSync(String(res.stdout).trim());
    rootCache.set(cwd, root);
    return root;
  }

  // Path to a staged python file whose bytes hash to the pinned digest, or null when
  // neither the worktree copy nor origin/main's blob matches. The verified bytes are
  // staged and executed from the staging copy, never from the worktree path: hashing
  // a path and executing that path leaves a window where a concurrent writer swaps
  // the file between the two.
  function checkerFile(root: string): string | null {
    let bytes: Buffer | null = null;
    try {
      bytes = readFileSync(join(root, "utils/check-doc-links.py"));
    } catch {
      // fall through to origin/main
    }
    if (!bytes || createHash("sha256").update(bytes).digest("hex") !== CHECKER_SHA256) {
      const res = spawnSync("git", ["show", "refs/remotes/origin/main:utils/check-doc-links.py"],
        { cwd: root, encoding: "buffer", timeout: 10_000, maxBuffer: 4 << 20 });
      bytes = res.status === 0 ? res.stdout : null;
      if (!bytes || createHash("sha256").update(bytes).digest("hex") !== CHECKER_SHA256) {
        console.error("doc-links guard: no checker matching the pinned digest; doc-link check skipped");
        return null;
      }
    }
    // stdin carries the document, so the verified bytes are staged on disk; a
    // staging failure must skip the check, not throw out of the tool_call handler
    try {
      const dir = mkdtempSync(join(tmpdir(), "doc-links-checker-"));
      const file = join(dir, "check-doc-links.py");
      writeFileSync(file, bytes);
      return file;
    } catch {
      console.error("doc-links guard: checker staging failed; doc-link check skipped");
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
    if (!/\.(md|markdown)$/i.test(p)) return undefined;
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
    if (!root) return undefined; // not a checkout: nothing to check against
    let abs = isAbsolute(p) ? p : resolve(cwd, p);
    try {
      abs = realpathSync(abs); // pi may pass the symlinked path (macOS /var)
    } catch {
      // not on disk yet: pi's write creates missing parent directories, so resolve
      // through the deepest existing ancestor instead of skipping the check
      const tail: string[] = [];
      let probe = abs;
      for (;;) {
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
    const rel = relative(root, abs);
    // "..notes" is a file whose name starts with dots, not an outside path
    if (rel === ".." || rel.startsWith(`..${sep}`) || isAbsolute(rel) || rel === "") {
      return undefined; // outside the checkout
    }
    let doc: string | null = null;
    if (tool === "write") {
      if (typeof input.content === "string") doc = input.content;
    } else {
      try {
        doc = readFileSync(abs, "utf8");
      } catch {
        return undefined; // unreadable target: allow, the edit call itself will fail
      }
      // pi's edit tool carries {edits: [{oldText, newText}]}; other harnesses use a
      // single old/new pair. oldText matches at most once (pi's unique-match contract);
      // a function replacement keeps `$` sequences in newText literal.
      const edits = Array.isArray(input.edits)
        ? (input.edits as Record<string, unknown>[])
        : [{ oldText: input.oldText ?? input.old_string, newText: input.newText ?? input.new_string }];
      for (const e of edits) {
        const oldText = typeof e?.oldText === "string" ? e.oldText : null;
        if (oldText === null || !doc.includes(oldText)) {
          doc = null; // cannot reconstruct the result: allow, the edit call will fail
          break;
        }
        const newText = typeof e?.newText === "string" ? e.newText : "";
        doc = doc.replace(oldText, () => newText);
      }
    }
    if (doc === null) return undefined;
    const checker = checkerFile(root);
    if (!checker) return undefined; // untrusted checker: skip rather than execute
    // "./" keeps a root-level "-notes.md" from being parsed as an option
    const relArg = rel.startsWith("-") ? `./${rel}` : rel;
    let res;
    try {
      res = spawnSync(
        "python3", [checker, "--root", root, "--check-file", relArg],
        { cwd: root, input: doc, encoding: "utf8", timeout: 15_000 },
      );
    } finally {
      rmSync(checker, { force: true });
      rmSync(dirname(checker), { force: true, recursive: true });
    }
    if (res.status === 1) {
      return {
        block: true,
        reason: `Blocked: the write would introduce broken doc links.\n${String(res.stdout).trim()}`,
      };
    }
    return undefined;
  });
}
