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

# --- F-8a47df64c802: shared source-document eligibility across both modes ---
rm -f "$TEMP_REPO/draft.md"
printf 'scratch/\n' > "$TEMP_REPO/.gitignore"
git -C "$TEMP_REPO" add .gitignore
mkdir -p "$TEMP_REPO/scratch"
expect "claude: a link between two ignored drafts is allowed" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/scratch/draft1.md","content":"[next](draft2.md)\\n"}}'
printf 'tracked\n' > "$TEMP_REPO/scratch/tracked.md"
git -C "$TEMP_REPO" add -f scratch/tracked.md
expect "claude: a tracked file under an ignored directory stays eligible" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/scratch/tracked.md","content":"[x](absent.md)\\n"}}'

# --- F-34eca58f3c34: a trailing slash requires a directory ---
expect "claude: a trailing-slash link to a regular file is broken" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](fenced-real.md/)\\n"}}'
expect "claude: a trailing-slash link to a directory is allowed" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](utils/)\\n"}}'

# --- F-0d403ac85635: image alt text is plain text, never a link ---
expect "claude: a link inside image alt text is not a link" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"![See [the guide](absent-alt.md)](fenced-real.md)\\n"}}'
expect "claude: a broken image source is still caught" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"![alt](absent.png)\\n"}}'

# --- F-0b68e7b3921b: HTML URL attributes are whitespace-trimmed like a browser ---
expect "claude: an HTML href with surrounding whitespace resolves" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"<a href=\" fenced-real.md \">x</a>\\n"}}'
expect "claude: a percent-encoded space in a missing target is caught" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](no%20such%20file.md)\\n"}}'

# --- F-92e0d9e5bd1c: raw-text element content is never rendered ---
expect "claude: a link inside a textarea is not checked" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"<textarea>[x](absent-raw.md)</textarea>\\n"}}'
expect "claude: checking resumes after a raw-text element closes" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"<textarea>text</textarea>\n\n[x](absent.md)\n"}}'

# --- F-62828e62badb: the repo-wide scan agrees with the hooks on Markdown names ---
printf '[x](absent.md)\\n' > "$TEMP_REPO/.md"
git -C "$TEMP_REPO" add -A 2>/dev/null || true
expect "checker: repo-wide mode checks a bare .md filename" 1 ".md:1: broken link" \
  python3 "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO"
rm "$TEMP_REPO/.md"

# --- F-50b85e27887b: parser nesting exhaustion is a validation failure ---
NESTED="$TEMP_DIR/nested.md"
python3 - "$NESTED" <<'PY'
import sys
with open(sys.argv[1], "w", encoding="utf-8") as fh:
    for depth in range(1, 30):
        fh.write(">" * depth + " [x](deep{0}.md)\n".format(depth))
PY
expect "checker: nesting exhaustion fails --check-file with a diagnostic" 2 "nesting limit" \
  bash -c "python3 -I '$TEMP_REPO/utils/check-doc-links.py' --root '$TEMP_REPO' --check-file guide.md < '$NESTED'"
cp "$NESTED" "$TEMP_REPO/nested-deep.md"
expect "checker: nesting exhaustion fails the repo-wide scan" 2 "nesting limit" \
  python3 "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO"
rm "$TEMP_REPO/nested-deep.md"

# --- F-6d17a0a3bb8b: unclosed fences are reported, closed ones are not ---
expect "claude: an unclosed fence is reported" 2 "unclosed code fence" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"text\n\n```python\nprint(1)\nmore code\n"}}'
expect "claude: a closed fence inside a block quote is not reported" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"> ```python\\n> print(1)\\n> ```\\n"}}'

# --- F-8a47df64c802 / stale KNOWN_BROKEN: fixing a grandfathered link reports the entry ---
printf '[fixed](README.md) [k2](./.gitlab/dd-trace-integration/.gitlab-ci.yml)\\n' > "$TEMP_REPO/test-validation/README.md"
expect "checker: a fixed known-broken link reports the stale entry" 1 "no longer broken" \
  python3 "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO"
printf '[k1](../test-apps/README.md) [k2](./.gitlab/dd-trace-integration/.gitlab-ci.yml)\\n' > "$TEMP_REPO/test-validation/README.md"

# --- F-3a34fba489bc / F-0d0756a88d4f: symlinks are aliases of their canonical target ---
printf '[x](absent-alias.md)\\n' > "$TEMP_REPO/docs-target.md"
ln -s docs-target.md "$TEMP_REPO/alias.md"
git -C "$TEMP_REPO" add docs-target.md
expect "checker: a Markdown symlink is scanned once under its canonical name" 1 "docs-target.md:1: broken link" \
  bash -c "python3 -I '$TEMP_REPO/utils/check-doc-links.py' --root '$TEMP_REPO' 2>&1"
if python3 -I "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO" 2>/dev/null | grep -q 'alias.md:'; then
  fail "checker: the symlink alias is scanned as its own document"
else
  pass
fi
rm "$TEMP_REPO/alias.md" "$TEMP_REPO/docs-target.md"
printf '[out](nope-nowhere.md)\\n' > "$TEMP_DIR/outside.md"
ln -s ../outside.md "$TEMP_REPO/escape.md"
expect "checker: a symlink escaping the checkout is not a source document" 0 "doc links: OK" \
  python3 "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO"
