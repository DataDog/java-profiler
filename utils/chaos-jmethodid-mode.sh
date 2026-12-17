#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc
#
# Checks which jmethodID mode the profiler selected in a chaos run, from the
# datadog.ProfilerCounter events of the newest recording the dd-java-agent
# debug dump wrote (-Ddd.profiling.debug.dump_path).
#
# Usage: chaos-jmethodid-mode.sh <dump-dir> <lazy|preload>
#   lazy:    jmethodid_mode is 3 and klass_trace_id_offset is positive
#   preload: jmethodid_mode is 2 (full preload)
#
# Env vars:
#   JFR_TOOL  the jfr binary (default: $JAVA_HOME/bin/jfr, else jfr next to
#             the java on PATH, symlinks resolved)
#
# Exit 0 when the mode matches. Otherwise prints "FAIL:<reason>" to stderr,
# the marker the CI jobs grep for, and exits 1.

set -u

DUMP_DIR=${1:-}
EXPECTED=${2:-}

fail() {
  echo "FAIL:$*" >&2
  exit 1
}

case "${EXPECTED}" in
  lazy | preload) ;;
  *) fail "chaos-jmethodid-mode.sh: expected mode must be lazy or preload, got '${EXPECTED}'" ;;
esac

if [ -z "${JFR_TOOL:-}" ]; then
  if [ -n "${JAVA_HOME:-}" ] && [ -x "${JAVA_HOME}/bin/jfr" ]; then
    JFR_TOOL="${JAVA_HOME}/bin/jfr"
  else
    # /usr/bin/java is often an alternatives symlink with no jfr next to it.
    JAVA_BIN=$(readlink -f "$(command -v java 2>/dev/null)" 2>/dev/null)
    JFR_TOOL="$(dirname "${JAVA_BIN:-java}")/jfr"
  fi
fi
if [ ! -x "${JFR_TOOL}" ]; then
  fail "jfr tool not found at ${JFR_TOOL}; cannot check the jmethodID mode"
fi

# -nt per file: directory order is not modification order.
NEWEST=""
while IFS= read -r -d '' f; do
  if [ -z "${NEWEST}" ] || [ "${f}" -nt "${NEWEST}" ]; then
    NEWEST="${f}"
  fi
done < <(find "${DUMP_DIR}" -name '*.jfr' -type f -print0 2>/dev/null)
if [ -z "${NEWEST}" ]; then
  fail "no profiler recording in ${DUMP_DIR} to check the jmethodID mode"
fi

# The agent's dump concatenates the JDK and ddprof recordings; jfr print on
# the whole file reports no ProfilerCounter events, so print each chunk alone.
CHUNK_DIR=$(mktemp -d)
trap 'rm -rf "${CHUNK_DIR}"' EXIT
FILE_SIZE=$(wc -c <"${NEWEST}")
OFFSET=0
EVENTS=""
while [ "${OFFSET}" -lt "${FILE_SIZE}" ]; do
  # Chunk header: magic "FLR\0", u2 major, u2 minor, big-endian i64 chunk size.
  HEADER=$(od -An -v -t x1 -j "${OFFSET}" -N 16 "${NEWEST}" | tr -d ' \n')
  SIZE=0
  if [ "${#HEADER}" -eq 32 ] && [ "${HEADER:0:8}" = "464c5200" ]; then
    SIZE=$((16#${HEADER:16:16}))
  fi
  if [ "${SIZE}" -le 16 ] || [ $((OFFSET + SIZE)) -gt "${FILE_SIZE}" ]; then
    fail "${NEWEST} is not a sequence of complete JFR chunks (at byte ${OFFSET})"
  fi
  tail -c +$((OFFSET + 1)) "${NEWEST}" | head -c "${SIZE}" >"${CHUNK_DIR}/chunk.jfr"
  if ! OUT=$("${JFR_TOOL}" print --events datadog.ProfilerCounter "${CHUNK_DIR}/chunk.jfr" 2>&1); then
    fail "jfr print failed on ${NEWEST} (chunk at byte ${OFFSET}): $(printf '%s' "${OUT}" | head -1)"
  fi
  EVENTS="${EVENTS}${OUT}"$'\n'
  OFFSET=$((OFFSET + SIZE))
done

# The last value of counter $1: each ddprof chunk repeats the gauges.
counter() {
  printf '%s\n' "${EVENTS}" | awk -v want="$1" '
    $1 == "name" { name = $3; gsub(/"/, "", name) }
    $1 == "count" && name == want { value = $3 }
    END { if (value != "") print value }'
}

MODE=$(counter jmethodid_mode)
OFFSET=$(counter klass_trace_id_offset)
echo "jmethodID mode check: expected=${EXPECTED} jmethodid_mode=${MODE:-missing} klass_trace_id_offset=${OFFSET:-missing} (${NEWEST})"

if [ -z "${MODE}" ]; then
  fail "no jmethodid_mode counter in ${NEWEST}; is the ddprof jar under test older than the counter?"
fi
case "${EXPECTED}" in
  lazy)
    if [ "${MODE}" != "3" ] || ! [[ "${OFFSET}" =~ ^[0-9]+$ ]] || [ "${OFFSET}" -eq 0 ]; then
      fail "lazy jmethodID mode expected, got jmethodid_mode=${MODE} klass_trace_id_offset=${OFFSET:-missing}"
    fi
    ;;
  preload)
    if [ "${MODE}" != "2" ]; then
      fail "full jmethodID preload expected, got jmethodid_mode=${MODE}; does the tracer map jmethodid_optim.enabled=false to fjmethodid=true?"
    fi
    ;;
esac
exit 0
