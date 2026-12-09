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
  if "$@"; then pass; else fail "$description"; fi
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

# --- chaos_collect_crash_files ----------------------------------------------------------
src=$(new_dir); ev="$TEMP_DIR/ev1"
out=$(chaos_collect_crash_files "$ev" "$src" "" "$TEMP_DIR/missing" 2>&1)
check "no crash files: reported" grep -q 'no core, replay_pid' <<< "$out"
check "no crash files: evidence dir created and empty" [ -d "$ev" ] && [ -z "$(ls -A "$ev")" ]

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
check "core just under the cap is kept" [ -f "$ev/core.4242.gz" ] && [ ! -e "$ev/core.4242.skipped" ]

src1=$(new_dir); src2=$(new_dir); ev="$TEMP_DIR/ev5"
echo a > "$src1/replay_pid1.log"; echo b > "$src2/replay_pid2.log"
chaos_collect_crash_files "$ev" "$src1" "$src2" >/dev/null 2>&1
check "every search directory is scanned" [ -f "$ev/replay_pid1.log" ] && [ -f "$ev/replay_pid2.log" ]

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
NOJ="$TEMP_DIR/nojcmd"
mkdir -p "$NOJ"
for tool in date grep cat head wc tr sleep dirname basename mkdir kill pgrep bash; do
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

# --- wiring --------------------------------------------------------------------------------
check "harness sources the evidence helpers" grep -q 'chaos-evidence.sh' "$ROOT/utils/run-chaos-harness.sh"
check "harness collects crash files on failure" grep -q 'chaos_collect_crash_files' "$ROOT/utils/run-chaos-harness.sh"
check "harness starts and stops the sampler" bash -c 'grep -q chaos_start_sampler "$1" && grep -q chaos_stop_sampler "$1"' _ "$ROOT/utils/run-chaos-harness.sh"
check "CI wrapper exports the evidence dir" grep -q 'CHAOS_EVIDENCE_DIR="${ROOT}/chaos-evidence"' "$ROOT/.gitlab/reliability/chaos_check.sh"
for f in .gitlab/reliability/.gitlab-ci.yml .gitlab/reliability/pr-child.gitlab-ci.yml; do
  check "$f uploads chaos-evidence/ in the chaos job" \
    bash -c 'awk "/chaos-results-/{f=1} f&&/chaos-evidence\//{ok=1} END{exit !ok}" "$1"' _ "$ROOT/$f"
done

echo "$((TESTS - FAILED))/$TESTS passed"
[ "$FAILED" -eq 0 ]
