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

# Both publishers that generate the dashboard must also create the benchmarks archive
# page, or the dashboard links to a missing page on a fresh gh-pages branch. Run each
# publisher's block, the text between its leading comment and its end marker, in an
# empty directory: a guard around the call, a moved comment or a wrong test type
# fails the check.
START='# Keep the retired benchmarks archive page generated'
END='# End of benchmarks archive block'
for publisher in "${HERE}/../../reliability/publish-gh-pages.sh" \
                 "${HERE}/../../dd-trace-integration/publish-gh-pages.sh"; do
  name=$(basename "$(dirname "$publisher")")
  block=$(awk -v s="$START" -v e="$END" 'index($0, s) == 1 {on=1} index($0, e) == 1 {on=0} on' "$publisher")
  if [ -z "$block" ]; then
    fail "$name publisher has no benchmarks archive block between '$START' and '$END'"
    continue
  fi
  case "$block" in
    *'2>/dev/null'*) fail "$name publisher block hides generate-index.sh stderr" ;;
    *) pass "$name publisher block keeps generate-index.sh stderr visible" ;;
  esac
  pages=$(mktemp -d "$WORK/pages.XXXXXX")
  runner="$WORK/publisher-block-$name.sh"
  {
    echo 'set -euo pipefail'
    printf 'SCRIPT_DIR=%q\n' "$(dirname "$publisher")"
    echo 'log_info() { :; }'
    echo 'log_warn() { echo "WARN: $*" >&2; }'
    echo "$block"
  } > "$runner"
  if (cd "$pages" && bash "$runner") >"$WORK/publisher.out" 2>&1; then
    if [ -s "$pages/benchmarks/index.md" ]; then
      pass "$name publisher block creates benchmarks/index.md without stored history"
      assert_has "$name publisher block writes the archive page" "$(cat "$pages/benchmarks/index.md")" "This archive holds no stored runs."
    else
      fail "$name publisher block ran but created no benchmarks/index.md"
    fi
  else
    fail "$name publisher block failed: $(cat "$WORK/publisher.out")"
  fi
done

exit "$FAILED"
