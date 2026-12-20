#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc.

# Tests for the doc-links write guard adapters: .claude/hooks/doc-links-guard.py (Claude
# Code PreToolUse) and .pi/extensions/doc-links-guard.ts (pi tool_call), both running
# utils/check-doc-links.py --check-file. Cases run in a throwaway repo (git init, no
# branch commits: the index and the worktree matter, plus a dangling commit the trusted
# origin/main ref names for the fallback case); global git config is ignored.
# Needs Node.js 22.6+ (--experimental-strip-types) for the pi cases; the Claude cases
# run without Node. Run with: bash utils/tests/test_doc_links_guard.sh

set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd "$SCRIPT_DIR/../.." && pwd)
TESTS=0
FAILED=0
export GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1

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
  elif [ -n "$needle" ] && ! grep -qF -- "$needle" "$TEMP_DIR/out" "$TEMP_DIR/err"; then
    fail "$name: output lacks '$needle': $(cat "$TEMP_DIR/out" "$TEMP_DIR/err")"
  else
    pass
  fi
}

# Throwaway repo with a git-tracked scaffold; the guard adapters run the checker copy
# inside it, so --check-file resolves targets against THIS repo, not $ROOT.
TEMP_REPO="$TEMP_DIR/repo"
mkdir -p "$TEMP_REPO/utils" "$TEMP_REPO/.git"
cp "$ROOT/utils/check-doc-links.py" "$TEMP_REPO/utils/"
git -C "$TEMP_REPO" init -q
mkdir -p "$TEMP_REPO/test-validation"
# Exactly the checker's KNOWN_BROKEN entries: the repo-wide mode then exercises the
# grandfathering (broken but exempted, no stale-entry report) and comes out clean.
printf '[k1](../test-apps/README.md) [k2](./.gitlab/dd-trace-integration/.gitlab-ci.yml)\n' > "$TEMP_REPO/test-validation/README.md"
printf '```python\nprint(1)\n```\n[real](fenced-real.md)\n' > "$TEMP_REPO/guide.md"
printf 'target\n' > "$TEMP_REPO/fenced-real.md"
git -C "$TEMP_REPO" add -A
# Created after `add -A`: tracked by the worktree, not by git — the untracked-but-
# not-ignored half of the --check-file target universe.
printf 'u\n' > "$TEMP_REPO/untracked.md"
mkdir -p "$TEMP_REPO/doc"
printf 'paren doc\n' > "$TEMP_REPO/note(1).md"
git -C "$TEMP_REPO" add note\(1\).md 2>/dev/null || git -C "$TEMP_REPO" add "note(1).md"


# The repo-wide mode runs clean on the fixture repo.
expect "checker: repo-wide mode is clean on the fixture" 0 "doc links: OK" \
  python3 -I "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO"
mkdir "$TEMP_DIR/unconfigured-home"
expect "checker: missing parser is an environment error" 2 "install-guard-parsers.py" \
  env HOME="$TEMP_DIR/unconfigured-home" python3 -I "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO"
START_HOOK=$(python3 -I - "$ROOT/.claude/settings.json" <<'PY'
import json
import sys
with open(sys.argv[1], encoding="utf-8") as fh:
    hooks = [h["command"] for entry in json.load(fh)["hooks"]["SessionStart"]
             if "startup" in entry["matcher"].split("|") for h in entry["hooks"]
             if "doc-links-guard.py" in h["command"]]
(command,) = hooks
print(command)
PY
)
expect "claude: startup hints at optional setup without blocking" 0 'Optional java-profiler' \
  env HOME="$TEMP_DIR/unconfigured-home" CLAUDE_PROJECT_DIR="$ROOT" bash -c "$START_HOOK" < /dev/null
if python3 -I -c 'import json, sys; m = json.load(sys.stdin)["systemMessage"]; assert "install-guard-parsers.py --markdown-only" in m' \
     < "$TEMP_DIR/out" && [ ! -e "$TEMP_DIR/unconfigured-home/.local" ]; then
  pass
else
  fail "Claude startup did not emit a user-visible setup hint without installing"
