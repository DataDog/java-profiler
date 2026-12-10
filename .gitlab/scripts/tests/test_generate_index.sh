#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.
#
# Tests for .gitlab/common/generate-index.sh and for the reliability publisher's
# call that keeps the retired benchmarks archive page generated.
# Run with: bash .gitlab/scripts/tests/test_generate_index.sh

set -uo pipefail

HERE=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" &>/dev/null && pwd)
GEN="${HERE}/../../common/generate-index.sh"
PUBLISHER="${HERE}/../../reliability/publish-gh-pages.sh"

FAILED=0
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

command -v jq >/dev/null 2>&1 || { echo "FAIL: jq is required by generate-index.sh"; exit 1; }

fail() { echo "FAIL: $*"; FAILED=1; }
pass() { echo "PASS: $*"; }

# gen <test-type> <history-json|""> -> prints the generated index page
gen() {
  local dir
  dir=$(mktemp -d -p "$WORK" 2>/dev/null || mktemp -d "$WORK/d.XXXXXX")
  if [ -n "$2" ]; then
    mkdir -p "$dir/_data"
    printf '%s\n' "$2" > "$dir/_data/$1.json"
  fi
  bash "$GEN" "$1" "$dir" >/dev/null 2>&1 || { echo "GENERATOR_FAILED"; return; }
  cat "$dir/$1/index.md"
}

assert_has() { # <name> <page> <text>
  case "$2" in *"$3"*) pass "$1" ;; *) fail "$1: missing '$3'" ;; esac
}
assert_lacks() { # <name> <page> <text>
  case "$2" in *"$3"*) fail "$1: unexpected '$3'" ;; *) pass "$1" ;; esac
}

RUN='{"runs":[{"timestamp":"2026-01-02T03:04:05Z","status":"passed","ddprof_branch":"main","lib_version":"1.2.3","ddprof_sha":"abcdef0123456789","summary":{}}]}'

page=$(gen benchmarks "")
assert_has "benchmarks without history says the archive is empty" "$page" "This archive holds no stored runs."
assert_lacks "benchmarks without history does not suggest pending runs" "$page" "No test runs recorded yet."

page=$(gen benchmarks '{"runs":[]}')
assert_has "benchmarks with an empty run list says the archive is empty" "$page" "This archive holds no stored runs."
assert_lacks "benchmarks with an empty run list does not suggest pending runs" "$page" "No test runs recorded yet."

page=$(gen reliability "")
assert_has "reliability without history keeps the pending text" "$page" "No test runs recorded yet."
assert_lacks "reliability without history has no archive text" "$page" "This archive holds no stored runs."

page=$(gen benchmarks "$RUN")
assert_has "benchmarks with history lists the run" "$page" "abcdef01"
assert_lacks "benchmarks with history has no archive text" "$page" "This archive holds no stored runs."

# The reliability publisher is the only caller left. Run its benchmarks-index block,
# the text between the block's leading comment and the commit step, in an empty
# gh-pages directory: a guard around the call leaves no page (or breaks the
# block's syntax), and both fail this check.
START='# Keep the retired benchmarks archive page generated'
END='# Commit and push'
block=$(awk -v s="$START" -v e="$END" 'index($0, s) == 1 {on=1} index($0, e) == 1 {on=0} on' "$PUBLISHER")
if [ -z "$block" ]; then
  fail "reliability publisher has no benchmarks-index block between '$START' and '$END'"
else
  pages=$(mktemp -d "$WORK/pages.XXXXXX")
  case "$block" in
    *'2>/dev/null'*) fail "publisher block hides generate-index.sh stderr" ;;
    *) pass "publisher block keeps generate-index.sh stderr visible" ;;
  esac
  runner="$WORK/publisher-block.sh"
  {
    echo 'set -euo pipefail'
    printf 'SCRIPT_DIR=%q\n' "$(dirname "$PUBLISHER")"
    echo 'log_info() { :; }'
    echo 'log_warn() { echo "WARN: $*" >&2; }'
    echo "$block"
  } > "$runner"
  if (cd "$pages" && bash "$runner") >"$WORK/publisher.out" 2>&1; then
    if [ -s "$pages/benchmarks/index.md" ]; then
      pass "publisher block creates benchmarks/index.md without stored history"
      assert_has "publisher block writes the archive page" "$(cat "$pages/benchmarks/index.md")" "This archive holds no stored runs."
    else
      fail "publisher block ran but created no benchmarks/index.md"
    fi
  else
    fail "publisher block failed: $(cat "$WORK/publisher.out")"
  fi
fi

exit "$FAILED"
