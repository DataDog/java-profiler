// Copyright 2026, Datadog, Inc.
// OpenCode adapter for .claude/hooks/protect-knowledgebase.py, for OpenCode V1
// (server) and V2 (setup) alike. Covers edit, multiedit, and write (filePath/path
// inputs) and patch/apply_patch (patchText headers, so GPT-model patch runs cannot
// bypass the guard). The hook's exit 2 blocks the call with the hook's stderr as the
// reason; any other outcome allows it, as in Claude Code and Pi.
import { spawnSync } from "node:child_process";
import { existsSync } from "node:fs";
import { join } from "node:path";

// projectRoot and the V1/V2 handler bodies are copied across all five .opencode/plugins/*.ts
// adapters (and adapted again in .pi/extensions/*.ts); change every copy together.
// V1 passes { directory, worktree, ... } where directory is the session directory
// (possibly a subdirectory) and worktree the checkout top; V2 passes
// { location: { directory, project: { directory } } }. Prefer the checkout top,
// which the hooks expect as CLAUDE_PROJECT_DIR.
function projectRoot(ctx: unknown): string {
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

// The session directory: where the tools resolve relative paths, and the directory a
// hook's payload cwd must name (it may be a subdirectory of, or outside, the checkout
// top that projectRoot returns). The checkout top stays the repository scope: hook
// lookup and CLAUDE_PROJECT_DIR.
function sessionDir(ctx: unknown, root: string): string {
  const c = ctx as Record<string, any> | undefined;
  for (const candidate of [c?.location?.directory, c?.directory]) {
    if (typeof candidate === "string" && candidate) return candidate;
  }
  return root;
}

// Every path a patch tool call names: the patchText headers (`*** Add/Update/Delete
// File: <path>` and the `*** Move to: <path>` destination of the preceding Update).
// Checking every header path covers a mutation, a deletion, and a move whose
// destination lands in .knowledgebase/ (the moved-away source is caught by its
// Update header).
function patchPaths(patchText: string): string[] {
  const paths: string[] = [];
  for (const line of patchText.split("\n")) {
    const m = /^\s*\*\*\* (?:Add File|Update File|Delete File|Move to):\s*(\S.*?)\s*$/.exec(line);
    if (m) paths.push(m[1]);
  }
  return paths;
}

// The paths a guarded file-tool call would touch: edit and write name one file,
// patch and apply_patch name any number through patchText headers.
function inputPaths(tool: string, input: Record<string, unknown>): string[] {
  if (tool === "patch" || tool === "apply_patch") {
    const text = input?.patchText ?? input?.patch;
    return typeof text === "string" ? patchPaths(text) : [];
  }
  const path = input?.filePath ?? input?.path;
  return typeof path === "string" && path ? [path] : [];
}

const GUARDED_TOOLS = new Set(["edit", "multiedit", "write", "patch", "apply_patch"]);

export default {
  id: "protect-knowledgebase",
  // OpenCode V1 (1.19.x, Bits Code): server(ctx) returns the named hook handlers.
  async server(ctx: unknown) {
    const root = projectRoot(ctx);
    const cwd = sessionDir(ctx, root);
    const hook = join(root, ".claude", "hooks", "protect-knowledgebase.py");
    return {
      "tool.execute.before": async (input: { tool: string }, output: { args: Record<string, unknown> }) => {
        if (!GUARDED_TOOLS.has(input?.tool)) return;
        if (!existsSync(hook)) return; // a checkout from before the hook
        for (const path of inputPaths(input?.tool, output?.args ?? {})) {
          const payload = JSON.stringify({ cwd, tool_input: { file_path: path } });
          const res = spawnSync("python3", [hook], {
            input: payload,
            encoding: "utf8",
            env: { ...process.env, CLAUDE_PROJECT_DIR: root },
            timeout: 60_000,
          });
          // The hook blocks the whole call, not the single offending path.
          if (res.status === 2) throw new Error(res.stderr.trim());
        }
      },
    };
  },
  // OpenCode V2 (2.4.3+): setup(ctx) registers tool hooks; throwing blocks.
  async setup(ctx: {
    tool: { hook(name: "execute.before", callback: (event: unknown) => Promise<void>): Promise<unknown> };
  }) {
    const root = projectRoot(ctx);
    const cwd = sessionDir(ctx, root);
    const hook = join(root, ".claude", "hooks", "protect-knowledgebase.py");
    await ctx.tool.hook("execute.before", async (raw: unknown) => {
      const event = raw as { tool?: unknown; input?: Record<string, unknown> };
      if (!GUARDED_TOOLS.has(event?.tool)) return;
      if (!existsSync(hook)) return; // a checkout from before the hook
      for (const path of inputPaths(event?.tool, event?.input ?? {})) {
        const payload = JSON.stringify({ cwd, tool_input: { file_path: path } });
        const res = spawnSync("python3", [hook], {
          input: payload,
          encoding: "utf8",
          env: { ...process.env, CLAUDE_PROJECT_DIR: root },
          timeout: 60_000,
        });
        // The hook blocks the whole call, not the single offending path.
        if (res.status === 2) throw new Error(res.stderr.trim());
      }
    });
  },
};