fi
expect "claude: configured startup is quiet" 0 '' \
  env CLAUDE_PROJECT_DIR="$ROOT" bash -c "$START_HOOK" < /dev/null
if [ ! -s "$TEMP_DIR/out" ] && [ ! -s "$TEMP_DIR/err" ]; then pass; else fail "unexpected configured startup hint"; fi


# --- Claude Code adapter: JSON payload on stdin, exit 2 blocks, 0 allows ---
claude() {
  local payload=$1
  printf '%s' "$payload" | CLAUDE_PROJECT_DIR="$ROOT" python3 "$ROOT/.claude/hooks/doc-links-guard.py"
}
# Same adapter against the throwaway repo: CLAUDE_PROJECT_DIR must name it, or the
# hook's outside-the-checkout guard returns 0 before any checking happens.
claude_repo() {
  local payload=$1
  printf '%s' "$payload" | CLAUDE_PROJECT_DIR="$TEMP_REPO" python3 "$ROOT/.claude/hooks/doc-links-guard.py"
}

expect "claude: write with broken link is blocked" 2 "broken link" \
  claude '{"tool_name":"Write","tool_input":{"file_path":"'"$ROOT"'/README.md","content":"[x](docs/absent.md)\n"}}'
expect "claude: write with resolvable link is allowed" 0 "" \
  claude '{"tool_name":"Write","tool_input":{"file_path":"'"$ROOT"'/README.md","content":"[x](doc/README.md)\n"}}'
expect "claude: missing parser is reported without blocking" 0 "check unavailable" \
  env HOME="$TEMP_DIR/unconfigured-home" CLAUDE_PROJECT_DIR="$TEMP_REPO" bash -c \
  'printf "%s" "$1" | python3 -I "$2/.claude/hooks/doc-links-guard.py"' bash \
  '{"tool_name":"Write","tool_input":{"file_path":"guide.md","content":"[x](absent.md)"}}' "$ROOT"

# Checker runs that yield no verdict are reported, and the broken-link write is still
# allowed: python3 absent from PATH (launch failure), a python3 that dies by a signal,
# and one exiting with a status the checker never uses.
PY3=$(python3 -I -c 'import sys; print(sys.executable)')
for kind in missing signal status; do
  mkdir -p "$TEMP_DIR/bin-$kind"
  ln -s "$(command -v git)" "$TEMP_DIR/bin-$kind/git"
done
printf '#!/bin/sh\nkill -TERM $$\n' > "$TEMP_DIR/bin-signal/python3"
printf '#!/bin/sh\nexit 3\n' > "$TEMP_DIR/bin-status/python3"
chmod +x "$TEMP_DIR/bin-signal/python3" "$TEMP_DIR/bin-status/python3"
BROKEN_WRITE='{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](absent.md)\n"}}'
claude_bin() {
  printf '%s' "$BROKEN_WRITE" | env PATH="$1" CLAUDE_PROJECT_DIR="$TEMP_REPO" "$PY3" "$ROOT/.claude/hooks/doc-links-guard.py"
}
expect "claude: a checker launch failure is reported without blocking" 0 "check unavailable: checker did not run" \
  claude_bin "$TEMP_DIR/bin-missing"
expect "claude: a checker killed by a signal is reported without blocking" 0 "check unavailable: checker terminated by signal" \
  claude_bin "$TEMP_DIR/bin-signal"
expect "claude: an unexpected checker status is reported without blocking" 0 "check unavailable: checker exited with status 3" \
  claude_bin "$TEMP_DIR/bin-status"
expect "claude: a decoded path with a null is a broken link, not a subprocess error" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"guide.md","content":"[x](absent%00.md)"}}'
expect "claude: edit new_string with broken link is blocked" 2 "broken link" \
  claude '{"tool_name":"Edit","tool_input":{"file_path":"'"$ROOT"'/README.md","old_string":"Google Test","new_string":"[x](docs/absent.md)"}}'
expect "claude: multiedit with broken link is blocked" 2 "broken link" \
  claude '{"tool_name":"MultiEdit","tool_input":{"file_path":"'"$ROOT"'/README.md","edits":[{"old_string":"Google Test","new_string":"[x](docs/absent.md)"}]}}'
