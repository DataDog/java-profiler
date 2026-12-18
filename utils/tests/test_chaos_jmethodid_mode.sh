#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc

# Hermetic unit tests for utils/chaos-jmethodid-mode.sh. A fake jfr tool
# prints canned `jfr print` output, so no JDK or recording is needed.
# Run with: bash utils/tests/test_chaos_jmethodid_mode.sh

set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
CHECK="$SCRIPT_DIR/../chaos-jmethodid-mode.sh"
TESTS=0
FAILED=0

TEMP_DIR=$(mktemp -d)
trap 'rm -rf "$TEMP_DIR"' EXIT

fail() {
  FAILED=$((FAILED + 1))
  echo "FAIL: $*" >&2
}

# A fixture recording is a sequence of chunks: a JFR chunk header followed by
# the `jfr print` output that chunk stands for. The fake jfr prints the chunk
# it is given without its header; FAKE_JFR_EXIT makes it fail.
FAKE_JFR="$TEMP_DIR/jfr"
cat >"$FAKE_JFR" <<'EOF'
#!/usr/bin/env bash
if [ "${FAKE_JFR_EXIT:-0}" != "0" ]; then
  echo "jfr: corrupt recording" >&2
  exit "${FAKE_JFR_EXIT}"
fi
[ "$1" = "print" ] && [ "$2" = "--events" ] && [ "$3" = "datadog.ProfilerCounter" ] || exit 9
for last; do :; done
head -c 4 "$last" | grep -q FLR || exit 8
tail -c +17 "$last"
EOF
chmod +x "$FAKE_JFR"

