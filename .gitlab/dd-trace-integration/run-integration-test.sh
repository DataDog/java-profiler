#!/bin/bash
# Copyright 2026, Datadog, Inc.

set -euo pipefail

# run-integration-test.sh - Simplified integration tests for profiler
#
# This script runs self-contained integration tests without building dd-trace-java.
# It tests the patched dd-java-agent with both profiler-only and tracer+profiler scenarios.
#
# Expected environment variables:
# - LIBC_VARIANT: glibc or musl
# - ARCH: x64 or arm64
# - JVM_TYPE: hotspot or openj9
# - JAVA_VERSION: 8, 11, 17, 21, 25
#
# Optional:
# - CI_PROJECT_DIR: Project root (auto-detected if not set)
# - JAVA_HOME: Java installation (must be set)
# - TEST_DURATION: Test duration in seconds (default: 60)

# ========================================
# Configuration
# ========================================

# Use CI_PROJECT_DIR if available, otherwise calculate from script location
if [ -n "${CI_PROJECT_DIR:-}" ]; then
  PROJECT_ROOT="${CI_PROJECT_DIR}"
else
  HERE=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" &> /dev/null && pwd)
  PROJECT_ROOT="${HERE}/../.."
fi

# Test configuration
TEST_DURATION="${TEST_DURATION:-60}"
TEST_THREADS=4
CPU_ITERATIONS=10000
ALLOC_RATE=1000
# Must match -Ddd.profiling.upload.period below: the expected window count is
# derived from it.
UPLOAD_PERIOD=10
VALIDATION_FAILURES=0
SCENARIO1_FAILED=0
SCENARIO2_FAILED=0

# Colors for output
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
NC='\033[0m' # No Color

function log_info() {
  echo -e "${GREEN}[INFO]${NC} $*"
}

# union_jfr <dir> <out-file> — concatenate every non-empty .jfr snapshot
# under <dir>, oldest first, into <out-file>; prints the number of
# concatenated files (0 for a missing or empty directory, without failing a
# set -e caller). Mtime order because each chunk carries its own start time
# and readers take chunks in file order; -ot selection sort stays portable
# where `sort -z` and `find -printf` are not (busybox, macOS). Dumps are one
# upload period apart, so the 1-second mtime granularity of -ot on bash 3.2
# cannot reorder them. A 0-byte snapshot is a broken dump: it adds nothing to
# the union and must not count as a window — min_windows already budgets a
# lost window through its two-window subtraction.
union_jfr() {
  local dir="$1" out="$2" f i j tmp count=0
  local enumeration_complete=false
  local -a files=()
  # An absent dump directory must stay survivable: a missing <dir> never
  # runs find (the guard short-circuits) and a dangling symlink is walked
  # by find with no records — either way only the marker reaches the loop,
  # the function exits 0, and a count of 0 drives the caller's not-found
  # branch. A find that fails mid-walk after printing some paths would
  # otherwise validate a partial listing and could pass the window gate
  # over snapshots it did not see, so the marker is emitted when — and only
  # when — find ran to completion: no marker means an incomplete listing
  # and the caller fails instead of validating what was printed.
  while IFS= read -r -d '' f; do
    if [ -z "${f}" ]; then
      enumeration_complete=true
      break
    fi
    if [ -s "${f}" ]; then
      files+=("${f}")
    else
      echo "union_jfr: skipping empty snapshot: ${f}" >&2
    fi
  done < <(
    if [[ ! -e "${dir}" && ! -L "${dir}" ]] || find "${dir}" -name '*.jfr' -type f -print0 2>/dev/null; then
      printf '\0'
    fi
  )
  if [ "${enumeration_complete}" != true ]; then
    printf 'union_jfr: incomplete snapshot listing: %s\n' "${dir}" >&2
    return 1
  fi
  count=${#files[@]}
  # ~TEST_DURATION/UPLOAD_PERIOD files, so O(N^2) selection sort is cheap.
  for ((i = 0; i < count; i++)); do
    for ((j = i + 1; j < count; j++)); do
      if [[ "${files[j]}" -ot "${files[i]}" ]]; then
        tmp="${files[i]}"; files[i]="${files[j]}"; files[j]="$tmp"
      fi
    done
  done
  # A failed truncate or read must fail the caller: printf would report the
  # full count over a truncated union and pass the window gate. Errexit is
  # not in force inside the command substitution, so each write guards itself.
  : > "${out}" || return 1
  # Guarded by count so an empty array never expands under set -u on bash 3.2.
  if [ "${count}" -gt 0 ]; then
    for f in "${files[@]}"; do
      cat "${f}" >> "${out}" || return 1
    done
  fi
  printf '%d\n' "${count}"
}

function log_warn() {
  echo -e "${YELLOW}[WARN]${NC} $*"
}

function log_error() {
  echo -e "${RED}[ERROR]${NC} $*"
}

# ========================================
# Validate Environment
# ========================================
echo "=== Integration Test Configuration ==="
echo "LIBC_VARIANT=${LIBC_VARIANT:-<not set>}"
echo "ARCH=${ARCH:-<not set>}"
echo "JVM_TYPE=${JVM_TYPE:-<not set>}"
echo "JAVA_VERSION=${JAVA_VERSION:-<not set>}"
echo "JAVA_HOME=${JAVA_HOME:-<not set>}"
echo "TEST_DURATION=${TEST_DURATION}"
echo ""

# Validate required variables
if [ -z "${LIBC_VARIANT:-}" ] || [ -z "${ARCH:-}" ] || [ -z "${JVM_TYPE:-}" ] || [ -z "${JAVA_VERSION:-}" ]; then
  log_error "Missing required environment variables"
  log_error "Required: LIBC_VARIANT, ARCH, JVM_TYPE, JAVA_VERSION"
  exit 1
fi

# require_component <name> <value> — the dump directories are rm -rf targets
# built from env components, so a value must be a plain filename fragment:
# no path separator and no empty string.
require_component() {
  if ! [[ "$2" =~ ^[A-Za-z0-9._-]+$ ]]; then
    log_error "Invalid $1: '$2' (must match [A-Za-z0-9._-]+)"
    exit 2
  fi
}
require_component LIBC_VARIANT "${LIBC_VARIANT}"
require_component ARCH "${ARCH}"
require_component JVM_TYPE "${JVM_TYPE}"
require_component JAVA_VERSION "${JAVA_VERSION}"

# min_windows divides by UPLOAD_PERIOD and the log line interpolates the
# value, so a non-numeric duration must fail before any setup runs, not
# become a silent zero later.
case "${TEST_DURATION}" in
  ''|*[!0-9]*)
    log_error "TEST_DURATION must be a number of seconds, got: '${TEST_DURATION}'"
    exit 2
    ;;
