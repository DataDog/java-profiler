#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc

# Hermetic tests for utils/chaos-evidence.sh (crash-file collection and native-memory
# sampling) and for its wiring into the chaos harness and the GitLab jobs.
# Run with: bash utils/tests/test_chaos_evidence.sh

# The single-quoted bash -c bodies below expand their own positional arguments.
# shellcheck disable=SC2016
set -uo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd "$SCRIPT_DIR/../.." && pwd)
TESTS=0
FAILED=0

TEMP_DIR=$(mktemp -d)
trap 'rm -rf "$TEMP_DIR"' EXIT

pass() { TESTS=$((TESTS + 1)); }
fail() {
  TESTS=$((TESTS + 1))
  FAILED=$((FAILED + 1))
  echo "FAIL: $*" >&2
}
check() {
  local description=$1
  shift
  if "$@"; then pass; else fail "$description"; return 1; fi
}

# Fake /proc and cgroup trees; a fake jcmd and (when the host has none, e.g. macOS) a pass-through timeout.
PROC="$TEMP_DIR/proc"
CGROUP="$TEMP_DIR/cgroup"
BIN="$TEMP_DIR/bin"
mkdir -p "$PROC/sys/kernel" "$CGROUP" "$BIN"
cat > "$BIN/jcmd" <<'EOF2'
#!/usr/bin/env bash
if [ "${FAKE_JCMD_FAIL:-0}" = 1 ]; then echo "attach failed" >&2; exit 1; fi
echo "Native Memory Tracking: pid=$1 $2 $3"
EOF2
chmod +x "$BIN/jcmd"
if ! command -v timeout >/dev/null 2>&1; then
  printf '#!/usr/bin/env bash\nshift\nexec "$@"\n' > "$BIN/timeout"
  chmod +x "$BIN/timeout"
fi
export PATH="$BIN:$PATH"
export CHAOS_PROC_ROOT="$PROC" CHAOS_CGROUP_ROOT="$CGROUP"

# shellcheck source=utils/chaos-evidence.sh
. "$ROOT/utils/chaos-evidence.sh"

new_dir() { mktemp -d "$TEMP_DIR/case.XXXXXX"; }
fails() { ! "$@" 2>/dev/null; }

# --- chaos_core_pattern_dir -----------------------------------------------------------
echo '/var/crash/core_%e_%p_%t' > "$PROC/sys/kernel/core_pattern"
check "absolute core_pattern yields its directory" [ "$(chaos_core_pattern_dir)" = "/var/crash" ]
echo '|/usr/share/apport/apport %p' > "$PROC/sys/kernel/core_pattern"
check "piped core_pattern yields nothing" [ -z "$(chaos_core_pattern_dir)" ]
echo 'core' > "$PROC/sys/kernel/core_pattern"
check "relative core_pattern yields nothing" [ -z "$(chaos_core_pattern_dir)" ]
rm "$PROC/sys/kernel/core_pattern"
check "unreadable core_pattern yields nothing" [ -z "$(chaos_core_pattern_dir)" ]

# --- chaos_log_core_settings ------------------------------------------------------------
echo '/var/crash/core_%e_%p_%t' > "$PROC/sys/kernel/core_pattern"
out=$(chaos_log_core_settings 2>&1)
check "core settings log the core_pattern" grep -q 'core_pattern=/var/crash/core_%e_%p_%t' <<< "$out"
check "core settings log ulimit -c" grep -q 'ulimit -c=' <<< "$out"
rm "$PROC/sys/kernel/core_pattern"
check "core settings report an unknown core_pattern" grep -q 'core_pattern=unknown' <<< "$(chaos_log_core_settings 2>&1)"
# Root may raise the hard limit itself; any other user ends at the finite hard limit.
if [ "$(id -u)" = 0 ]; then expected="unlimited unlimited"; else expected="8 8"; fi
limits=$( { ulimit -Sc 0 && ulimit -Hc 8; } || { echo "setup failed"; exit; }
  chaos_log_core_settings >/dev/null 2>&1; echo "$(ulimit -Sc) $(ulimit -Hc)")
check "soft core limit is raised to a finite hard limit" [ "$limits" = "$expected" ]
out=$(ulimit() { return 1; }; chaos_log_core_settings 2>&1)
check "core limit failure is reported" grep -q "could not raise the soft 'ulimit -c'" <<< "$out"

