// Copyright 2026, Datadog, Inc.
// OpenCode adapter of the native-code CLAUDE.md stubs, for OpenCode V1 (server)
// and V2 (setup) alike: appends the native instructions to the first read, edit,
// write or patch result that reaches the model for a path below a directory listed
// in .agents/native-agents.json. Once per sessionID, and again after a compaction
// drops them.
import { readFileSync, realpathSync } from "node:fs";
import { basename, dirname, join, relative, resolve, sep } from "node:path";

// OpenCode V2 runs one plugin instance per open directory across every session
// (subagents included): entries must be bounded so a long-lived host cannot grow
// them without limit.
const MAX_TRACKED_SESSIONS = 256;

// The file tools whose result reaches the model: the shell-free read paths plus the
// batch editors (multiedit edits files like edit).
const INJECTING_TOOLS = new Set(["read", "edit", "multiedit", "write", "patch", "apply_patch"]);

// projectRoot and the V1/V2 handler bodies are copied across all five .opencode/plugins/*.ts
// adapters (and adapted again in .pi/extensions/*.ts); change every copy together.
// V1 passes { directory, worktree, ... } where directory is the session directory
// (possibly a subdirectory) and worktree the checkout top; V2 passes
// { location: { directory, project: { directory } } }. Prefer the checkout top,
// because the manifest and the instruction paths are relative to it.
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

// The session directory: where the tools resolve relative paths (it may be a
// subdirectory of the checkout top that projectRoot returns). The checkout top stays
// the repository scope: the manifest and the instruction paths are relative to it.
function sessionDir(ctx: unknown, root: string): string {
  const c = ctx as Record<string, any> | undefined;
  for (const candidate of [c?.location?.directory, c?.directory]) {
    if (typeof candidate === "string" && candidate) return candidate;
  }
  return root;
}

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

// Every path a patch tool call names: the patchText headers (`*** Add/Update/Delete
// File: <path>` and the `*** Move to: <path>` destination of the preceding Update).
function patchPaths(patchText: string): string[] {
  const paths: string[] = [];
  for (const line of patchText.split("\n")) {
    const m = /^\s*\*\*\* (?:Add File|Update File|Delete File|Move to):\s*(\S.*?)\s*$/.exec(line);
    if (m) paths.push(m[1]);
  }
  return paths;
}

// The paths a file-tool call touches, resolved against the session directory, where the
// tools themselves resolve relative paths (the manifest lookup still uses the checkout root).
function inputPaths(tool: string, input: Record<string, unknown>, dir: string): string[] {
  if (tool === "patch" || tool === "apply_patch") {
    const text = input?.patchText ?? input?.patch;
    return typeof text === "string" ? patchPaths(text).map((p) => resolve(dir, p)) : [];
  }
  const path = input?.filePath ?? input?.path;
  return typeof path === "string" && path ? [resolve(dir, path)] : [];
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

// Appends note to a tool result the model reads: a string `output` in place, or an
// array `content` of parts by pushing a text part. Returns true when the shape was
// one of the two known ones and the note landed.
function appendNote(target: Record<string, any>, note: string): boolean {
  if (typeof target?.output === "string") {
    target.output += note;
    return true;
  }
  if (Array.isArray(target?.content)) {
    target.content.push({ type: "text", text: note });
    return true;
  }
  return false; // an unknown result shape: leave the result alone
}

export default {
  id: "native-agents",
  // OpenCode V1 (1.19.x, Bits Code): server(ctx) returns the named hook handlers.
  async server(ctx: unknown) {
    const root = realize(projectRoot(ctx));
    const session = sessionDir(ctx, root);
    const injected = new Set<string>();
    const arm = (sessionID: string) => {
      rememberSession(injected, sessionID);
    };
    return {
      "tool.execute.after": (
        input: { tool: string; sessionID?: string; args?: Record<string, unknown> },
        output: Record<string, any>,
      ) => {
        const tool = input?.tool;
        if (!INJECTING_TOOLS.has(tool)) return;
        const outRec = output as { error?: unknown; metadata?: { error?: unknown } } | undefined;
        if (outRec?.error != null || outRec?.metadata?.error != null) return; // a failed call reads no file into the model
        const sessionID = typeof input?.sessionID === "string" ? input.sessionID : "";
        if (injected.has(sessionID)) return;
        for (const path of inputPaths(tool, input?.args ?? {}, session)) {
          const rel = relative(root, realize(path)).split(sep).join("/");
          const found = instructionsFor(root, rel);
          if (!found) continue;
          const note = `\n\nInstructions from ${found.path}, which apply to the file above:\n\n${found.text}`;
          if (!appendNote(output, note)) return;
          arm(sessionID);
          return;
        }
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
    const root = realize(projectRoot(ctx));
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
      const tool = event?.tool;
      if (!INJECTING_TOOLS.has(tool)) return;
      if (event?.status === "error") return; // a failed call reads no file into the model
      const sessionID = typeof event?.sessionID === "string" ? event.sessionID : "";
      if (injected.has(sessionID)) return;
      for (const path of inputPaths(tool, event?.input ?? {}, session)) {
        const rel = relative(root, realize(path)).split(sep).join("/");
        const found = instructionsFor(root, rel);
        if (!found) continue;
        const note = `\n\nInstructions from ${found.path}, which apply to the file above:\n\n${found.text}`;
        if (!appendNote(event?.result ?? {}, note)) return;
        rememberSession(injected, sessionID);
        return;
      }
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
