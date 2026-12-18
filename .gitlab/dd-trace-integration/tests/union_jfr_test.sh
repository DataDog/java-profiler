#! /bin/bash

# Copyright 2026, Datadog, Inc

# Hermetic tests for union_jfr() and min_windows() in
# .gitlab/dd-trace-integration/run-integration-test.sh.
# Run with: bash .gitlab/dd-trace-integration/tests/union_jfr_test.sh
#
# Both functions are extracted with sed and eval'd: the script body runs on
# execution. Pinned: every .jfr snapshot under the directory is concatenated
# oldest-first (the newest snapshot alone no longer decides what gets
# validated); the window count is printed; an empty or missing directory
# yields a count of 0 without failing a set -e caller; a failed snapshot read
# aborts the caller; the guaranteed window floor never drops to a vacuous 0.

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

# Extract the union_jfr and min_windows definitions from the script so the
# test pins the shipped implementations, not a copy that can drift.
UNION_JFR_DEF=$(sed -n '/^union_jfr() {$/,/^}$/p' "${SCRIPT}")
[ -n "${UNION_JFR_DEF}" ] || { fail "union_jfr() definition not found in run-integration-test.sh"; exit 1; }
eval "${UNION_JFR_DEF}"

MIN_WINDOWS_DEF=$(sed -n '/^min_windows() {$/,/^}$/p' "${SCRIPT}")
[ -n "${MIN_WINDOWS_DEF}" ] || { fail "min_windows() definition not found in run-integration-test.sh"; exit 1; }
eval "${MIN_WINDOWS_DEF}"

# require_component is extracted the same way; log_error is stubbed because
# the real definition lives outside the extracted region.
REQUIRE_COMPONENT_DEF=$(sed -n '/^require_component() {$/,/^}$/p' "${SCRIPT}")
[ -n "${REQUIRE_COMPONENT_DEF}" ] || { fail "require_component() definition not found in run-integration-test.sh"; exit 1; }
log_error() { echo "log_error: $*" >&2; }
eval "${REQUIRE_COMPONENT_DEF}"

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

# A 0-byte snapshot is a broken dump: it must not count as a window (the
# min_windows gate budgets lost windows, and a run of empty files would
# otherwise pass it), contributes nothing to the union, and the skip is
# visible on stderr.
Z="${WORK}/zeroes"
mkdir -p "${Z}"
echo -n ONE > "${Z}/a.jfr"
: > "${Z}/b-empty.jfr"
echo -n TWO > "${Z}/c.jfr"
touch -t 202601010000 "${Z}/a.jfr"
touch -t 202601010100 "${Z}/b-empty.jfr"
touch -t 202601010200 "${Z}/c.jfr"
COUNT=$(union_jfr "${Z}" "${OUT}" 2>"${WORK}/skip-stderr.log")
[ "${COUNT}" = 2 ] || fail "an empty snapshot must not count as a window, got: ${COUNT}"
[ "$(cat "${OUT}")" = "ONETWO" ] \
  || fail "an empty snapshot must not contribute bytes, got: $(cat "${OUT}")"
grep -qF "skipping empty snapshot" "${WORK}/skip-stderr.log" \
  || fail "a skipped empty snapshot must be reported on stderr"
pass "empty snapshots are skipped, not counted as windows"

# All snapshots empty: the count is 0 and the caller's not-found branch fires.
AZ="${WORK}/all-zeroes"
mkdir -p "${AZ}"
: > "${AZ}/a.jfr"
: > "${AZ}/b.jfr"
COUNT=$(union_jfr "${AZ}" "${OUT}" 2>/dev/null)
[ "${COUNT}" = 0 ] \
  || fail "a directory of only empty snapshots must report 0 windows, got: ${COUNT}"
pass "a directory of only empty snapshots yields a count of 0"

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

