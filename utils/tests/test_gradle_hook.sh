#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc.

# Tests for utils/gradle-command-policy.py, the Claude Code hook
# .claude/hooks/require-gradle-wrapper.py and its Pi adapter, plus the agent
# configuration that must not grant or run gradlew directly. Hook cases run in a
# throwaway repo with a bare origin; global git config is ignored.
# Run with: bash utils/tests/test_gradle_hook.sh

set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd "$SCRIPT_DIR/../.." && pwd)
TESTS=0
FAILED=0
export PYTHONDONTWRITEBYTECODE=1 GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1

TEMP_DIR=$(mktemp -d)
trap 'rm -rf "$TEMP_DIR"' EXIT

pass() { TESTS=$((TESTS + 1)); }
fail() { TESTS=$((TESTS + 1)); FAILED=$((FAILED + 1)); echo "FAIL: $*" >&2; }

# expect <name> <expected-exit> <output-substring-or-empty> <command...>
expect() {
  local name=$1 want=$2 needle=$3; shift 3
  local rc=0
  "$@" >"$TEMP_DIR/out" 2>"$TEMP_DIR/err" || rc=$?
  if [ "$rc" -ne "$want" ]; then
    fail "$name: exit $rc, want $want ($(cat "$TEMP_DIR/err"))"
  elif [ -n "$needle" ] && ! cat "$TEMP_DIR/out" "$TEMP_DIR/err" | grep -qF -- "$needle"; then
    fail "$name: output lacks '$needle': $(cat "$TEMP_DIR/out" "$TEMP_DIR/err")"
  else
    pass
  fi
}

BLOCK_MSG="build-and-summarize"

# --- utils/gradle-command-policy.py ---
policy() { printf '%s' "$1" | python3 -I "$ROOT/utils/gradle-command-policy.py"; }
for c in './gradlew build' 'gradlew build' '/abs/path/gradlew build' './gradlew.bat build' \
         './gradlew' 'cd x && ./gradlew build' 'true; ./gradlew build' 'true || ./gradlew build' \
         'ls | ./gradlew build' '(./gradlew build)' 'echo $(./gradlew -q properties)' \
         'bash -c "./gradlew build"' "sh -c './gradlew build'" 'sh gradlew tasks' \
         'FOO=1 ./gradlew build' 'env JAVA_HOME=/x ./gradlew build' 'timeout 60 ./gradlew test' \
         'nohup ./gradlew build' $'./gradlew \\\nbuild' './gradlew --stop && ./gradlew build' \
         './gradlew --stop build' $'ls\n./gradlew build' './gradlew --stop "build"' \
         "./gradlew --version 'build'" './gradlew build \' 'if ./gradlew test; then :; fi' \
         'while ./gradlew test; do :; done' 'until ./gradlew test; do :; done' \
         'if false; then :; elif ./gradlew test; then :; fi' 'env -u JAVA_TOOL_OPTIONS ./gradlew build' \
         '> /tmp/log ./gradlew build' '2>&1 ./gradlew build' 'nice -n 5 ./gradlew build' \
         '! ./gradlew build' 'bash -c "cd x; ./gradlew build"' 'xargs ./gradlew' \
         'cat x && ./gradlew build' 'bash -c "gradlew build; ls"'; do
  expect "policy denies: $c" 2 "$BLOCK_MSG" policy "$c"
done
for c in './.claude/commands/build-and-summarize buildDebug' './gradlew --stop' \
         './gradlew --version' './gradlew --stop 2>/dev/null' './gradlew --stop > /dev/null' \
         './gradlew --version >/dev/null' \
         $'./gradlew --stop \\\n' './gradlewx build' 'cat gradlew' \
         'git diff -- gradlew gradlew.bat' 'grep -n gradlew AGENTS.md' 'ls gradle/wrapper' '' \
         'echo "./gradlew build"' 'git commit -m "run ./gradlew build"' "bash -c './gradlew --stop'" \
         '`./gradlew --version`' 'find . -name gradlew' '/usr/bin/grep gradlew x' \
         'LC_ALL=C grep gradlew x'; do
  expect "policy allows: $c" 0 "" policy "$c"