rm "$TEMP_REPO/escape.md" "$TEMP_DIR/outside.md"

# Two tracked directory-symlink aliases of one target are both valid spellings:
# --check-file resolves each through the alias and must accept both.
mkdir -p "$TEMP_REPO/docs_real"
printf 'real page\n' > "$TEMP_REPO/docs_real/page.md"
ln -s docs_real "$TEMP_REPO/docs_a"
ln -s docs_real "$TEMP_REPO/docs_b"
git -C "$TEMP_REPO" add docs_a docs_b
printf '[a](docs_a/page.md) [b](docs_b/page.md)\n' > "$TEMP_REPO/aliased.md"
git -C "$TEMP_REPO" add aliased.md
if [ "$(python3 -I "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO" --check-file aliased.md < "$TEMP_REPO/aliased.md" 2>&1 | wc -c)" -eq 0 ]; then
  pass
else
  fail "checker: a directory-symlink alias of one target was reported broken"
fi
rm "$TEMP_REPO/docs_a" "$TEMP_REPO/docs_b" "$TEMP_REPO/aliased.md"

# A self-closing slash does not close a raw-text element: the body of <title/>
# is RCDATA a browser never renders, so a link inside it is not a violation while
# the visible link after the real close tag still is.
printf '<title/>\n\n[broken](absent-raw.md)\n\n</title>\n\n[ok](fenced-real.md)\n' > "$TEMP_REPO/selfclosed.md"
git -C "$TEMP_REPO" add selfclosed.md
expect "checker: a self-closed raw-text tag still opens the raw body" 0 "doc links: OK" \
  python3 "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO"
rm "$TEMP_REPO/selfclosed.md"

# A tracked directory symlink pointing at the checkout root: the link resolves to
# '.', so every document is under it and a link through the alias must validate.
ln -s . "$TEMP_REPO/rootalias"
git -C "$TEMP_REPO" add rootalias
printf '[x](rootalias/fenced-real.md)\n' > "$TEMP_REPO/rootlink.md"
git -C "$TEMP_REPO" add rootlink.md
expect "checker: a link through a checkout-root symlink alias validates" 0 "doc links: OK" \
  python3 "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO"
expect "checker: a root-alias directory link validates in single-file checks" 0 "" \
  bash -c 'python3 -I "$1/utils/check-doc-links.py" --root "$1" --check-file rootlink.md < "$2"' \
  bash "$TEMP_REPO" "$TEMP_REPO/rootlink.md"
# A directory link through a root alias is the only destination: the targeted
# query must still admit the alias and its descendants.
printf '[d](rootalias/)\n' > "$TEMP_REPO/rootdirlink.md"
git -C "$TEMP_REPO" add rootdirlink.md
expect "checker: a root-alias directory link validates" 0 "" \
  bash -c 'python3 -I "$1/utils/check-doc-links.py" --root "$1" --check-file rootdirlink.md < "$2"' \
  bash "$TEMP_REPO" "$TEMP_REPO/rootdirlink.md"
# Stacked root aliases must not multiply the path set exponentially: three aliases
# stay bounded and the repo-wide check still comes out clean.
ln -s . "$TEMP_REPO/rootalias2" && ln -s . "$TEMP_REPO/rootalias3"
git -C "$TEMP_REPO" add rootalias2 rootalias3
expect "checker: stacked root aliases stay bounded and clean" 0 "doc links: OK" \
  python3 "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO"
# An alias expansion that outgrows its cap must fail the run instead of silently
# reporting an existing target broken.
python3 - "$TEMP_REPO" <<'PY'
import importlib.util
import sys
spec = importlib.util.spec_from_file_location("cdl", sys.argv[1] + "/utils/check-doc-links.py")
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
m._EXPANSION_LIMIT = 3
try:
    m.listed_paths(sys.argv[1])
except m.AliasExpansionLimit:
    raise SystemExit(0)
raise SystemExit("the alias expansion completed past its cap")
PY
if [ $? -eq 0 ]; then pass; else fail "checker: the alias expansion cap did not fail the run"; fi
rm "$TEMP_REPO/rootalias" "$TEMP_REPO/rootalias2" "$TEMP_REPO/rootalias3" "$TEMP_REPO/rootlink.md" "$TEMP_REPO/rootdirlink.md"

# --- F-6d43bf437ce2: the trailing slash is judged on the path component ---
expect "claude: a fragment after a file path does not demand a directory" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](fenced-real.md#intro)\n"}}'
expect "claude: a slash before a fragment still demands a directory" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](fenced-real.md/#intro)\n"}}'

# --- F-26902923ca40: a raw-text element's own attributes are still checked ---
expect "claude: a raw-text open tag's src is checked" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"<script src=\"absent.js\"></script>\n"}}'

# --- F-368d90d84000: both modes agree on canonical eligibility ---
ln -s scratch/ignored-doc.md "$TEMP_REPO/alias-doc.md"
printf '[gone](absent-ignored.md)\n' > "$TEMP_REPO/scratch/ignored-doc.md"
expect "checker: an alias to an ignored untracked document is not scanned repo-wide" 0 "doc links: OK" \
  python3 "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO"
