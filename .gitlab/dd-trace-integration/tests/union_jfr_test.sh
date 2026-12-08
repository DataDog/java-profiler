#! /bin/bash

# Copyright 2026, Datadog, Inc

# Hermetic tests for union_jfr() in .gitlab/dd-trace-integration/run-integration-test.sh.
# Run with: bash .gitlab/dd-trace-integration/tests/union_jfr_test.sh
#
# union_jfr is extracted with sed and eval'd: the script body runs on execution.
# Pinned: every .jfr snapshot under the directory is concatenated oldest-first
# (the newest snapshot alone no longer decides what gets validated); the window
# count is printed; an empty or missing directory yields a count of 0 without
# failing a set -e caller.

set -euo pipefail

HERE=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
SCRIPT="${HERE}/../run-integration-test.sh"

FAILED=0
WORK=$(mktemp -d)
trap 'rm -rf "${WORK}"' EXIT

fail() {
  echo "FAIL: $*" >&2
  FAILED=1
}

pass() {
  echo "  ok: $*"
}

# Extract the union_jfr definition from the script so the test pins the
# shipped implementation, not a copy that can drift.
UNION_JFR_DEF=$(sed -n '/^union_jfr() {$/,/^}$/p' "${SCRIPT}")
[ -n "${UNION_JFR_DEF}" ] || { fail "union_jfr() definition not found in run-integration-test.sh"; exit 1; }
eval "${UNION_JFR_DEF}"

OUT="${WORK}/union.jfr"

# All snapshots are concatenated, oldest first, and the count is printed.
D="${WORK}/dumps"
mkdir -p "$D"
echo -n OLD > "${D}/a-first-in-readdir.jfr"
echo -n MID > "${D}/b.jfr"
echo -n NEW > "${D}/c-newest.jfr"
touch -t 202601010000 "${D}/a-first-in-readdir.jfr"
touch -t 202601010100 "${D}/b.jfr"
touch -t 202601010200 "${D}/c-newest.jfr"
COUNT=$(union_jfr "$D" "${OUT}")
[ "${COUNT}" = 3 ] || fail "union_jfr should report 3 windows, got: ${COUNT}"
[ "$(cat "${OUT}")" = "OLDMIDNEW" ] \
  || fail "union_jfr should concatenate oldest-first, got: $(cat "${OUT}")"
pass "every snapshot is concatenated oldest-first and the count is reported"

# Re-running into the same output file must not append a second copy.
COUNT=$(union_jfr "$D" "${OUT}")
[ "${COUNT}" = 3 ] || fail "union_jfr should still report 3 windows, got: ${COUNT}"
[ "$(cat "${OUT}")" = "OLDMIDNEW" ] \
  || fail "a second union_jfr run must truncate before writing, got: $(cat "${OUT}")"
pass "a repeated run truncates the output file first"

# A directory with no .jfr files yields a count of 0 (the caller's not-found
# branch then reports the failure).
E="${WORK}/empty"
mkdir -p "$E"
COUNT=$(union_jfr "$E" "${OUT}")
[ "${COUNT}" = 0 ] || fail "union_jfr should report 0 windows for a directory with no .jfr files, got: ${COUNT}"
[ ! -s "${OUT}" ] || fail "an empty directory must leave the output file empty"
pass "a directory without .jfr files yields a count of 0"

# A missing directory must not error the caller out via set -e + pipefail, and
# still reports 0. A fresh bash process: errexit is ignored inside a
# substitution on the left of ||, so the check must run where set -e is in
# force.
REACHED=$(bash -c 'set -euo pipefail; eval "$1"; x=$(union_jfr "$2" "$3"); echo "reached:$x"' \
          _ "${UNION_JFR_DEF}" "${WORK}/does-not-exist" "${OUT}" 2>/dev/null || true)
[ "${REACHED}" = "reached:0" ] || fail "union_jfr must not abort a set -e caller on a missing directory and must report 0, got: ${REACHED}"
pass "a missing directory yields a count of 0 and does not abort a set -e caller"