esac

# Validate JAVA_HOME
if [ -z "${JAVA_HOME:-}" ]; then
  log_error "JAVA_HOME not set"
  exit 1
fi

if [ ! -x "${JAVA_HOME}/bin/java" ]; then
  log_error "Java not found at: ${JAVA_HOME}/bin/java"
  exit 1
fi

if [ ! -x "${JAVA_HOME}/bin/javac" ]; then
  log_error "javac not found at: ${JAVA_HOME}/bin/javac"
  exit 1
fi

# ========================================
# System Diagnostics Functions
# ========================================

collect_system_metrics() {
  local phase="$1"  # start|mid|end
  local output="${RESULTS_DIR}/diagnostics/system-metrics-${phase}.json"

  mkdir -p "${RESULTS_DIR}/diagnostics"

  # Collect metrics
  local cpu_count=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo "1")
  local cpu_quota=$(cat /sys/fs/cgroup/cpu/cpu.cfs_quota_us 2>/dev/null || echo "-1")
  local cpu_period=$(cat /sys/fs/cgroup/cpu/cpu.cfs_period_us 2>/dev/null || echo "-1")
  local load_avg=$(command -v uptime >/dev/null 2>&1 && uptime | awk -F'load average:' '{print $2}' | xargs || echo "unavailable")
  local container=$(test -f /.dockerenv && echo "true" || echo "false")

  # Parse throttling stats
  local throttle_stats=$(cat /sys/fs/cgroup/cpu/cpu.stat 2>/dev/null || echo "")
  local nr_periods=$(echo "$throttle_stats" | grep nr_periods | awk '{print $2}')
  local nr_throttled=$(echo "$throttle_stats" | grep nr_throttled | awk '{print $2}')
  local throttled_time=$(echo "$throttle_stats" | grep throttled_time | awk '{print $2}')

  # Calculate throttle percentage
  local throttle_pct=0
  if [ -n "$nr_periods" ] && [ "$nr_periods" -gt 0 ] && [ "$cpu_period" -gt 0 ]; then
    throttle_pct=$(awk "BEGIN {printf \"%.2f\", ($throttled_time / ($nr_periods * $cpu_period)) * 100}")
  fi

  # Write JSON
  cat > "$output" <<EOF
{
  "timestamp": "$(date -Iseconds 2>/dev/null || date +%Y-%m-%dT%H:%M:%S%z)",
  "phase": "$phase",
  "cpu_count": $cpu_count,
  "cpu_quota": $cpu_quota,
  "cpu_period": $cpu_period,
  "load_average": "$load_avg",
  "container": $container,
  "throttling": {
    "nr_periods": ${nr_periods:-0},
    "nr_throttled": ${nr_throttled:-0},
    "throttled_time_ns": ${throttled_time:-0},
    "percentage": $throttle_pct
  }
}
EOF

  log_info "System metrics collected ($phase): CPU=$cpu_count, Throttled=${throttle_pct}%"
}

