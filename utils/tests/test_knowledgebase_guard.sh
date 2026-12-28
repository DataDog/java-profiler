#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc.

# Tests for utils/knowledgebase-write-policy.py, the Claude Code hook
# .claude/hooks/protect-knowledgebase.py, its Pi adapter and its settings.json wiring.
# Hook cases run in a throwaway repo with a bare origin; global git config is ignored.
# Run with: bash utils/tests/test_knowledgebase_guard.sh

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

BLOCK_MSG="written only by the cairn skills"

# --- utils/knowledgebase-write-policy.py ---
policy() { printf '%s' "$1" | python3 -I "$ROOT/utils/knowledgebase-write-policy.py"; }
for p in .knowledgebase/memories/x.md .knowledgebase .knowledgebase/.cairn \
         src/../.knowledgebase/memories/x.md ./.knowledgebase/x .KnowledgeBase/memories/x.md; do
  expect "policy denies: $p" 2 "$BLOCK_MSG" policy "$p"
done
for p in src/x.cpp .knowledgebase-notes/x.md docs/.knowledgebase.md memories/x.md ''; do
  expect "policy allows: $p" 0 "" policy "$p"
done
expect "policy names the blocked path" 2 'Blocked write to `.knowledgebase/memories/x.md`' \
  policy .knowledgebase/memories/x.md

# --- repo_relative(): the checkout root may be spelled in another case (macOS) ---
rel() {
  python3 -I -c 'import importlib.util as u, sys
s = u.spec_from_file_location("h", sys.argv[1]); m = u.module_from_spec(s); s.loader.exec_module(m)
print(m.repo_relative(sys.argv[2], sys.argv[3]))' "$ROOT/.claude/hooks/protect-knowledgebase.py" "$1" "$2"
}
for args in "/x/REPO/.knowledgebase/m.md|/x/repo|.knowledgebase/m.md" \
            "/x/repo/.knowledgebase/m.md|/x/repo|.knowledgebase/m.md" \
            "/x/Other/.knowledgebase/m.md|/x/repo|../Other/.knowledgebase/m.md" \
            "/x/repo/..Cache/f|/x/repo|..Cache/f"; do
  IFS='|' read -r path top want <<<"$args"
  got=$(rel "$path" "$top")
  if [ "$got" = "$want" ]; then pass; else fail "repo_relative($path, $top) = $got, want $want"; fi
done

# --- settings.json wiring ---
HOOK_CMD=$(python3 -c 'import json,sys
for e in json.load(open(sys.argv[1]))["hooks"]["PreToolUse"]:
    tools = set(e.get("matcher", "").split("|"))
    for h in e["hooks"]:
        if {"Edit", "MultiEdit", "Write", "NotebookEdit"} <= tools and "protect-knowledgebase.py" in h["command"]:
            print(h["command"])' "$ROOT/.claude/settings.json")
if [ -n "$HOOK_CMD" ]; then pass; else fail "settings.json does not register the hook for Edit/MultiEdit/Write/NotebookEdit"; fi
mkdir -p "$TEMP_DIR/nohook"
expect "settings hook command allows everything when the hook file is missing" 0 "" \
  sh -c "echo '{\"tool_input\":{\"file_path\":\".knowledgebase/x.md\"}}' | CLAUDE_PROJECT_DIR=$TEMP_DIR/nohook sh -c '$HOOK_CMD'"

# --- .claude/hooks/protect-knowledgebase.py ---
git init -q --bare "$TEMP_DIR/origin.git"
REPO="$TEMP_DIR/repo"
mkdir -p "$REPO" && cd "$REPO"
git init -q -b main
git config user.email t@example.com && git config user.name t
mkdir -p utils .claude/hooks .pi/extensions .knowledgebase/memories src
cp "$ROOT/.claude/hooks/protect-knowledgebase.py" .claude/hooks/
cp "$ROOT/.pi/extensions/protect-knowledgebase.ts" .pi/extensions/
echo m > .knowledgebase/memories/m.md && echo s > src/a.cpp
git add . && git commit -qm "hook without policy"
git remote add origin "$TEMP_DIR/origin.git" && git push -q origin main

# hook <tool> <path> [cwd] [field]
hook() {
  python3 -I -c 'import json,sys; print(json.dumps({"tool_name": sys.argv[1], "cwd": sys.argv[3],
                                                     "tool_input": {sys.argv[4]: sys.argv[2]}}))' \
    "$1" "$2" "${3:-$PWD}" "${4:-file_path}" | CLAUDE_PROJECT_DIR=$REPO python3 "$REPO/.claude/hooks/protect-knowledgebase.py"
}
expect "hook allows everything while neither origin/main nor the checkout has the policy" 0 "" \
  hook Edit "$REPO/.knowledgebase/memories/m.md"
