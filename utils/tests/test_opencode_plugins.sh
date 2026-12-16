#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc.

# Tests for the OpenCode adapters in .opencode/plugins/, driven through stub V1
# (server) and V2 (setup) contexts in a throwaway repo whose origin/main carries the
# trusted policy scripts. Needs Node.js 22.6 or newer (--experimental-strip-types);
# older versions skip. Run with: bash utils/tests/test_opencode_plugins.sh

set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd "$SCRIPT_DIR/../.." && pwd)
TESTS=0
FAILED=0
export PYTHONDONTWRITEBYTECODE=1 GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1
unset CI SANDBOX_IDENTITY DDPROF_NO_BABYSIT 2>/dev/null || true

TEMP_DIR=$(mktemp -d)
trap 'rm -rf "$TEMP_DIR"' EXIT

pass() { TESTS=$((TESTS + 1)); }
fail() { TESTS=$((TESTS + 1)); FAILED=$((FAILED + 1)); echo "FAIL: $*" >&2; }

if ! node --experimental-strip-types --no-warnings -e '' >/dev/null 2>&1; then
  echo "SKIP: opencode plugin tests (node with --experimental-strip-types not found)"
  exit 0
fi

# --- The V1/V2 stub driver (see its header for the scenario contract). ---
cat > "$TEMP_DIR/driver.mjs" <<'EOF'
// Driver: imports one OpenCode plugin and replays a scenario against its V1
// server() or V2 setup() exports with stub contexts, printing one JSON array of
// per-step outcomes.
//
// usage: node --experimental-strip-types --no-warnings driver.mjs <v1|v2> <plugin.ts> <scenario.json>
// Scenario ops:
//   {"op":"before","tool":"bash","input":{"command":"..."},"sessionID":"s","callID":"c"}
//   {"op":"after","tool":"read","input":{...},"result":{...},"sessionID":"s","callID":"c","status":"completed"}
//   {"op":"event","name":"session.compacted","sessionID":"s"}
//   {"op":"wait"}
// Outcomes: {"op":"before","outcome":"allow"} or {"op":"before","outcome":"block","message":...}
//           {"op":"after","outcome":"ok","text":<result text after the handler ran>}
//           {"op":"event","outcome":"sent"}
const [mode, plugin, scenarioPath] = process.argv.slice(2);
const fs = await import("node:fs");
const scenario = JSON.parse(fs.readFileSync(scenarioPath, "utf8"));
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const SESSION = (s) => (typeof s === "string" ? s : "s");
const CALL = (c) => (typeof c === "string" ? c : "c");

const mod = await import(plugin);
const results = [];