# --- chaos_prepare_evidence_dir -----------------------------------------------------------
d="$TEMP_DIR/prep/new"
chaos_prepare_evidence_dir "$d"
check "new evidence dir is created and stamped" [ -f "$d/.run-start" ]
echo old > "$d/native-memory.log"
chaos_prepare_evidence_dir "$d"
check "stamped evidence dir is cleared for the next run" bash -c '[ -f "$1/.run-start" ] && [ ! -e "$1/native-memory.log" ]' _ "$d"
d="$TEMP_DIR/prep/empty"; mkdir -p "$d"
check "empty unstamped dir is accepted" chaos_prepare_evidence_dir "$d"
d="$TEMP_DIR/prep/foreign"; mkdir -p "$d"; echo keep > "$d/agent.jar"
out=$(chaos_prepare_evidence_dir "$d" 2>&1); rc=$?
check "non-empty unstamped dir is refused" [ "$rc" != 0 ]
check "refusal is reported with a FAIL: reason" grep -q '^FAIL:evidence dir' <<< "$out"
check "refused dir keeps its files" [ -f "$d/agent.jar" ]
f="$TEMP_DIR/prep/file"; echo keep > "$f"
out=$(chaos_prepare_evidence_dir "$f" 2>&1); rc=$?
check "regular file at the evidence path is refused" bash -c '[ "$1" != 0 ] && grep -q "is not a directory" <<< "$2"' _ "$rc" "$out"
check "refused regular file is kept" [ -f "$f" ]

# --- chaos_collect_crash_files ----------------------------------------------------------
src=$(new_dir); ev="$TEMP_DIR/ev1"
out=$(chaos_collect_crash_files "$ev" "$src" "" "$TEMP_DIR/missing" 2>&1)
check "no crash files: reported" grep -q 'no core, replay_pid' <<< "$out"
check "no crash files: evidence dir created and empty" bash -c '[ -d "$1" ] && [ -z "$(ls -A "$1")" ]' _ "$ev"

src=$(new_dir); ev="$TEMP_DIR/ev2"
head -c 200000 /dev/zero > "$src/core_java_123_1700000000"
echo replay > "$src/replay_pid123.log"
echo jfr > "$src/hs_err_pid123.jfr"
echo unrelated > "$src/other.log"
out=$(chaos_collect_crash_files "$ev" "$src" 2>&1)
check "core is gzipped into the evidence dir" [ -f "$ev/core_java_123_1700000000.gz" ]
check "stored core round-trips" cmp -s <(gzip -dc "$ev/core_java_123_1700000000.gz") "$src/core_java_123_1700000000"
check "replay_pid log copied" [ -f "$ev/replay_pid123.log" ]
check "hs_err jfr copied" [ -f "$ev/hs_err_pid123.jfr" ]
check "unrelated files ignored" [ ! -e "$ev/other.log" ]
check "found files: no 'no core' message" bash -c '! grep -q "no core, replay_pid" <<< "$1"' _ "$out"

src=$(new_dir); ev="$TEMP_DIR/ev3"
head -c 3000000 /dev/urandom > "$src/core"
CHAOS_CORE_MAX_MB=1 chaos_collect_crash_files "$ev" "$src" >/dev/null 2>&1
check "oversized core is not uploaded" [ ! -e "$ev/core.gz" ]
check "oversized core leaves a .skipped note" grep -q 'exceeds 1 MiB' "$ev/core.skipped"

src=$(new_dir); ev="$TEMP_DIR/ev4"
head -c 500000 /dev/urandom > "$src/core.4242"
CHAOS_CORE_MAX_MB=1 chaos_collect_crash_files "$ev" "$src" >/dev/null 2>&1
check "core just under the cap is kept" bash -c '[ -f "$1/core.4242.gz" ] && [ ! -e "$1/core.4242.skipped" ]' _ "$ev"

src1=$(new_dir); src2=$(new_dir); ev="$TEMP_DIR/ev5"
echo a > "$src1/replay_pid1.log"; echo b > "$src2/replay_pid2.log"
chaos_collect_crash_files "$ev" "$src1" "$src2" >/dev/null 2>&1
check "every search directory is scanned" bash -c '[ -f "$1/replay_pid1.log" ] && [ -f "$1/replay_pid2.log" ]' _ "$ev"

# stale files: only those newer than CHAOS_NEWER_THAN are collected
src=$(new_dir); ev="$TEMP_DIR/ev6"
echo old > "$src/replay_pid9.log"; head -c 1000 /dev/zero > "$src/core.9"
touch -t 202001010000 "$src/replay_pid9.log" "$src/core.9"
marker="$TEMP_DIR/marker6"; touch -t 202101010000 "$marker"
echo new > "$src/replay_pid10.log"
CHAOS_NEWER_THAN="$marker" chaos_collect_crash_files "$ev" "$src" >/dev/null 2>&1
check "file newer than the marker is collected" [ -f "$ev/replay_pid10.log" ]
check "older replay log is ignored" [ ! -e "$ev/replay_pid9.log" ]
check "older core is ignored" [ ! -e "$ev/core.9.gz" ]