rm "$TEMP_REPO/alias-doc.md" "$TEMP_REPO/scratch/ignored-doc.md"

# --- regression: tag-like text inside a raw-text body is still suppressed ---
expect "claude: an inner tag inside a textarea is not checked" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"<textarea><a href=\"absent-inner.md\">x</a></textarea>\n"}}'

# --- Bits: a raw-text close after body text must end the suppression ---
expect "claude: a close tag after raw body text resumes link checking" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"<textarea>body text</textarea>\n\n[x](absent.md)\n"}}'
expect "claude: an HTML link after a raw close on the same line is checked" 2 "broken link" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"<textarea>body</textarea> <a href=\"absent.html\">x</a>\n"}}'

# --- Bits: a reference definition inside a raw-text body never renders ---
# the checker's raw state outlives the blank line that ends markdown-it's html
# block, so the definition line is parsed as Markdown but is textarea content per
# HTML semantics: it must not be validated as a destination
expect "claude: a reference definition inside a raw-text body is not validated" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"text <textarea>\n\n[x]: absent-raw.md\n\n</textarea>\n\n[x]\n"}}'

# --- Bits: a reference-style image's alt text is not traversed ---
expect "claude: a nested link inside reference-image alt text is not validated" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[![alt with [nested](absent-alt.md)](fenced-real.md)]\n"}}'

# --- Bits: destinations through a tracked directory symlink resolve ---
mkdir -p "$TEMP_REPO/real-skills"
printf '[skill](../README.md)\n' > "$TEMP_REPO/real-skills/SKILL.md"
ln -s real-skills "$TEMP_REPO/linked-skills"
git -C "$TEMP_REPO" add real-skills linked-skills
expect "claude: a link through a tracked directory symlink is allowed" 0 "" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](linked-skills/SKILL.md)\n"}}'
expect "checker: a broken link through a tracked directory symlink is reported" 1 "linked-skills/absent.md" \
  bash -c "printf '[x](linked-skills/absent.md)\\n' | python3 -I '$TEMP_REPO/utils/check-doc-links.py' --root '$TEMP_REPO' --check-file guide.md"
rm -rf "$TEMP_REPO/real-skills" "$TEMP_REPO/linked-skills"

# --- F-82c49f502f81: the pathspec mode is explicit, never inherited ---
expect "checker: GIT_LITERAL_PATHSPECS=1 does not break the targeted lookup" 0 "" \
  bash -c "printf '[x](note(1).md)\\n' | GIT_LITERAL_PATHSPECS=1 python3 -I '$TEMP_REPO/utils/check-doc-links.py' --root '$TEMP_REPO' --check-file guide.md"

# --- F-6cc3be9cc500: git is bounded by the checker's own deadline ---
mkdir -p "$TEMP_DIR/bin-nogit"
ln -sf "$(command -v python3)" "$TEMP_DIR/bin-nogit/python3"
expect "checker: an unavailable git is an environment error, not a violation" 2 "doc links:" \
  bash -c "printf '[x](fenced-real.md)
' | env PATH='$TEMP_DIR/bin-nogit' python3 -I '$TEMP_REPO/utils/check-doc-links.py' --root '$TEMP_REPO' --check-file guide.md"

# --- F-72bc4a4d3343: a bare exit 1 is a checker failure, never a block ---
mkdir -p "$TEMP_DIR/bin-exit1"
printf '#!/bin/sh\nexit 1\n' > "$TEMP_DIR/bin-exit1/python3"
chmod +x "$TEMP_DIR/bin-exit1/python3"
expect "claude: a violation status without diagnostics does not block" 0 "violation status without a violation diagnostic" \
  claude_bin "$TEMP_DIR/bin-exit1:$PATH"

# --- F-eddab94c3011: the document protocol is UTF-8 under any locale ---
NAVE=$(printf 'na\303\257ve')
NOPE=$(printf 'n\303\266pe')
printf 'target\n' > "$TEMP_REPO/$NAVE.md"
git -C "$TEMP_REPO" add "$TEMP_REPO/$NAVE.md"
expect "claude: a resolvable non-ASCII link is allowed under LC_ALL=C" 0 "" \
  env LC_ALL=C LANG=C CLAUDE_PROJECT_DIR="$TEMP_REPO" bash -c "printf '%s' '{\"tool_name\":\"Write\",\"tool_input\":{\"file_path\":\"guide.md\",\"content\":\"[x]($NAVE.md)\\n\"}}' | python3 '$ROOT/.claude/hooks/doc-links-guard.py'"
expect "claude: a missing non-ASCII target is caught under LC_ALL=C" 2 "broken link" \
  env LC_ALL=C LANG=C CLAUDE_PROJECT_DIR="$TEMP_REPO" bash -c "printf '%s' '{\"tool_name\":\"Write\",\"tool_input\":{\"file_path\":\"guide.md\",\"content\":\"[x]($NOPE.md)\\n\"}}' | python3 '$ROOT/.claude/hooks/doc-links-guard.py'"
rm "$TEMP_REPO/$NAVE.md"

