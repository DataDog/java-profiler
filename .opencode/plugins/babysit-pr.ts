// Copyright 2026, Datadog, Inc.
// OpenCode adapter for .claude/hooks/babysit-pr.py, for OpenCode V1 (server, tool
// name "bash") and V2 (setup, tool name "shell") alike: on a successful
// `gh pr create|new` in this repo's checkout, append the hook's trigger message to
// the result the model reads. Suppression (SANDBOX_IDENTITY, CI, DDPROF_NO_BABYSIT)
// lives in the hook, which protects Claude Code, Pi and OpenCode uniformly.
// A loose TS pre-filter (gh + pr create|new, applied to the backslash-joined
// command) skips the spawn for commands that cannot match; the hook's PR_CMD stays
// authoritative. Directory semantics, payload shape and the spawn policy live in
// .opencode/lib/hook-adapter.ts.
import { existsSync } from "node:fs";
import { join } from "node:path";
import { appendToResult, effectiveWorkdir, isShellTool, repoRoot, runHook, sessionDir } from "../lib/hook-adapter.ts";

// Cheap pre-filter so the python3 spawn only happens for plausible trigger
// commands; babysit-pr.py's PR_CMD remains authoritative. Loose on purpose: it
// only skips when the command cannot match. Backslash-joined like the hook, so a
// line-continued `gh pr \<newline> create` still passes.
function prefilter(command: string): boolean {
  const joined = command.replace(/\\\n/g, " ");
  return /\bgh\b/.test(joined) && /\bpr\s+(create|new)\b/.test(joined);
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

export default {
  id: "babysit-pr",
  // OpenCode V1 (1.19.x, Bits Code): server(ctx) returns the named hook handlers.
  // tool.execute.after carries the args, so the command needs no before-hook.
  async server(ctx: unknown) {
    const root = repoRoot(ctx);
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
        const payload = {
          cwd: effectiveWorkdir(session, input?.args?.workdir),
          tool_input: { command },
          tool_response: { stdout: resultText(output) },
        };
        const outcome = runHook(hook, root, payload.cwd, payload);
        if (!outcome.blocked) return;
        // The hook's exit 2 feeds its stderr to the model; append it in place, as
        // Claude Code's PostToolUse does.
        if (outcome.reason) appendToResult(output, "\n" + outcome.reason);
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
    const root = repoRoot(ctx);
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
      commands.set(key, { command, cwd: effectiveWorkdir(session, event?.input?.workdir) });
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
      // The after event's own workdir wins; else the one the before hook saw; else
      // the session directory.
      const cwd = typeof event?.input?.workdir === "string" && event.input.workdir
        ? effectiveWorkdir(session, event.input.workdir)
        : remembered?.cwd ?? session;
      commands.delete(key);
      if (!command || !prefilter(command)) return;
      if (!existsSync(hook)) return; // a checkout from before the trigger
      const payload = {
        cwd,
        tool_input: { command },
        tool_response: { stdout: resultText(event?.result) },
      };
      const outcome = runHook(hook, root, payload.cwd, payload);
      if (!outcome.blocked || !outcome.reason) return;
      // Append the hook's instruction to the result the model reads: a string
      // `output` in place, or an array `content` of parts by pushing a text part.
      if (event?.result) appendToResult(event.result, "\n" + outcome.reason);
    });
  },
};