# the same directory given twice is scanned once
src=$(new_dir); ev="$TEMP_DIR/ev7"
head -c 1000 /dev/zero > "$src/core.7"
out=$(chaos_collect_crash_files "$ev" "$src" "$src/." 2>&1)
check "duplicate directory scanned once" [ "$(grep -c 'core: stored' <<< "$out")" = 1 ]

# unreadable core
if [ "$(id -u)" != 0 ]; then
  src=$(new_dir); ev="$TEMP_DIR/ev8"
  head -c 1000 /dev/zero > "$src/core.8"; chmod 000 "$src/core.8"
  out=$(chaos_collect_crash_files "$ev" "$src" 2>&1)
  check "unreadable core is reported, no empty gz kept" bash -c 'grep -q unreadable <<< "$1" && [ ! -e "$2/core.8.gz" ]' _ "$out" "$ev"
fi

# write failure (disk full, file-size limit): no truncated archive is kept
src=$(new_dir); ev="$TEMP_DIR/ev9"
head -c 3000000 /dev/urandom > "$src/core.9"
out=$(ulimit -f 100; chaos_collect_crash_files "$ev" "$src" 2>&1)
check "failed core write is reported" grep -q 'could not write' <<< "$out"
check "failed core write keeps no truncated archive" [ ! -e "$ev/core.9.gz" ]

# --- chaos_sample_native_memory_once ------------------------------------------------------
mkdir -p "$PROC/77"
printf 'Name:\tjava\nVmRSS:\t  6291456 kB\nVmHWM:\t 6291456 kB\nThreads:\t42\n' > "$PROC/77/status"
echo 6442450944 > "$CGROUP/memory.current"
echo 6442450944 > "$CGROUP/memory.max"
log="$TEMP_DIR/sample.log"
chaos_sample_native_memory_once 77 "$log"
check "sample records RSS" grep -q 'VmRSS:.*6291456 kB' "$log"
check "sample records thread count" grep -q 'Threads:.*42' "$log"
check "sample records cgroup v2 memory.current" grep -q 'cgroup memory.current=6442450944' "$log"
check "sample records NMT summary" grep -q 'Native Memory Tracking: pid=77 VM.native_memory summary' "$log"
FAKE_JCMD_FAIL=1 chaos_sample_native_memory_once 77 "$log"
check "jcmd failure is recorded, not fatal" grep -q 'jcmd failed or timed out' "$log"
chaos_sample_native_memory_once 78 "$log"
check "missing /proc entry does not abort the sample" grep -q 'pid=78' "$log"
mkdir -p "$CGROUP/memory"
echo 123 > "$CGROUP/memory/memory.usage_in_bytes"
chaos_sample_native_memory_once 77 "$TEMP_DIR/sample-v1.log"
check "sample records cgroup v1 memory.usage_in_bytes" grep -q 'cgroup memory.usage_in_bytes=123' "$TEMP_DIR/sample-v1.log"
CHAOS_SAMPLE_JCMD=0 chaos_sample_native_memory_once 77 "$TEMP_DIR/sample-off.log"
check "CHAOS_SAMPLE_JCMD=0 skips jcmd" bash -c 'grep -q "jcmd sampling disabled" "$1" && ! grep -q "Native Memory Tracking" "$1"' _ "$TEMP_DIR/sample-off.log"
NOJ="$TEMP_DIR/nojcmd"
mkdir -p "$NOJ"
for tool in date grep cat head wc tr sleep dirname basename mkdir kill pgrep pkill bash; do
  p=$(command -v "$tool") && ln -sf "$p" "$NOJ/$tool"
done
( PATH="$NOJ"; chaos_sample_native_memory_once 77 "$TEMP_DIR/sample-nojcmd.log" )
check "absent jcmd is recorded" grep -q 'jcmd not available' "$TEMP_DIR/sample-nojcmd.log"

# --- sampler lifecycle -------------------------------------------------------------------
wait_for() { # <seconds> <command...>
  local n=$(( $1 * 10 )); shift
  while [ "$n" -gt 0 ]; do "$@" && return 0; sleep 0.1; n=$((n - 1)); done
  return 1
}
sample_count() { local c; c=$(grep -sc '^=== ' "$1"); [ "${c:-0}" -ge "$2" ]; }
pid_gone() { ! kill -0 "$1" 2>/dev/null; }

