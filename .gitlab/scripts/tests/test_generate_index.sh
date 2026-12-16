#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.
#
# Tests for .gitlab/common/generate-index.sh and for the publishers that keep the
# retired benchmarks archive page generated.
# Run with: bash .gitlab/scripts/tests/test_generate_index.sh

set -uo pipefail

HERE=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" &>/dev/null && pwd)
GEN="${HERE}/../../common/generate-index.sh"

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
# whole publisher against a stub `git` that fails the clone, ignores every other
# command and, at the commit check, copies the pages directory out. Nothing is
# cloned or pushed, and a guard anywhere around the archive step leaves no page.
STUB="$WORK/stub-bin"
mkdir -p "$STUB"
cat > "$STUB/git" <<'STUB_GIT'
#!/bin/bash
case "$1" in
  clone) exit 1 ;;
  diff) rm -rf "$GIT_STUB_OUT"; cp -R "$PWD" "$GIT_STUB_OUT"; exit 0 ;;
  *) exit 0 ;;
esac
STUB_GIT
chmod +x "$STUB/git"
# The publishers must stay offline: a PR lookup for a non-main branch calls curl.
cat > "$STUB/curl" <<'STUB_CURL'
#!/bin/bash
echo "curl $*" >> "$CURL_STUB_LOG"
exit 1
STUB_CURL
chmod +x "$STUB/curl"

for name in reliability dd-trace-integration; do
  publisher="${HERE}/../../${name}/publish-gh-pages.sh"
  call=$(grep 'generate-index.sh" benchmarks' "$publisher" || true)
  if [ -z "$call" ]; then
    fail "$name publisher has no generate-index.sh benchmarks call"
  elif case "$call" in *'2>/dev/null'*) true ;; *) false ;; esac; then
    fail "$name publisher hides generate-index.sh stderr"
  else
    pass "$name publisher keeps generate-index.sh stderr visible"
  fi
  out="$WORK/stub-out-$name"
  home=$(mktemp -d "$WORK/home.XXXXXX")
  (cd "$home" && env -u DDOCTOSTS_ID_TOKEN HOME="$home" PATH="$STUB:$PATH" \
      DDPROF_COMMIT_BRANCH=main GITHUB_TOKEN=dummy-token GIT_STUB_OUT="$out" \
      CURL_STUB_LOG="$WORK/curl-$name.log" \
      bash "$publisher" "$home/no-results") >"$WORK/publisher-$name.log" 2>&1
  status=$?
  if [ -s "$WORK/curl-$name.log" ]; then
    fail "$name publisher made a network call: $(head -n 1 "$WORK/curl-$name.log")"
  else
    pass "$name publisher makes no network call"
  fi
  if [ "$status" -ne 0 ]; then
    fail "$name publisher exited $status: $(tail -n 5 "$WORK/publisher-$name.log")"
  elif [ ! -s "$out/benchmarks/index.md" ]; then
    fail "$name publisher created no benchmarks/index.md without stored history"
  else
    pass "$name publisher creates benchmarks/index.md without stored history"
    assert_has "$name publisher writes the archive page" "$(cat "$out/benchmarks/index.md")" "This archive holds no stored runs."
  fi
done

exit "$FAILED"