# --- F-d5715dc08267: invalid UTF-8 never crashes the hook ---
printf 'broken\xff\xfe text\n' > "$TEMP_REPO/bad-utf8.md"
expect "claude: an edit on a non-UTF-8 file that cannot match is allowed" 0 "" \
  claude_repo '{"tool_name":"Edit","tool_input":{"file_path":"'"$TEMP_REPO"'/bad-utf8.md","old_string":"absent-marker","new_string":"x"}}'
expect "claude: an edit on a non-UTF-8 file is still reconstructed and checked" 2 "broken link" \
  claude_repo '{"tool_name":"Edit","tool_input":{"file_path":"'"$TEMP_REPO"'/bad-utf8.md","old_string":"text","new_string":"[x](absent.md)"}}'
rm "$TEMP_REPO/bad-utf8.md"

# --- F-240c466305bc: relative tool paths resolve against the payload cwd ---
mkdir -p "$TEMP_REPO/cwdsub"
expect "claude: a relative write resolves against the payload cwd" 2 "broken link" \
  env CLAUDE_PROJECT_DIR="$TEMP_REPO" bash -c "printf '%s' '{\"tool_name\":\"Write\",\"cwd\":\"$TEMP_REPO/cwdsub\",\"tool_input\":{\"file_path\":\"sub.md\",\"content\":\"[x](../fenced-real.md) [y](absent-cwd.md)\n\"}}' | python3 '$ROOT/.claude/hooks/doc-links-guard.py'"

# --- F-246570dd8e4a: special-file edit targets fail fast, without blocking ---
mkfifo "$TEMP_REPO/fifo.md"
expect "claude: a fifo edit target is reported without blocking" 0 "not a readable regular file" \
  bash -c "printf '%s' '{\"tool_name\":\"Edit\",\"tool_input\":{\"file_path\":\"'"$TEMP_REPO"'/fifo.md\",\"old_string\":\"a\",\"new_string\":\"b\"}}' | timeout 15 env CLAUDE_PROJECT_DIR='$TEMP_REPO' python3 '$ROOT/.claude/hooks/doc-links-guard.py'"
rm "$TEMP_REPO/fifo.md"

# --- F-1578c70d0af5: the replace_all preview is size-bounded ---
python3 -c "print('x\\n' * 5000, end='')" > "$TEMP_REPO/many-x.md"
NEWBIG=$(python3 -c "print('y' * 2000, end='')")
TESTS=$((TESTS + 1))
RC=0
printf '%s' '{"tool_name":"Edit","tool_input":{"file_path":"'"$TEMP_REPO"'/many-x.md","old_string":"x","new_string":"'"$NEWBIG"'","replace_all":true}}' \
  | CLAUDE_PROJECT_DIR="$TEMP_REPO" timeout 20 python3 "$ROOT/.claude/hooks/doc-links-guard.py" \
  >"$TEMP_DIR/out" 2>"$TEMP_DIR/err" || RC=$?
if [ "$RC" -eq 0 ] && grep -qF "edit preview would exceed" "$TEMP_DIR/err"; then
  pass
else
  fail "claude: the replace_all preview cap did not bound the preview: rc=$RC ($(cat "$TEMP_DIR/err" | head -2))"
fi
rm "$TEMP_REPO/many-x.md"

# --- F-40d7079b8ad4: an oversized worktree checker is a mismatch, not a full read ---
cp "$TEMP_REPO/utils/check-doc-links.py" "$TEMP_DIR/checker2.bak"
dd if=/dev/zero of="$TEMP_REPO/utils/check-doc-links.py" bs=1048576 count=5 2>/dev/null
expect "claude: an oversized worktree checker is skipped with a diagnostic" 0 "no checker matching the pinned digest" \
  claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","content":"[x](absent.md)\\n"}}'
cp "$TEMP_DIR/checker2.bak" "$TEMP_REPO/utils/check-doc-links.py"

# --- F-8033d7b9a88d: a stalled checker times out without blocking ---
mkdir -p "$TEMP_DIR/bin-stall"
printf '#!/bin/sh\nsleep 30\n' > "$TEMP_DIR/bin-stall/python3"
chmod +x "$TEMP_DIR/bin-stall/python3"
export BROKEN_WRITE
expect "claude: a stalled checker is reported without blocking" 0 "checker timed out" \
  bash -c "printf '%s' \"\$BROKEN_WRITE\" | env PATH='$TEMP_DIR/bin-stall:$PATH' CLAUDE_PROJECT_DIR='$TEMP_REPO' timeout 30 '$PY3' '$ROOT/.claude/hooks/doc-links-guard.py'"

# --- the trusted-ref fallback is deadline-bounded: a stalled git cannot hang the hook ---
cp "$TEMP_REPO/utils/check-doc-links.py" "$TEMP_DIR/checker4.bak"
printf '# tampered-stall\n' >> "$TEMP_REPO/utils/check-doc-links.py"
mkdir -p "$TEMP_DIR/bin-stallgit"
printf '#!/bin/sh\nsleep 60\n' > "$TEMP_DIR/bin-stallgit/git"
chmod +x "$TEMP_DIR/bin-stallgit/git"
TESTS=$((TESTS + 1))
RC=0
printf '%s' "$BROKEN_WRITE" | env PATH="$TEMP_DIR/bin-stallgit:$PATH" CLAUDE_PROJECT_DIR="$TEMP_REPO" timeout 30 "$PY3" "$ROOT/.claude/hooks/doc-links-guard.py" \
  >"$TEMP_DIR/out" 2>"$TEMP_DIR/err" || RC=$?
