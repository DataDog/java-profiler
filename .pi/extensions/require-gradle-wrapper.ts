// Copyright 2026, Datadog, Inc.
import type { ExtensionAPI } from "@earendil-works/pi-coding-agent";
import { spawnSync } from "node:child_process";
import { existsSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

// The checkout that supplied this adapter, never the one Pi works in: Pi may run in a
// subdirectory, or in another checkout whose project resources it did not trust.
const ROOT = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const HOOK = join(ROOT, ".claude", "hooks", "require-gradle-wrapper.py");

// Pi adapter for .claude/hooks/require-gradle-wrapper.py: same JSON payload, and the
// hook's exit 2 blocks the bash call. Any other outcome allows it, as in Claude Code.
export default function (pi: ExtensionAPI) {
  pi.on("tool_call", async (event, ctx) => {
    if (event.toolName !== "bash") return undefined;
    const command = String(event.input.command ?? "");
    if (!command.includes("gradlew")) return undefined; // most commands: skip the python3 spawn
    if (!existsSync(HOOK)) return undefined; // an adapter copied out of its checkout
    const payload = JSON.stringify({ cwd: ctx.cwd, tool_input: { command } });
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