expect "claude: non-markdown write is not checked" 0 "" \
  claude '{"tool_name":"Write","tool_input":{"file_path":"'"$ROOT"'/x.txt","content":"[x](docs/absent.md)"}}'
expect "claude: .markdown write is checked" 2 "broken link" \
  claude '{"tool_name":"Write","tool_input":{"file_path":"'"$ROOT"'/x.markdown","content":"[x](docs/absent.md)"}}'
expect "claude: write outside the checkout is not checked" 0 "" \
  claude '{"tool_name":"Write","tool_input":{"file_path":"/tmp/elsewhere/README.md","content":"[x](docs/absent.md)"}}'
expect "claude: malformed payload is allowed" 0 "" \
  claude 'not-json'
expect "claude: non-string write content is allowed" 0 "" \
  claude '{"tool_name":"Write","tool_input":{"file_path":"'"$ROOT"'/README.md","content":123}}'
# A bare `..` target must not reach git as an out-of-repository pathspec: that exits 2
# and the guards would allow the whole write, including the unrelated broken link.
expect "claude: bare parent target does not disable the guard" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/parent-links.md","content":"[parent](..) [bad](missing.md)\n"}}'
# The incoming document exists prospectively: a self-link in a new file must not block.
expect "claude: self-link in a new file is allowed" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/fresh.md","content":"[section](fresh.md#sec)\n"}}'
# Code spans delimited by two backticks are code, not links.
expect "claude: double-backtick code span is not a link" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/spans.md","content":"``[skip](Nope2.md)``\n"}}'
# Nested parentheses in a destination: a tracked target resolves, an absent one is caught.
expect "claude: nested-paren destination resolves a tracked file" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/notes.md","content":"[x](note(1).md)\n"}}'
expect "claude: nested-paren destination catches a missing file" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/notes.md","content":"[x](absent((1)).md)\n"}}'

# Edit that inserts a link INSIDE an existing fenced code block of the file being
# edited: the resulting document keeps the fence, so the link is inside code and the
# write must not be blocked (fragment-only checking false-blocks this).
expect "claude: edit inside an existing fenced block is allowed" 0 "" \
  claude_repo '{"tool_name":"Edit","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","old_string":"print(1)","new_string":"print(1)\n# see [x](docs/absent.md)"}}'
# A fragment that only opens a fence (the file already closes it) must not be reported
# as an unclosed fence by fragment-only checking.
expect "claude: edit whose fragment is balanced by the file is allowed" 0 "" \
  claude_repo '{"tool_name":"Edit","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","old_string":"print(1)","new_string":"```python\nprint(1)"}}'

# Claude Code's Edit replaces every occurrence under replace_all: the guard must
# reconstruct that result, or a broken link introduced by a later occurrence (here:
# the one outside the fence) escapes the check.
printf '```python\nprint(1)\n```\nprint(1)\n' > "$TEMP_REPO/dup.md"
expect "claude: edit replace_all introducing a broken link outside the fence is blocked" 2 "broken link" \
  claude_repo '{"tool_name":"Edit","tool_input":{"file_path":"'"$TEMP_REPO"'/dup.md","old_string":"print(1)","new_string":"[x](docs/absent.md)","replace_all":true}}'

# The whole resulting document is validated: an unrelated edit to an already-broken
# draft is blocked, and the reason says the document contains the violation rather
# than claiming the edit introduced it.
printf '[old](missing-before.md)\n\nunrelated text\n' > "$TEMP_REPO/draft.md"
expect "claude: an unrelated edit to a broken draft reports the document's violations" 2 \
  "resulting document contains doc-link violations" \
  claude_repo '{"tool_name":"Edit","tool_input":{"file_path":"'"$TEMP_REPO"'/draft.md","old_string":"unrelated text","new_string":"edited text"}}'
if grep -qF "missing-before.md" "$TEMP_DIR/err" && ! grep -qF "would introduce" "$TEMP_DIR/err"; then
  pass
else
  fail "claude: broken-draft reason does not name the pre-existing link: $(cat "$TEMP_DIR/err")"
fi

# A write that FIXES a known-broken link must not be blocked by a stale KNOWN_BROKEN entry.
expect "claude: fixing a known-broken link is allowed" 0 "" \
  env CLAUDE_PROJECT_DIR="$TEMP_REPO" bash -c "printf '%s' '{\"tool_name\":\"Write\",\"tool_input\":{\"file_path\":\"$TEMP_REPO/test-validation/README.md\",\"content\":\"[fixed](README.md)\\n\"}}' | python3 '$ROOT/.claude/hooks/doc-links-guard.py'"

# A cwd outside any git checkout: the failed root lookup must fail open (exit 0), and
# must not feed git's empty output to realpath.
expect "claude: write from a non-repo cwd is allowed" 0 "" \
  env CLAUDE_PROJECT_DIR="$TEMP_DIR/nonrepo" bash -c "mkdir -p $TEMP_DIR/nonrepo && printf '%s' '{\"tool_name\":\"Write\",\"tool_input\":{\"file_path\":\"$TEMP_DIR/nonrepo/x.md\",\"content\":\"[x](absent.md)\\n\"}}' | python3 '$ROOT/.claude/hooks/doc-links-guard.py'"

# --check-file target resolution in the throwaway repo: a tracked target, a directory
# holding a tracked file, and an untracked-but-not-ignored file all resolve.
expect "claude: write targeting an untracked file is allowed" 0 "" \
  env CLAUDE_PROJECT_DIR="$TEMP_REPO" bash -c "printf '%s' '{\"tool_name\":\"Write\",\"tool_input\":{\"file_path\":\"$TEMP_REPO/notes.md\",\"content\":\"[x](untracked.md)\\n\"}}' | python3 '$ROOT/.claude/hooks/doc-links-guard.py'"

# --- pi adapter: tool_call handler, block returns {block:true} ---
if node --experimental-strip-types --no-warnings -e '' >/dev/null 2>&1; then
  cat > "$TEMP_DIR/pi-driver.mjs" <<'JS'
import { readFileSync } from "node:fs";

const [ext, cwd, toolName, path, content, field, oldText] = process.argv.slice(2);
const mod = await import(ext);
let handler;
mod.default({ on: (name, fn) => { if (name === "tool_call") handler = fn; } });
const input = field === "edits"
  ? { path: "@" + path, edits: [{ oldText, newText: content }] }
  : field === "atpath"
  ? { path, edits: [{ oldText, newText: content }] }
  : field === "newText"
  ? { path, oldText, newText: content }
  : { path, content: field === "contentFile" ? readFileSync(content, "utf8") : content };
const result = await handler({ toolName, input }, { cwd });
if (result?.block) { console.error(result.reason); process.exit(2); }
JS
  # The guards execute the checker only when its sha256 matches the digest pinned in the
# guard sources: a branch-modified checker must never gain execution through the guard.
CHECKER_SUM=$(sha256sum "$ROOT/utils/check-doc-links.py" 2>/dev/null || shasum -a 256 "$ROOT/utils/check-doc-links.py" | cut -d' ' -f1)
CHECKER_SUM=${CHECKER_SUM%% *}
TESTS=$((TESTS + 1))
if [ -n "$CHECKER_SUM" ]; then pass; else fail "no sha256 tool found (sha256sum/shasum)"; fi
for guard_file in "$ROOT/.pi/extensions/doc-links-guard.ts" "$ROOT/.claude/hooks/doc-links-guard.py"; do
  TESTS=$((TESTS + 1))
  if grep -q "$CHECKER_SUM" "$guard_file"; then pass; else fail "checker digest drift in $guard_file"; fi
done

# A checker whose digest does not match must be skipped (allow + diagnostic), never run.
cp "$TEMP_REPO/utils/check-doc-links.py" "$TEMP_DIR/checker.bak"
printf '# tampered\n' >> "$TEMP_REPO/utils/check-doc-links.py"
expect "claude: tampered checker is skipped, not executed" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](absent.md)\n"}}'
expect "pi: tampered checker is skipped, not executed" 0 "" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/guide.md" '[x](absent.md)' content