# A failed snapshot read must abort the caller: printf would otherwise report
# the full window count over a truncated union, passing the gate with missing
# data. The cat override simulates the read failure (root ignores chmod).
U="${WORK}/readfail"
mkdir -p "${U}"
echo -n JFR > "${U}/ok.jfr"
echo -n BAD > "${U}/bad.jfr"
if bash -c 'set -euo pipefail; eval "$1"; eval "$2"; x=$(union_jfr "$3" "$4"); echo "reached:$x"' \
   _ "${UNION_JFR_DEF}" 'cat() { case "$1" in *bad.jfr) return 1;; esac; command cat "$@"; }' \
   "${U}" "${OUT}" >/dev/null 2>&1; then
  fail "a failing snapshot read must abort a set -e caller, not report its window count"
fi
pass "a failing snapshot read aborts the set -e caller instead of reporting the full count"

# The truncate guard fails the caller the same way when the output path's
# directory is missing: ENOENT for any uid, so no permission trickery needed.
if bash -c 'set -euo pipefail; eval "$1"; x=$(union_jfr "$2" "$3"); echo "reached:$x"' \
   _ "${UNION_JFR_DEF}" "${U}" "${WORK}/no-such-dir/out.jfr" >/dev/null 2>&1; then
  fail "an output path that cannot be truncated must abort a set -e caller"
fi
pass "a failed truncate aborts the set -e caller"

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

# A listing find cannot complete must abort the caller, not validate the
# paths it happened to print before failing: a find that fails mid-walk over
# the dump directory would otherwise pass the window gate on a partial
# union. Root ignores the permission bit, so the check runs only for non-root.
P="${WORK}/partial"
mkdir -p "${P}/sub"
echo -n ONE > "${P}/a.jfr"
echo -n TWO > "${P}/sub/b.jfr"
chmod 000 "${P}/sub"
if [ "$(id -u)" != 0 ]; then
  if bash -c 'set -euo pipefail; eval "$1"; x=$(union_jfr "$2" "$3"); echo "reached:$x"' \
     _ "${UNION_JFR_DEF}" "${P}" "${OUT}" >/dev/null 2>&1; then
    fail "an incomplete snapshot listing must abort a set -e caller, not report its partial count"
  fi
fi
chmod 755 "${P}/sub"
pass "a snapshot listing find cannot complete aborts the set -e caller"

# A dangling symlink as the dump directory behaves like an absent directory,
# not an error: find without -L lstats its argument, so the listing completes
# with no records, the count is 0 and the caller's not-found branch fires —
# the run still fails closed through the zero-window abort.
ln -s "${WORK}/dangling-target" "${WORK}/dangling"
DANGLING=$(bash -c 'set -euo pipefail; eval "$1"; x=$(union_jfr "$2" "$3"); echo "reached:$x"' \
          _ "${UNION_JFR_DEF}" "${WORK}/dangling" "${OUT}" 2>/dev/null || true)
[ "${DANGLING}" = "reached:0" ] \
  || fail "a dangling symlink dump directory must yield a count of 0 without aborting the set -e caller, got: ${DANGLING}"
pass "a dangling symlink dump directory yields a count of 0"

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
# MIN_WINDOWS from reality. min_windows is evaluated here, not grepped: the
# boundary behavior (default run, short but multi-window run, and durations
# at or below two periods that must clamp to 1 instead of turning the
# window-count gate vacuous) is what the grep pins cannot check.
[ "$(min_windows 60 10)" = 4 ] || fail "min_windows 60 10 should be 4, got: $(min_windows 60 10)"
[ "$(min_windows 40 10)" = 2 ] || fail "min_windows 40 10 should be 2, got: $(min_windows 40 10)"
[ "$(min_windows 29 10)" = 1 ] \
  || fail "min_windows 29 10 must clamp to 1 (an unclamped 0 disables the gate), got: $(min_windows 29 10)"
[ "$(min_windows 10 10)" = 1 ] \
  || fail "min_windows 10 10 must clamp to 1 (an unclamped -1 disables the gate), got: $(min_windows 10 10)"