if [ "$RC" -eq 0 ] && grep -qF "no checker matching the pinned digest" "$TEMP_DIR/err"; then pass; else fail "claude: a stalled trusted-ref git did not fail fast: rc=$RC ($(head -1 "$TEMP_DIR/err"))"; fi
cp "$TEMP_DIR/checker4.bak" "$TEMP_REPO/utils/check-doc-links.py"

# --- F-b956b64c1100: the configured hook is registered for every edit tool ---
TESTS=$((TESTS + 1))
WIRED=$(python3 -I - "$ROOT/.claude/settings.json" <<'PY'
import json
import sys
with open(sys.argv[1], encoding="utf-8") as fh:
    hooks = json.load(fh)["hooks"]["PreToolUse"]
for tool in ("Write", "Edit", "MultiEdit"):
    matched = [h["command"] for entry in hooks
               if tool in entry["matcher"].split("|") for h in entry["hooks"]
               if "/doc-links-guard.py" in h["command"]]
    if not matched:
        sys.exit(f"doc-links hook not registered for {tool}")
print("wired")
PY
)
if [ "$WIRED" = "wired" ]; then pass; else fail "claude: hook wiring incomplete: $WIRED"; fi

# --- F-31739d62b652: a batch applies more than one edit ---
expect "claude: multiedit where the second edit breaks the document is blocked" 2 "broken link" \
  claude_repo '{"tool_name":"MultiEdit","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","edits":[{"old_string":"print(1)","new_string":"print(1)"},{"old_string":"[real](fenced-real.md)","new_string":"[real](fenced-real.md) [x](absent.md)"}]}}'
expect "claude: a batch valid only after all edits is allowed" 0 "" \
  claude_repo '{"tool_name":"MultiEdit","tool_input":{"file_path":"'"$TEMP_REPO"'/guide.md","edits":[{"old_string":"[real](fenced-real.md)","new_string":"[broken](absent.md)"},{"old_string":"[broken](absent.md)","new_string":"[real](fenced-real.md)"}]}}'

# --- F-681b747ce499 / F-474fd0a75420: diagnostics name the specific target ---
TESTS=$((TESTS + 1))
RC=0
claude_repo '{"tool_name":"Write","tool_input":{"file_path":"'"$TEMP_REPO"'/parent-links.md","content":"[parent](..) [bad](missing.md)\\n"}}' \
  >"$TEMP_DIR/out" 2>"$TEMP_DIR/err" || RC=$?
if [ "$RC" -eq 2 ] && grep -qF "missing.md" "$TEMP_DIR/err"; then pass; else fail "claude: bare-parent verdict does not name missing.md: rc=$RC"; fi
printf '[x](absent.md)\\n' > "$TEMP_REPO/UPPER.MD"
git -C "$TEMP_REPO" add -A 2>/dev/null || true
expect "checker: repo-wide mode names the .MD diagnostic" 1 "UPPER.MD:1: broken link" \
  python3 "$TEMP_REPO/utils/check-doc-links.py" --root "$TEMP_REPO"
rm "$TEMP_REPO/UPPER.MD"

# the pi broken-draft cases below need the draft again
printf '[old](missing-before.md)\n\nunrelated text\n' > "$TEMP_REPO/draft.md"

# --- F-4fac6c95fba9: a suffixless alias to a Markdown file is still Markdown ---
ln -s guide.md "$TEMP_REPO/notes"
expect "claude: an edit through a suffixless alias is checked" 2 "broken link" \
  claude_repo '{"tool_name":"Edit","tool_input":{"file_path":"'"$TEMP_REPO"'/notes","old_string":"[real](fenced-real.md)","new_string":"[x](absent.md)"}}'
expect "claude: a resolvable edit through a suffixless alias is allowed" 0 "" \
  claude_repo '{"tool_name":"Edit","tool_input":{"file_path":"'"$TEMP_REPO"'/notes","old_string":"[real](fenced-real.md)","new_string":"[fixed](fenced-real.md)"}}'
rm "$TEMP_REPO/notes"

# --- F-1611b064f776: positive tilde cases pin the expansion, not just the block ---
TILDE_DIR=$(mktemp -d "$HOME/.doc-links-tilde-XXXXXX")
TILDE_REPO="$TILDE_DIR/repo"
mkdir -p "$TILDE_REPO/utils"
cp "$ROOT/utils/check-doc-links.py" "$TILDE_REPO/utils/"
printf '[real](fenced-real.md)\n' > "$TILDE_REPO/notes.md"
printf 't\n' > "$TILDE_REPO/fenced-real.md"
git -C "$TILDE_REPO" init -q
TILDE_SPELL="${TILDE_REPO/#$HOME/~}"
expect "claude: a tilde write resolving at its real location is allowed" 0 "" \
  env CLAUDE_PROJECT_DIR="$TILDE_REPO" bash -c "printf '%s' '{\"tool_name\":\"Write\",\"tool_input\":{\"file_path\":\"$TILDE_SPELL/notes.md\",\"content\":\"[x](fenced-real.md)\\n\"}}' | python3 '$ROOT/.claude/hooks/doc-links-guard.py'"