# With the pinned checker at refs/remotes/origin/main, a tampered worktree copy is
# replaced by the trusted blob: the write is blocked, and the worktree copy (which would
# allow it and leave a marker) never runs. Built without touching the fixture's index.
BLOB=$(git -C "$TEMP_REPO" hash-object -w "$TEMP_DIR/checker.bak")
UTILS_TREE=$(printf '100644 blob %s\tcheck-doc-links.py\n' "$BLOB" | git -C "$TEMP_REPO" mktree)
PINNED_TREE=$(printf '040000 tree %s\tutils\n' "$UTILS_TREE" | git -C "$TEMP_REPO" mktree)
PINNED=$(git -C "$TEMP_REPO" -c user.name=t -c user.email=t@example.com commit-tree "$PINNED_TREE" -m pinned)
git -C "$TEMP_REPO" update-ref refs/remotes/origin/main "$PINNED"
printf 'open("%s", "a").close()\n' "$TEMP_DIR/tampered-ran" > "$TEMP_REPO/utils/check-doc-links.py"
expect "claude: tampered checker falls back to the pinned origin/main blob" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](absent.md)\n"}}'
expect "pi: tampered checker falls back to the pinned origin/main blob" 2 "broken link" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/guide.md" '[x](absent.md)' content
TESTS=$((TESTS + 1))
if [ -e "$TEMP_DIR/tampered-ran" ]; then fail "a guard executed the tampered worktree checker"; else pass; fi
git -C "$TEMP_REPO" update-ref -d refs/remotes/origin/main
cp "$TEMP_DIR/checker.bak" "$TEMP_REPO/utils/check-doc-links.py"

