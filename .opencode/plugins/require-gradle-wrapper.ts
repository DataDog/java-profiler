// Copyright 2026, Datadog, Inc.
// OpenCode adapter for .claude/hooks/require-gradle-wrapper.py, for OpenCode V1
// (server, tool name "bash") and V2 (setup, tool name "shell") alike. The hook's
// exit 2 blocks the call with the hook's stderr as the reason; any other outcome
// allows it, as in Claude Code and Pi.
import { spawnSync } from "node:child_process";
import { existsSync } from "node:fs";
import { join, resolve } from "node:path";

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

// The effective working directory of a shell call: its workdir (relative to the session
// directory) when it names one, else the session directory. A workdir may lie in another
// linked worktree, so the hooks must judge git state there, not in the plugin root.
function shellDir(session: string, workdir: unknown): string {
  return typeof workdir === "string" && workdir ? resolve(session, workdir) : session;
}

// The tool OpenCode uses for shell commands: "bash" in V1, "shell" in V2.
function isShellTool(tool: unknown): boolean {
  return tool === "bash" || tool === "shell";
}

// The directories to judge a shell call in: the session directory and the call's
// effective working directory. The workdir is chosen by the model and a command can also
// change directory itself (`cd`, `git -C`), so a workdir outside the checkout must not
// make the wrapper policy vanish: the call is judged in both and blocked if either blocks.
function judgedDirs(session: string, workdir: unknown): string[] {
  return [...new Set([session, shellDir(session, workdir)])];
}

// cwd is the directory the hook runs git in (the payload cwd); root is the repository
// scope the hook gets as CLAUDE_PROJECT_DIR.
async function runHook(hook: string, root: string, cwd: string, command: string): Promise<void> {
  const payload = JSON.stringify({ cwd, tool_input: { command } });
  const res = spawnSync("python3", [hook], {
    input: payload,
    encoding: "utf8",
    env: { ...process.env, CLAUDE_PROJECT_DIR: root },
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
    const session = sessionDir(ctx, root);
    return {
      "tool.execute.before": async (input: { tool: string }, output: { args: { command?: unknown; workdir?: unknown } }) => {
        if (!isShellTool(input?.tool)) return;
        const command = String(output?.args?.command ?? "");
        // Most commands do not mention gradlew: skip the python3 spawn.
        if (!command.includes("gradlew")) return;
        const hook = join(root, ".claude", "hooks", "require-gradle-wrapper.py");
        if (!existsSync(hook)) return; // a checkout from before the hook
        for (const cwd of judgedDirs(session, output?.args?.workdir)) await runHook(hook, root, cwd, command);
      },
    };
  },
  // OpenCode V2 (2.4.3+): setup(ctx) registers tool hooks; throwing blocks.
  async setup(ctx: {
    tool: { hook(name: "execute.before", callback: (event: unknown) => Promise<void>): Promise<unknown> };
  }) {
    const root = projectRoot(ctx);
    const session = sessionDir(ctx, root);
    await ctx.tool.hook("execute.before", async (raw: unknown) => {
      const event = raw as { tool?: unknown; input?: { command?: unknown; workdir?: unknown } };
      if (!isShellTool(event?.tool)) return;
      const command = String(event?.input?.command ?? "");
      if (!command.includes("gradlew")) return;
      const hook = join(root, ".claude", "hooks", "require-gradle-wrapper.py");
      if (!existsSync(hook)) return; // a checkout from before the hook
      for (const cwd of judgedDirs(session, event?.input?.workdir)) await runHook(hook, root, cwd, command);
    });
  },
};
