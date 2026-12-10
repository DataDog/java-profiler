#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc
#
# Native-memory sampler for utils/run-chaos-harness.sh. Sourced, never executed.
# Appends RSS, cgroup memory and the NMT summary of the chaos JVM to a log file at a
# fixed interval, so a native-memory exhaustion leaves a trend behind.
#
# Env vars (all optional):
#   CHAOS_SAMPLE_INTERVAL   seconds between native-memory samples (default 30)
#   CHAOS_SAMPLE_JCMD       0 skips the jcmd NMT sample (RSS/cgroup only); default 1
#   CHAOS_PROC_ROOT / CHAOS_CGROUP_ROOT   /proc and /sys/fs/cgroup, overridable for tests

CHAOS_PROC_ROOT="${CHAOS_PROC_ROOT:-/proc}"
CHAOS_CGROUP_ROOT="${CHAOS_CGROUP_ROOT:-/sys/fs/cgroup}"

# One sample: RSS, cgroup memory and the NMT summary of <pid>, appended to <file>.
chaos_sample_native_memory_once() {
  local pid=$1 file=$2
  {
    echo "=== $(date -u +%Y-%m-%dT%H:%M:%SZ) pid=${pid}"
    grep -E '^(VmRSS|VmHWM|Threads):' "${CHAOS_PROC_ROOT}/${pid}/status" 2>/dev/null
    local f
    for f in memory.current memory.usage_in_bytes memory.max memory.limit_in_bytes; do
      [ -r "${CHAOS_CGROUP_ROOT}/${f}" ] && echo "cgroup ${f}=$(cat "${CHAOS_CGROUP_ROOT}/${f}")"
      [ -r "${CHAOS_CGROUP_ROOT}/memory/${f}" ] && echo "cgroup ${f}=$(cat "${CHAOS_CGROUP_ROOT}/memory/${f}")"
    done
    # jcmd attach can hang on a wedged JVM, so bound it.
    if [ "${CHAOS_SAMPLE_JCMD:-1}" = 0 ]; then
      echo "jcmd sampling disabled"
    elif command -v jcmd >/dev/null 2>&1; then
      timeout 20 jcmd "${pid}" VM.native_memory summary 2>&1 || echo "jcmd failed or timed out (rc=$?)"
    else
      echo "jcmd not available"
    fi
  } >> "${file}" 2>&1
}

# Sample until <parent-pid> exits. The harness wraps java in `timeout`, so the JVM is
# the parent's child when one exists, else the parent itself.
chaos_sampler_loop() {
  local parent=$1 file=$2 interval=$3 pid
  # Let `timeout` fork the JVM first, or the first sample targets `timeout` itself.
  sleep 1
  while kill -0 "${parent}" 2>/dev/null; do
    pid=$(pgrep -P "${parent}" 2>/dev/null | head -1)
    chaos_sample_native_memory_once "${pid:-${parent}}" "${file}"
    sleep "${interval}"
  done
}

# Start the sampler in the background; sets CHAOS_SAMPLER_PID.
chaos_start_sampler() {
  local parent=$1 file=$2
  mkdir -p "$(dirname "${file}")"
  # Detached from the harness's stdout/stderr so a straggling sleep or jcmd cannot hold the job log open.
  chaos_sampler_loop "${parent}" "${file}" "${CHAOS_SAMPLE_INTERVAL:-30}" >/dev/null 2>&1 &
  CHAOS_SAMPLER_PID=$!
}

chaos_stop_sampler() {
  [ -n "${CHAOS_SAMPLER_PID:-}" ] || return 0
  kill "${CHAOS_SAMPLER_PID}" 2>/dev/null
  pkill -P "${CHAOS_SAMPLER_PID}" 2>/dev/null
  { wait "${CHAOS_SAMPLER_PID}"; } 2>/dev/null
  CHAOS_SAMPLER_PID=
}
