// Copyright 2026, Datadog, Inc.
// OpenCode adapter for .claude/hooks/protect-knowledgebase.py, for OpenCode V1
// (server) and V2 (setup) alike. Covers edit, multiedit, and write (filePath/path
// inputs) and patch/apply_patch (patchText headers, so GPT-model patch runs cannot
// bypass the guard). The hook's exit 2 blocks the call with the hook's stderr as
// the reason; any other outcome allows it, as in Claude Code and Pi. Directory
// semantics, payload shape and the spawn policy live in
// .opencode/lib/hook-adapter.ts.
import { existsSync } from "node:fs";
import { join } from "node:path";
import { block, repoRoot, runHook, sessionDir, toolPaths } from "../lib/hook-adapter.ts";

const GUARDED_TOOLS = new Set(["edit", "multiedit", "write", "patch", "apply_patch"]);

function judge(root: string, session: string, tool: string, input: Record<string, unknown>): void {
  const hook = join(root, ".claude", "hooks", "protect-knowledgebase.py");
  if (!existsSync(hook)) return; // a checkout from before the hook
  for (const path of toolPaths(tool, input)) {
    // The payload cwd is the session directory: the tools resolve relative paths
    // there, so a call started in a subdirectory still resolves ../.knowledgebase
    // against the checkout it actually runs in. The hook blocks the whole call,
    // not the single offending path.
    block(runHook(hook, root, session, { cwd: session, tool_input: { file_path: path } }));
  }
}

export default {
  id: "protect-knowledgebase",
  // OpenCode V1 (1.19.x, Bits Code): server(ctx) returns the named hook handlers.
  async server(ctx: unknown) {
    const root = repoRoot(ctx);
    const session = sessionDir(ctx, root);
    return {
      "tool.execute.before": async (input: { tool: string }, output: { args: Record<string, unknown> }) => {
        if (!GUARDED_TOOLS.has(input?.tool)) return;
        judge(root, session, input.tool, output?.args ?? {});
      },
    };
  },
  // OpenCode V2 (2.4.3+): setup(ctx) registers tool hooks; throwing blocks.
  async setup(ctx: {
    tool: { hook(name: "execute.before", callback: (event: unknown) => Promise<void>): Promise<unknown> };
  }) {
    const root = repoRoot(ctx);
    const session = sessionDir(ctx, root);
    await ctx.tool.hook("execute.before", async (raw: unknown) => {
      const event = raw as { tool?: unknown; input?: Record<string, unknown> };
      if (!GUARDED_TOOLS.has(event?.tool)) return;
      judge(root, session, String(event?.tool ?? ""), event?.input ?? {});
    });
  },
};
