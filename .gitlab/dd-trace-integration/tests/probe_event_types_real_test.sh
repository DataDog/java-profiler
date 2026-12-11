#! /bin/bash

# Copyright 2026, Datadog, Inc

# Executes the real probe-event-types.jfrs through jbang/jfr-shell against a
# deterministic synthetic recording (probe_event_types_fixture.java): three
# tracked types present, three absent. This covers what the hermetic
# validate_conformance_probe_test.sh cannot: variable interpolation in the
# HAS lines, the absent-type line suppression, and PROBE_COMPLETE surviving
# failed queries. Requires jbang on PATH; the dd-trace-integration CI job
# runs install-prerequisites.sh before this script.
#
# Run with: bash .gitlab/dd-trace-integration/tests/probe_event_types_real_test.sh

set -uo pipefail

HERE=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
REPO_ROOT=$(cd "${HERE}/../../.." && pwd)
PROBE="${REPO_ROOT}/test-validation/probe-event-types.jfrs"
FIXTURE="${HERE}/probe_event_types_fixture.java"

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

if ! command -v jbang &> /dev/null; then
  fail "jbang not found on PATH; install-prerequisites.sh must run first"
  exit 1
fi
[ -f "${PROBE}" ] || { fail "probe script not found: ${PROBE}"; exit 1; }
[ -f "${FIXTURE}" ] || { fail "fixture not found: ${FIXTURE}"; exit 1; }

# Same Maven routing as validate-jfr-conformance.sh: jafar-shell resolves from
# Maven Central, unreachable directly from CI runners.
JBANG_REPOS_OPT=""
if [ -n "${MAVEN_REPOSITORY_PROXY:-}" ]; then
  JBANG_REPOS_OPT="--repos=central=${MAVEN_REPOSITORY_PROXY}"
fi

RECORDING="${WORK}/synthetic.jfr"
# Unset JAVA_HOME so jbang uses its managed HotSpot JDK 25 rather than an
# OpenJ9 JDK 25 under test, which lacks jdk.jfr.Recording support.
# shellcheck disable=SC2086  # empty or one --repos option
if ! env -u JAVA_HOME jbang run --java 25 ${JBANG_REPOS_OPT} "${FIXTURE}" "${RECORDING}" > "${WORK}/gen.log" 2>&1; then
  cat "${WORK}/gen.log" >&2
  fail "fixture recording generation failed"
  exit 1
fi
[ -s "${RECORDING}" ] || { fail "generated recording is empty"; exit 1; }

# stderr is not silenced: the absent-type queries print "Event type ... not
# found" there by design; only stdout drives the HAS contract.
# test-validation/jfr-shell.java pins jafar-shell to 0.30.0: the jfr-shell@btraceio
# catalog alias re-resolves its launcher on every fresh runner and its pinned
# version moved upstream, silently switching versions under CI.
# --continue-on-error: a type the engine cannot resolve fails its `set` by design
# (the absent-type HAS line is suppressed); on 0.30.0 the probe then exits 1
# whenever a tracked custom type is absent, so completeness is PROBE_COMPLETE in
# the output, never the exit code.
# shellcheck disable=SC2086  # empty or one --repos option
env -u JAVA_HOME jbang --java 25 ${JBANG_REPOS_OPT} "${REPO_ROOT}/test-validation/jfr-shell.java" script --continue-on-error "${PROBE}" "${RECORDING}" \
  > "${WORK}/probe-stdout.log" 2> "${WORK}/probe-stderr.log"
PROBE_EXIT=$?

[ "${PROBE_EXIT}" -le 1 ] \
  || fail "the probe exited ${PROBE_EXIT}; only 0 (all types resolvable) or 1 (a tracked type failed its set) are valid"
pass "the probe exits 0 or 1; exit code carries no completeness signal"

grep -qF "HAS jdk.ExecutionSample 2" "${WORK}/probe-stdout.log" \
  || fail "expected HAS jdk.ExecutionSample 2 in the probe output"