bash -c 'sleep 60 & wait' &
parent=$!
wait_for 5 pgrep -P "$parent" >/dev/null
child=$(pgrep -P "$parent" | head -1)
log="$TEMP_DIR/loop.log"
CHAOS_SAMPLE_INTERVAL=1 chaos_start_sampler "$parent" "$log"
check "sampler pid is set" [ -n "${CHAOS_SAMPLER_PID:-}" ]
check "sampler writes repeated samples" wait_for 8 sample_count "$log" 2
check "sampler follows the parent's child process" grep -q "pid=${child}" "$log"
sampler=$CHAOS_SAMPLER_PID
chaos_stop_sampler
check "stop terminates the sampler" pid_gone "$sampler"
check "stop clears the sampler pid" [ -z "$CHAOS_SAMPLER_PID" ]
n=$(grep -c '^=== ' "$log"); sleep 1.5
check "no samples after stop" [ "$(grep -c '^=== ' "$log")" = "$n" ]
chaos_stop_sampler
check "stop without a sampler is a no-op" [ -z "$CHAOS_SAMPLER_PID" ]
kill "$parent" "$child" 2>/dev/null; wait "$parent" 2>/dev/null

sleep 60 &
parent=$!
log="$TEMP_DIR/loop2.log"
CHAOS_SAMPLE_INTERVAL=1 chaos_start_sampler "$parent" "$log"
check "sampler falls back to the parent pid without children" wait_for 8 grep -sq "pid=${parent}" "$log"
sampler=$CHAOS_SAMPLER_PID
kill "$parent"; wait "$parent" 2>/dev/null
check "sampler exits on its own when the parent exits" wait_for 8 pid_gone "$sampler"
chaos_stop_sampler

# --- chaos_jvm_env --------------------------------------------------------------------------
(
  export CI_JOB_TOKEN=secret-token DD_API_KEY=secret-key LD_PRELOAD=/lib/fake.so \
    MALLOC_CONF=narenas:1 TCMALLOC_RELEASE_RATE=10 LC_ALL=C JAVA_TOOL_OPTIONS=-Dx=1
  # shellcheck disable=SC2034 # set but deliberately not exported
  NOT_EXPORTED=1
  chaos_jvm_env
  printf '%s\n' "${CHAOS_JVM_ENV[@]}"
) > "$TEMP_DIR/jvm-env"
check "JVM env keeps PATH" grep -q '^PATH=' "$TEMP_DIR/jvm-env"
check "JVM env keeps the preloaded allocator" grep -qx 'LD_PRELOAD=/lib/fake.so' "$TEMP_DIR/jvm-env"
check "JVM env keeps MALLOC_* tuning" grep -qx 'MALLOC_CONF=narenas:1' "$TEMP_DIR/jvm-env"
check "JVM env keeps TCMALLOC_* tuning" grep -qx 'TCMALLOC_RELEASE_RATE=10' "$TEMP_DIR/jvm-env"
check "JVM env keeps LC_* locale" grep -qx 'LC_ALL=C' "$TEMP_DIR/jvm-env"
check "JVM env keeps JAVA_TOOL_OPTIONS" grep -qx 'JAVA_TOOL_OPTIONS=-Dx=1' "$TEMP_DIR/jvm-env"
check "JVM env drops CI job variables" fails grep -q 'CI_JOB_TOKEN' "$TEMP_DIR/jvm-env"
check "JVM env drops DD_* variables" fails grep -q 'DD_API_KEY' "$TEMP_DIR/jvm-env"
check "JVM env drops unexported variables" fails grep -q 'NOT_EXPORTED' "$TEMP_DIR/jvm-env"

# --- wiring --------------------------------------------------------------------------------
check "harness sources the evidence helpers" grep -q 'chaos-evidence.sh' "$ROOT/utils/run-chaos-harness.sh"
check "harness collects crash files on failure" grep -q 'chaos_collect_crash_files' "$ROOT/utils/run-chaos-harness.sh"
check "harness guards the evidence dir before clearing it" grep -q 'chaos_prepare_evidence_dir "${EVIDENCE_DIR}" || exit 1' "$ROOT/utils/run-chaos-harness.sh"
check "harness starts the JVM with only the allowlisted environment" grep -qF 'env -i "${CHAOS_JVM_ENV[@]}"' "$ROOT/utils/run-chaos-harness.sh"
check "harness starts and stops the sampler" bash -c 'grep -q chaos_start_sampler "$1" && grep -q chaos_stop_sampler "$1"' _ "$ROOT/utils/run-chaos-harness.sh"
check "CI wrapper exports the evidence dir" grep -q 'CHAOS_EVIDENCE_DIR="${ROOT}/chaos-evidence"' "$ROOT/.gitlab/reliability/chaos_check.sh"
for f in .gitlab/reliability/.gitlab-ci.yml .gitlab/reliability/pr-child.gitlab-ci.yml; do
  check "$f uploads chaos-evidence/ in the chaos job" \
    bash -c 'awk "/chaos-results-/{f=1} f&&/chaos-evidence\//{ok=1} END{exit !ok}" "$1"' _ "$ROOT/$f"
done

echo "$((TESTS - FAILED))/$TESTS passed"
[ "$FAILED" -eq 0 ]
