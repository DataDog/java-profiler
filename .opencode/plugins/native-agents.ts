// Copyright 2026, Datadog, Inc.
// OpenCode adapter of the native-code CLAUDE.md stubs, for OpenCode V1 (server)
// and V2 (setup) alike: appends the native instructions to the first read, edit,
// write or patch result that reaches the model for a path below a directory listed
// in .agents/native-agents.json. Once per sessionID, and again after a compaction
// drops them. Directory semantics, payload shape and result plumbing live in
// .opencode/lib/hook-adapter.ts.
import { readFileSync, realpathSync } from "node:fs";
import { basename, dirname, join, relative, resolve, sep } from "node:path";
import { appendToResult, repoRoot, sessionDir, toolPaths } from "../lib/hook-adapter.ts";

// OpenCode V2 runs one plugin instance per open directory across every session
// (subagents included): entries must be bounded so a long-lived host cannot grow
// them without limit.
const MAX_TRACKED_SESSIONS = 256;

// The file tools whose result reaches the model: the shell-free read paths plus the
// batch editors (multiedit edits files like edit).
const INJECTING_TOOLS = new Set(["read", "edit", "multiedit", "write", "patch", "apply_patch"]);

// p with symlinks resolved, like git's root, so both sides of relative() agree. A
// patch or write may name a file and directories that do not exist yet: those keep
// their names below the deepest existing ancestor.
function realize(p: string): string {
  try {
    return realpathSync(p);
  } catch {
    const parent = dirname(p);
    return parent === p ? p : join(realize(parent), basename(p));
  }
}

// The instructions for rel, a path relative to root, if it is below a directory
// listed in root's .agents/native-agents.json; null for any other path or a
// missing or malformed file.
function instructionsFor(root: string, rel: string): { path: string; text: string } | null {
  try {
    const list = JSON.parse(readFileSync(join(root, ".agents", "native-agents.json"), "utf8"));
    if (!list.dirs.some((dir: string) => rel.startsWith(dir + "/"))) return null;
    return { path: list.instructions, text: readFileSync(join(root, list.instructions), "utf8") };
  } catch {
    return null; // a missing list or instructions file, or a list of the wrong shape
  }
}

// Bounded session tracking: adding past the cap drops the oldest entry.
function rememberSession(set: Set<string>, sessionID: string): void {
  set.delete(sessionID);
  set.add(sessionID);
  while (set.size > MAX_TRACKED_SESSIONS) set.delete(set.values().next().value!);
}

// Injects the native instructions into target when the call touches a covered
// path; returns true when it injected (and armed) for the session.
function inject(root: string, session: string, tool: string, input: Record<string, unknown>, target: Record<string, any>, sessionID: string, armed: Set<string>): boolean {
  for (const raw of toolPaths(tool, input)) {
    // Tool paths resolve against the session directory, where the tools themselves
    // resolve relative paths (the manifest lookup still uses the checkout root).
    const rel = relative(root, realize(resolve(session, raw))).split(sep).join("/");
    const found = instructionsFor(root, rel);
    if (!found) continue;
    const note = `\n\nInstructions from ${found.path}, which apply to the file above:\n\n${found.text}`;
    if (!appendToResult(target, note)) return false;
    rememberSession(armed, sessionID);
    return true;
  }
  return false;
}

export default {
  id: "native-agents",
  // OpenCode V1 (1.19.x, Bits Code): server(ctx) returns the named hook handlers.
  async server(ctx: unknown) {
    const root = realize(repoRoot(ctx));
    const session = sessionDir(ctx, root);
    const injected = new Set<string>();
    return {
      "tool.execute.after": (
        input: { tool: string; sessionID?: string; args?: Record<string, unknown> },
        output: Record<string, any>,
      ) => {
        if (!INJECTING_TOOLS.has(input?.tool)) return;
        const outRec = output as { error?: unknown; metadata?: { error?: unknown } } | undefined;
        if (outRec?.error != null || outRec?.metadata?.error != null) return; // a failed call reads no file into the model
        const sessionID = typeof input?.sessionID === "string" ? input.sessionID : "";
        if (injected.has(sessionID)) return;
        inject(root, session, input.tool, input?.args ?? {}, output, sessionID, injected);
      },
      // V1 event hook receives the payload as its first argument, shaped
      // { event: { type, properties } }. Compaction re-arms the injection; a
      // deleted session can never read again, so its entry is dropped.
      event: (payload: { event?: { type?: unknown; properties?: { sessionID?: unknown } } }) => {
        const event = payload?.event ?? payload;
        const type = (event as { type?: unknown })?.type;
        if (type !== "session.compacted" && type !== "session.deleted") return;
        const sessionID = (event as { properties?: { sessionID?: unknown } })?.properties?.sessionID;
        if (typeof sessionID === "string") injected.delete(sessionID);
      },
    };
  },
  // OpenCode V2 (2.4.3+): setup(ctx) registers tool hooks and event subscriptions.
  async setup(ctx: {
    tool: {
      hook(
        name: "execute.after",
        callback: (event: unknown) => Promise<void>,
      ): Promise<unknown>;
    };
    event: { subscribe(options: { signal?: AbortSignal }): AsyncIterable<unknown> };
  }) {
    const root = realize(repoRoot(ctx));
    const session = sessionDir(ctx, root);
    const injected = new Set<string>();
    const controller = new AbortController();
    await ctx.tool.hook("execute.after", async (raw: unknown) => {
      const event = raw as {
        tool?: unknown;
        sessionID?: unknown;
        input?: Record<string, unknown>;
        result?: Record<string, any>;
        status?: unknown;
      };
      if (!INJECTING_TOOLS.has(event?.tool)) return;
      if (event?.status === "error") return; // a failed call reads no file into the model
      const sessionID = typeof event?.sessionID === "string" ? event.sessionID : "";
      if (injected.has(sessionID)) return;
      inject(root, session, String(event?.tool ?? ""), event?.input ?? {}, event?.result ?? {}, sessionID, injected);
    });
    // Subscribe without a types filter and filter here: every runtime accepts the
    // bare { signal } form. Compaction re-arms the injection; a deleted session
    // can never read again, so its entry is dropped.
    void (async () => {
      try {
        for await (const raw of ctx.event.subscribe({ signal: controller.signal })) {
          const ev = raw as { type?: unknown; data?: { sessionID?: unknown }; properties?: { sessionID?: unknown } };
          if (ev?.type !== "session.compaction.ended" && ev?.type !== "session.deleted") continue;
          const sessionID = ev?.data?.sessionID ?? ev?.properties?.sessionID;
          if (typeof sessionID === "string") injected.delete(sessionID);
        }
      } catch {
        // The subscription ended with the host or the plugin: nothing to re-arm.
      }
    })();
    return () => controller.abort();
  },
};