start_cpu_monitor() {
  # Background process sampling CPU count every 5s
  local monitor_file="${RESULTS_DIR}/diagnostics/cpu-timeline.log"
  mkdir -p "${RESULTS_DIR}/diagnostics"

  (
    while true; do
      local cpu_now=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo "1")
      echo "$(date +%s) $cpu_now" >> "$monitor_file"
      sleep 5
    done
  ) &

  echo $! > "${RESULTS_DIR}/diagnostics/monitor.pid"
  log_info "CPU monitor started (PID: $!)"
}

stop_cpu_monitor() {
  local pid_file="${RESULTS_DIR}/diagnostics/monitor.pid"
  if [ -f "$pid_file" ]; then
    local monitor_pid=$(cat "$pid_file")
    kill "$monitor_pid" 2>/dev/null || true
    rm "$pid_file"
    log_info "CPU monitor stopped"
  fi
}

generate_diagnostics_summary() {
  local output="${RESULTS_DIR}/diagnostics/summary.txt"

  # Analyze CPU timeline for changes
  local cpu_changes=$(awk '{print $2}' "${RESULTS_DIR}/diagnostics/cpu-timeline.log" | sort -u | wc -l)
  local cpu_min=$(awk '{print $2}' "${RESULTS_DIR}/diagnostics/cpu-timeline.log" | sort -n | head -1)
  local cpu_max=$(awk '{print $2}' "${RESULTS_DIR}/diagnostics/cpu-timeline.log" | sort -n | tail -1)

  # Extract throttling from end metrics
  local throttle_pct=$(grep '"percentage"' "${RESULTS_DIR}/diagnostics/system-metrics-end.json" | awk -F': ' '{print $2}' | tr -d ',')

  cat > "$output" <<EOF
=== System Diagnostics Summary ===
CPU Range: ${cpu_min} - ${cpu_max} cores
CPU Changes: ${cpu_changes} unique values
Throttling: ${throttle_pct}%
Container: $(grep '"container"' "${RESULTS_DIR}/diagnostics/system-metrics-start.json" | awk -F': ' '{print $2}' | tr -d ',')
EOF

  log_info "Diagnostics summary generated"
}

# Create results directory
RESULTS_DIR="${PROJECT_ROOT}/integration-test-results/${LIBC_VARIANT}-${ARCH}-${JVM_TYPE}-jdk${JAVA_VERSION}"
mkdir -p "${RESULTS_DIR}"
CONFIG_NAME="${LIBC_VARIANT}-${ARCH}-${JVM_TYPE}-jdk${JAVA_VERSION}"

# A rerun in a reused container or checkout must not publish the previous
# invocation's verdicts: collect_artifacts copies every log under
# /tmp/jfr-validation on exit, and a rerun that aborts before a validator
# writes its log (union write failure, zero windows, any early exit) would
# otherwise re-publish the stale pass, which the gate reads as this run's
# result. Clear this cell's verdict logs and both scenario unions up front
# so an aborted rerun leaves no log and the always-on artifact upload ships
# no earlier run's union (each scenario clears its dump directory at
# its own start).
rm -f "/tmp/jfr-validation/profiler-only-${CONFIG_NAME}.log" \
      "/tmp/jfr-validation/tracer-profiler-${CONFIG_NAME}.log" \
      "${RESULTS_DIR}/profiler-only-${CONFIG_NAME}.log" \
      "${RESULTS_DIR}/tracer-profiler-${CONFIG_NAME}.log" \
      "${RESULTS_DIR}/profiler-only-${CONFIG_NAME}.union.jfr" \
      "${RESULTS_DIR}/tracer-profiler-${CONFIG_NAME}.union.jfr"

log_info "Results directory: ${RESULTS_DIR}"
log_info "Java version:"
"${JAVA_HOME}/bin/java" -version 2>&1 | head -3 || true

# ========================================
# Install Prerequisites
# ========================================
echo ""
log_info "Installing prerequisites (jbang for JFR validation)..."

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [ -f "${SCRIPT_DIR}/install-prerequisites.sh" ]; then
  source "${SCRIPT_DIR}/install-prerequisites.sh"
else
  log_warn "install-prerequisites.sh not found, skipping"
fi

# Ensure jbang is in PATH
export PATH="$HOME/.jbang/bin:$PATH"

# Verify jbang is available
if ! command -v jbang &> /dev/null; then
  log_error "jbang not found after installation"
  log_error "JFR validation will not work"
  exit 1
fi

log_info "jbang version: $(jbang version 2>&1 | head -1 || true)"

