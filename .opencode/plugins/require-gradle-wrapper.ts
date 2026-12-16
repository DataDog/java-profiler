// Copyright 2026, Datadog, Inc.
// OpenCode adapter for .claude/hooks/require-gradle-wrapper.py, for OpenCode V1
// (server, tool name "bash") and V2 (setup, tool name "shell") alike. The hook's
// exit 2 blocks the call with the hook's stderr as the reason; any other outcome
// allows it, as in Claude Code and Pi.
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

// The tool OpenCode uses for shell commands: "bash" in V1, "shell" in V2.
function isShellTool(tool: unknown): boolean {
  return tool === "bash" || tool === "shell";
}

async function runHook(hook: string, cwd: string, command: string): Promise<void> {
  const payload = JSON.stringify({ cwd, tool_input: { command } });
  const res = spawnSync("python3", [hook], {
    input: payload,
    encoding: "utf8",
    env: { ...process.env, CLAUDE_PROJECT_DIR: cwd },
    timeout: 60_000,
  });
  if (res.status === 2) {
    throw new Error(res.stderr.trim());
  }
  // Any other status (including a spawn failure or timeout) allows the call, as
  // in Claude Code and Pi.
}

export default {
  id: "require-gradle-wrapper",
  // OpenCode V1 (1.19.x, Bits Code): server(ctx) returns the named hook handlers.
  async server(ctx: unknown) {
    const root = projectRoot(ctx);
    return {
      "tool.execute.before": async (input: { tool: string }, output: { args: { command?: unknown } }) => {
        if (!isShellTool(input?.tool)) return;
        const command = String(output?.args?.command ?? "");
        // Most commands do not mention gradlew: skip the python3 spawn.
        if (!command.includes("gradlew")) return;
        const hook = join(root, ".claude", "hooks", "require-gradle-wrapper.py");
        if (!existsSync(hook)) return; // a checkout from before the hook
        await runHook(hook, root, command);
      },
    };
  },
  // OpenCode V2 (2.4.3+): setup(ctx) registers tool hooks; throwing blocks.
  async setup(ctx: {
    tool: { hook(name: "execute.before", callback: (event: unknown) => Promise<void>): Promise<unknown> };
  }) {
    const root = projectRoot(ctx);
    await ctx.tool.hook("execute.before", async (raw: unknown) => {
      const event = raw as { tool?: unknown; input?: { command?: unknown } };
      if (!isShellTool(event?.tool)) return;
      const command = String(event?.input?.command ?? "");
      if (!command.includes("gradlew")) return;
      const hook = join(root, ".claude", "hooks", "require-gradle-wrapper.py");
      if (!existsSync(hook)) return; // a checkout from before the hook
      await runHook(hook, root, command);
    });
  },
};
