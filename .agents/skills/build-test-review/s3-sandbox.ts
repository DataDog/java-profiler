// Copyright 2026, Datadog, Inc.
import { spawn } from "node:child_process";
import { appendFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { createBashToolDefinition, type BashOperations, type ExtensionAPI } from "@earendil-works/pi-coding-agent";

// Pi S3 bash backend: Pi keeps its provider credentials, and each command runs through s3-sandbox.sh,
// which receives only the S3_* paths the parent set before launch. Evidence goes to S3_EVIDENCE.
const SANDBOX = fileURLToPath(new URL("./s3-sandbox.sh", import.meta.url));
const NAMES = ["S3_CLONE", "S3_EXECUTION", "S3_SCRATCH", "S3_HELPER", "S3_JDK"] as const;

export default function (pi: ExtensionAPI) {
  const clone = process.env.S3_CLONE;
  const evidence = process.env.S3_EVIDENCE;
  if (!clone || !evidence) throw new Error("s3-sandbox: set S3_CLONE and S3_EVIDENCE before launching Pi");
  const env: Record<string, string> = { PATH: "/usr/bin" };
  for (const name of NAMES) if (process.env[name]) env[name] = process.env[name]!;
  const log = (record: object) => appendFileSync(evidence, JSON.stringify(record) + "\n");

  const operations: BashOperations = {
    exec(command, cwd, { onData, signal, timeout }) {
      return new Promise((resolve, reject) => {
        if (cwd !== clone || signal?.aborted) {
          reject(new Error(`s3-sandbox: expected cwd ${clone}; no process launched`));
          return;
        }
        log({ event: "launch", command, cwd });
        const child = spawn(SANDBOX, [command], { cwd: "/", env, stdio: ["ignore", "pipe", "pipe"] });
        child.stdout.on("data", onData);
        child.stderr.on("data", onData);
        let timedOut = false;
        const abort = () => child.kill("SIGKILL");
        const timer = timeout ? setTimeout(() => { timedOut = true; abort(); }, timeout * 1000) : undefined;
        signal?.addEventListener("abort", abort, { once: true });
        child.on("error", reject);
        child.on("close", (exitCode, exitSignal) => {
          clearTimeout(timer);
          signal?.removeEventListener("abort", abort);
          log({ event: "exit", command, exitCode, exitSignal, timedOut });
          if (timedOut) reject(new Error(`timeout:${timeout}`));
          else if (signal?.aborted) reject(new Error("aborted"));
          else resolve({ exitCode });
        });
      });
    },
  };

  pi.registerTool(createBashToolDefinition(clone, { operations, exposeSessionEnvironment: false }));
  pi.on("session_start", (_event, ctx) => {
    log({ event: "session_start", session: ctx.sessionManager.getSessionId(), cwd: ctx.cwd,
      provider: ctx.model?.provider, model: ctx.model?.id, sandbox: SANDBOX,
      bash: pi.getAllTools().find((tool) => tool.name === "bash")?.sourceInfo,
      activeTools: pi.getActiveTools(), mcpServers: Object.keys(pi.getMcpServers()) });
  });
}