# ========================================
# Artifact Collection on Exit
# ========================================
function collect_artifacts() {
  log_info "Collecting artifacts..."

  # Copy JFR recordings from dump directories
  find /tmp -type d -name 'jfr-*' -exec sh -c 'cp "$0"/*.jfr "${1}/" 2>/dev/null || true' {} "${RESULTS_DIR}" \; 2>/dev/null || true

  # Copy agent logs
  find /tmp -maxdepth 1 -name '*-agent.log' -exec cp {} "${RESULTS_DIR}/" \; 2>/dev/null || true

  # Copy HotSpot JVM crash dumps
  find /tmp -maxdepth 1 -name 'hs_err*' -exec cp {} "${RESULTS_DIR}/" \; 2>/dev/null || true
  find . -maxdepth 1 -name 'hs_err*' -exec cp {} "${RESULTS_DIR}/" \; 2>/dev/null || true

  # Copy OpenJ9 crash dumps
  find /tmp -maxdepth 1 -name 'javacore*.txt' -exec cp {} "${RESULTS_DIR}/" \; 2>/dev/null || true
  find /tmp -maxdepth 1 -name 'Snap*.trc' -exec cp {} "${RESULTS_DIR}/" \; 2>/dev/null || true
  find /tmp -maxdepth 1 -name 'jitdump*' -exec cp {} "${RESULTS_DIR}/" \; 2>/dev/null || true
  find /tmp -maxdepth 1 -name 'core.*' -exec cp {} "${RESULTS_DIR}/" \; 2>/dev/null || true
  find . -maxdepth 1 -name 'javacore*.txt' -exec cp {} "${RESULTS_DIR}/" \; 2>/dev/null || true
  find . -maxdepth 1 -name 'Snap*.trc' -exec cp {} "${RESULTS_DIR}/" \; 2>/dev/null || true

  # Copy validation reports
  find /tmp/jfr-validation -name '*.log' -exec cp {} "${RESULTS_DIR}/" \; 2>/dev/null || true

  # Copy any test output logs
  find /tmp -maxdepth 1 -name 'test-*.log' -exec cp {} "${RESULTS_DIR}/" \; 2>/dev/null || true

  log_info "Artifacts collected to: ${RESULTS_DIR}"
}

trap collect_artifacts EXIT

# ========================================
# Calculate Threshold Multiplier
# ========================================
# Base multiplier is 1.0, adjusted for platform and JVM type

THRESHOLD_MULTIPLIER=1.0

# Platform adjustments
case "${ARCH}-${LIBC_VARIANT}" in
  x64-glibc)
    PLATFORM_MULT=1.0
    ;;
  x64-musl)
    PLATFORM_MULT=1.0
    ;;
  arm64-glibc)
    PLATFORM_MULT=0.8
    ;;
  arm64-musl)
    PLATFORM_MULT=0.8
    ;;
  *)
    log_warn "Unknown platform: ${ARCH}-${LIBC_VARIANT}, using default multiplier"
    PLATFORM_MULT=1.0
    ;;
esac

# JVM type adjustments
case "${JVM_TYPE}" in
  hotspot)
    JVM_MULT=1.0
    ;;
  openj9)
    JVM_MULT=0.5  # OpenJ9 typically produces fewer samples
    ;;
  *)
    log_warn "Unknown JVM type: ${JVM_TYPE}, using default multiplier"
    JVM_MULT=1.0
    ;;
esac

# Extra adjustment for musl libc (Docker-on-runner with significant overhead)
LIBC_MULT=1.0
if [ "${LIBC_VARIANT}" = "musl" ]; then
  LIBC_MULT=0.25
fi

# Calculate final multiplier
THRESHOLD_MULTIPLIER=$(awk "BEGIN {print ${PLATFORM_MULT} * ${JVM_MULT} * ${LIBC_MULT}}")

log_info "Threshold multiplier: ${THRESHOLD_MULTIPLIER} (platform=${PLATFORM_MULT}, jvm=${JVM_MULT}, libc=${LIBC_MULT})"

