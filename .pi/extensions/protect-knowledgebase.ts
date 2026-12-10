// Copyright 2026, Datadog, Inc.
import type { ExtensionAPI } from "@earendil-works/pi-coding-agent";
import { spawnSync } from "node:child_process";
import { existsSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

// The checkout that supplied this adapter, never the one Pi works in: Pi may run in a
// subdirectory, or in another checkout whose project resources it did not trust.
const ROOT = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const HOOK = join(ROOT, ".claude", "hooks", "protect-knowledgebase.py");

// Pi adapter for .claude/hooks/protect-knowledgebase.py. Pi's edit and write tools take
// `path`, drop a leading `@` and expand `~` (the hook expands `~`); Pi has no notebook tool.
export default function (pi: ExtensionAPI) {
  pi.on("tool_call", async (event, ctx) => {
    if (event.toolName !== "edit" && event.toolName !== "write") return undefined;
    const path = String(event.input.path ?? "").replace(/^@/, "");
    if (!path) return undefined;
    if (!existsSync(HOOK)) return undefined; // an adapter copied out of its checkout
    const payload = JSON.stringify({ cwd: ctx.cwd, tool_input: { file_path: path } });
    // -I: an inherited PYTHONPATH must not import startup code such as sitecustomize.py.
    const res = spawnSync("python3", ["-I", HOOK], {
      input: payload,
      encoding: "utf8",
      env: { ...process.env, CLAUDE_PROJECT_DIR: ROOT },
      timeout: 60_000,
    });
    return res.status === 2 ? { block: true, reason: res.stderr.trim() } : undefined;
  });
}
