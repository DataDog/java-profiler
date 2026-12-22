// Copyright 2026, Datadog, Inc.
// Shared OpenCode adapter core: the one place that maps an OpenCode tool call or
// event onto the .claude/hooks payload contract. The five plugins in
// .opencode/plugins/ import from here instead of carrying their own copies; the
// .pi/extensions/*.ts adapters stay separate (different runtime APIs).
//
// The four directory values and their invariants:
// - repoRoot: the checkout top. Hook script lookup, CLAUDE_PROJECT_DIR, the native
//   agents manifest, and the hook process's spawn cwd. Never derived from the
//   session directory: a session in a subdirectory must still find the hooks.
// - sessionDir: where the tools resolve relative paths, and where a shell call
//   runs absent a workdir. May be a subdirectory of repoRoot, or another worktree.
// - workDir: the per-call effective working directory of a shell call, resolved
//   against sessionDir. Chosen by the model, so policy must not trust it alone:
//   a call is judged in both sessionDir and workDir (see judgedDirs), because the
//   command can change directory itself (`cd`, `git -C`).
// - process cwd: where the hook process itself runs (repoRoot), so a hook's own
//   relative-path behavior never depends on the session's location.
import { spawnSync } from "node:child_process";
import { resolve } from "node:path";

// The checkout top from the host context. V1 passes { directory, worktree, ... }
// where directory is the session directory (possibly a subdirectory) and worktree
// the checkout top; V2 passes { location: { directory, project: { directory } } }.
// Prefer the checkout top, which the hooks expect as CLAUDE_PROJECT_DIR.
export function repoRoot(ctx: unknown): string {
  const c = ctx as Record<string, any> | undefined;
  const candidates = [
    c?.location?.project?.directory,
    typeof c?.project === "string" ? c.project : c?.project?.directory,
    c?.worktree,
    c?.location?.directory,
    c?.directory,
  ];
  for (const candidate of candidates) {
    if (typeof candidate === "string" && candidate) return candidate;
  }
  return process.cwd();
}

// The session directory from the host context: location.directory in V2,
// directory in V1. Falls back to the checkout top when the host names neither.
export function sessionDir(ctx: unknown, root: string): string {
  const c = ctx as Record<string, any> | undefined;
  for (const candidate of [c?.location?.directory, c?.directory]) {
    if (typeof candidate === "string" && candidate) return candidate;
  }
  return root;
}

// The effective working directory of a shell call: its workdir (relative to the
// session directory) when it names one, else the session directory. A workdir may
// lie in another linked worktree, so the hooks must judge git state there, not in
// the plugin root.
export function effectiveWorkdir(session: string, workdir: unknown): string {
  return typeof workdir === "string" && workdir ? resolve(session, workdir) : session;
}

// The directories to judge a shell call in: the session directory and the call's
// effective working directory. The workdir is chosen by the model and a command
// can also change directory itself (`cd`, `git -C`), so a workdir outside the
// checkout must not make a policy vanish: the call is judged in both and blocked
// if either blocks.
export function judgedDirs(session: string, workdir: unknown): string[] {
  return [...new Set([session, effectiveWorkdir(session, workdir)])];
}

// The tool OpenCode uses for shell commands: "bash" in V1, "shell" in V2.
export function isShellTool(tool: unknown): boolean {
  return tool === "bash" || tool === "shell";
}

export interface HookOutcome {
  blocked: boolean;
  reason: string;
}

// `cwd` is the directory being judged; `command_cwd`, when supplied, is where
// the shell resolves relative arguments. The hook runs in repoRoot with
// CLAUDE_PROJECT_DIR set to repoRoot.
//
// Synchronous on purpose: the hook decides on git state that must not move under
// the call, and the timeout bounds the wait. Exit 2 blocks the call with the
// hook's stderr as the reason; any other outcome (including a spawn failure or
// timeout) allows it, as in Claude Code and Pi.
export function runHook(hook: string, repoRoot: string, payload: object): HookOutcome {
  const res = spawnSync("python3", [hook], {
    input: JSON.stringify(payload),
    encoding: "utf8",
    cwd: repoRoot,
    env: { ...process.env, CLAUDE_PROJECT_DIR: repoRoot },
    timeout: 60_000,
  });
  return { blocked: res.status === 2, reason: res.status === 2 ? res.stderr.trim() : "" };
}

// Throws the hook's reason: the OpenCode-side shape of "exit 2 blocks the call".
export function block(outcome: HookOutcome): void {
  if (outcome.blocked) throw new Error(outcome.reason);
}

// Every path a patch tool call names: the patchText headers (`*** Add/Update/
// Delete File: <path>` and the `*** Move to: <path>` destination of the preceding
// Update). Checking every header path covers a mutation, a deletion, and a move
// whose destination lands in a protected directory (the moved-away source is
// caught by its Update header).
//
// Hunk awareness: only an Update section has hunk/file body context lines carrying a
// single leading space, so after an Update header only a column-0 `***` line is
// structural — an indented `*** <Action>:` line there is hunk context quoting a
// documented example header, not a write target. OpenCode's patch parser still
// accepts indented headers after Add/Delete/Move sections and before the first
// section (or after `*** End Patch`), so those stay write targets.
export function patchPaths(patchText: string): string[] {
  const paths: string[] = [];
  let inUpdate = false;
  for (const line of patchText.split("\n")) {
    if (line.startsWith("***")) {
      const m = /^\*\*\* (Add File|Update File|Delete File|Move to):\s*(\S.*?)\s*$/.exec(line);
      if (m) paths.push(m[2]);
      inUpdate = m !== null && m[1] === "Update File";
      continue;
    }
    if (!inUpdate) {
      const m = /^\s*\*\*\* (?:Add File|Update File|Delete File|Move to):\s*(\S.*?)\s*$/.exec(line);
      if (m) {
        paths.push(m[1]);
        inUpdate = m[0].startsWith("*** Update File:");
      }
    }
  }
  return paths;
}

// The raw paths a file-tool call would touch: edit and write name one file, patch
// and apply_patch name any number through patchText headers. Raw on purpose: the
// consumer decides the base they resolve against (tool calls resolve relative
// paths against the session directory).
export function toolPaths(tool: string, input: Record<string, unknown>): string[] {
  if (tool === "patch" || tool === "apply_patch") {
    const text = input?.patchText ?? input?.patch;
    return typeof text === "string" ? patchPaths(text) : [];
  }
  const path = input?.filePath ?? input?.path;
  return typeof path === "string" && path ? [path] : [];
}

// V2 delivers `content` to the model and keeps `output` as the machine value.
// Prefer text or parts in `content`, falling back to V1's string `output`.
// Returns true only when the note landed.
export function appendToResult(target: Record<string, any>, note: string): boolean {
  if (typeof target?.content === "string") {
    target.content += note;
    return true;
  }
  if (Array.isArray(target?.content)) {
    target.content.push({ type: "text", text: note });
    return true;
  }
  if (typeof target?.output === "string") {
    target.output += note;
    return true;
  }
  return false; // an unknown result shape: leave the result alone
}
