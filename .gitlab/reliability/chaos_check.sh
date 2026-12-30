#!/usr/bin/env bash
#
# CI entry point for utils/run-chaos-harness.sh. It provides the CI cache and
# crash-log paths and checks the PR child's required workload artifact.

HERE="$( cd "$( dirname "${BASH_SOURCE[0]}" )" >/dev/null 2>&1 && pwd )"
ROOT="$( cd "${HERE}/../.." >/dev/null 2>&1 && pwd )"

if [[ "${CI_PIPELINE_SOURCE:-}" == parent_pipeline ]]; then
    # Reject an incomplete handoff before the standalone runner can build inline.
    jar="${ROOT}/ddprof-stresstest/build/libs/chaos.jar"
    if [[ ! -f "$jar" || ! -s "$jar" ]]; then
        echo "FAIL:Required chaos.jar artifact is missing or empty" >&2
        exit 1
    fi
fi

export CHAOS_JDK_DIR="${CHAOS_JDK_DIR:-/opt/jdk-${CHAOS_JDK}}"
export CHAOS_WORK_DIR="${CHAOS_WORK_DIR:-/var/lib/datadog}"
export CHAOS_ERROR_FILE="${ROOT}/hs_err.log"

exec "${ROOT}/utils/run-chaos-harness.sh" "$@"