rm -rf "$TILDE_DIR"

# --- F-6f0c110f1004 / F-772e2b7325e4 / F-a349b99831de: hook internals at their
# boundaries, exercised directly ---
python3 -I - "$ROOT/.claude/hooks/doc-links-guard.py" "$TEMP_DIR" <<'PY'
import importlib.util
import pathlib
import sys

spec = importlib.util.spec_from_file_location("hook", sys.argv[1])
hook = importlib.util.module_from_spec(spec)
spec.loader.exec_module(hook)

scratch = pathlib.Path(sys.argv[2])
limit = hook._PREVIEW_LIMIT

# an edit target of exactly the read limit is read whole; one byte more is reported
exact = scratch / "read-exact.bin"
exact.write_bytes(b"a" * limit)
data = hook._read_regular(str(exact), limit)
assert data is not None and len(data) == limit, f"exact-limit read returned {len(data) if data else None}"
exact.write_bytes(b"a" * (limit + 1))
data = hook._read_regular(str(exact), limit)
assert data is not None and len(data) == limit + 1, "the bounded read must return limit+1 for an oversized file"

# an empty old_string must end the reconstruction, not spin the replace loop
try:
    hook._replace_bounded("content", "", "x", True)
except hook.PreviewUnavailable:
    pass
else:
    raise AssertionError("an empty old_string did not stop the replace loop")

# a non-string new_string or a non-dict edit entry is cannot-reconstruct, not a crash
target = scratch / "edit-target.md"
target.write_text("abc\n", encoding="utf-8")
base = {"file_path": str(target)}
assert hook._resulting_content("Edit", {**base, "old_string": "a", "new_string": 5}, str(target)) is None
assert hook._resulting_content("MultiEdit", {"edits": ["not-a-dict"]}, str(target)) is None
assert hook._resulting_content("Edit", {**base, "old_string": "a", "new_string": "b"}, str(target)) == "bbc\n"
target.unlink()
exact.unlink()
print("hook boundary fixtures passed")
PY
TESTS=$((TESTS + 1))
rc=$?
if [ "$rc" -eq 0 ]; then pass; else fail "hook boundary fixtures failed (rc=$rc)"; fi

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
  : field === "editsJson"
  ? { path, edits: JSON.parse(content) }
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

