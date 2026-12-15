#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.
set -euo pipefail

fail() {
    printf 'Speedlab: %s\n' "$*" >&2
    exit 1
}

[[ ${CLEANUP:-} == true ]] || fail 'CLEANUP must be true for java-profiler benchmarks.'
[[ ${GIT_STRATEGY:-} == clone ]] || fail 'GIT_STRATEGY must be clone to exclude files from previous jobs.'
cd "${CI_PROJECT_DIR:?CI_PROJECT_DIR is required}"

# A cancelled build can succeed without a JAR. Check before Speedlab's checkout and SSM setup;
# Speedlab still validates the JAR and creates the content-addressed manifest; the version
# pattern matches VERSION in Speedlab's scripts/ddprof-candidate.py.
[[ -f version.txt && ! -L version.txt ]] || fail 'Missing build-artifact version.txt.'
mapfile -t coordinates < version.txt
if [[ ${#coordinates[@]} != 1 || ! ${coordinates[0]} =~ ^com\.datadoghq:ddprof:([0-9]+\.[0-9]+\.[0-9]+((-[A-Za-z0-9._-]+)?-SNAPSHOT)?)$ ]]; then
    fail 'Expected one com.datadoghq:ddprof:<version> coordinate in build-artifact version.txt.'
fi
jar="ddprof-lib/build/libs/ddprof-${BASH_REMATCH[1]}.jar"
[[ -f $jar && -s $jar && ! -L $jar ]] || fail "Missing or empty build-artifact JAR: $jar"
printf 'Speedlab: found same-pipeline artifact %s\n' "$jar"