# The pi adapter reports checker runs without a verdict and allows the write.
NODE=$(node -p process.execPath)
pi_bin() {
  env PATH="$1" "$NODE" --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/guide.md" '[x](absent.md)' content
}
expect "pi: a checker launch failure is reported without blocking" 0 "check unavailable: checker did not run" \
  pi_bin "$TEMP_DIR/bin-missing"
expect "pi: a checker killed by a signal is reported without blocking" 0 "check unavailable: checker terminated by SIGTERM" \
  pi_bin "$TEMP_DIR/bin-signal"
expect "pi: an unexpected checker status is reported without blocking" 0 "check unavailable: checker exited with status 3" \
  pi_bin "$TEMP_DIR/bin-status"

expect "pi: an unrelated edit to a broken draft reports the document's violations" 2 \
  "resulting document contains doc-link violations" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/draft.md" 'edited text' edits 'unrelated text'
if grep -qF "missing-before.md" "$TEMP_DIR/err" && ! grep -qF "would introduce" "$TEMP_DIR/err"; then
  pass
else
  fail "pi: broken-draft reason does not name the pre-existing link: $(cat "$TEMP_DIR/err")"
fi

# Character references decode before the fragment split: &#46; is a period, not a
# fragment delimiter, so the link resolves to the existing README.md and must pass;
# an escaped backtick is literal punctuation, so the link it wraps stays active.
printf 'r\n' > "$TEMP_REPO/README.md"
expect "claude: character reference decodes before the fragment split" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](README&#46;md)\\n"}}'
expect "pi: character reference decodes before the fragment split" 0 "" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/guide.md" '[x](README&#46;md)' content
expect "claude: escaped backticks do not hide a broken link" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"\\`[x](absent.md)\\`\\n"}}'

# Deleted from the worktree but still in the index: not a valid link target.
printf 'stale\n' > "$TEMP_REPO/stale.md"
git -C "$TEMP_REPO" add stale.md
rm "$TEMP_REPO/stale.md"
expect "claude: link to a worktree-deleted indexed file is broken" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](stale.md)\n"}}'

# A root-level markdown file named with a leading dash is checked, not parsed as an option.
printf 'target\n' > "$TEMP_REPO/-notes.md"
git -C "$TEMP_REPO" add -A 2>/dev/null || true
expect "pi: dash-leading filename is checked" 2 "broken link" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/-notes.md" '[x](absent.md)' content
rm "$TEMP_REPO/-notes.md"

