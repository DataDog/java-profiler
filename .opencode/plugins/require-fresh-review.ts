// Copyright 2026, Datadog, Inc.
// OpenCode adapter for .claude/hooks/require-fresh-review.py, for OpenCode V1
// (server, tool name "bash") and V2 (setup, tool name "shell") alike. The hook's
// exit 2 blocks the call with the hook's stderr as the reason; any other outcome
// allows it, as in Claude Code and Pi. Directory semantics, payload shape and the
// spawn policy live in .opencode/lib/hook-adapter.ts.
import { existsSync } from "node:fs";
import { join } from "node:path";
import { block, isShellTool, judgedDirs, repoRoot, runHook, sessionDir } from "../lib/hook-adapter.ts";

function judge(root: string, session: string, command: string, workdir: unknown): void {
  const hook = join(root, ".claude", "hooks", "require-fresh-review.py");
  if (!existsSync(hook)) return; // a checkout from before the gate
  // Both directories, like the wrapper gate: the model picks the workdir and the
  // command can `cd`, so a workdir outside the checkout must not switch the gate
  // off (the session directory's own marker still counts).
  for (const cwd of judgedDirs(session, workdir)) {
    block(runHook(hook, root, cwd, { cwd, tool_input: { command } }));
  }
}

export default {
  id: "require-fresh-review",
  // OpenCode V1 (1.19.x, Bits Code): server(ctx) returns the named hook handlers.
  async server(ctx: unknown) {
    const root = repoRoot(ctx);
    const session = sessionDir(ctx, root);
    return {
      "tool.execute.before": async (input: { tool: string }, output: { args: { command?: unknown; workdir?: unknown } }) => {
        if (!isShellTool(input?.tool)) return;
        judge(root, session, String(output?.args?.command ?? ""), output?.args?.workdir);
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
      const event = raw as { tool?: unknown; input?: { command?: unknown; workdir?: unknown } };
      if (!isShellTool(event?.tool)) return;
      judge(root, session, String(event?.input?.command ?? ""), event?.input?.workdir);
    });
  },
};
