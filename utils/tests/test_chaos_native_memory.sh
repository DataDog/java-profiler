#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc

# Hermetic tests for utils/chaos-native-memory.sh (native-memory sampling) and for its
# wiring, and the crash-file uploads, in the chaos harness and the GitLab jobs.
# Run with: bash utils/tests/test_chaos_native_memory.sh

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
mkdir -p "$PROC" "$CGROUP" "$BIN"
cat > "$BIN/jcmd" <<'EOF2'
#!/usr/bin/env bash
if [ "${FAKE_JCMD_FAIL:-0}" = 1 ]; then echo "attach failed" >&2; exit 1; fi
jflags=""
while [ "${1#-J}" != "$1" ]; do jflags="$jflags $1"; shift; done
echo "Native Memory Tracking: pid=$1 $2 $3 jflags=$jflags"
EOF2
chmod +x "$BIN/jcmd"
if ! command -v timeout >/dev/null 2>&1; then
  printf '#!/usr/bin/env bash\nshift\nexec "$@"\n' > "$BIN/timeout"
  chmod +x "$BIN/timeout"
fi
export PATH="$BIN:$PATH"
export CHAOS_PROC_ROOT="$PROC" CHAOS_CGROUP_ROOT="$CGROUP"

# shellcheck source=utils/chaos-native-memory.sh
. "$ROOT/utils/chaos-native-memory.sh"

fails() { ! "$@" 2>/dev/null; }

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
check "jcmd runs with a capped heap" grep -q 'jflags=.*-J-Xmx32m' "$log"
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
check "sampler skips the sample when the parent has no child" wait_for 8 grep -sq "no JVM process under pid ${parent}" "$log"
check "skipped sample does not target the parent" fails grep -q "pid=${parent}" "$log"
sampler=$CHAOS_SAMPLER_PID
kill "$parent"; wait "$parent" 2>/dev/null
check "sampler exits on its own when the parent exits" wait_for 8 pid_gone "$sampler"
chaos_stop_sampler

bash -c 'sleep 60 & wait' 2>/dev/null &
parent=$!
wait_for 5 pgrep -P "$parent" >/dev/null
CHAOS_SAMPLE_INTERVAL=1 chaos_start_sampler "$parent" "$TEMP_DIR/loop3.log"
wait_for 8 sample_count "$TEMP_DIR/loop3.log" 1
chaos_stop_sampler 2> "$TEMP_DIR/stop2.err"
check "stopping a running sampler prints no job notice" [ ! -s "$TEMP_DIR/stop2.err" ]
pkill -P "$parent" 2>/dev/null; kill "$parent" 2>/dev/null; wait "$parent" 2>/dev/null

# --- chaos_wait_forwarding_signals ----------------------------------------------------------
bash -c 'exit 5' &
chaos_wait_forwarding_signals $!
check "wait returns the child's exit status" [ $? = 5 ]
check "wait removes its signal traps" [ -z "$(trap -p TERM)" ]

cat > "$TEMP_DIR/child.sh" <<'EOF2'
trap 'kill "$s" 2>/dev/null; touch "$1"; exit 7' TERM
touch "$2"
sleep 30 & s=$!
wait
EOF2
# TERM goes out only once the child has its trap (the ready file). One that lands before
# chaos_wait_forwarding_signals sets its trap is swallowed by the placeholder, so it is resent.
(
  trap ':' TERM
  bash "$TEMP_DIR/child.sh" "$TEMP_DIR/got-term" "$TEMP_DIR/child-ready" &
  chaos_wait_forwarding_signals $!
  echo "rc=$?" > "$TEMP_DIR/wait-rc"
) &
waiter=$!
wait_for 5 [ -f "$TEMP_DIR/child-ready" ]
for _ in $(seq 50); do
  [ -f "$TEMP_DIR/got-term" ] && break
  kill -TERM "$waiter" 2>/dev/null
  sleep 0.1
done
wait "$waiter"
check "TERM to the waiting shell is forwarded to the child" [ -f "$TEMP_DIR/got-term" ]
check "wait goes on after the signal and returns the child's status" grep -qx 'rc=7' "$TEMP_DIR/wait-rc"

# --- wiring --------------------------------------------------------------------------------
H="$ROOT/utils/run-chaos-harness.sh"
check "harness sources the sampler" grep -q '\. "${HERE}/chaos-native-memory.sh"' "$H"
check "harness replaces the previous sample log" grep -q 'rm -f "${NATIVE_MEMORY_LOG}"' "$H"
check "harness samples the JVM into the log" grep -q 'chaos_start_sampler "${CHAOS_TIMEOUT_PID}" "${NATIVE_MEMORY_LOG}"' "$H"
check "harness stops the sampler" grep -q '^chaos_stop_sampler$' "$H"
check "harness waits for the JVM with signal forwarding" grep -q '^chaos_wait_forwarding_signals "${CHAOS_TIMEOUT_PID}"$' "$H"
check "CI wrapper writes the sample log into the project dir" grep -q 'CHAOS_NATIVE_MEMORY_LOG="${ROOT}/native-memory.log"' "$ROOT/.gitlab/reliability/chaos_check.sh"
for f in .gitlab/reliability/.gitlab-ci.yml .gitlab/reliability/pr-child.gitlab-ci.yml; do
  for path in native-memory.log 'hs_*_pid*.jfr' 'replay_pid*.log'; do
    check "$f uploads $path in the chaos job" \
      awk -v p="- $path" '/chaos-results-/{f=1} {sub(/^ +/, "")} f && $0 == p {ok=1} END{exit !ok}' "$ROOT/$f"
  done
done

echo "$((TESTS - FAILED))/$TESTS passed"
[ "$FAILED" -eq 0 ]