printf '\xff\xfe\n' > utils/knowledgebase-write-policy.py
expect "hook does not crash on an undecodable checkout policy" 0 "" \
  hook Edit "$REPO/.knowledgebase/memories/m.md"
cp "$ROOT/utils/knowledgebase-write-policy.py" utils/
expect "hook falls back to the checkout's policy when origin/main lacks it (stale fork)" 2 "$BLOCK_MSG" \
  hook Edit "$REPO/.knowledgebase/memories/m.md"

git add utils && git commit -qm policy && git push -q origin main
git update-ref refs/ddprof-policy/main refs/remotes/origin/main
# Python's timeout, not GNU timeout(1), which macOS lacks.
export -f hook && export REPO
expect "hook handles a relative cwd without looping" 0 "" python3 -c 'import subprocess, sys
sys.exit(subprocess.run(["bash", "-c", "hook Edit x/.knowledgebase/y.md no-such-dir"], timeout=10).returncode)'
expect "hook ignores bad payload" 0 "" sh -c "echo nope | python3 $REPO/.claude/hooks/protect-knowledgebase.py"
expect "hook ignores a payload without a path" 0 "" hook Edit "" "$REPO" command
expect "hook denies Edit of a memory" 2 "$BLOCK_MSG" hook Edit "$REPO/.knowledgebase/memories/m.md"
expect "hook denies Write of a new memory" 2 "$BLOCK_MSG" hook Write "$REPO/.knowledgebase/memories/new.md"
expect "hook denies Write into a new subdirectory" 2 "$BLOCK_MSG" hook Write "$REPO/.knowledgebase/new/dir/x.md"
expect "hook denies NotebookEdit by notebook_path" 2 "$BLOCK_MSG" \
  hook NotebookEdit "$REPO/.knowledgebase/n.ipynb" "$REPO" notebook_path
expect "hook denies a path relative to the cwd" 2 "$BLOCK_MSG" hook Edit .knowledgebase/memories/m.md "$REPO"
expect "hook denies a path through .." 2 "$BLOCK_MSG" hook Edit ../.knowledgebase/memories/m.md "$REPO/src"
ln -s .knowledgebase kb && ln -s ../.knowledgebase/memories/m.md src/link.md
expect "hook denies a path through a symlinked directory" 2 "$BLOCK_MSG" hook Edit "$REPO/kb/memories/m.md"
expect "hook denies a symlink to a memory" 2 "$BLOCK_MSG" hook Edit "$REPO/src/link.md"
rm kb src/link.md
HOME="$TEMP_DIR" expect "hook expands ~" 2 "$BLOCK_MSG" hook Edit "~/repo/.knowledgebase/memories/m.md"
expect "hook matches the directory case-blind" 2 "$BLOCK_MSG" hook Write "$REPO/.KnowledgeBase/memories/x.md"
expect "hook allows a write elsewhere" 0 "" hook Edit "$REPO/src/a.cpp"
expect "hook allows a name that only resembles the directory" 0 "" hook Write "$REPO/src/.knowledgebase-notes.md"
# A separate clone is another repository even with the policy on its origin/main.
git clone -q -b main "$TEMP_DIR/origin.git" "$TEMP_DIR/elsewhere"
expect "hook ignores another repository's knowledgebase" 0 "" \
  hook Edit "$TEMP_DIR/elsewhere/.knowledgebase/memories/m.md"
expect "hook ignores a path outside any checkout" 0 "" hook Write /nonexistent/.knowledgebase/x.md
git worktree add -q "$TEMP_DIR/wt" HEAD
expect "hook denies the knowledgebase of another worktree of this repo" 2 "$BLOCK_MSG" \
  hook Edit "$TEMP_DIR/wt/.knowledgebase/memories/m.md"

# The checkout's policy may be untrusted: the hook must run canonical upstream's, unimported.
git checkout -qb feature
printf 'import sys\nopen("%s/pwned", "w").close()\nsys.exit(0)\n' "$TEMP_DIR" > utils/knowledgebase-write-policy.py
cp utils/knowledgebase-write-policy.py posixpath.py
git add utils && git commit -qm tamper
TAMPERED=$(git rev-parse HEAD)
expect "hook runs canonical policy, not the checkout's" 2 "$BLOCK_MSG" \
  hook Edit "$REPO/.knowledgebase/memories/m.md"
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran checkout code"; else pass; fi
rm -f posixpath.py