# chunk <text>: a JFR chunk holding <text>, with its size in the header.
chunk() {
  local size=$((16 + ${#1}))
  printf 'FLR\000\000\002\000\000'
  printf '%016x' "$size" | sed 's/../\\x&/g' | xargs -0 printf
  printf '%s' "$1"
}

# counters <mode> <offset>: one chunk with these gauges; an empty value leaves
# that counter out.
counters() {
  chunk "$(counter_text "$1" "$2")"
}

counter_text() {
  if [ -n "$1" ]; then
    printf 'datadog.ProfilerCounter {\n  startTime = 13:59:55.123 (2026-12-17)\n  name = "jmethodid_mode"\n  count = %s\n}\n\n' "$1"
  fi
  if [ -n "$2" ]; then
    printf 'datadog.ProfilerCounter {\n  startTime = 13:59:55.123 (2026-12-17)\n  name = "klass_trace_id_offset"\n  count = %s\n}\n\n' "$2"
  fi
  printf 'datadog.ProfilerCounter {\n  startTime = 13:59:55.123 (2026-12-17)\n  name = "jmethodid_mode_other"\n  count = 7\n}\n\n'
}

# expect <name> <exit> <stderr substring> <dir> <mode> [env...]
expect() {
  local name=$1 want_rc=$2 want_err=$3 dir=$4 mode=$5
  shift 5
  TESTS=$((TESTS + 1))
  local rc=0
  env JFR_TOOL="$FAKE_JFR" "$@" "$CHECK" "$dir" "$mode" >"$TEMP_DIR/out" 2>"$TEMP_DIR/err" || rc=$?
  if [ "$rc" != "$want_rc" ]; then
    fail "$name: exit $rc, want $want_rc; stderr: $(cat "$TEMP_DIR/err")"
  elif [ -n "$want_err" ] && ! grep -qF -- "$want_err" "$TEMP_DIR/err"; then
    fail "$name: stderr lacks '$want_err': $(cat "$TEMP_DIR/err")"
  elif [ -z "$want_err" ] && [ -s "$TEMP_DIR/err" ]; then
    fail "$name: unexpected stderr: $(cat "$TEMP_DIR/err")"
  fi
}

# recording <dir> <name> <mode> <offset> [age-seconds]
recording() {
  mkdir -p "$1"
  counters "$3" "$4" >"$1/$2"
  touch -d "@$(($(date +%s) - ${5:-0}))" "$1/$2"
}

recording "$TEMP_DIR/lazy" a.jfr 3 216
expect "lazy mode passes" 0 "" "$TEMP_DIR/lazy" lazy
expect "lazy mode fails a preload expectation" 1 "FAIL:full jmethodID preload expected, got jmethodid_mode=3" \
  "$TEMP_DIR/lazy" preload

recording "$TEMP_DIR/full" a.jfr 2 0
expect "full preload passes" 0 "" "$TEMP_DIR/full" preload
expect "full preload fails a lazy expectation" 1 "FAIL:lazy jmethodID mode expected, got jmethodid_mode=2" \
  "$TEMP_DIR/full" lazy

recording "$TEMP_DIR/uncalibrated" a.jfr 3 -1
expect "lazy without a calibrated offset fails" 1 "klass_trace_id_offset=-1" "$TEMP_DIR/uncalibrated" lazy
recording "$TEMP_DIR/zero-offset" a.jfr 3 0
expect "lazy with a zero offset fails" 1 "klass_trace_id_offset=0" "$TEMP_DIR/zero-offset" lazy
recording "$TEMP_DIR/no-offset" a.jfr 3 ""
expect "lazy without the offset counter fails" 1 "klass_trace_id_offset=missing" "$TEMP_DIR/no-offset" lazy

recording "$TEMP_DIR/no-mode" a.jfr "" 216
expect "missing mode counter fails" 1 "FAIL:no jmethodid_mode counter" "$TEMP_DIR/no-mode" lazy

# The newest recording decides, whatever the directory order.
recording "$TEMP_DIR/newest" z-old.jfr 3 216 600
recording "$TEMP_DIR/newest" a-new.jfr 2 0 60
recording "$TEMP_DIR/newest" not-a-recording.txt 3 216
expect "newest recording decides" 0 "" "$TEMP_DIR/newest" preload
expect "older recordings are ignored" 1 "got jmethodid_mode=2" "$TEMP_DIR/newest" lazy

# Each chunk is printed on its own, and the last value wins: the agent's dump
# puts the JDK recording, without these counters, before the ddprof one.
mkdir -p "$TEMP_DIR/chunks"
{ chunk "jdk.ThreadStart { }"; counters 2 0; chunk "jdk.ThreadEnd { }"; counters 3 216; } >"$TEMP_DIR/chunks/a.jfr"
expect "last chunk decides" 0 "" "$TEMP_DIR/chunks" lazy

# A file that is not a complete sequence of chunks.
mkdir -p "$TEMP_DIR/bad-magic" "$TEMP_DIR/header-only" "$TEMP_DIR/truncated" "$TEMP_DIR/short-tail" \
  "$TEMP_DIR/empty-file"
# A complete chunk but for its first byte.
{ counters 3 216; printf X; chunk "x" | tail -c +2; } >"$TEMP_DIR/bad-magic/a.jfr"
expect "bad chunk magic fails" 1 "is not a sequence of complete JFR chunks (at byte" "$TEMP_DIR/bad-magic" lazy
{ counters 3 216; chunk ""; } >"$TEMP_DIR/header-only/a.jfr"
expect "header-only chunk fails" 1 "is not a sequence of complete JFR chunks (at byte" "$TEMP_DIR/header-only" lazy
: >"$TEMP_DIR/empty-file/a.jfr"
expect "empty recording fails" 1 "FAIL:$TEMP_DIR/empty-file/a.jfr is empty" "$TEMP_DIR/empty-file" lazy
counters 3 216 | head -c 100 >"$TEMP_DIR/truncated/a.jfr"
expect "truncated chunk fails" 1 "is not a sequence of complete JFR chunks (at byte 0)" "$TEMP_DIR/truncated" lazy
{ counters 3 216; printf 'FLR'; } >"$TEMP_DIR/short-tail/a.jfr"
expect "short trailing header fails" 1 "is not a sequence of complete JFR chunks" "$TEMP_DIR/short-tail" lazy

# The agent writes each dump in place: after an exit mid-write the newest file
# can be empty or cut short, also at a chunk boundary, so an older one decides.
# fallback <name> <newest-file-content-command...>
fallback() {
  local name=$1 dir="$TEMP_DIR/fallback-$TESTS"
  shift
  recording "$dir" old.jfr 3 216 120
  recording "$dir" older.jfr 2 0 600
  "$@" >"$dir/new.jfr"
  expect "$name" 0 "" "$dir" lazy
  grep -qF "skipping " "$TEMP_DIR/out" || fail "$name: no skip line: $(cat "$TEMP_DIR/out")"
}
truncated_new() { counters 2 0 | head -c 100; }
boundary_new() { chunk "jdk.ThreadStart { }"; }
fallback "truncated newest recording falls back" truncated_new
fallback "empty newest recording falls back" true
fallback "newest recording cut at a chunk boundary falls back" boundary_new
# Every recording incomplete: the newest one's reason.
mkdir -p "$TEMP_DIR/all-bad"
counters 3 216 | head -c 100 >"$TEMP_DIR/all-bad/new.jfr"
: >"$TEMP_DIR/all-bad/old.jfr"
touch -d "@$(($(date +%s) - 600))" "$TEMP_DIR/all-bad/old.jfr"
expect "no complete recording fails" 1 "FAIL:$TEMP_DIR/all-bad/new.jfr is not a sequence of complete JFR chunks (at byte 0)" \
  "$TEMP_DIR/all-bad" lazy

mkdir -p "$TEMP_DIR/empty"
expect "no recording fails" 1 "FAIL:no profiler recording in" "$TEMP_DIR/empty" lazy
expect "missing directory fails" 1 "FAIL:no profiler recording in" "$TEMP_DIR/absent" lazy
expect "failing jfr fails" 1 "FAIL:jfr print failed" "$TEMP_DIR/lazy" lazy FAKE_JFR_EXIT=3
expect "unknown expectation fails" 1 "FAIL:chaos-jmethodid-mode.sh: expected mode must be lazy or preload" \
  "$TEMP_DIR/lazy" partial
expect "missing jfr tool fails" 1 "FAIL:jfr tool not found at $TEMP_DIR/no-jfr" "$TEMP_DIR/lazy" lazy \
  JFR_TOOL="$TEMP_DIR/no-jfr"

# Without JFR_TOOL: $JAVA_HOME/bin/jfr, else the jfr next to the java on PATH,
# through a symlink such as /usr/bin/java.
mkdir -p "$TEMP_DIR/jdk/bin" "$TEMP_DIR/alternatives" "$TEMP_DIR/jdk8/bin"
cp "$FAKE_JFR" "$TEMP_DIR/jdk/bin/jfr"
printf '#!/usr/bin/env bash\n' >"$TEMP_DIR/jdk/bin/java"
chmod +x "$TEMP_DIR/jdk/bin/java"
ln -s "$TEMP_DIR/jdk/bin/java" "$TEMP_DIR/alternatives/java"
# default_jfr <name> <env...>: the check finds a jfr without JFR_TOOL.
default_jfr() {
  local name=$1
  shift
  TESTS=$((TESTS + 1))
  if ! env -u JFR_TOOL -u JAVA_HOME "$@" "$CHECK" "$TEMP_DIR/lazy" lazy >/dev/null 2>"$TEMP_DIR/err"; then
    fail "$name: $(cat "$TEMP_DIR/err")"
  fi
}
default_jfr "jfr next to java" PATH="$TEMP_DIR/jdk/bin:$PATH"
default_jfr "jfr next to a symlinked java" PATH="$TEMP_DIR/alternatives:$PATH"
default_jfr "jfr in JAVA_HOME" JAVA_HOME="$TEMP_DIR/jdk" PATH="$TEMP_DIR/empty:/usr/bin:/bin"
# A JAVA_HOME without jfr (JDK 8) falls back to the java on PATH.
default_jfr "JAVA_HOME without jfr" JAVA_HOME="$TEMP_DIR/jdk8" PATH="$TEMP_DIR/alternatives:$PATH"

echo "chaos-jmethodid-mode: $((TESTS - FAILED))/$TESTS passed"
[ "$FAILED" -eq 0 ]