if (mode === "v1") {
  const root = process.env.OC_ROOT;
  const handlers = await mod.default.server({ directory: root, project: root, worktree: root, client: { version: "1.19.6" } });
  for (const step of scenario) {
    if (step.op === "before") {
      try {
        await handlers["tool.execute.before"](
          { tool: step.tool, sessionID: SESSION(step.sessionID), callID: CALL(step.callID) },
          { args: step.input ?? {} });
        results.push({ op: "before", outcome: "allow" });
      } catch (e) {
        results.push({ op: "before", outcome: "block", message: String(e.message ?? e) });
      }
    } else if (step.op === "after") {
      const output = { title: "", output: typeof step.result === "string" ? step.result : (step.result?.output ?? ""), metadata: step.result?.metadata ?? {}, error: step.result?.error };
      await handlers["tool.execute.after"](
        { tool: step.tool, sessionID: SESSION(step.sessionID), callID: CALL(step.callID), args: step.input ?? {} },
        output);
      results.push({ op: "after", outcome: "ok", text: output.output });
    } else if (step.op === "event") {
      await handlers.event({ event: { type: step.name, properties: { sessionID: SESSION(step.sessionID) } } });
      results.push({ op: "event", outcome: "sent" });
    } else if (step.op === "wait") {
      await sleep(100);
    }
  }
} else {
  const hooks = {};
  const queue = [];
  let wake = null;
  const controller = new AbortController();
  const root = process.env.OC_ROOT;
  const ctx = {
    location: { directory: root, project: { directory: root } },
    tool: { hook: async (name, cb) => { hooks[name] = cb; return { dispose() {} }; } },
    event: {
      subscribe: (opts) => (async function* () {
        for (;;) {
          if (opts?.signal?.aborted) return;
          if (!queue.length) {
            await new Promise((r) => { wake = r; });
            if (opts?.signal?.aborted) return;
          }
          yield queue.shift();
        }
      })(),
    },
  };
  await mod.default.setup(ctx);
  for (const step of scenario) {
    if (step.op === "before") {
      try {
        await hooks["execute.before"]({ tool: step.tool, sessionID: SESSION(step.sessionID), callID: CALL(step.callID), input: step.input ?? {} });
        results.push({ op: "before", outcome: "allow" });
      } catch (e) {
        results.push({ op: "before", outcome: "block", message: String(e.message ?? e) });
      }
    } else if (step.op === "after") {
      const result = typeof step.result === "string" ? { output: step.result } : structuredClone(step.result ?? {});
      await hooks["execute.after"]({
        tool: step.tool, sessionID: SESSION(step.sessionID), callID: CALL(step.callID),
        input: step.input ?? {}, result, status: step.status ?? "completed",
      });
      const text = typeof result.output === "string" ? result.output
        : Array.isArray(result.content)
          ? result.content.filter((p) => p?.type === "text").map((p) => p.text).join("\n")
          : "";
      results.push({ op: "after", outcome: "ok", text });
    } else if (step.op === "event") {
      queue.push({ type: step.name, data: { sessionID: SESSION(step.sessionID) } });
      if (wake) { const w = wake; wake = null; w(); }
      await sleep(100); // let the plugin's subscription loop process the event
      results.push({ op: "event", outcome: "sent" });
    } else if (step.op === "wait") {
      await sleep(100);
    }
  }
  controller.abort();
}
console.log(JSON.stringify(results));
EOF

# --- Option A offline seed shape (the repo copy, not the throwaway one) ---
if node -e '
  const l = JSON.parse(require("fs").readFileSync(process.argv[1], "utf8"));
  process.exit(l.lockfileVersion === 3 &&
    l.packages && l.packages[""] &&
    l.packages[""].dependencies &&
    l.packages[""].dependencies["@opencode-ai/plugin"] === "*" ? 0 : 1);
' "$ROOT/.opencode/package-lock.json"; then pass; else fail "package-lock.json shape"; fi
if [ -f "$ROOT/.opencode/node_modules/.gitkeep" ]; then pass; else fail "node_modules/.gitkeep missing"; fi

# --- The throwaway checkout: origin/main carries the trusted policy scripts. ---
REPO="$TEMP_DIR/repo"
git init -q --bare "$TEMP_DIR/origin.git"
mkdir -p "$REPO" && cd "$REPO"
git init -q -b main
git config user.email t@example.com && git config user.name t
mkdir -p utils .claude/hooks .agents .opencode/plugins \
  ddprof-lib/src/main/cpp ddprof-lib/src/main/java ddprof-lib/src/test/fuzz .knowledgebase/memories
cp "$ROOT"/utils/gradle-command-policy.py "$ROOT"/utils/knowledgebase-write-policy.py \
   "$ROOT"/utils/review-marker.py utils/