grep -qF "HAS datadog.ExecutionSample 3" "${WORK}/probe-stdout.log" \
  || fail "expected HAS datadog.ExecutionSample 3 in the probe output"
grep -qF "HAS datadog.Endpoint 2" "${WORK}/probe-stdout.log" \
  || fail "expected HAS datadog.Endpoint 2 in the probe output"
pass "present types report their exact event counts (interpolation works, custom types included)"

if grep -qF "HAS datadog.ObjectSample " "${WORK}/probe-stdout.log"; then
  fail "absent custom type datadog.ObjectSample must not produce a HAS line"
fi
pass "an absent custom type produces no HAS line"

# JDK built-in types resolve through the engine's schema even when the
# recording has none of them (observed on JDK 25 recordings): their HAS line
# is emitted with count 0, so line presence means resolvable and the
# validation thresholds read the count.
grep -qF "HAS jdk.ObjectAllocationSample 0" "${WORK}/probe-stdout.log" \
  || fail "expected HAS jdk.ObjectAllocationSample 0 for an absent JDK built-in type"
grep -qF "HAS jdk.ThreadAllocationStatistics 0" "${WORK}/probe-stdout.log" \
  || fail "expected HAS jdk.ThreadAllocationStatistics 0 for an absent JDK built-in type"
pass "absent JDK built-in types report count 0"

# The engine wraps each emitted line in double quotes; assertions are
# quote-agnostic so a jfr-shell quoting change degrades to substring matches
# instead of failing spuriously.
HAS_LINES=$(grep -cE '"?HAS [^ ]+ [0-9]+"?' "${WORK}/probe-stdout.log" || true)
[ "${HAS_LINES}" -eq 5 ] \
  || fail "expected 5 HAS lines with numeric counts, got ${HAS_LINES}"
pass "every HAS line carries a numeric count"

grep -qF "PROBE_COMPLETE" "${WORK}/probe-stdout.log" \
  || fail "PROBE_COMPLETE missing from the probe output"
LAST_EMIT=$(grep -E '^"?(HAS |PROBE_COMPLETE)' "${WORK}/probe-stdout.log" | tail -1)
case "${LAST_EMIT}" in
  '"PROBE_COMPLETE"' | 'PROBE_COMPLETE') ;;
  *) fail "expected PROBE_COMPLETE as the last script-emitted line, got: ${LAST_EMIT}" ;;
esac
pass "PROBE_COMPLETE is emitted last, after the failed queries"

# Pin the shipped has_event_type: extract it from validate-jfr-conformance.sh
# and drive it through its EVENT_PROBE contract with the real probe output, so
# a drift in the shipped grep fails here instead of passing a local copy.
CONF_SCRIPT="${REPO_ROOT}/test-validation/validate-jfr-conformance.sh"
HAS_EVENT_TYPE_DEF=$(sed -n '/^has_event_type() {$/,/^}$/p' "${CONF_SCRIPT}")
[ -n "${HAS_EVENT_TYPE_DEF}" ] \
  || { fail "has_event_type() definition not found in validate-jfr-conformance.sh"; exit 1; }
eval "${HAS_EVENT_TYPE_DEF}"
# shellcheck disable=SC2034  # read by the eval'd has_event_type, invisible to shellcheck
EVENT_PROBE=$(cat "${WORK}/probe-stdout.log")
[ "$(has_event_type datadog.ExecutionSample)" = "true" ] \
  || fail "has_event_type semantics must flag a present type true"
[ "$(has_event_type datadog.Endpoint)" = "true" ] \
  || fail "has_event_type semantics must flag a custom type with events true"
[ "$(has_event_type datadog.ObjectSample)" = "false" ] \
  || fail "has_event_type semantics must flag an absent type false"
pass "the shipped has_event_type grep semantics agree with the real probe output"