# A link farm must not overflow the git argv nor spawn a process per chunk:
# 300 distinct resolvable targets pass.
FARM_DIR="$TEMP_REPO/farmtargets"
mkdir -p "$FARM_DIR"
for i in $(seq 1 300); do printf 't\n' > "$FARM_DIR/t$i.md"; done
FARM="$TEMP_DIR/farm.md"
{ for i in $(seq 1 300); do echo "[t$i](farmtargets/t$i.md)"; done; echo "[d](farmtargets)"; } > "$FARM"
expect "pi: 300-link document does not overflow the git argv" 0 "" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/farm.md" "$(cat "$FARM")" content

# Bound the write diagnostics without losing the checker verdict.
MANY_LINKS="$TEMP_DIR/many-links.md"
python3 -I - "$MANY_LINKS" <<'PY'
import sys
with open(sys.argv[1], "w", encoding="utf-8") as output:
    output.write(("[broken](" + "a" * 3900 + ".md)\n\n") * 600)
PY
expect "pi: oversized diagnostics do not discard a broken-link verdict" 2 "additional violations not shown" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/guide.md" "$MANY_LINKS" contentFile
expect "checker: individually long write diagnostics are clipped" 1 "…" \
  bash -c 'python3 -I "$1/utils/check-doc-links.py" --root "$1" --check-file guide.md < "$2"' \
  bash "$TEMP_REPO" "$MANY_LINKS"
if [ "$(wc -c < "$TEMP_DIR/out")" -lt 100000 ] && grep -q '…$' "$TEMP_DIR/out"; then
  pass
else
  fail "write diagnostics exceeded the fixture budget"
fi

# Uppercase .MD is checked in the repo-wide mode, like both write hooks do.
printf '[x](absent.md)\n' > "$TEMP_REPO/UPPER.MD"
git -C "$TEMP_REPO" add -A 2>/dev/null || true
expect "checker: repo-wide mode checks .MD" 1 "broken link" \
  python3 "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO"
rm "$TEMP_REPO/UPPER.MD"

expect "pi: write with broken link is blocked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$ROOT" write "$ROOT/README.md" '[x](docs/absent.md)' content
  expect "pi: edit edits[]-shaped with broken link is blocked (real pi edit tool shape)" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/guide.md" '[x](docs/absent.md)' edits '[real](fenced-real.md)'
  expect "pi: edit newText with broken link is blocked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/guide.md" '[x](docs/absent.md)' newText '[real](fenced-real.md)'
  expect "pi: write with resolvable link is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$ROOT" write "$ROOT/README.md" '[x](doc/README.md)' content
  expect "pi: non-markdown write is not checked" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$ROOT" write "$ROOT/x.txt" '[x](docs/absent.md)' content
  expect "pi: .markdown write is checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$ROOT" write "$ROOT/x.markdown" '[x](docs/absent.md)' content
  expect "pi: write outside the checkout is not checked" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$ROOT" write /tmp/elsewhere/README.md '[x](docs/absent.md)' content
  expect "pi: edit inside an existing fenced block is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/guide.md" 'print(1)
