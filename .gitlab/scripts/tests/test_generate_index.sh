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

# The reliability publisher is the only caller left; the call must stay unconditional
# so a fresh gh-pages branch still gets the page.
line=$(grep -n 'generate-index.sh" benchmarks' "$PUBLISHER" | head -n 1 | cut -d: -f1)
if [ -z "$line" ]; then
  fail "reliability publisher does not generate the benchmarks index"
else
  pass "reliability publisher generates the benchmarks index"
  prev=$(sed -n "$((line - 1))p" "$PUBLISHER")
  case "$prev" in
    *'if [ -f'*) fail "benchmarks index generation is guarded by a file test" ;;
    *) pass "benchmarks index generation is unconditional" ;;
  esac
  if sed -n "${line}p" "$PUBLISHER" | grep -q '2>/dev/null'; then
    fail "benchmarks index generation hides stderr"
  else
    pass "benchmarks index generation keeps stderr visible"
  fi
fi

exit "$FAILED"