# Snapshots in a subdirectory are found and concatenated in mtime order too.
N="${WORK}/nested"
mkdir -p "${N}/sub"
echo -n TOP > "${N}/top.jfr"
echo -n DEEP > "${N}/sub/deep.jfr"
touch -t 202601010100 "${N}/top.jfr"
touch -t 202601010000 "${N}/sub/deep.jfr"
COUNT=$(union_jfr "$N" "${OUT}")
[ "${COUNT}" = 2 ] || fail "union_jfr should find snapshots in subdirectories, got: ${COUNT}"
[ "$(cat "${OUT}")" = "DEEPTOP" ] \
  || fail "a subdirectory snapshot must be ordered by mtime, got: $(cat "${OUT}")"
pass "snapshots in subdirectories are found and ordered by mtime"

# A newer non-.jfr file must not be concatenated: the -name filter selects
# snapshots only.
F="${WORK}/filtered"
mkdir -p "${F}"
echo -n JFR > "${F}/recording.jfr"
echo -n TXT > "${F}/newer.log"
touch -t 202601010000 "${F}/recording.jfr"
touch -t 202601010900 "${F}/newer.log"
COUNT=$(union_jfr "$F" "${OUT}")
[ "${COUNT}" = 1 ] || fail "union_jfr should ignore non-.jfr files, got: ${COUNT}"
[ "$(cat "${OUT}")" = "JFR" ] || fail "a newer non-.jfr file must not be concatenated, got: $(cat "${OUT}")"
pass "non-.jfr files are ignored"

# A directory named *.jfr must not be concatenated: only regular files count.
D2="${WORK}/dirjfr"
mkdir -p "${D2}/plain" "${D2}/fake.jfr"
echo -n JFR > "${D2}/plain/recording.jfr"
touch -t 202601010000 "${D2}/plain/recording.jfr"
touch -t 202601011000 "${D2}/fake.jfr"
COUNT=$(union_jfr "$D2" "${OUT}")
[ "${COUNT}" = 1 ] || fail "union_jfr should ignore directories named *.jfr, got: ${COUNT}"
[ "$(cat "${OUT}")" = "JFR" ] || fail "a directory named *.jfr must not be concatenated, got: $(cat "${OUT}")"
pass "directories named *.jfr are ignored"

# The scenario call sites must keep building the union (not selecting a single
# window) and keep the guards: a regression that switches a scenario back to
# one snapshot, drops the zero-window early abort, or drops the window-count
# validation gate must fail here.
for call in SCENARIO1 SCENARIO2; do
  grep -qF "${call}_WINDOWS=\$(union_jfr " "${SCRIPT}" \
    || fail "${call} must select its recording through union_jfr in run-integration-test.sh"
  grep -qF "if [ \"\${${call}_WINDOWS}\" -eq 0 ]; then" "${SCRIPT}" \
    || fail "${call} must keep its zero-window early-abort guard in run-integration-test.sh"
  grep -qF "if [ \"\${${call}_WINDOWS}\" -lt \"\${MIN_WINDOWS}\" ]; then" "${SCRIPT}" \
    || fail "${call} must keep its window-count validation gate in run-integration-test.sh"
done
pass "both scenario call sites build the union and keep the window guards"

# The expected window count must stay derived from the upload period that the
# java invocation actually passes, so a changed period cannot silently detach
# MIN_WINDOWS from reality.
grep -qF 'MIN_WINDOWS=$(( TEST_DURATION / UPLOAD_PERIOD - 1 ))' "${SCRIPT}" \
  || fail "MIN_WINDOWS must stay derived from TEST_DURATION and UPLOAD_PERIOD"
grep -qF -- "-Ddd.profiling.upload.period=\${UPLOAD_PERIOD}" "${SCRIPT}" \
  || fail "the java invocation must pass UPLOAD_PERIOD as dd.profiling.upload.period"
[ "$(grep -c -- '-Ddd.profiling.upload.period=' "${SCRIPT}")" = 2 ] \
  || fail "both scenario java invocations must set dd.profiling.upload.period"
pass "MIN_WINDOWS stays derived from the upload period both scenarios pass"

[ "${FAILED}" -eq 0 ] || exit 1
echo "All union_jfr tests passed."