# see [x](docs/absent.md)' edits 'print(1)'
  expect "pi: write targeting a tracked file is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/notes.md" '[x](fenced-real.md)' content
  expect "pi: write targeting a directory holding a tracked file is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/notes.md" '[x](utils)' content
  expect "pi: write targeting an untracked-but-not-ignored file is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/notes.md" '[x](untracked.md)' content
  # A session whose cwd is a subdirectory still checks writes into the repository: the
  # checker is resolved from the repository root, not from ctx.cwd.
  expect "pi: write from a subdirectory cwd is checked against the repo" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO/doc" write "$TEMP_REPO/sub-guide.md" '[x](docs/absent.md)' content
  # pi resolves file:// URL forms to the target file: the guard must anchor the check
  # at the same path, not at the garbage filesystem location the raw URL resolves to.
  expect "pi: file:/// write with a broken link is blocked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "file://$TEMP_REPO/notes.md" '[x](docs/absent.md)' content
  expect "pi: file:/// write with resolvable links is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "file://$TEMP_REPO/notes.md" '[x](fenced-real.md)' content
  # pi and Claude Code expand ~ against the home directory: a ~-spelled path that
  # resolves inside the checkout must be checked at its real location. The fixture
  # lives under $HOME so the ~/ rewrite actually changes the path (mktemp -d lands
  # in /tmp or /var/folders, neither under $HOME); the write must fail, because the
  # target's parent directory does not exist and no guard-side write creates it.
  TILDE_DIR=$(mktemp -d "$HOME/.doc-links-tilde-XXXXXX")
  TILDE_REPO="$TILDE_DIR/repo"
  mkdir -p "$TILDE_REPO/utils" "$TILDE_REPO/doc"
  cp "$ROOT/utils/check-doc-links.py" "$TILDE_REPO/utils/"
  printf '[real](fenced-real.md)\n' > "$TILDE_REPO/notes.md"
  printf 't\n' > "$TILDE_REPO/fenced-real.md"
  git -C "$TILDE_REPO" init -q  # not a checkout: repoRoot fails and the guard allows
  TILDE_SPELL="${TILDE_REPO/#$HOME/~}"
  expect "pi: ~-spelled write inside the checkout is checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TILDE_REPO" write "$TILDE_SPELL/notes.md" '[x](absent.md)' content
  TILDE_PAYLOAD='{"tool_name":"Write","tool_input":{"file_path":"'"$TILDE_SPELL"'/notes.md","content":"[x](absent.md)\n"}}'
  # || CLAUDE_RC=$? keeps the blocked hook's exit 2 out of set -e's reach: the
  # unguarded pipeline would kill the whole suite before the assertion runs
  CLAUDE_RC=0
  printf '%s' "$TILDE_PAYLOAD" \
    | CLAUDE_PROJECT_DIR="$TILDE_REPO" python3 "$ROOT/.claude/hooks/doc-links-guard.py" \
    >"$TEMP_DIR/out" 2>"$TEMP_DIR/err" || CLAUDE_RC=$?
  TESTS=$((TESTS + 1))
  if [ "$CLAUDE_RC" -eq 2 ] && cat "$TEMP_DIR/out" "$TEMP_DIR/err" | grep -qF "broken link"; then
    pass
  else
    fail "claude: ~-spelled write inside the checkout is checked: exit $CLAUDE_RC ($(cat "$TEMP_DIR/err"))"
  fi
  rm -rf "$TILDE_DIR"

  # a non-local-host file:// URL cannot be resolved (fileURLToPath throws); pi's
  # normalizePath throws the same way, so the tool call itself fails and nothing is
  # written — the guard allowing it is consistent.
  expect "pi: remote-host file:// URL fails open" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "file://no-such-host.invalid/notes.md" '[x](docs/absent.md)' content
  # an uppercase-scheme path is not normalized but is still checked (anchored at the
  # literal path pi would write), never skipped.
  expect "pi: FILE:// path is still checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "FILE://$TEMP_REPO/notes.md" '[x](docs/absent.md)' content
  expect "pi: @-prefixed edit path is normalized" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/guide.md" '[x](docs/absent.md)' atpath '[real](fenced-real.md)'
  # pi's write tool creates missing parent directories: the guard must check through the
  # deepest existing ancestor, not skip the write because the directory is not on disk yet.
  expect "pi: write into a nonexistent parent directory is checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/new/docs/guide.md" '[x](docs/absent.md)' content
  expect "pi: nonexistent-parent write resolves through the real ancestor" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/new/docs/guide.md" '[x](../../fenced-real.md)' content

  # Exercise the configured Claude command, not a test copy of its launch flags.
  # The startup marker must work in normal Python and be absent from both isolated launches.
  PLANT="$TEMP_DIR/plant"
  mkdir -p "$PLANT"
  cat > "$PLANT/sitecustomize.py" <<PY
import sys
with open("$TEMP_DIR/pythonpath-hits", "a") as fh:
    fh.write(sys.argv[0] + "\n")