# pi's write creates the exact requested spelling: a nonbreaking space in a path
# component is not folded to the plain-space sibling (that fold is pi's EDIT lookup
# fallback), so the write is checked under the name the tool will actually create,
# while an edit through the folded spelling still follows pi's edit lookup.
mkdir -p "$TEMP_REPO/doc s"
printf '[x](target.md)\n' > "$TEMP_REPO/doc s/notes.md"
printf 't\n' > "$TEMP_REPO/doc s/target.md"
git -C "$TEMP_REPO" add "doc s/notes.md" "doc s/target.md"
NBPATH="$TEMP_REPO/doc$(printf '\302\240')s/notes.md"
expect "pi: a write is checked under the exact spelling it creates" 2 "broken link" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$NBPATH" '[x](target.md)' content
expect "pi: an edit still follows the folded lookup" 2 "broken link" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$NBPATH" '[x](absent.md)' newText '[x](target.md)'
rm -r "$TEMP_REPO/doc s"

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
  # occurrence counting follows pi's split semantics: overlapping regions of one
  # match must not read as a second occurrence and discard the check
  printf 'aaa\n' > "$TEMP_REPO/overlap.md"
  expect "pi: an overlapping single-occurrence edit is checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/overlap.md" $'aa [x](docs/absent.md)' edits 'aa'
  printf 'one\ntwo\n' > "$TEMP_REPO/ws.md"
  expect "pi: a whitespace-normalizing edit is checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/ws.md" $'one [x](docs/absent.md)\ntwo' edits $'one  \ntwo'
  # pi's edit lookup falls back to the NFKC-normalized spelling when the exact path
  # is missing: the guard must check the file pi would actually edit
  printf 'plain\n' > "$TEMP_REPO/nbsp target.md"
  expect "pi: an edit through a nonbreaking-space path hits the plain file" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/nbsp$(printf '\xc2\xa0')target.md" '[x](docs/absent.md)' edits plain
  rm -f "$TEMP_REPO/crlf.md" "$TEMP_REPO/fuzzy.md" "$TEMP_REPO/overlap.md" "$TEMP_REPO/ws.md" "$TEMP_REPO/nbsp target.md"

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

  # --- F-4fac6c95fba9: a suffixless alias to a Markdown file is still Markdown ---
  ln -s guide.md "$TEMP_REPO/notes"
  expect "pi: an edit through a suffixless alias is checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/notes" '[x](absent.md)' edits '[real](fenced-real.md)'
  expect "pi: a resolvable edit through a suffixless alias is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/notes" '[fixed](fenced-real.md)' edits '[real](fenced-real.md)'
  rm "$TEMP_REPO/notes"

  # --- F-fba4753d98f8: a dangling symlink anchors at the file the write creates ---
  mkdir -p "$TEMP_REPO/sub"
  ln -s ../new-target.md "$TEMP_REPO/sub/alias.md"
  expect "pi: a write through a dangling symlink anchors at its referent" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/sub/alias.md" '[x](fenced-real.md)' content
  expect "pi: a broken link through a dangling symlink is still caught" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/sub/alias.md" '[x](absent.md)' content
  rm "$TEMP_REPO/sub/alias.md" "$TEMP_REPO/new-target.md" 2>/dev/null || true
  rmdir "$TEMP_REPO/sub"

  # --- F-1611b064f776: positive tilde case pins the expansion, not just the block ---
  TILDE_DIR=$(mktemp -d "$HOME/.doc-links-tilde-XXXXXX")
  TILDE_REPO="$TILDE_DIR/repo"
  mkdir -p "$TILDE_REPO/utils"
  cp "$ROOT/utils/check-doc-links.py" "$TILDE_REPO/utils/"
  printf '[real](fenced-real.md)\n' > "$TILDE_REPO/notes.md"
  printf 't\n' > "$TILDE_REPO/fenced-real.md"
  git -C "$TILDE_REPO" init -q
  TILDE_SPELL="${TILDE_REPO/#$HOME/~}"
  expect "pi: a tilde write resolving at its real location is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TILDE_REPO" write "$TILDE_SPELL/notes.md" '[x](fenced-real.md)' content
  rm -rf "$TILDE_DIR"

  # --- F-d797957ad19f: a duplicate-match edit yields null (pi's edit would fail) ---
  printf 'abc\nabc\n' > "$TEMP_REPO/dupmatch.md"
  expect "pi: an edit matching more than once is allowed (pi's edit fails)" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/dupmatch.md" '[x](absent.md)' edits 'abc'
  rm "$TEMP_REPO/dupmatch.md"

  # --- F-e06d41973339: a fifo edit target cannot hang the pi adapter ---
  mkfifo "$TEMP_REPO/fifo-edit.md"
  expect "pi: a fifo edit target is reported without blocking" 0 "not a readable regular file" \
    bash -c "timeout 20 node --experimental-strip-types --no-warnings '$TEMP_DIR/pi-driver.mjs' \
    '$ROOT/.pi/extensions/doc-links-guard.ts' '$TEMP_REPO' edit '$TEMP_REPO/fifo-edit.md' 'b' edits 'a'"
  rm "$TEMP_REPO/fifo-edit.md"

  # --- F-5b7fb6b8985e: an edit target of exactly the preview limit is still read ---
  python3 -c "import sys; sys.stdout.buffer.write(b'x\n' * 838861)" > "$TEMP_REPO/exact-limit.md"
  TESTS=$((TESTS + 1))
  RC=0
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/exact-limit.md" 'first line' edits 'x' \
    >"$TEMP_DIR/out" 2>"$TEMP_DIR/err" || RC=$?
  if [ "$RC" -eq 0 ] && ! grep -qF "exceed" "$TEMP_DIR/err"; then pass; else fail "pi: an exact-limit edit target was rejected: rc=$RC ($(head -1 "$TEMP_DIR/err"))"; fi
  rm "$TEMP_REPO/exact-limit.md"

  # --- F-8033d7b9a88d / F-72bc4a4d3343: stalled checker and bare exit 1 on pi ---
  TMO=$(command -v timeout)