# Validate-jfr.jfrs must enforce the min_execution_samples floor ($3) that
# validate-jfr-conformance.sh computes and logs as a requirement: presence
# alone would pass a union whose sampling stopped early. The fixture holds
# exactly 3 datadog.ExecutionSample events, so a floor of 5 must fail and the
# exact floor of 3 must pass.
VALIDATOR="${REPO_ROOT}/test-validation/validate-jfr.jfrs"
run_validator() {
  # shellcheck disable=SC2086  # empty or one --repos option
  env -u JAVA_HOME jbang --java 25 ${JBANG_REPOS_OPT} \
    "${REPO_ROOT}/test-validation/jfr-shell.java" script --continue-on-error \
    "${VALIDATOR}" "${RECORDING}" "$@" \
    > "${WORK}/validator-stdout.log" 2> "${WORK}/validator-stderr.log"
}
# After the recording: $2 scenario, $3 min_exec, $4 min_alloc, $5 min_threads,
# $6 expected_cpu=any (auto-detect; conformance mode would reject the
# fixture's jdk events), $7 expected_alloc, $8 endpoints off, $9-$13
# unexpected off, $14-$19 HAS flags matching the fixture: datadog.ObjectSample
# is the one tracked custom type absent from the recording. The engine renders
# the interpolated count as 3.0, hence the pin's exact message.
run_validator threshold-fail 5 1 1 any any false false false false false false true true true false true true
grep -qF "ExecutionSample events below the minimum (3.0 < 5)" "${WORK}/validator-stdout.log" \
  || fail "a floor above the fixture's 3 events must report the below-minimum error"
grep -qF "VALIDATION_FAILED" "${WORK}/validator-stdout.log" \
  || fail "a floor above the fixture's 3 events must fail the validation"
pass "min_execution_samples above the event count fails the validation"

# Auto-detect mode (any): the fixture holds both jdk and datadog events, and
# conformance-mode purity would reject the 2 jdk ones before the floor runs.
run_validator threshold-pass 3 1 1 any any false false false false false false true true true false true true
if grep -qF "SUCCESS: All validations passed" "${WORK}/validator-stdout.log"; then
  pass "min_execution_samples at the event count passes the validation"
else
  fail "the exact floor of 3 events must pass the validation (got: $(tail -5 "${WORK}/validator-stdout.log"))"
fi

# The recency gate ($20/$21): a cutoff past every fixture event must fail
# with the sustained-sampling error, a cutoff below every fixture event
# must pass, and a positive cutoff with both exec HAS flags false must take
# the guarded zero-count path instead of aborting on the unregistered-type
# query (the recording's exec types are present, so the flags alone drive it).
run_validator recency-fail 1 1 1 any any false false false false false false true true true false true true 4000000000000000000 2
grep -qF "ExecutionSample events stopped before the recency cutoff (0 recent of 3.0 total" "${WORK}/validator-stdout.log" \
  || fail "a cutoff past every fixture event must report the sustained-sampling error"
grep -qF "VALIDATION_FAILED" "${WORK}/validator-stdout.log" \
  || fail "a cutoff past every fixture event must fail the validation"
pass "a cutoff past every fixture event fails the validation"

run_validator recency-pass 1 1 1 any any false false false false false false true true true false true true 1 2
if grep -qF "SUCCESS: All validations passed" "${WORK}/validator-stdout.log"; then
  pass "a cutoff below every fixture event passes the validation"
else
  fail "a tiny cutoff must pass the recency gate (got: $(tail -5 "${WORK}/validator-stdout.log"))"
fi

run_validator recency-guard 1 1 1 any any false false false false false false false false true false true true 1 2
# The engine renders the guarded literal zero as 0.0, as with every
# interpolated count.
if grep -qF "ExecutionSample events stopped before the recency cutoff (0.0 recent of 0.0 total" "${WORK}/validator-stdout.log"; then
  pass "the recency gate is flag-guarded and does not abort on unregistered types"
else
  fail "a positive cutoff with unregistered exec types must report the recency error, not abort on the missing-type query (got: $(tail -5 "${WORK}/validator-stdout.log"))"
fi

[ "${FAILED}" -eq 0 ] || exit 1
echo "probe-event-types real-probe tests passed."