# min_windows <duration> <period> — the guaranteed dump count for a run of
# <duration> seconds at one snapshot per <period>. The recording start is not
# phase-locked to the app's duration clock: the JDK-8 startup delay of up to
# one upload period and the shutdown race together can cost two windows (an
# arm64 hotspot-8 run delivered duration/period - 2 with a healthy profiler),
# so <duration>/<period> - 2 bounds every phase. The floor of 1 keeps the
# count well-defined for a duration below three periods.
min_windows() {
  # 10# forces base 10: a leading-zero TEST_DURATION (08, 09) is otherwise
  # parsed as octal and aborts the arithmetic.
  local n=$(( 10#$1 / $2 - 2 ))
  if [ "${n}" -lt 1 ]; then
    n=1
  fi
  printf '%d\n' "${n}"
}

# now_ns — current epoch time in nanoseconds. GNU date prints %N natively;
# non-GNU date (busybox, macOS) prints a literal N, which degrades to whole
# seconds — the recency grace is measured in tens of seconds, so a
# one-second anchor is precise enough for the cutoff arithmetic.
now_ns() {
  local t
  t=$(date +%s%N)
  case "${t}" in (*N) t="$(date +%s)000000000" ;; esac
  printf '%s\n' "${t}"
}

MIN_WINDOWS=$(min_windows "${TEST_DURATION}" "${UPLOAD_PERIOD}")
# The sample floor must budget the same coverage the window gate guarantees
# (two lost windows): scaling it on the full TEST_DURATION would demand more
# samples than a union at the window floor can hold.
MIN_EXEC_DURATION=$((MIN_WINDOWS * UPLOAD_PERIOD))
# The recency gate tolerates one isolated sparse window at the end of the
# run: its grace is the same two-upload-period subtraction the window floor
# budgets, so the budgeted shutdown-window loss cannot flake it while a
# sampling stop that never resumed still fails (nothing lands after it).
RECENT_WINDOW_GRACE=$((2 * UPLOAD_PERIOD))

log_info "Expected upload windows: >=${MIN_WINDOWS} (${TEST_DURATION}s at ${UPLOAD_PERIOD}s each, minus two for the unaligned start and shutdown slip)"
log_info "Sample-floor budget: ${MIN_EXEC_DURATION}s of guaranteed union coverage"

# ========================================
# Find Patched Agent
# ========================================
log_info "Locating patched dd-java-agent..."

PATCHED_AGENT="${PROJECT_ROOT}/dd-java-agent-patched.jar"

if [ ! -f "${PATCHED_AGENT}" ]; then
  log_error "Patched agent not found: ${PATCHED_AGENT}"
  log_error "Expected artifact from prepare-patched-agent job"
  exit 1
fi

log_info "Patched agent: ${PATCHED_AGENT}"
log_info "Agent size: $(du -h "${PATCHED_AGENT}" | cut -f1)"

# Verify ddprof is actually in the patched agent
log_info "Verifying ddprof presence in patched agent..."
NATIVE_LIBS=$(unzip -l "${PATCHED_AGENT}" | grep -c "shared/META-INF/native-libs/.*\.so$" || echo "0")
CLASSDATA=$(unzip -l "${PATCHED_AGENT}" | grep -c "shared/.*\.classdata$" || echo "0")
log_info "  - Native libraries: ${NATIVE_LIBS}"
log_info "  - Classdata files: ${CLASSDATA}"

if [ "${NATIVE_LIBS}" -eq 0 ]; then
  log_error "No ddprof native libraries found in patched agent!"
  log_error "Patching may have failed"
  exit 1
fi

# ========================================
# Compile Test Application
# ========================================
log_info "Compiling test application..."

TEST_APP_SRC="${PROJECT_ROOT}/.gitlab/test-apps/ProfilerTestApp.java"
TEST_APP_DIR="/tmp/test-app-$$"

if [ ! -f "${TEST_APP_SRC}" ]; then
  log_error "Test app not found: ${TEST_APP_SRC}"
  exit 1
fi

mkdir -p "${TEST_APP_DIR}"
cp "${TEST_APP_SRC}" "${TEST_APP_DIR}/"

cd "${TEST_APP_DIR}"

if ! "${JAVA_HOME}/bin/javac" ProfilerTestApp.java 2>&1; then
  log_error "Test app compilation failed"
  exit 1
fi

log_info "✓ Test application compiled successfully"

# ========================================
# Run Scenario 1: Profiler-Only
# ========================================
echo ""
echo "========================================"
echo "  Scenario 1: Profiler-Only"
echo "========================================"
echo ""

SCENARIO1_JFR_DIR="/tmp/jfr-profiler-only-${LIBC_VARIANT}-${ARCH}-${JVM_TYPE}-jdk${JAVA_VERSION}"
SCENARIO1_LOG="/tmp/profiler-only-agent.log"

# The dump path is a fixed /tmp location, so a re-run in the same container
# would otherwise mix a previous run's windows into the union. The guard keeps
# env-derived components from turning that cleanup into an arbitrary delete.
if [[ "${SCENARIO1_JFR_DIR}" != /tmp/jfr-profiler-only-* || "${SCENARIO1_JFR_DIR}" == *..* ]]; then
  log_error "Dump path must stay a fixed /tmp location, refusing: ${SCENARIO1_JFR_DIR}"
  exit 1
fi
rm -rf "${SCENARIO1_JFR_DIR}"
mkdir -p "${SCENARIO1_JFR_DIR}"

# Collect system metrics at test start
collect_system_metrics "start"
start_cpu_monitor

log_info "Running profiler-only test (${TEST_DURATION}s)..."
log_info "JFR dump directory: ${SCENARIO1_JFR_DIR}"
log_info "Log output: ${SCENARIO1_LOG}"

# Log Java version details for debugging allocation profiling
log_info "Java version details:"
"${JAVA_HOME}/bin/java" -XshowSettings:properties -version 2>&1 | grep -E "java\.(version|vendor|runtime|vm)" || true
echo ""

# Run test with profiler-only configuration
"${JAVA_HOME}/bin/java" \
  -javaagent:"${PATCHED_AGENT}" \
  -Ddd.profiling.enabled=true \
  -Ddd.profiling.ddprof.enabled=true \
  -Ddd.trace.enabled=false \
  -Ddd.profiling.start-delay=0 \
  -Ddd.profiling.start-force-first=true \
  -Ddd.profiling.upload.period=${UPLOAD_PERIOD} \
  -Ddd.profiling.debug.dump_path="${SCENARIO1_JFR_DIR}" \
  -Ddd.service.name=profiler-integration-test \
  -Ddd.trace.startup.logs=true \
  -Ddatadog.slf4j.simpleLogger.defaultLogLevel=debug \
  -cp . ProfilerTestApp \
    --duration "${TEST_DURATION}" \
    --threads "${TEST_THREADS}" \
    --cpu-iterations "${CPU_ITERATIONS}" \
    --alloc-rate "${ALLOC_RATE}" \
  > "${SCENARIO1_LOG}" 2>&1
# Anchor the recency cutoff at the end of the app phase, before any artifact
# work: validation happens later, but the cutoff must describe the run, not
# the moment of validation.
SCENARIO1_END_NS=$(now_ns)

# Show agent startup logs
log_info "Agent startup log (first 100 lines):"
head -100 "${SCENARIO1_LOG}"

log_info "✓ Profiler-only test completed"

# Collect mid-test system metrics
collect_system_metrics "mid"

# Collect the run's upload windows (see union_jfr): each debug dump holds one
# upload period's chunk, so the union is a non-overlapping sum and the
# duration-scaled thresholds below apply to that sum, not one window.
log_info "Collecting JFR upload windows in ${SCENARIO1_JFR_DIR}..."

SCENARIO1_JFR="${RESULTS_DIR}/profiler-only-${CONFIG_NAME}.union.jfr"
SCENARIO1_WINDOWS=$(union_jfr "${SCENARIO1_JFR_DIR}" "${SCENARIO1_JFR}")

if [ "${SCENARIO1_WINDOWS}" -eq 0 ]; then
  # Early aborts before validation (no JFR, recording too small) still skip
  # scenario 2; the cell then has no log and gates fail-closed as "without a
  # result". Only validation failures continue to scenario 2.
  log_error "No JFR snapshots found in: ${SCENARIO1_JFR_DIR}"
  ls -la "${SCENARIO1_JFR_DIR}" || true
  exit 1
fi

log_info "Concatenated ${SCENARIO1_WINDOWS} upload window(s) into ${SCENARIO1_JFR}"

JFR_SIZE=$(stat -f%z "${SCENARIO1_JFR}" 2>/dev/null || stat -c%s "${SCENARIO1_JFR}" 2>/dev/null)
log_info "JFR recording size: ${JFR_SIZE} bytes"

# The union's size must hold up per window: one non-trivial window must not
# pass a check the single newest dump used to satisfy.
if [ "${JFR_SIZE}" -lt $(( 1024 * SCENARIO1_WINDOWS )) ]; then
  log_error "JFR recording is too small (< 1KB per upload window on average)"
  exit 1
fi

# A window count below the minimum means the profiler or its uploader stopped
# mid-run; report it as a validation failure through the same log format the
# conformance validator writes, so the gate reads one format.
VALIDATION_LOG="/tmp/jfr-validation/profiler-only-${CONFIG_NAME}.log"
mkdir -p /tmp/jfr-validation

if [ "${SCENARIO1_WINDOWS}" -lt "${MIN_WINDOWS}" ]; then
  log_error "Insufficient upload windows: ${SCENARIO1_WINDOWS} found, expected >= ${MIN_WINDOWS}"
  VALIDATION_EXIT=1
  {
    echo "VALIDATION_STARTED: $(date -u +"%Y-%m-%dT%H:%M:%SZ")"
    echo "Configuration: ddprof=true, tracer=false, duration=${TEST_DURATION}s"
    echo "Platform: arch=${ARCH}, libc=${LIBC_VARIANT}, jvm-type=${JVM_TYPE}"
    echo "JFR file: ${SCENARIO1_JFR}"
    echo "Profile: ddprof_only"
    echo "---"
    echo "VALIDATION_FAILED: ${SCENARIO1_WINDOWS} upload window(s) found, expected >= ${MIN_WINDOWS} (${TEST_DURATION}s at ${UPLOAD_PERIOD}s per window)"
  } > "${VALIDATION_LOG}"
else
  log_info "Running conformance-based JFR validation..."

  # Use conformance wrapper with explicit configuration flags
  # Since we're using the patched agent with ddprof, ddprof is enabled by default
  set +e
  "${PROJECT_ROOT}/test-validation/validate-jfr-conformance.sh" \
    "${SCENARIO1_JFR}" \
    --ddprof-enabled=true \
    --tracer-enabled=false \
    --test-duration="${TEST_DURATION}" \
    --sample-budget="${MIN_EXEC_DURATION}" \
    --recency-cutoff=$((SCENARIO1_END_NS - RECENT_WINDOW_GRACE * 1000000000)) \
    --arch="${ARCH}" \
    --libc="${LIBC_VARIANT}" \
    --jvm-type="${JVM_TYPE}" \
    --output="${VALIDATION_LOG}"

  VALIDATION_EXIT=$?
  set -e
fi

# Show validation output and check exit code
if [ ${VALIDATION_EXIT} -ne 0 ]; then
  echo ""
  log_error "=========================================="
  log_error "  PROFILER-ONLY VALIDATION FAILED"
  log_error "  Exit code: ${VALIDATION_EXIT}"
  log_error "=========================================="
  log_error ""

  if [ -f "${VALIDATION_LOG}" ]; then
    log_error "Validation output:"
    cat "${VALIDATION_LOG}"
  else
    log_error "Validation log file not found: ${VALIDATION_LOG}"
  fi

  VALIDATION_FAILURES=$((VALIDATION_FAILURES + 1))
  SCENARIO1_FAILED=1
  log_warn "Continuing with the tracer+profiler scenario despite the validation failure"
else
  log_info "✓ Profiler-only validation PASSED"
fi

# Copy validation log to results directory for artifact collection
if [ -f "${VALIDATION_LOG}" ]; then
  cp "${VALIDATION_LOG}" "${RESULTS_DIR}/profiler-only-${CONFIG_NAME}.log"
  log_info "Copied validation log to ${RESULTS_DIR}/profiler-only-${CONFIG_NAME}.log"
fi

# ========================================
# Run Scenario 2: Tracer+Profiler
# ========================================
echo ""
echo "========================================"
echo "  Scenario 2: Tracer+Profiler"
echo "========================================"
echo ""

SCENARIO2_JFR_DIR="/tmp/jfr-tracer-profiler-${LIBC_VARIANT}-${ARCH}-${JVM_TYPE}-jdk${JAVA_VERSION}"
SCENARIO2_LOG="/tmp/tracer-profiler-agent.log"

# Same fixed-path cleanup as scenario 1.
if [[ "${SCENARIO2_JFR_DIR}" != /tmp/jfr-tracer-profiler-* || "${SCENARIO2_JFR_DIR}" == *..* ]]; then
  log_error "Dump path must stay a fixed /tmp location, refusing: ${SCENARIO2_JFR_DIR}"
  exit 1
fi
rm -rf "${SCENARIO2_JFR_DIR}"
mkdir -p "${SCENARIO2_JFR_DIR}"

log_info "Running tracer+profiler test (${TEST_DURATION}s)..."
log_info "JFR dump directory: ${SCENARIO2_JFR_DIR}"
log_info "Log output: ${SCENARIO2_LOG}"

# Run test with tracer+profiler configuration
"${JAVA_HOME}/bin/java" \
  -javaagent:"${PATCHED_AGENT}" \
  -Ddd.profiling.enabled=true \
  -Ddd.profiling.ddprof.enabled=true \
  -Ddd.trace.enabled=true \
  -Ddd.profiling.start-delay=0 \
  -Ddd.profiling.start-force-first=true \
  -Ddd.profiling.upload.period=${UPLOAD_PERIOD} \
  -Ddd.profiling.debug.dump_path="${SCENARIO2_JFR_DIR}" \
  -Ddd.service.name=profiler-integration-test \
  -Ddd.trace.startup.logs=true \
  -Ddatadog.slf4j.simpleLogger.defaultLogLevel=debug \
  -cp . ProfilerTestApp \
    --duration "${TEST_DURATION}" \
    --threads "${TEST_THREADS}" \
    --cpu-iterations "${CPU_ITERATIONS}" \
    --alloc-rate "${ALLOC_RATE}" \
  > "${SCENARIO2_LOG}" 2>&1
# Anchor the recency cutoff at the end of the app phase, as in scenario 1.
SCENARIO2_END_NS=$(now_ns)

log_info "✓ Tracer+profiler test completed"

# Collect the run's upload windows, as in scenario 1 (see union_jfr): the
# dump directory accumulates one chunk per upload period, and the thresholds
# below apply to the non-overlapping sum.
log_info "Collecting JFR upload windows in ${SCENARIO2_JFR_DIR}..."

SCENARIO2_JFR="${RESULTS_DIR}/tracer-profiler-${CONFIG_NAME}.union.jfr"
SCENARIO2_WINDOWS=$(union_jfr "${SCENARIO2_JFR_DIR}" "${SCENARIO2_JFR}")

if [ "${SCENARIO2_WINDOWS}" -eq 0 ]; then
  log_error "No JFR snapshots found in: ${SCENARIO2_JFR_DIR}"
  ls -la "${SCENARIO2_JFR_DIR}" || true
  exit 1
fi

log_info "Concatenated ${SCENARIO2_WINDOWS} upload window(s) into ${SCENARIO2_JFR}"

JFR_SIZE=$(stat -f%z "${SCENARIO2_JFR}" 2>/dev/null || stat -c%s "${SCENARIO2_JFR}" 2>/dev/null)
log_info "JFR recording size: ${JFR_SIZE} bytes"

# Per-window floor as in scenario 1: one non-trivial window must not pass.
if [ "${JFR_SIZE}" -lt $(( 1024 * SCENARIO2_WINDOWS )) ]; then
  log_error "JFR recording is too small (< 1KB per upload window on average)"
  exit 1
fi

# Run JFR validation with conformance checking, guarding the window count as
# in scenario 1.
VALIDATION_LOG="/tmp/jfr-validation/tracer-profiler-${CONFIG_NAME}.log"
mkdir -p /tmp/jfr-validation

if [ "${SCENARIO2_WINDOWS}" -lt "${MIN_WINDOWS}" ]; then
  log_error "Insufficient upload windows: ${SCENARIO2_WINDOWS} found, expected >= ${MIN_WINDOWS}"
  VALIDATION_EXIT=1
  {
    echo "VALIDATION_STARTED: $(date -u +"%Y-%m-%dT%H:%M:%SZ")"
    echo "Configuration: ddprof=true, tracer=true, duration=${TEST_DURATION}s"
    echo "Platform: arch=${ARCH}, libc=${LIBC_VARIANT}, jvm-type=${JVM_TYPE}"
    echo "JFR file: ${SCENARIO2_JFR}"
    echo "Profile: ddprof_with_tracer"
    echo "---"
    echo "VALIDATION_FAILED: ${SCENARIO2_WINDOWS} upload window(s) found, expected >= ${MIN_WINDOWS} (${TEST_DURATION}s at ${UPLOAD_PERIOD}s per window)"
  } > "${VALIDATION_LOG}"
else
  log_info "Running conformance-based JFR validation..."

  # Use conformance wrapper with tracer enabled
  set +e
  "${PROJECT_ROOT}/test-validation/validate-jfr-conformance.sh" \
    "${SCENARIO2_JFR}" \
    --ddprof-enabled=true \
    --tracer-enabled=true \
    --test-duration="${TEST_DURATION}" \
    --sample-budget="${MIN_EXEC_DURATION}" \
    --recency-cutoff=$((SCENARIO2_END_NS - RECENT_WINDOW_GRACE * 1000000000)) \
    --arch="${ARCH}" \
    --libc="${LIBC_VARIANT}" \
    --jvm-type="${JVM_TYPE}" \
    --output="${VALIDATION_LOG}"

  VALIDATION_EXIT=$?
  set -e
fi

# Show validation output and check exit code
if [ ${VALIDATION_EXIT} -ne 0 ]; then
  echo ""
  log_error "=========================================="
  log_error "  TRACER+PROFILER VALIDATION FAILED"
  log_error "  Exit code: ${VALIDATION_EXIT}"
  log_error "=========================================="
  log_error ""

  if [ -f "${VALIDATION_LOG}" ]; then
    log_error "Validation output:"
    cat "${VALIDATION_LOG}"
  else
    log_error "Validation log file not found: ${VALIDATION_LOG}"
  fi

  VALIDATION_FAILURES=$((VALIDATION_FAILURES + 1))
  SCENARIO2_FAILED=1
  log_warn "Validation failure recorded - reported at the end of the run"
else
  log_info "✓ Tracer+profiler validation PASSED"
fi

# Copy validation log to results directory for artifact collection
if [ -f "${VALIDATION_LOG}" ]; then
  cp "${VALIDATION_LOG}" "${RESULTS_DIR}/tracer-profiler-${CONFIG_NAME}.log"
  log_info "Copied validation log to ${RESULTS_DIR}/tracer-profiler-${CONFIG_NAME}.log"
fi

# Collect final system metrics and generate summary
collect_system_metrics "end"
stop_cpu_monitor
generate_diagnostics_summary

# ========================================
# Cleanup
# ========================================
cd "${PROJECT_ROOT}"
rm -rf "${TEST_APP_DIR}"

# ========================================
# Summary
# ========================================
echo ""
echo "========================================"
echo "  Integration Tests Summary"
echo "========================================"
echo ""
log_info "Platform: ${LIBC_VARIANT}-${ARCH}"
log_info "JVM: ${JVM_TYPE} JDK${JAVA_VERSION}"
if [ "${SCENARIO1_FAILED}" -eq 0 ]; then
  log_info "✓ Scenario 1: Profiler-Only - PASSED"
else
  log_error "✗ Scenario 1: Profiler-Only - FAILED"
fi
if [ "${SCENARIO2_FAILED}" -eq 0 ]; then
  log_info "✓ Scenario 2: Tracer+Profiler - PASSED"
else
  log_error "✗ Scenario 2: Tracer+Profiler - FAILED"
fi
log_info ""
if [ "${VALIDATION_FAILURES}" -eq 0 ]; then
  log_info "All integration tests PASSED"
else
  log_error "${VALIDATION_FAILURES} validation(s) FAILED"
fi
log_info "Results saved to: ${RESULTS_DIR}"
echo ""

if [ "${VALIDATION_FAILURES}" -gt 0 ]; then
  exit 1
fi
exit 0