STALLPATH="$TEMP_DIR/bin-stall:$PATH"
expect "pi: a stalled checker is reported without blocking" 0 "checker timed out" \
    bash -c "env PATH='$STALLPATH' '$TMO' 30 '$NODE' --experimental-strip-types --no-warnings '$TEMP_DIR/pi-driver.mjs' \
    '$ROOT/.pi/extensions/doc-links-guard.ts' '$TEMP_REPO' write '$TEMP_REPO/guide.md' '[x](absent.md)' content"
  expect "pi: a violation status without diagnostics does not block" 0 "violation status without a violation diagnostic" \
    pi_bin "$TEMP_DIR/bin-exit1:$PATH"

  # --- F-3c093bbbb55e: the 300-link case is a real lookup, not a silent skip ---
  TESTS=$((TESTS + 1))
  RC=0
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/farm.md" "$(cat "$FARM")" content \
    >"$TEMP_DIR/out" 2>"$TEMP_DIR/err" || RC=$?
  if [ "$RC" -eq 0 ] && ! grep -qF "check unavailable" "$TEMP_DIR/err"; then pass; else fail "pi: the 300-link case did not complete a real lookup: rc=$RC"; fi
  FARM_BROKEN="$TEMP_DIR/farm-broken.md"
  { cat "$FARM"; echo "[m](farmtargets/missing-one.md)"; } > "$FARM_BROKEN"
  expect "pi: a missing target in a 300-link document is named" 2 "missing-one.md" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/farm.md" "$(cat "$FARM_BROKEN")" content

  # --- F-1a500ead0a1e: more than 128 destinations still resolve exactly ---
  WIDE="$TEMP_DIR/wide.md"
  { for i in $(seq 1 150); do echo "[t$i](farmtargets/t$i.md)"; done; echo "[bad](absent-wide.md)"; } > "$WIDE"
  expect "pi: a 150-destination document with a missing target is caught" 2 "absent-wide.md" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/wide.md" "$(cat "$WIDE")" content
  # portable in-place edit: GNU sed rejects BSD sed's empty backup-suffix argument
  grep -v 'absent-wide' "$WIDE" > "$WIDE.filtered" && mv "$WIDE.filtered" "$WIDE"
  expect "pi: a 150-destination document with resolvable targets is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/wide.md" "$(cat "$WIDE")" content

  # --- F-31739d62b652: a pi batch applies more than one edit ---
  expect "pi: a two-edit batch where the second edit breaks the document is blocked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/guide.md" \
    '[{"oldText":"print(1)","newText":"print(1)"},{"oldText":"[real](fenced-real.md)","newText":"[real](fenced-real.md) [x](absent.md)"}]' editsJson
  expect "pi: a batch valid only after all edits is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/guide.md" \
    '[{"oldText":"[real](fenced-real.md)","newText":"[broken](absent.md)"},{"oldText":"[broken](absent.md)","newText":"[real](fenced-real.md)"}]' editsJson

  # --- F-81710f4976ca: a whitespace-only final line without a newline survives a
  # fuzzy edit on an earlier line --- The edit preview must not discard the check.
  printf 'aaa\nquoted \nbbb\n   ' > "$TEMP_REPO/wsfinal.md"
  expect "pi: a fuzzy edit with an untouched whitespace-only final line is checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/wsfinal.md" \
    '[{"oldText":"quoted\n","newText":"[x](docs/absent.md)\n"}]' editsJson
  expect "pi: the same fuzzy edit with a resolvable link is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" edit "$TEMP_REPO/wsfinal.md" \
    '[{"oldText":"quoted\n","newText":"[x](fenced-real.md)\n"}]' editsJson
  rm "$TEMP_REPO/wsfinal.md"

  # --- F-cc90bab90fdf: a nonexistent parent under a symlinked ancestor resolves
  # through the canonical location, not the lexical path ---
  mkdir -p "$TEMP_REPO/deep/a"
  ln -s deep/a "$TEMP_REPO/shortcut"
  expect "pi: a symlinked ancestor anchors relative links canonically" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/shortcut/docs/guide.md" '[x](../../fenced-real.md)' content
  expect "pi: a canonical-only resolvable link through a symlinked ancestor is allowed" 0 "" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$TEMP_REPO" write "$TEMP_REPO/shortcut/docs/guide.md" '[x](../../../fenced-real.md)' content
  rm "$TEMP_REPO/shortcut"

  # --- F-13022b1d522b: a checkout directory whose name ends in whitespace is valid ---
  WSDIR="$TEMP_DIR/ws "
  mkdir -p "$WSDIR/utils" && cp "$ROOT/utils/check-doc-links.py" "$WSDIR/utils/"
  (cd "$WSDIR" && git init -q && printf 't\n' > fenced-real.md && git add -A)
  expect "pi: a checkout root with trailing whitespace in its name is checked" 2 "broken link" \
    node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$WSDIR" write "$WSDIR/guide.md" '[x](absent.md)' content
  rm -rf "$WSDIR"

  # --- F-3c1bbd776018: an operational git failure is reported, not swallowed ---
  # (a checkout with a corrupt HEAD reads as a confirmed non-checkout; the
  # operational path is git itself being unresolvable)
  GITLESS="$TEMP_DIR/gitless"
  mkdir -p "$GITLESS"
  expect "pi: a broken git lookup is reported without blocking" 0 "check unavailable" \
    env PATH="$TEMP_DIR/bin-nogit" "$NODE" --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
    "$ROOT/.pi/extensions/doc-links-guard.ts" "$GITLESS" write "$GITLESS/guide.md" '[x](absent.md)' content

  # --- F-9d05feac014e: a named pipe in the checker slot cannot hang the tool call ---
  cp "$TEMP_REPO/utils/check-doc-links.py" "$TEMP_DIR/checker3.bak"
  rm "$TEMP_REPO/utils/check-doc-links.py"
  mkfifo "$TEMP_REPO/utils/check-doc-links.py"
  expect "pi: a checker slot holding a fifo is skipped without blocking" 0 "no checker matching the pinned digest" \
    bash -c "timeout 20 node --experimental-strip-types --no-warnings '$TEMP_DIR/pi-driver.mjs' \
    '$ROOT/.pi/extensions/doc-links-guard.ts' '$TEMP_REPO' write '$TEMP_REPO/guide.md' '[x](absent.md)' content"
  rm "$TEMP_REPO/utils/check-doc-links.py"  # a fifo: cp would block opening it for write
  cp "$TEMP_DIR/checker3.bak" "$TEMP_REPO/utils/check-doc-links.py"
else
  echo "SKIP: pi doc-links-guard cases (node with --experimental-strip-types not found)"
fi

echo "$TESTS tests, $FAILED failed"
[ "$FAILED" -eq 0 ]
