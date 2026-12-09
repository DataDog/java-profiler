#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc
#
# Crash-evidence helpers for utils/run-chaos-harness.sh. Sourced, never executed.
# Collects cores and JVM crash side files, and samples native memory of the
# chaos JVM. Everything lands in one evidence directory the CI job uploads.
#
# Env vars (all optional):
#   CHAOS_SAMPLE_INTERVAL   seconds between native-memory samples (default 30)
#   CHAOS_CORE_MAX_MB       cap for one compressed core, in MiB (default 512)
#   CHAOS_SAMPLE_JCMD       0 skips the jcmd NMT sample (RSS/cgroup only); default 1
#   CHAOS_NEWER_THAN        file; only crash files newer than it are collected
#   CHAOS_PROC_ROOT / CHAOS_CGROUP_ROOT   /proc and /sys/fs/cgroup, overridable for tests

CHAOS_PROC_ROOT="${CHAOS_PROC_ROOT:-/proc}"
CHAOS_CGROUP_ROOT="${CHAOS_CGROUP_ROOT:-/sys/fs/cgroup}"

# Raise the core limit and log the settings that decide whether a core can exist.
# `ulimit -c unlimited` also raises the hard limit, which only root can do; otherwise
# raise the soft limit to the hard limit.
chaos_log_core_settings() {
  ulimit -c unlimited 2>/dev/null || ulimit -Sc "$(ulimit -Hc)" 2>/dev/null \
    || echo "core: could not raise the soft 'ulimit -c' to the hard limit ($(ulimit -Hc))"
  echo "core: ulimit -c=$(ulimit -c) core_pattern=$(cat "${CHAOS_PROC_ROOT}/sys/kernel/core_pattern" 2>/dev/null || echo unknown)"
}

# Empty <dir> for a new run and stamp the run start in <dir>/.run-start. A non-empty
# directory without that stamp was not written by this harness, so it is left untouched.
chaos_prepare_evidence_dir() {
  local dir=$1
  if [ -e "${dir}" ] && [ ! -e "${dir}/.run-start" ]; then
    if [ ! -d "${dir}" ]; then
      echo "FAIL:evidence dir ${dir} exists and is not a directory; not removing it" >&2
      return 1
    fi
    if [ -n "$(ls -A "${dir}")" ]; then
      echo "FAIL:evidence dir ${dir} is not empty and has no .run-start stamp; not clearing it" >&2
      return 1
    fi
  fi
  rm -rf "${dir}" && mkdir -p "${dir}" && touch "${dir}/.run-start"
}

# Set CHAOS_JVM_ENV to NAME=value for each exported variable the chaos JVM needs: the
# allocator, locale, Java and loader settings. A JVM core holds its environment, so CI
# job variables (tokens, credentials) must not reach the JVM.
chaos_jvm_env() {
  CHAOS_JVM_ENV=()
  local name
  for name in $(compgen -e); do
    case "${name}" in
      PATH|HOME|USER|LANG|TZ|TMPDIR|JAVA_HOME|JAVA_TOOL_OPTIONS|JDK_JAVA_OPTIONS|_JAVA_OPTIONS|\
      LD_PRELOAD|LD_LIBRARY_PATH|GLIBC_TUNABLES|LC_*|MALLOC_*|TCMALLOC_*)
        CHAOS_JVM_ENV+=("${name}=${!name}") ;;
    esac
  done
}

# Print the directory of an absolute core_pattern, nothing for a pipe or relative pattern.
chaos_core_pattern_dir() {
  local pattern
  pattern=$(cat "${CHAOS_PROC_ROOT}/sys/kernel/core_pattern" 2>/dev/null)
  case "${pattern}" in
    /*) dirname "${pattern}" ;;
  esac
}

# Gzip a core into the evidence dir. A core whose compressed size exceeds the cap
# is dropped and replaced by a .skipped note, so artifact size stays bounded.
chaos_store_core() {
  local core=$1 evidence_dir=$2
  local cap=$(( ${CHAOS_CORE_MAX_MB:-512} * 1024 * 1024 ))
  local out
  out="${evidence_dir}/$(basename "${core}").gz"
  # head -c cap+1 stops the compressor early, so an oversized core never fills the disk.
  gzip -1 -c "${core}" 2>/dev/null | head -c $(( cap + 1 )) > "${out}"
  local rc=${PIPESTATUS[0]} head_rc=${PIPESTATUS[1]}
  # A failed write (disk full, file-size limit) leaves a truncated archive.
  if [ "${head_rc}" != 0 ]; then
    rm -f "${out}"
    echo "core: could not write ${out} (head rc=${head_rc}); not uploaded"
    return
  fi
  local size
  size=$(wc -c < "${out}" | tr -d ' ')
  # head stops early only at cap+1 bytes, so gzip's SIGPIPE (rc 141) implies size > cap.
  if [ "${size}" -le "${cap}" ] && [ "${rc}" != 0 ]; then
    rm -f "${out}"
    echo "core: ${core} unreadable (gzip rc=${rc}); not uploaded"
  elif [ "${size}" -gt "${cap}" ]; then
    rm -f "${out}"
    echo "core ${core} (raw $(wc -c < "${core}" | tr -d ' ') bytes) exceeds ${CHAOS_CORE_MAX_MB:-512} MiB compressed; not uploaded" \
      > "${evidence_dir}/$(basename "${core}").skipped"
    echo "core: ${core} skipped (over cap)"
  else
    echo "core: stored ${out} (${size} bytes)"
  fi
}

# True unless CHAOS_NEWER_THAN names a file that <path> is not newer than, so cores
# left by an earlier job in a shared directory are not attributed to this run.
chaos_is_current() {
  [ -z "${CHAOS_NEWER_THAN:-}" ] || [ ! -e "${CHAOS_NEWER_THAN}" ] || [ "$1" -nt "${CHAOS_NEWER_THAN}" ]
}

# Copy cores, replay_pid*.log and hs_err_pid*.jfr from the given directories.
# Usage: chaos_collect_crash_files <evidence-dir> <search-dir>...
chaos_collect_crash_files() {
  local evidence_dir=$1
  shift
  mkdir -p "${evidence_dir}"
  local dir f found=0 seen=" "
  for dir in "$@"; do
    if [ -z "${dir}" ] || [ ! -d "${dir}" ]; then continue; fi
    # Callers pass overlapping directories (cwd, error-file dir); scan each once.
    dir=$(CDPATH='' cd -- "${dir}" >/dev/null && pwd -P)
    case "${seen}" in *" ${dir} "*) continue ;; esac
    seen="${seen}${dir} "
    for f in "${dir}"/core "${dir}"/core.* "${dir}"/core_*; do
      [ -f "${f}" ] || continue
      chaos_is_current "${f}" || continue
      found=1
      chaos_store_core "${f}" "${evidence_dir}"
    done
    for f in "${dir}"/replay_pid*.log "${dir}"/hs_err_pid*.jfr; do
      [ -f "${f}" ] || continue
      chaos_is_current "${f}" || continue
      found=1
      cp "${f}" "${evidence_dir}/" && echo "crash file: copied ${f}"
    done
  done
  [ "${found}" = 1 ] || echo "crash files: no core, replay_pid*.log or hs_err_pid*.jfr found in $*"
}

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