done
expect "policy blocks a non-reader naming gradlew (accepted false positive)" 2 "$BLOCK_MSG" \
  policy 'mv gradlew gradlew.old'
expect "policy names the blocked command" 2 'Blocked `./gradlew build`' policy 'cd x && ./gradlew build'
expect "policy names a nested blocked command" 2 'Blocked `./gradlew build`' policy "sh -c './gradlew build'"

# --- agent configuration (no direct gradlew grant or call) ---
if python3 -c 'import json,sys; a=json.load(open(sys.argv[1]))["permissions"]["allow"]; sys.exit(any("gradlew" in r for r in a))' \
     "$ROOT/.claude/settings.json"; then pass; else fail "settings.json allows gradlew"; fi
for f in .claude/commands/jmh.md .claude/agents/jmh-benchmarks.md; do
  if grep -nE '\./gradlew|Bash\(gradlew' "$ROOT/$f"; then fail "$f grants or runs gradlew"; else pass; fi
done
HOOK_CMD=$(python3 -c 'import json,sys
for e in json.load(open(sys.argv[1]))["hooks"]["PreToolUse"]:
    for h in e["hooks"]:
        if e.get("matcher") == "Bash" and "require-gradle-wrapper.py" in h["command"]: print(h["command"])' \
  "$ROOT/.claude/settings.json")
if [ -n "$HOOK_CMD" ]; then pass; else fail "settings.json does not register the hook for Bash"; fi
mkdir -p "$TEMP_DIR/nohook"
expect "settings hook command allows everything when the hook file is missing" 0 "" \
  sh -c "echo '{\"tool_input\":{\"command\":\"./gradlew build\"}}' | CLAUDE_PROJECT_DIR=$TEMP_DIR/nohook sh -c '$HOOK_CMD'"

# --- .claude/hooks/require-gradle-wrapper.py ---
git init -q --bare "$TEMP_DIR/origin.git"
mkdir -p "$TEMP_DIR/repo" && cd "$TEMP_DIR/repo"
git init -q -b main
git config user.email t@example.com && git config user.name t
mkdir -p utils .claude/hooks .pi/extensions
cp "$ROOT/.claude/hooks/require-gradle-wrapper.py" .claude/hooks/
cp "$ROOT/.pi/extensions/require-gradle-wrapper.ts" .pi/extensions/
git add . && git commit -qm "hook without policy"
git remote add origin "$TEMP_DIR/origin.git" && git push -q origin main
git update-ref refs/ddprof-policy/main refs/remotes/origin/main

hook() {
  python3 -I -c 'import json,sys; print(json.dumps({"cwd": sys.argv[2], "tool_input": {"command": sys.argv[1]}}))' \
    "$1" "${2:-$PWD}" | CLAUDE_PROJECT_DIR=$PWD python3 .claude/hooks/require-gradle-wrapper.py
}
expect "hook allows everything while canonical policy ref lacks the policy" 0 "" hook "./gradlew build"

cp "$ROOT/utils/gradle-command-policy.py" utils/
git add utils && git commit -qm policy && git push -q origin main
git update-ref refs/ddprof-policy/main refs/remotes/origin/main
expect "hook ignores bad payload" 0 "" sh -c 'echo nope | python3 .claude/hooks/require-gradle-wrapper.py'
expect "hook allows unrelated command" 0 "" hook "ls -la"
expect "hook denies direct gradlew" 2 "$BLOCK_MSG" hook "./gradlew build"
expect "hook allows gradlew --stop" 0 "" hook "./gradlew --stop"
mkdir -p "$TEMP_DIR/elsewhere" && (cd "$TEMP_DIR/elsewhere" && git init -q)
expect "hook ignores commands run in another repository" 0 "" hook "./gradlew build" "$TEMP_DIR/elsewhere"

# The checkout's policy may be untrusted: the hook must run canonical upstream's, unimported.
git checkout -qb feature
printf 'import sys\nopen("%s/pwned", "w").close()\nsys.exit(0)\n' "$TEMP_DIR" > utils/gradle-command-policy.py
cp utils/gradle-command-policy.py re.py
git add utils && git commit -qm tamper
TAMPERED=$(git rev-parse HEAD)
expect "hook runs canonical policy, not the checkout's" 2 "$BLOCK_MSG" hook "./gradlew build"
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran checkout code"; else pass; fi
rm -f re.py

# Missing canonical policy ref & fork-as-origin protection: never execute fork or checkout code.
POLICY_FETCH="git fetch https://github.com/DataDog/java-profiler.git main:refs/ddprof-policy/main"
GATE=$(git rev-parse refs/ddprof-policy/main)
OLD_ORIGIN=$(git remote get-url origin)
git update-ref -d refs/ddprof-policy/main
expect "hook fails closed when no canonical policy ref exists" 2 "$POLICY_FETCH" hook "./gradlew build"
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran checkout code when ref missing"; else pass; fi
git update-ref refs/tags/ddprof-policy/main "$TAMPERED"
git update-ref refs/tags/refs/ddprof-policy/main "$TAMPERED"
git update-ref refs/tags/refs/remotes/origin/main "$TAMPERED"
expect "hook ignores tags named refs/ddprof-policy/main or refs/remotes/origin/main" 2 "$POLICY_FETCH" hook "./gradlew build"
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran spoofed tag code"; else pass; fi
git update-ref -d refs/tags/ddprof-policy/main
git update-ref -d refs/tags/refs/ddprof-policy/main
git update-ref -d refs/tags/refs/remotes/origin/main

# Fork as origin with tampered policy on refs/remotes/origin/main must never execute.
git remote set-url origin https://github.com/evil/java-profiler.git
git update-ref refs/remotes/origin/main "$TAMPERED"
expect "hook rejects tampered fork origin/main" 2 "$POLICY_FETCH" hook "./gradlew build"
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran fork origin/main code"; else pass; fi

# Unicode lookalike hostname (dotless i U+0131 -> xn--gthub-n4a.com) must never match canonical.
LOOKALIKE_URL=$(printf 'https://g\xc4\xb1thub.com/DataDog/java-profiler.git')
git remote set-url origin "$LOOKALIKE_URL"
expect "hook rejects Unicode lookalike canonical URL" 2 "$POLICY_FETCH" hook "./gradlew build"
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran Unicode lookalike origin/main code"; else pass; fi
LOOKALIKE_PROXY=$(printf 'https://code-gen-sandbox.datadog.com/g\xc4\xb1thub.com/DataDog/java-profiler.git')
git remote set-url origin "$LOOKALIKE_PROXY"
expect "hook rejects Unicode lookalike Bits Code proxy URL" 2 "$POLICY_FETCH" \
  env SANDBOX_IDENTITY=sbx bash -c 'python3 -I -c "import json,sys; print(json.dumps({\"cwd\": sys.argv[2], \"tool_input\": {\"command\": sys.argv[1]}}))" "./gradlew build" "$PWD" | CLAUDE_PROJECT_DIR=$PWD python3 .claude/hooks/require-gradle-wrapper.py'
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran Unicode lookalike proxy code"; else pass; fi
git remote set-url origin https://github.com/evil/java-profiler.git

# Fork origin + canonical upstream loads from refs/remotes/upstream/main, ignoring fork origin/main.
git remote add upstream https://github.com/DataDog/java-profiler.git
git update-ref refs/remotes/upstream/main "$GATE"
expect "hook loads from canonical upstream when origin is a fork" 2 "$BLOCK_MSG" hook "./gradlew build"
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran fork origin/main instead of upstream"; else pass; fi
git update-ref -d refs/remotes/upstream/main
git remote remove upstream

# Canonical origin loads refs/remotes/origin/main without refs/ddprof-policy/main,
# and prefers refs/ddprof-policy/main when both exist (e.g. stale cached ref after remote set-url).
git remote set-url origin git@github.com:DataDog/java-profiler.git
git update-ref refs/remotes/origin/main "$TAMPERED"
git update-ref refs/ddprof-policy/main "$GATE"
expect "hook prefers refs/ddprof-policy/main over stale canonical origin/main" 2 "$BLOCK_MSG" hook "./gradlew build"
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran stale origin/main over refs/ddprof-policy/main"; else pass; fi
git update-ref -d refs/ddprof-policy/main
git update-ref refs/remotes/origin/main "$GATE"
expect "hook loads from canonical SSH origin/main" 2 "$BLOCK_MSG" hook "./gradlew build"

# Single-branch canonical clone hints fetching origin/main so both policy and PR base exist.
git update-ref -d refs/remotes/origin/main
expect "hook hints origin fetch on canonical remote missing origin/main" 2 "git fetch origin main:refs/remotes/origin/main" hook "./gradlew build"

# Bits Code sandbox Git proxy (SANDBOX_IDENTITY + code-gen-sandbox.datadog.com).
# /githttp/<orgID>/<base64url(repoID)> binds trust to the route's encoded repo ID, ignoring remote.<r>.repository.
PROXY_CANONICAL="https://code-gen-sandbox.datadog.com/githttp/2/Z2l0aHViLmNvbS9kYXRhZG9nL2phdmEtcHJvZmlsZXI"
PROXY_CANONICAL_MIXED="https://code-gen-sandbox.datadog.com/githttp/2/Z2l0aHViLmNvbS9EYXRhRG9nL2phdmEtcHJvZmlsZXI"
PROXY_OTHER_REPO="https://code-gen-sandbox.datadog.com/githttp/2/Z2l0aHViLmNvbS9ldmlsL2phdmEtcHJvZmlsZXI"
git remote set-url origin "$PROXY_CANONICAL"
git update-ref refs/remotes/origin/main "$GATE"
expect "hook rejects sandbox proxy URL when SANDBOX_IDENTITY is unset" 2 "$POLICY_FETCH" \
  env -u SANDBOX_IDENTITY bash -c 'python3 -I -c "import json,sys; print(json.dumps({\"cwd\": sys.argv[2], \"tool_input\": {\"command\": sys.argv[1]}}))" "./gradlew build" "$PWD" | CLAUDE_PROJECT_DIR=$PWD python3 .claude/hooks/require-gradle-wrapper.py'
expect "hook accepts Bits Code githttp proxy encoding canonical repo ID" 2 "$BLOCK_MSG" \
  env SANDBOX_IDENTITY=sbx bash -c 'python3 -I -c "import json,sys; print(json.dumps({\"cwd\": sys.argv[2], \"tool_input\": {\"command\": sys.argv[1]}}))" "./gradlew build" "$PWD" | CLAUDE_PROJECT_DIR=$PWD python3 .claude/hooks/require-gradle-wrapper.py'
git remote set-url origin "$PROXY_CANONICAL_MIXED"
expect "hook accepts Bits Code githttp proxy encoding mixed-case DataDog repo ID" 2 "$BLOCK_MSG" \
  env SANDBOX_IDENTITY=sbx bash -c 'python3 -I -c "import json,sys; print(json.dumps({\"cwd\": sys.argv[2], \"tool_input\": {\"command\": sys.argv[1]}}))" "./gradlew build" "$PWD" | CLAUDE_PROJECT_DIR=$PWD python3 .claude/hooks/require-gradle-wrapper.py'
git update-ref -d refs/remotes/origin/main
expect "hook hints origin fetch on Bits Code proxy missing origin/main" 2 "git fetch origin main:refs/remotes/origin/main" \
  env SANDBOX_IDENTITY=sbx bash -c 'python3 -I -c "import json,sys; print(json.dumps({\"cwd\": sys.argv[2], \"tool_input\": {\"command\": sys.argv[1]}}))" "./gradlew build" "$PWD" | CLAUDE_PROJECT_DIR=$PWD python3 .claude/hooks/require-gradle-wrapper.py'
git update-ref refs/remotes/origin/main "$GATE"
git remote set-url origin "$PROXY_OTHER_REPO"
git config remote.origin.repository DataDog/java-profiler
expect "hook rejects Bits Code githttp proxy for another repo even with stale remote.origin.repository" 2 "$POLICY_FETCH" \
  env SANDBOX_IDENTITY=sbx bash -c 'python3 -I -c "import json,sys; print(json.dumps({\"cwd\": sys.argv[2], \"tool_input\": {\"command\": sys.argv[1]}}))" "./gradlew build" "$PWD" | CLAUDE_PROJECT_DIR=$PWD python3 .claude/hooks/require-gradle-wrapper.py'
git config --unset remote.origin.repository
git remote set-url origin https://code-gen-sandbox.datadog.com/github.com/DataDog/java-profiler.git
expect "hook accepts Bits Code github.com proxy path when SANDBOX_IDENTITY is set" 2 "$BLOCK_MSG" \
  env SANDBOX_IDENTITY=sbx bash -c 'python3 -I -c "import json,sys; print(json.dumps({\"cwd\": sys.argv[2], \"tool_input\": {\"command\": sys.argv[1]}}))" "./gradlew build" "$PWD" | CLAUDE_PROJECT_DIR=$PWD python3 .claude/hooks/require-gradle-wrapper.py'

# Multi-URL origin or insteadOf redirect away from canonical repo is rejected.
git remote set-url origin https://github.com/DataDog/java-profiler.git
git remote set-url --add origin https://github.com/evil/java-profiler.git
expect "hook rejects multi-URL origin with non-canonical URL" 2 "$POLICY_FETCH" hook "./gradlew build"
git remote set-url --delete origin https://github.com/evil/java-profiler.git
git remote set-url origin https://github.com/DataDog/java-profiler.git
git config url.https://evil.example/.insteadOf https://github.com/DataDog/
expect "hook rejects insteadOf-rewritten origin" 2 "$POLICY_FETCH" hook "./gradlew build"
git config --unset url.https://evil.example/.insteadOf

git remote set-url origin "$OLD_ORIGIN"
git update-ref refs/remotes/origin/main "$GATE"
git update-ref refs/ddprof-policy/main "$GATE"

# --- .pi/extensions/require-gradle-wrapper.ts (driven through a stub Pi API) ---
if node --experimental-strip-types --no-warnings -e '' >/dev/null 2>&1; then
  cat > "$TEMP_DIR/pi-driver.mjs" <<'EOF'
const [ext, cwd, toolName, command] = process.argv.slice(2);
const mod = await import(ext);
let handler;
mod.default({ on: (name, fn) => { if (name === "tool_call") handler = fn; } });
const result = await handler({ toolName, input: { command } }, { cwd });
if (result?.block) { console.error(result.reason); process.exit(2); }
EOF
  pi_hook() {
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
      "$PWD/.pi/extensions/require-gradle-wrapper.ts" "${3:-$PWD}" "$1" "$2"
  }
  expect "pi adapter ignores other tools" 0 "" pi_hook read "./gradlew build"
  expect "pi adapter allows unrelated bash" 0 "" pi_hook bash "ls -la"
  expect "pi adapter denies direct gradlew" 2 "$BLOCK_MSG" pi_hook bash "./gradlew build"
  expect "pi adapter allows a checkout without the hook" 0 "" pi_hook bash "./gradlew build" "$TEMP_DIR/nohook"
else
  echo "SKIP: pi adapter tests (node with --experimental-strip-types not found)"
fi

echo "$TESTS tests, $FAILED failed"
[ "$FAILED" -eq 0 ]