[ "$(min_windows 5 10)" = 1 ] \
  || fail "min_windows 5 10 must clamp to 1 (an unclamped -1 disables the gate), got: $(min_windows 5 10)"
pass "min_windows computes the guaranteed floor and never turns vacuous"

# require_component is evaluated here, not grepped: only a component that is
# a plain filename fragment may reach the rm -rf dump paths built from it.
# The subshells contain the rejection exit; without them the suite itself ends.
( require_component JVM_TYPE hotspot ) \
  || fail "require_component must accept 'hotspot'"
( require_component JAVA_VERSION 8 ) \
  || fail "require_component must accept '8'"
for BAD in "a/b" "" "a b" "../x"; do
  if ( require_component JVM_TYPE "${BAD}" 2>/dev/null ); then
    fail "require_component must reject '${BAD}'"
  fi
done
pass "require_component rejects separator, empty and space components"

# A non-numeric TEST_DURATION must fail the run, not become a silent zero in
# the arithmetic: the script validates it during environment validation,
# before any setup runs.
grep -qF "TEST_DURATION must be a number of seconds" "${SCRIPT}" \
  || fail "run-integration-test.sh must reject a non-numeric TEST_DURATION before using it in arithmetic"
pass "a non-numeric TEST_DURATION is rejected before the arithmetic uses it"

# A rerun that aborts before rebuilding a scenario's output must not
# re-publish the previous invocation's results: the run clears this cell's
# four verdict logs and both stale unions before any scenario work runs.
# The pins match the rm's own text because the bare path literals also
# appear in the later VALIDATION_LOG, SCENARIO*_JFR and copy lines, so
# greps for those alone stay green without the rm.
# shellcheck disable=SC2016
RM_FIRST='rm -f "/tmp/jfr-validation/profiler-only-${CONFIG_NAME}.log"'
grep -qF "${RM_FIRST}" "${SCRIPT}" \
  || fail "run-integration-test.sh must clear the stale profiler-only verdict log before the run starts"
RM_BLOCK=$(grep -F -A5 "${RM_FIRST}" "${SCRIPT}")
# shellcheck disable=SC2016
for op in '"/tmp/jfr-validation/tracer-profiler-${CONFIG_NAME}.log"' \
          '"${RESULTS_DIR}/profiler-only-${CONFIG_NAME}.log"' \
          '"${RESULTS_DIR}/tracer-profiler-${CONFIG_NAME}.log"' \
          '"${RESULTS_DIR}/profiler-only-${CONFIG_NAME}.union.jfr"' \
          '"${RESULTS_DIR}/tracer-profiler-${CONFIG_NAME}.union.jfr"'; do
  case "${RM_BLOCK}" in
    *"${op}"*) ;;
    *) fail "the verdict-log clear must also remove ${op}" ;;
  esac
done
pass "the four stale verdict logs and both stale unions are cleared before any scenario work runs"

# The union's size floor must scale with the window count, not stay at the
# 1KB a single newest dump used to satisfy: one non-trivial window among
# several tiny ones must still fail.
SIZE_GATES=$(grep -c '1024 \* SCENARIO' "${SCRIPT}")
[ "${SIZE_GATES}" -eq 2 ] \
  || fail "both scenarios must gate the union size at 1KB per upload window, found ${SIZE_GATES}"
pass "the size floor holds per upload window in both scenarios"

# The single quotes are deliberate: grep -F matches the script's literal
# source text, and $(...) is not an expansion here.
# shellcheck disable=SC2016
grep -qF 'MIN_WINDOWS=$(min_windows "${TEST_DURATION}" "${UPLOAD_PERIOD}")' "${SCRIPT}" \
  || fail "MIN_WINDOWS must stay derived through min_windows from TEST_DURATION and UPLOAD_PERIOD"
