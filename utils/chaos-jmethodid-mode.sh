#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc
#
# Checks which jmethodID mode the profiler selected in a chaos run, from the
# datadog.ProfilerCounter events of the newest complete recording that holds
# them in the dd-java-agent debug dump (-Ddd.profiling.debug.dump_path).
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

FILES=()
while IFS= read -r -d '' f; do
  FILES+=("${f}")
done < <(find "${DUMP_DIR}" -name '*.jfr' -type f -print0 2>/dev/null)
if [ "${#FILES[@]}" -eq 0 ]; then
  fail "no profiler recording in ${DUMP_DIR} to check the jmethodID mode"
fi

CHUNK_DIR=$(mktemp -d)
trap 'rm -rf "${CHUNK_DIR}"' EXIT

# read_recording <file>: sets EVENTS to the jfr print output of each chunk, or
# sets REASON and returns 1. Chunks are printed alone: on the agent's JDK+ddprof
# concatenation, jfr print reports no ProfilerCounter events.
read_recording() {
  local file=$1 size header offset=0 file_size out
  EVENTS=""
  REASON=""
  file_size=$(wc -c <"${file}")
  if [ "${file_size}" -eq 0 ]; then
    REASON="${file} is empty"
    return 1
  fi
  while [ "${offset}" -lt "${file_size}" ]; do
    # Chunk header: magic "FLR\0", u2 major, u2 minor, big-endian i64 chunk size.
    header=$(od -An -v -t x1 -j "${offset}" -N 16 "${file}" | tr -d ' \n')
    size=0
    if [ "${#header}" -eq 32 ] && [ "${header:0:8}" = "464c5200" ]; then
      size=$((16#${header:16:16}))
    fi
    if [ "${size}" -le 16 ] || [ $((offset + size)) -gt "${file_size}" ]; then
      REASON="${file} is not a sequence of complete JFR chunks (at byte ${offset})"
      return 1
    fi
    tail -c +$((offset + 1)) "${file}" | head -c "${size}" >"${CHUNK_DIR}/chunk.jfr"
    if ! out=$("${JFR_TOOL}" print --events datadog.ProfilerCounter "${CHUNK_DIR}/chunk.jfr" 2>&1); then
      REASON="jfr print failed on ${file} (chunk at byte ${offset}): $(printf '%s' "${out}" | head -1)"
      return 1
    fi
    EVENTS="${EVENTS}${out}"$'\n'
    offset=$((offset + size))
  done
}

# The last value of counter $1: each ddprof chunk repeats the gauges.
counter() {
  printf '%s\n' "${EVENTS}" | awk -v want="$1" '
    $1 == "name" { name = $3; gsub(/"/, "", name) }
    $1 == "count" && name == want { value = $3 }
    END { if (value != "") print value }'
}

# The agent writes each dump in place, so after an exit mid-write the newest
# file can be empty or cut short, even at the JDK/ddprof boundary. The mode is
# fixed at profiler start: use the newest recording that holds the counter.
CHOSEN=""
NEWEST_REASON=""
while [ "${#FILES[@]}" -gt 0 ]; do
  # -nt per file: directory order is not modification order.
  i=0
  for j in "${!FILES[@]}"; do
    if [ "${FILES[j]}" -nt "${FILES[i]}" ]; then
      i=${j}
    fi
  done
  f=${FILES[i]}
  FILES=("${FILES[@]:0:i}" "${FILES[@]:i+1}")
  if read_recording "${f}"; then
    if [ -n "$(counter jmethodid_mode)" ]; then
      CHOSEN=${f}
      break
    fi
    REASON="no jmethodid_mode counter in ${f}; is the ddprof jar under test older than the counter?"
  fi
  echo "skipping ${REASON}"
  NEWEST_REASON=${NEWEST_REASON:-${REASON}}
done
if [ -z "${CHOSEN}" ]; then
  fail "${NEWEST_REASON}"
fi

MODE=$(counter jmethodid_mode)
OFFSET=$(counter klass_trace_id_offset)
echo "jmethodID mode check: expected=${EXPECTED} jmethodid_mode=${MODE:-missing} klass_trace_id_offset=${OFFSET:-missing} (${CHOSEN})"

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