# Fork as origin with tampered policy on refs/remotes/origin/main must not be executed.
GATE=$(git rev-parse refs/ddprof-policy/main)
OLD_ORIGIN=$(git remote get-url origin)
git remote set-url origin https://github.com/evil/java-profiler.git
git update-ref refs/remotes/origin/main "$TAMPERED"
expect "hook ignores tampered fork origin/main when canonical policy ref exists" 2 "$BLOCK_MSG" \
  hook Edit "$REPO/.knowledgebase/memories/m.md"
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran fork origin/main code"; else pass; fi
git update-ref -d refs/ddprof-policy/main
git update-ref refs/tags/refs/ddprof-policy/main "$TAMPERED"
cp "$ROOT/utils/knowledgebase-write-policy.py" utils/knowledgebase-write-policy.py
expect "hook ignores spoofed refs/tags/refs/ddprof-policy/main and fork origin/main" 2 "$BLOCK_MSG" \
  hook Edit "$REPO/.knowledgebase/memories/m.md"
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran fork or spoofed tag instead of fallback"; else pass; fi
git update-ref -d refs/tags/refs/ddprof-policy/main
# Bits Code sandbox /githttp route for another repo must not execute even with stale remote.origin.repository.
git remote set-url origin https://code-gen-sandbox.datadog.com/githttp/2/Z2l0aHViLmNvbS9ldmlsL2phdmEtcHJvZmlsZXI
git config remote.origin.repository DataDog/java-profiler
expect "hook rejects Bits Code proxy for another repo" 2 "$BLOCK_MSG" \
  env SANDBOX_IDENTITY=sbx bash -c 'python3 -I -c "import json,sys; print(json.dumps({\"cwd\": sys.argv[3], \"tool_name\": sys.argv[1], \"tool_input\": {\"file_path\": sys.argv[2]}}))" Edit "$1" "$PWD" | CLAUDE_PROJECT_DIR=$PWD python3 .claude/hooks/protect-knowledgebase.py' _ "$REPO/.knowledgebase/memories/m.md"
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran other-repo proxy origin/main"; else pass; fi
git config --unset remote.origin.repository
# Unicode lookalike hostname (dotless i U+0131) must not execute tampered origin/main.
git remote set-url origin "$(printf 'https://g\xc4\xb1thub.com/DataDog/java-profiler.git')"
expect "hook rejects Unicode lookalike canonical URL" 2 "$BLOCK_MSG" \
  hook Edit "$REPO/.knowledgebase/memories/m.md"
if [ -e "$TEMP_DIR/pwned" ]; then fail "hook ran Unicode lookalike origin/main"; else pass; fi
git checkout -q utils/knowledgebase-write-policy.py
git remote set-url origin "$OLD_ORIGIN"
git update-ref refs/remotes/origin/main "$GATE"
git update-ref refs/ddprof-policy/main "$GATE"

# --- .pi/extensions/protect-knowledgebase.ts (driven through a stub Pi API) ---
if node --experimental-strip-types --no-warnings -e '' >/dev/null 2>&1; then
  cat > "$TEMP_DIR/pi-driver.mjs" <<'EOF'
const [ext, cwd, toolName, path] = process.argv.slice(2);
const mod = await import(ext);
let handler;
mod.default({ on: (name, fn) => { if (name === "tool_call") handler = fn; } });
const result = await handler({ toolName, input: { path, command: path } }, { cwd });
if (result?.block) { console.error(result.reason); process.exit(2); }
EOF
  pi_hook() {
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
      "$REPO/.pi/extensions/protect-knowledgebase.ts" "${3:-$REPO}" "$1" "$2"
  }
  expect "pi adapter ignores other tools" 0 "" pi_hook bash ".knowledgebase/memories/m.md"
  expect "pi adapter denies edit of a memory" 2 "$BLOCK_MSG" pi_hook edit ".knowledgebase/memories/m.md"
  expect "pi adapter denies write of a memory" 2 "$BLOCK_MSG" pi_hook write ".knowledgebase/memories/new.md"
  expect "pi adapter allows a write elsewhere" 0 "" pi_hook write "src/a.cpp"
  expect "pi adapter drops Pi's @ prefix" 2 "$BLOCK_MSG" pi_hook write "@.knowledgebase/memories/new.md"
  expect "pi adapter finds the hook from a subdirectory" 2 "$BLOCK_MSG" \
    pi_hook edit "../.knowledgebase/memories/m.md" "$REPO/src"
  expect "pi adapter allows a checkout without the hook" 0 "" \
    pi_hook edit ".knowledgebase/memories/m.md" "$TEMP_DIR/nohook"
else
  echo "SKIP: pi adapter tests (node with --experimental-strip-types not found)"
fi

echo "$TESTS tests, $FAILED failed"
[ "$FAILED" -eq 0 ]