PY
  PYTHONPATH="$PLANT" python3 -c 'pass'
  expect "the Python startup marker is active without isolation" 0 '-c' \
    grep -Fx -- '-c' "$TEMP_DIR/pythonpath-hits"
  : > "$TEMP_DIR/pythonpath-hits"
  mkdir -p "$TEMP_REPO/.claude/hooks"
  cp "$ROOT/.claude/hooks/doc-links-guard.py" "$TEMP_REPO/.claude/hooks/"
  CLAUDE_HOOK=$(python3 -I - "$ROOT/.claude/settings.json" <<'PY'
import json
import sys
with open(sys.argv[1], encoding="utf-8") as fh:
    hooks = [h["command"] for entry in json.load(fh)["hooks"]["PreToolUse"]
             if "Write" in entry["matcher"].split("|") for h in entry["hooks"]
             if "/doc-links-guard.py" in h["command"]]
(command,) = hooks
print(command)
PY
  )
  claude_plant() {
    printf '%s' "$1" | env PYTHONPATH="$PLANT" CLAUDE_PROJECT_DIR="$TEMP_REPO" bash -c "$CLAUDE_HOOK"
  }
  expect "claude: the configured hook blocks a broken link under PYTHONPATH" 2 "broken link" \
    claude_plant '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](absent.md)\n"}}'
  expect "pi: a broken link is still blocked under PYTHONPATH" 2 "broken link" \
    env PYTHONPATH="$PLANT" node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/guide.md" '[x](absent.md)' content
  if [ -s "$TEMP_DIR/pythonpath-hits" ]; then
    fail "a write-guard interpreter loaded PYTHONPATH modules: $(cat "$TEMP_DIR/pythonpath-hits")"
  else
    pass
  fi

  # pi's edit tool matches on LF-normalized text and falls back to fuzzy matching
  # (trailing whitespace, smart quotes): an edit pi accepts must be checked, not skipped
  # because the guard's literal lookup missed.
  printf 'first\r\nsecond\r\n' > "$TEMP_REPO/crlf.md"
  expect "pi: LF oldText spanning two lines of a CRLF file is checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/crlf.md" $'first [x](docs/absent.md)\nsecond' edits $'first\nsecond'
  expect "pi: a resolvable CRLF edit is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/crlf.md" $'first [x](fenced-real.md)\nsecond' edits $'first\nsecond'
  printf 'it\xe2\x80\x99s quoted   \nsecond\n' > "$TEMP_REPO/fuzzy.md"
  expect "pi: an edit pi applies through fuzzy matching is checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/fuzzy.md" "it's [x](docs/absent.md)" edits "it's quoted"
  expect "pi: a resolvable fuzzy edit is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/fuzzy.md" "it's [x](fenced-real.md)" edits "it's quoted"
  expect "pi: an edit that matches nowhere is allowed (pi's edit fails)" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/fuzzy.md" '[x](docs/absent.md)' edits 'no such text'
  rm -f "$TEMP_REPO/crlf.md" "$TEMP_REPO/fuzzy.md"

  # Link shapes the checker must see through every adapter: a repository-root /path
  # link, a destination on the next line, an unquoted HTML attribute value.
  expect "claude: a missing repository-root link is blocked" 2 "broken link" \
    claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](/absent.md)\n"}}'
  expect "claude: a resolvable repository-root link is allowed" 0 "" \
    claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](/fenced-real.md)\n"}}'
  expect "claude: a destination on the next line is checked" 2 "broken link" \
    claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](\nabsent.md)\n"}}'
  expect "claude: an unquoted HTML attribute value is checked" 2 "broken link" \
    claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"<img src=absent.png>\n"}}'
  expect "pi: a missing repository-root link is blocked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/guide.md" '[x](/absent.md)' content
  expect "pi: a destination on the next line is checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/guide.md" $'[x](\nabsent.md)' content
  expect "pi: an unquoted HTML attribute value is checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/guide.md" '<img src=absent.png>' content
else
  echo "SKIP: pi doc-links-guard cases (node with --experimental-strip-types not found)"
fi

echo "$TESTS tests, $FAILED failed"
[ "$FAILED" -eq 0 ]
