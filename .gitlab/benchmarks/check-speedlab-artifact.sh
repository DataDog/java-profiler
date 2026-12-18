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
# Speedlab still validates the JAR and creates the content-addressed manifest. Speedlab's
# scripts/ddprof-candidate.py rejects versions outside this pattern, such as a branch with '+'.
[[ -f version.txt && ! -L version.txt ]] || fail 'Missing build-artifact version.txt.'
# Bash 3.2 (macOS) has no mapfile; count lines so a second coordinate is rejected.
lines=0
coordinate=
while IFS= read -r line || [[ -n $line ]]; do
    lines=$((lines + 1))
    coordinate=$line
done < version.txt
pattern='^com\.datadoghq:ddprof:([0-9]+\.[0-9]+\.[0-9]+((-[A-Za-z0-9._-]+)?-SNAPSHOT)?)$'
if [[ $lines != 1 || ! $coordinate =~ $pattern ]]; then
    fail 'Expected one com.datadoghq:ddprof:<version> coordinate in build-artifact version.txt.'
fi
# build-artifact runs :ddprof-lib:jar, whose JAR takes the Gradle project name, not 'ddprof'.
jar="ddprof-lib/build/libs/ddprof-lib-${BASH_REMATCH[1]}.jar"
[[ -f $jar && -s $jar && ! -L $jar ]] || fail "Missing or empty build-artifact JAR: $jar"
printf 'Speedlab: found same-pipeline artifact %s\n' "$jar"