# The sample floor must budget the window gate's guaranteed coverage, not the
# full TEST_DURATION: otherwise a union at the window floor (two lost
# windows) is under-sampled by construction and can be falsely rejected.
# shellcheck disable=SC2016
grep -qF 'MIN_EXEC_DURATION=$((MIN_WINDOWS * UPLOAD_PERIOD))' "${SCRIPT}" \
  || fail "MIN_EXEC_DURATION must be the window gate's guaranteed coverage (MIN_WINDOWS x UPLOAD_PERIOD)"
# shellcheck disable=SC2016
[ "$(grep -c -- '--sample-budget="${MIN_EXEC_DURATION}"' "${SCRIPT}")" = 2 ] \
  || fail "both scenario validators must scale their sample floor on the MIN_EXEC_DURATION budget"
# shellcheck disable=SC2016
[ "$(grep -c -- '--test-duration="${TEST_DURATION}"' "${SCRIPT}")" = 2 ] \
  || fail "both scenario validators must report on the configured TEST_DURATION, not the floor budget"

# The sustained-sampling (recency) gate: both validators must anchor their
# cutoff at the end of each scenario's own app phase, with a grace equal to
# the two-window loss the window floor budgets — and the anchor must be
# captured by a portable now_ns, not by raw date arithmetic.
# shellcheck disable=SC2016
grep -qF -- 'RECENT_WINDOW_GRACE=$((2 * UPLOAD_PERIOD))' "${SCRIPT}" \
  || fail "the recency grace must mirror the window floor's two-upload-period loss budget"
[ "$(grep -c -- '--recency-cutoff=' "${SCRIPT}")" = 2 ] \
  || fail "both scenario validators must pass a recency cutoff"
# shellcheck disable=SC2016
grep -qF -- 'SCENARIO1_END_NS=$(now_ns)' "${SCRIPT}" \
  || fail "scenario 1 must capture its recency anchor when the app phase ends"
# shellcheck disable=SC2016
grep -qF -- 'SCENARIO2_END_NS=$(now_ns)' "${SCRIPT}" \
  || fail "scenario 2 must capture its recency anchor when the app phase ends"
grep -qF 'now_ns()' "${SCRIPT}" \
  || fail "the portable epoch-nanos helper now_ns must exist"
pass "the recency gate is anchored and graced in both scenarios"
grep -qF -- "-Ddd.profiling.upload.period=\${UPLOAD_PERIOD}" "${SCRIPT}" \
  || fail "the java invocation must pass UPLOAD_PERIOD as dd.profiling.upload.period"
[ "$(grep -c -- '-Ddd.profiling.upload.period=' "${SCRIPT}")" = 2 ] \
  || fail "both scenario java invocations must set dd.profiling.upload.period"

# A re-run in the same container must not validate a previous run's windows:
# both scenario dump directories are cleared before the run (behind a path
# guard that keeps the /tmp prefix and rejects traversal), not just created.
for dir in SCENARIO1_JFR_DIR SCENARIO2_JFR_DIR; do
  grep -qF "rm -rf \"\${${dir}}\"" "${SCRIPT}" \
    || fail "${dir} must be removed before the run so stale windows cannot enter the union"
  grep -qF "if [[ \"\${${dir}}\" != /tmp/jfr-" "${SCRIPT}" \
    || fail "${dir} cleanup must be guarded so env-derived components cannot redirect the delete"
done
# The traversal half of the guard is the security-critical half: pin it
# separately, in both scenarios, or a regression deleting only that branch
# keeps the prefix pin above green.
[ "$(grep -cF -- '== *..* ]]' "${SCRIPT}")" = 2 ] \
  || fail "both guards must reject .. traversal, not just check the /tmp prefix"
pass "both scenario dump directories are guarded and cleared before the run"
pass "MIN_WINDOWS stays derived from the upload period both scenarios pass"

[ "${FAILED}" -eq 0 ] || exit 1
echo "All union_jfr tests passed."
