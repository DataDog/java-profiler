// Copyright 2026, Datadog, Inc.
// OpenCode adapter for .claude/hooks/babysit-pr.py, for OpenCode V1 (server, tool
// name "bash") and V2 (setup, tool name "shell") alike: on a successful
// `gh pr create|new` in this repo's checkout, append the hook's trigger message to
// the result the model reads. Suppression (SANDBOX_IDENTITY, CI, DDPROF_NO_BABYSIT)
// lives in the hook, which protects Claude Code, Pi and OpenCode uniformly.
// A loose TS pre-filter (gh + pr create|new, applied to the backslash-joined
// command) skips the spawn for commands that cannot match; the hook's PR_CMD stays
// authoritative.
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

// A result's text: a string `output` when the tool declared one, else the text
// parts of its `content` array. Both shapes occur across OpenCode versions.
function resultText(result: Record<string, any> | undefined): string {
  if (typeof result?.output === "string") return result.output;
  if (Array.isArray(result?.content)) {
    return result.content
      .map((part: any) => (part && part.type === "text" && typeof part.text === "string" ? part.text : ""))
      .join("\n");
  }
  return "";
}

// Cheap pre-filter so the python3 spawn only happens for plausible trigger
// commands; babysit-pr.py's PR_CMD remains authoritative. Loose on purpose: it
// only skips when the command cannot match. Backslash-joined like the hook, so a
// line-continued `gh pr \<newline> create` still passes.
function prefilter(command: string): boolean {
  const joined = command.replace(/\\\n/g, " ");
  return /\bgh\b/.test(joined) && /\bpr\s+(create|new)\b/.test(joined);
}

export default {
  id: "babysit-pr",
  // OpenCode V1 (1.19.x, Bits Code): server(ctx) returns the named hook handlers.
  // tool.execute.after carries the args, so the command needs no before-hook.
  async server(ctx: unknown) {
    const root = projectRoot(ctx);
    const session = sessionDir(ctx, root);
    const hook = join(root, ".claude", "hooks", "babysit-pr.py");
    return {
      "tool.execute.after": async (
        input: { tool: string; args?: Record<string, unknown> },
        output: Record<string, any>,
      ) => {
        if (!isShellTool(input?.tool)) return;
        const outRec = output as { error?: unknown; metadata?: { error?: unknown } } | undefined;
        if (outRec?.error != null || outRec?.metadata?.error != null) {
          return; // a failed command (e.g. "a pull request ... already exists") is not this run's creation
        }
        const command = String(input?.args?.command ?? "");
        if (!command || !prefilter(command)) return;
        if (!existsSync(hook)) return; // a checkout from before the trigger
        const payload = JSON.stringify({
          cwd: shellDir(session, input?.args?.workdir),
          tool_input: { command },
          tool_response: { stdout: resultText(output) },
        });
        const res = spawnSyncWithStderr(hook, root, payload);
        if (res.status !== 2) return;
        const reason = res.stderr.trim();
        // The hook's exit 2 feeds its stderr to the model; append it in place, as
        // Claude Code's PostToolUse does.
        if (reason && typeof output?.output === "string") output.output += "\n" + reason;
      },
    };
  },
  // OpenCode V2 (2.4.3+): setup(ctx) registers tool hooks. The execute.after event
  // may not carry the tool input on every runtime, so the before hook remembers the
  // command and its working directory per call and the after hook falls back to them.
  // Entries are bounded and consumed by the matching after hook.
  async setup(ctx: {
    tool: {
      hook(
        name: "execute.before" | "execute.after",
        callback: (event: unknown) => Promise<void>,
      ): Promise<unknown>;
    };
  }) {
    const root = projectRoot(ctx);
    const session = sessionDir(ctx, root);
    const hook = join(root, ".claude", "hooks", "babysit-pr.py");
    const MAX_TRACKED_CALLS = 256;
    const commands = new Map<string, { command: string; cwd: string }>();
    const keyOf = (sessionID: unknown, callID: unknown): string => `${String(sessionID ?? "")}\n${String(callID ?? "")}`;
    await ctx.tool.hook("execute.before", async (raw: unknown) => {
      const event = raw as { tool?: unknown; sessionID?: unknown; callID?: unknown; input?: { command?: unknown; workdir?: unknown } };
      if (!isShellTool(event?.tool)) return;
      const command = String(event?.input?.command ?? "");
      if (!command || !prefilter(command)) return;
      const key = keyOf(event?.sessionID, event?.callID);
      commands.delete(key);
      commands.set(key, { command, cwd: shellDir(session, event?.input?.workdir) });
      while (commands.size > MAX_TRACKED_CALLS) commands.delete(commands.keys().next().value!);
    });
    await ctx.tool.hook("execute.after", async (raw: unknown) => {
      const event = raw as {
        tool?: unknown;
        sessionID?: unknown;
        callID?: unknown;
        input?: { command?: unknown; workdir?: unknown };
        result?: Record<string, any>;
        status?: unknown;
      };
      if (!isShellTool(event?.tool)) return;
      if (event?.status === "error") {
        // A failed command (e.g. "a pull request for branch ... already exists") is
        // not this run's creation — never a trigger.
        commands.delete(keyOf(event?.sessionID, event?.callID));
        return;
      }
      const key = keyOf(event?.sessionID, event?.callID);
      const remembered = commands.get(key);
      const command = typeof event?.input?.command === "string" && event.input.command
        ? event.input.command
        : remembered?.command ?? "";
      // The after event's own workdir wins; else the one the before hook saw; else the session.
      const cwd = typeof event?.input?.workdir === "string" && event.input.workdir
        ? shellDir(session, event.input.workdir)
        : remembered?.cwd ?? session;
      commands.delete(key);
      if (!command || !prefilter(command)) return;
      if (!existsSync(hook)) return; // a checkout from before the trigger
      const payload = JSON.stringify({
        cwd,
        tool_input: { command },
        tool_response: { stdout: resultText(event?.result) },
      });
      const res = spawnSyncWithStderr(hook, root, payload);
      if (res.status !== 2) return;
      const reason = res.stderr.trim();
      if (!reason) return;
      // Append the hook's instruction to the result the model reads: a string
      // `output` in place, or an array `content` of parts by pushing a text part.
      const result = event?.result;
      if (result && typeof result.output === "string") {
        result.output += "\n" + reason;
      } else if (result && Array.isArray(result.content)) {
        result.content.push({ type: "text", text: "\n" + reason });
      }
    });
  },
};

// Runs the hook with the payload on stdin and collects its stderr. Synchronous on
// purpose: the hook decides on git state that must not move under the call, and the
// 60s timeout bounds the wait. A spawn failure or timeout yields a status that is
// not 2, so the trigger is skipped (fail open).
function spawnSyncWithStderr(hook: string, root: string, payload: string): { status: number | null; stderr: string } {
  const res = spawnSync("python3", [hook], {
    input: payload,
    encoding: "utf8",
    cwd: root,
    env: { ...process.env, CLAUDE_PROJECT_DIR: root },
    timeout: 60_000,
  });
  return { status: res.status, stderr: res.stderr };
}