cp "$ROOT"/.claude/hooks/*.py .claude/hooks/
cp "$ROOT"/.opencode/plugins/*.ts .opencode/plugins/
cp "$ROOT"/.agents/native-agents.json .agents/
echo NATIVE-RULES-TOKEN > ddprof-lib/src/main/cpp/AGENTS.md
echo memory > .knowledgebase/memories/x.md
git add -A && git commit -qm gate
git remote add origin "$TEMP_DIR/origin.git" && git push -q origin main
# The hooks resolve a canonical policy ref, not origin/main: register the gate
# commit under the dedicated ref (PR 1's trust model).
git update-ref refs/ddprof-policy/main refs/remotes/origin/main
git checkout -qb feature
echo change > a.txt && git add a.txt && git commit -qm change
# No review marker yet: the require-fresh-review stale cases below run first.
NATIVE_INSTRUCTIONS="ddprof-lib/src/main/cpp/AGENTS.md"
CPP_FILE="ddprof-lib/src/main/cpp/profiler.cpp"
KB=".knowledgebase/memories/x.md"
PR_URL_LINE="https://github.com/datadog/java-profiler/pull/123"

# oc <mode> <plugin> <scenario> [VAR=value...] -> one JSON array line
oc() {
  local mode=$1 plugin=$2 scenario=$3; shift 3
  printf '%s' "$scenario" > "$TEMP_DIR/scenario.json"
  OC_ROOT="$REPO" node --experimental-strip-types --no-warnings "$TEMP_DIR/driver.mjs" \
    "$mode" "$REPO/.opencode/plugins/$plugin" "$TEMP_DIR/scenario.json" 2>"$TEMP_DIR/ocerr"
}

# ocjson <json-array> <index> <field> -> prints the field's value as text
ocjson() {
  printf '%s' "$1" | node -e '
    const fs = require("fs");
    const a = JSON.parse(fs.readFileSync(0, "utf8"));
    const o = a[Number(process.argv[1])];
    process.stdout.write(o === undefined ? "<no step>" : String(o[process.argv[2]] ?? ""));
  ' "$2" "$3"
}

# expect_step <name> <mode> <plugin> <scenario> <index> <field> <substring>
# An empty substring asserts the field is empty. <substring> is a grep -F needle.
expect_step() {
  local name=$1 mode=$2 plugin=$3 scenario=$4 idx=$5 field=$6 needle=$7
  local got rc=0 value
  got=$(oc "$mode" "$plugin" "$scenario") || rc=$?
  if [ "$rc" -ne 0 ]; then
    fail "$name [$mode/$plugin]: driver exit $rc ($(cat "$TEMP_DIR/ocerr"))"
    return
  fi
  value=$(ocjson "$got" "$idx" "$field")
  if [ -z "$needle" ]; then
    if [ -n "$value" ]; then fail "$name [$mode/$plugin]: $field '$value', want empty"; else pass; fi
  elif printf '%s' "$value" | grep -qF -- "$needle"; then
    pass
  else
    fail "$name [$mode/$plugin]: $field lacks '$needle' (got: $value)"
  fi
}

# --- require-gradle-wrapper: V1 bash and V2 shell ---
for mode in v1 v2; do
  expect_step "blocks direct gradlew" "$mode" require-gradle-wrapper.ts \
    '[{"op":"before","tool":"bash","input":{"command":"./gradlew build"}}]' \
    0 message "build-and-summarize"
  expect_step "allows build-and-summarize" "$mode" require-gradle-wrapper.ts \
    '[{"op":"before","tool":"bash","input":{"command":"./.claude/commands/build-and-summarize buildDebug"}}]' \
    0 outcome allow
  expect_step "allows gradlew --stop" "$mode" require-gradle-wrapper.ts \
    '[{"op":"before","tool":"bash","input":{"command":"./gradlew --stop"}}]' 0 outcome allow
  expect_step "ignores a non-shell tool" "$mode" require-gradle-wrapper.ts \
    '[{"op":"before","tool":"read","input":{"filePath":"./gradlew build"}}]' 0 outcome allow
done
expect_step "v2 shell tool is guarded" v2 require-gradle-wrapper.ts \
  '[{"op":"before","tool":"shell","input":{"command":"./gradlew build"}}]' \
  0 message "build-and-summarize"

# --- require-fresh-review: V1 bash and V2 shell ---
STALE="pre-pr-review"
for mode in v1 v2; do
  # V1 names the shell tool "bash", V2 "shell"; the adapter guards both.
  shell_tool=$([ "$mode" = v1 ] && echo bash || echo shell)
  expect_step "blocks pr create while the marker is stale" "$mode" require-fresh-review.ts \
    "[{\"op\":\"before\",\"tool\":\"$shell_tool\",\"input\":{\"command\":\"gh pr create --fill\"}}]" \
    0 message "$STALE"
  expect_step "ignores unrelated commands" "$mode" require-fresh-review.ts \
    "[{\"op\":\"before\",\"tool\":\"$shell_tool\",\"input\":{\"command\":\"ls -la\"}}]" 0 outcome allow
  expect_step "ignores a non-shell tool" "$mode" require-fresh-review.ts \
    '[{"op":"before","tool":"read","input":{"filePath":"gh pr create --fill"}}]' 0 outcome allow
done
# Mark the branch reviewed: the same command now passes.
git commit -q --allow-empty -m mark
python3 utils/review-marker.py write --tool test >/dev/null
expect_step "passes with a fresh marker" v1 require-fresh-review.ts \
  '[{"op":"before","tool":"bash","input":{"command":"gh pr create --fill"}}]' 0 outcome allow

# --- protect-knowledgebase: edit, write, patch ---
for mode in v1 v2; do
  expect_step "blocks an edit below .knowledgebase" "$mode" protect-knowledgebase.ts \
    "[{\"op\":\"before\",\"tool\":\"edit\",\"input\":{\"filePath\":\"$KB\"}}]" 0 message "knowledgebase"
  expect_step "blocks a multiedit below .knowledgebase" "$mode" protect-knowledgebase.ts \
    "[{\"op\":\"before\",\"tool\":\"multiedit\",\"input\":{\"filePath\":\"$KB\",\"edits\":[{}]}}]" 0 message "knowledgebase"
  expect_step "blocks a write naming path" "$mode" protect-knowledgebase.ts \
    "[{\"op\":\"before\",\"tool\":\"write\",\"input\":{\"path\":\"$KB\"}}]" 0 message "knowledgebase"
  expect_step "allows an edit outside .knowledgebase" "$mode" protect-knowledgebase.ts \
    '[{"op":"before","tool":"edit","input":{"filePath":"a.txt"}}]' 0 outcome allow
  expect_step "ignores an unguarded tool" "$mode" protect-knowledgebase.ts \
    "[{\"op\":\"before\",\"tool\":\"read\",\"input\":{\"filePath\":\"$KB\"}}]" 0 outcome allow
done
for header in Add Update Delete; do
  expect_step "blocks patch *** $header File:" v1 protect-knowledgebase.ts \
    "[{\"op\":\"before\",\"tool\":\"patch\",\"input\":{\"patchText\":\"*** $header File: $KB\\n@@\"}}]" \
    0 message "knowledgebase"
done
expect_step "blocks apply_patch Move to: into .knowledgebase" v2 protect-knowledgebase.ts \
  "[{\"op\":\"before\",\"tool\":\"apply_patch\",\"input\":{\"patchText\":\"*** Update File: a.txt\\n*** Move to: $KB\\n@@\"}}]" \
  0 message "knowledgebase"
expect_step "blocks a patch whose Update header names .knowledgebase" v2 protect-knowledgebase.ts \
  "[{\"op\":\"before\",\"tool\":\"patch\",\"input\":{\"patchText\":\"*** Update File: $KB\\n*** Move to: b.txt\\n@@\"}}]" \
  0 message "knowledgebase"
expect_step "allows a patch outside .knowledgebase" v1 protect-knowledgebase.ts \
  '[{"op":"before","tool":"patch","input":{"patchText":"*** Update File: a.txt\n*** Move to: b.txt\n@@"}}]' \
  0 outcome allow
expect_step "blocks a patch body in the patch field" v1 protect-knowledgebase.ts \
  "[{\"op\":\"before\",\"tool\":\"patch\",\"input\":{\"patch\":\"*** Update File: $KB\\n@@\"}}]" \
  0 message "knowledgebase"

# --- native-agents: injection, sessions, compaction, patch ---
# A read that touches a covered dir; expected to come back with the instructions.
read_covered() { printf '{"op":"after","tool":"read","input":{"filePath":"%s"},"result":{"output":"ORIGINAL"},"sessionID":"%s","callID":"c"}' "$CPP_FILE" "${1:-s}"; }
expect_step "v1 first read carries the instructions" v1 native-agents.ts \
  "[{\"op\":\"after\",\"tool\":\"read\",\"input\":{\"filePath\":\"$CPP_FILE\"},\"result\":{\"output\":\"ORIGINAL\"}}]" \
  0 text "Instructions from $NATIVE_INSTRUCTIONS"
expect_step "v1 instructions carry the file token" v1 native-agents.ts \
  "[{\"op\":\"after\",\"tool\":\"read\",\"input\":{\"filePath\":\"$CPP_FILE\"},\"result\":{\"output\":\"ORIGINAL\"}}]" \
  0 text "NATIVE-RULES-TOKEN"
expect_step "v2 string output carries the instructions" v2 native-agents.ts \
  "[{\"op\":\"after\",\"tool\":\"read\",\"input\":{\"filePath\":\"$CPP_FILE\"},\"result\":{\"output\":\"ORIGINAL\"}}]" \
  0 text "NATIVE-RULES-TOKEN"
expect_step "v2 array content carries the instructions" v2 native-agents.ts \
  '[{"op":"after","tool":"read","input":{"filePath":"'"$CPP_FILE"'"},"result":{"content":[{"type":"text","text":"ORIGINAL"}]}}]' \
  0 text "NATIVE-RULES-TOKEN"
expect_step "v2 injection keeps the original text part" v2 native-agents.ts \
  '[{"op":"after","tool":"read","input":{"filePath":"'"$CPP_FILE"'"},"result":{"content":[{"type":"text","text":"ORIGINAL"}]}}]' \
  0 text "ORIGINAL"
expect_step "a second read does not re-inject" v1 native-agents.ts \
  "[$(read_covered),{\"op\":\"after\",\"tool\":\"read\",\"input\":{\"filePath\":\"$CPP_FILE\"},\"result\":{\"output\":\"ORIGINAL\"},\"sessionID\":\"s\",\"callID\":\"c2\"}]" \
  1 text ORIGINAL
expect_step "a file outside the covered dirs is untouched" v1 native-agents.ts \
  '[{"op":"after","tool":"read","input":{"filePath":"ddprof-lib/src/main/java/A.java"},"result":{"output":"ORIGINAL"}}]' \
  0 text ORIGINAL
expect_step "sessions are isolated" v2 native-agents.ts \
  "[$(read_covered s1),$(read_covered s2)]" 1 text "NATIVE-RULES-TOKEN"
expect_step "v1 re-arms after session.compacted" v1 native-agents.ts \
  "[$(read_covered),{\"op\":\"event\",\"name\":\"session.compacted\",\"sessionID\":\"s\"},$(read_covered)]" \
  2 text "NATIVE-RULES-TOKEN"
expect_step "v2 re-arms after session.compaction.ended" v2 native-agents.ts \
  "[$(read_covered),{\"op\":\"event\",\"name\":\"session.compaction.ended\",\"sessionID\":\"s\"},$(read_covered)]" \
  2 text "NATIVE-RULES-TOKEN"
expect_step "session.deleted clears the session" v1 native-agents.ts \
  "[$(read_covered),{\"op\":\"event\",\"name\":\"session.deleted\",\"sessionID\":\"s\"},$(read_covered)]" \
  2 text "NATIVE-RULES-TOKEN"
expect_step "patch paths below a covered dir inject" v2 native-agents.ts \
  "[{\"op\":\"after\",\"tool\":\"patch\",\"input\":{\"patchText\":\"*** Update File: $CPP_FILE\\n@@\"},\"result\":{\"output\":\"ORIGINAL\"}}]" \
  0 text "NATIVE-RULES-TOKEN"
expect_step "patch paths outside the covered dirs do not inject" v1 native-agents.ts \
  '[{"op":"after","tool":"patch","input":{"patchText":"*** Update File: a.txt\n*** Move to: b.txt\n@@"},"result":{"output":"ORIGINAL"}}]' \
  0 text ORIGINAL
expect_step "a patch body in the patch field injects" v2 native-agents.ts \
  "[{\"op\":\"after\",\"tool\":\"patch\",\"input\":{\"patch\":\"*** Update File: $CPP_FILE\\n@\"},\"result\":{\"output\":\"ORIGINAL\"}}]" \
  0 text "NATIVE-RULES-TOKEN"
expect_step "write injects" v1 native-agents.ts \
  '[{"op":"after","tool":"write","input":{"path":"ddprof-lib/src/test/fuzz/new.cpp"},"result":{"output":"ORIGINAL"}}]' \
  0 text "NATIVE-RULES-TOKEN"
expect_step "edit injects" v2 native-agents.ts \
  '[{"op":"after","tool":"edit","input":{"filePath":"ddprof-lib/src/main/cpp/a.cpp"},"result":{"content":[{"type":"text","text":"ORIGINAL"}]}}]' \
  0 text "NATIVE-RULES-TOKEN"
# The V1 error guards on the injection path: with either error shape present the
# read result must come back unmodified (equality is the negative check).
for err_shape in '"error":"read failed"' '"metadata":{"error":"read failed"}'; do
  rc=0
  printf '%s' "[{\"op\":\"after\",\"tool\":\"read\",\"input\":{\"filePath\":\"$CPP_FILE\"},\"result\":{\"output\":\"ORIGINAL\",$err_shape}}]" \
    > "$TEMP_DIR/scenario.json"
  got=$(OC_ROOT="$REPO" node --experimental-strip-types --no-warnings "$TEMP_DIR/driver.mjs" \
    v1 "$REPO/.opencode/plugins/native-agents.ts" "$TEMP_DIR/scenario.json") || rc=$?
  if [ "$rc" -eq 0 ] && [ "$(ocjson "$got" 0 text)" = "ORIGINAL" ]; then
    pass
  else
    fail "v1 error guard keeps the read result unmodified ($err_shape): '$got' (exit $rc)"
  fi
done
expect_step "a failed call does not inject" v2 native-agents.ts \
  "[{\"op\":\"after\",\"tool\":\"read\",\"input\":{\"filePath\":\"$CPP_FILE\"},\"result\":{\"output\":\"ORIGINAL\"},\"status\":\"error\"}]" \
  0 text ORIGINAL
expect_step "an unguarded tool does not inject (v1)" v1 native-agents.ts \
  "[{\"op\":\"after\",\"tool\":\"grep\",\"input\":{\"filePath\":\"$CPP_FILE\"},\"result\":{\"output\":\"ORIGINAL\"}}]" \
  0 text ORIGINAL
expect_step "an unguarded tool does not inject (v2)" v2 native-agents.ts \
  "[{\"op\":\"after\",\"tool\":\"grep\",\"input\":{\"filePath\":\"$CPP_FILE\"},\"result\":{\"output\":\"ORIGINAL\"}}]" \
  0 text ORIGINAL
mv "$REPO/$NATIVE_INSTRUCTIONS" "$TEMP_DIR/instructions.bak"
expect_step "missing instructions file injects nothing" v1 native-agents.ts \
  "[$(read_covered)]" 0 text ORIGINAL
mv "$TEMP_DIR/instructions.bak" "$REPO/$NATIVE_INSTRUCTIONS"

# --- babysit-pr: trigger and suppression ---
after_trigger() { # tool result-json-string -> the after-op object
  printf '{"op":"after","tool":"%s","input":{"command":"gh pr create --fill"},"sessionID":"s","callID":"c","result":%s}' "$1" "$2"
}
# The V1 error guards: with either error shape present the hook must not run, so
# the result text must come back exactly as sent (equality is the negative check).
for err_shape in '"error":"gh: failed"' '"metadata":{"error":"gh: failed"}'; do
  rc=0
  printf '%s' "[{\"op\":\"after\",\"tool\":\"bash\",\"input\":{\"command\":\"gh pr create --fill\"},\"sessionID\":\"s\",\"callID\":\"c\",\"result\":{\"output\":\"$PR_URL_LINE\",$err_shape}}]" \
    > "$TEMP_DIR/scenario.json"
  got=$(OC_ROOT="$REPO" node --experimental-strip-types --no-warnings "$TEMP_DIR/driver.mjs" \
    v1 "$REPO/.opencode/plugins/babysit-pr.ts" "$TEMP_DIR/scenario.json") || rc=$?
  if [ "$rc" -eq 0 ] && [ "$(ocjson "$got" 0 text)" = "$PR_URL_LINE" ]; then
    pass
  else
    fail "v1 error guard keeps the result unmodified ($err_shape): '$got' (exit $rc)"
  fi
done
expect_step "v1 triggers on a created PR URL" v1 babysit-pr.ts \
  "[$(after_trigger bash "{\"output\":\"$PR_URL_LINE\"}")]" 0 text "Babysit-pr trigger: pull request #123"
expect_step "v2 triggers with the command from the before hook" v2 babysit-pr.ts \
  "[{\"op\":\"before\",\"tool\":\"shell\",\"input\":{\"command\":\"gh pr create --fill\"},\"sessionID\":\"s\",\"callID\":\"c\"},$(after_trigger shell "{\"output\":\"$PR_URL_LINE\"}")]" \
  1 text "Babysit-pr trigger: pull request #123"
expect_step "v2 triggers with the command from the after input" v2 babysit-pr.ts \
  "[$(after_trigger shell "{\"output\":\"$PR_URL_LINE\"}")]" 0 text "Babysit-pr trigger: pull request #123"
expect_step "v2 array content result gets the trigger" v2 babysit-pr.ts \
  "[$(after_trigger shell "{\"content\":[{\"type\":\"text\",\"text\":\"$PR_URL_LINE\"}]}")]" \
  0 text "Babysit-pr trigger: pull request #123"
expect_step "v2 trigger keeps the original text part" v2 babysit-pr.ts \
  "[$(after_trigger shell "{\"content\":[{\"type\":\"text\",\"text\":\"$PR_URL_LINE\"}]}")]" \
  0 text "$PR_URL_LINE"
expect_step "a foreign-repo URL does not trigger" v1 babysit-pr.ts \
  "[$(after_trigger bash '{"output":"https://github.com/datadog/speedlab/pull/5"}')]" \
  0 text "https://github.com/datadog/speedlab/pull/5"
expect_step "an unrelated command does not spawn the hook" v1 babysit-pr.ts \
  '[{"op":"after","tool":"bash","input":{"command":"gh pr view 123"},"sessionID":"s","callID":"c","result":{"output":"x"}}]' \
  0 text x
expect_step "a non-shell tool does not trigger" v2 babysit-pr.ts \
  "[{\"op\":\"after\",\"tool\":\"read\",\"input\":{\"filePath\":\"x\"},\"sessionID\":\"s\",\"callID\":\"c\",\"result\":{\"output\":\"$PR_URL_LINE\"}}]" \
  0 text "$PR_URL_LINE"
expect_step "a failed create does not trigger" v2 babysit-pr.ts \
  "[{\"op\":\"before\",\"tool\":\"shell\",\"input\":{\"command\":\"gh pr create --fill\"},\"sessionID\":\"s\",\"callID\":\"c\"},{\"op\":\"after\",\"tool\":\"shell\",\"sessionID\":\"s\",\"callID\":\"c\",\"result\":{\"output\":\"error: a pull request for branch feature already exists\"},\"status\":\"error\"}]" \
  1 text "a pull request for branch feature already exists"
for mode in v1 v2; do
  # v2 must be exercised through its own shell tool name: a bash-only loop cannot
  # detect a V2 adapter that misses "shell".
  shell_tool=$([ "$mode" = v1 ] && echo bash || echo shell)
  for var in "SANDBOX_IDENTITY=sbx" "CI=true" "CI=1" "DDPROF_NO_BABYSIT=1"; do
    rc=0
    key=${var%%=*} value=${var#*=}
    printf '%s' "[{\"op\":\"after\",\"tool\":\"$shell_tool\",\"input\":{\"command\":\"gh pr create --fill\"},\"sessionID\":\"s\",\"callID\":\"c\",\"result\":{\"output\":\"$PR_URL_LINE\"}}]" \
      > "$TEMP_DIR/scenario.json"
    got=$(OC_ROOT="$REPO" env "$key=$value" node --experimental-strip-types --no-warnings \
      "$TEMP_DIR/driver.mjs" "$mode" "$REPO/.opencode/plugins/babysit-pr.ts" \
      "$TEMP_DIR/scenario.json") || rc=$?
    if [ "$rc" -ne 0 ] || printf '%s' "$got" | grep -q "Babysit-pr trigger"; then
      fail "suppression $var [$mode]: got '$got' (exit $rc)"
    else
      pass
    fi
  done
done

# Eviction bounds: the oldest entry is dropped past the cap (a long-lived host must
# not grow the maps without limit). One node run per generated scenario.
node -e '
const fs = require("fs");
const cpp = process.argv[1];
const reads = [];
for (let i = 0; i < 257; i++) reads.push({op: "after", tool: "read", input: {filePath: cpp}, result: {output: "ORIGINAL"}, sessionID: "s" + i, callID: "c"});
reads.push({op: "after", tool: "read", input: {filePath: cpp}, result: {output: "ORIGINAL"}, sessionID: "s0", callID: "c"});
fs.writeFileSync(process.argv[2], JSON.stringify(reads));
' "$CPP_FILE" "$TEMP_DIR/evict-sessions.json"
rc=0
evict=$(OC_ROOT="$REPO" node --experimental-strip-types --no-warnings "$TEMP_DIR/driver.mjs" \
  v1 "$REPO/.opencode/plugins/native-agents.ts" "$TEMP_DIR/evict-sessions.json") || rc=$?
# Session s0 was evicted by the 257th distinct session: without the cap its entry
# would still be held, so only eviction lets s0's second read inject again.
if [ "$rc" -eq 0 ] && [ "$(ocjson "$evict" 257 text | grep -c NATIVE-RULES-TOKEN)" -eq 1 ]; then
  pass
else
  fail "session set evicts past the cap: '$evict' (exit $rc)"
fi
node -e '
const fs = require("fs");
const steps = [];
for (let i = 0; i < 257; i++) steps.push({op: "before", tool: "shell", input: {command: "gh pr create --fill"}, sessionID: "s", callID: "c" + i});
// c0 was evicted: the after hook falls back to an empty command and never spawns.
steps.push({op: "after", tool: "shell", sessionID: "s", callID: "c0", result: {output: "https://github.com/datadog/java-profiler/pull/123"}});
// c1 is retained: the tracked command drives the hook.
steps.push({op: "after", tool: "shell", sessionID: "s", callID: "c1", result: {output: "https://github.com/datadog/java-profiler/pull/123"}});
fs.writeFileSync(process.argv[1], JSON.stringify(steps));
' "$TEMP_DIR/evict-commands.json"
rc=0
evict=$(OC_ROOT="$REPO" node --experimental-strip-types --no-warnings "$TEMP_DIR/driver.mjs" \
  v2 "$REPO/.opencode/plugins/babysit-pr.ts" "$TEMP_DIR/evict-commands.json") || rc=$?
if [ "$rc" -eq 0 ] && [ "$(ocjson "$evict" 257 text)" = "$PR_URL_LINE" ] \
  && printf '%s' "$(ocjson "$evict" 258 text)" | grep -q "Babysit-pr trigger"; then
  pass
else
  fail "command map evicts past the cap: '$evict' (exit $rc)"
fi

# A hook exit 2 with empty stderr must not append anything.
mv .claude/hooks/babysit-pr.py "$TEMP_DIR/hook.bak"
printf '#!/bin/sh\nexit 2\n' > .claude/hooks/babysit-pr.py
expect_step "an exit-2 hook with no message appends nothing" v2 babysit-pr.ts \
  "[$(after_trigger shell "{\"output\":\"$PR_URL_LINE\"}")]" 0 text "$PR_URL_LINE"
mv "$TEMP_DIR/hook.bak" .claude/hooks/babysit-pr.py

# A line-continued gh pr command still reaches the hook (the join in prefilter).
expect_step "a line-continued trigger command still spawns the hook" v1 babysit-pr.ts \
  '[{"op":"after","tool":"bash","input":{"command":"gh pr \\\ncreate --fill"},"sessionID":"s","callID":"c","result":{"output":"https://github.com/datadog/java-profiler/pull/123"}}]' \
  0 text "Babysit-pr trigger: pull request #123"

# V1 has no error status in its after-hook output; the hook's own duplicate-create
# filter must keep this failed creation from triggering, through the V1 adapter.
node -e '
const fs = require("fs");
fs.writeFileSync(process.argv[1], JSON.stringify([{op: "after", tool: "bash",
  input: {command: process.argv[2]}, sessionID: "s", callID: "c",
  result: {output: "a pull request for branch feature already exists:\n" + process.argv[3]}}]));
' "$TEMP_DIR/scenario.json" "gh pr create --fill" "https://github.com/datadog/java-profiler/pull/555"
rc=0
dup=$(OC_ROOT="$REPO" node --experimental-strip-types --no-warnings "$TEMP_DIR/driver.mjs" \
  v1 "$REPO/.opencode/plugins/babysit-pr.ts" "$TEMP_DIR/scenario.json") || rc=$?
if [ "$rc" -eq 0 ] && printf '%s' "$dup" | grep -qF 'https://github.com/datadog/java-profiler/pull/555' \
  && ! printf '%s' "$dup" | grep -q "Babysit-pr trigger"; then
  pass
else
  fail "v1 duplicate-create output does not trigger: '$dup' (exit $rc)"
fi

echo "$TESTS tests, $FAILED failed"
[ "$FAILED" -eq 0 ]
