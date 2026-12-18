#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc
#
# Export one coverage cell, as left in the build directories by
# `./gradlew -PenableCoverage :ddprof-lib:coverageReport`, into a directory that
# utils/merge-coverage.sh accepts.
#
# Usage: ./utils/export-coverage-cell.sh --out=DIR --libc=glibc|musl --arch=ARCH --jdk=JDK \
#                                        --gradle-exit=N [--tests=PATTERN] [--excluded=PATTERNS] [--since=FILE]
#   --out=DIR         empty, or an earlier export (it holds .coverage-cell), which is replaced;
#                     any other non-empty directory is refused
#   --excluded=LIST   -PcoverageExcludeTests value of the run; recorded in cell.properties
#   --since=FILE      a file touched just before the Gradle run: only reports and JaCoCo data
#                     written after it are exported, so a run that failed before writing them
#                     in a reused checkout does not export an earlier run's data
#   --gradle-exit=N   exit code of the Gradle run; recorded so the merge can leave out a
#                     cell whose Gradle was killed by a signal (128 or more)
# Reports, JaCoCo data and classes that the run did not produce are skipped; the cell
# still gets a cell.properties, written last, so a directory without one is incomplete.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="" LIBC="" ARCH="" JDK="" GRADLE_EXIT="" TESTS="" EXCLUDED="" SINCE=""

die() {
    echo "Error: $*" >&2
    exit 1
}

for arg in "$@"; do
    case "$arg" in
        --out=*) OUT="${arg#*=}" ;;
        --libc=*) LIBC="${arg#*=}" ;;
        --arch=*) ARCH="${arg#*=}" ;;
        --jdk=*) JDK="${arg#*=}" ;;
        --gradle-exit=*) GRADLE_EXIT="${arg#*=}" ;;
        --tests=*) TESTS="${arg#*=}" ;;
        --excluded=*) EXCLUDED="${arg#*=}" ;;
        --since=*) SINCE="${arg#*=}" ;;
        *) die "unknown argument: $arg" ;;
    esac
done
[[ -n "$OUT" && -n "$LIBC" && -n "$ARCH" && -n "$JDK" ]] || die "--out, --libc, --arch and --jdk are required"
[[ "$GRADLE_EXIT" =~ ^[0-9]+$ ]] || die "--gradle-exit must be a number"
[[ -z "$SINCE" || -f "$SINCE" ]] || die "--since must name an existing file"
# Relative to where the script was started, like the other paths the caller passes.
[[ -z "$SINCE" || "$SINCE" == /* ]] || SINCE="$PWD/$SINCE"
# One property per line: a newline in a value would split it.
for value in "$OUT" "$LIBC" "$ARCH" "$JDK" "$TESTS" "$EXCLUDED"; do
    [[ "$value" != *$'\n'* ]] || die "arguments must not contain a newline"
done

mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd)"
# --out is cleaned below, so it must be empty or carry the marker an earlier export wrote
# (--out=ddprof-test/build would otherwise delete the JaCoCo data it is meant to copy).
MARKER=".coverage-cell"
if [[ -n "$(ls -A "$OUT")" && ! -f "$OUT/$MARKER" ]]; then
    die "--out $OUT is neither empty nor an earlier coverage export"
fi
touch "$OUT/$MARKER"
rm -rf "$OUT/cell.properties" "$OUT/.cell.properties.tmp" "$OUT/reports" "$OUT/jacoco" "$OUT/classes"

copy_if_present() {
    [[ ! -d "$ROOT/$1" ]] || cp -r "$ROOT/$1" "$OUT/$2"
}
# With --since, only files the run wrote are copied (an unwritten directory yields nothing).
copy_fresh() {
    [[ -d "$ROOT/$1" ]] || return 0
    if [[ -z "$SINCE" ]]; then
        cp -r "$ROOT/$1" "$OUT/$2"
        return 0
    fi
    # The NUL-separated list goes through a file so a failing find stops the export; inside a
    # process substitution its status would be lost and incomplete data would be marked complete.
    local list file rel
    list=$(mktemp "$OUT/.fresh-list.XXXXXX")
    find "$ROOT/$1" -type f -newer "$SINCE" -print0 > "$list" || { rm -f "$list"; die "could not list the files of $1 written since $SINCE"; }
    while IFS= read -r -d '' file; do
        rel="${file#"$ROOT/$1/"}"
        # ${rel%/*} instead of dirname: command substitution would strip a trailing newline.
        mkdir -p "$OUT/$2"
        [[ "$rel" != */* ]] || mkdir -p "$OUT/$2/${rel%/*}"
        cp "$file" "$OUT/$2/$rel"
    done < "$list"
    rm -f "$list"
}
copy_fresh ddprof-lib/build/reports/coverage reports
copy_fresh ddprof-test/build/jacoco jacoco
# Compiled classes are valid when Gradle skipped the compile as up to date, so they have no age test.
copy_if_present ddprof-lib/build/classes/java/main classes

COMMIT="$(git -C "$ROOT" rev-parse HEAD)"
printf 'libc=%s\narch=%s\njdk=%s\ntests=%s\nexcluded_tests=%s\ncommit=%s\ngradle_exit=%s\n' \
    "$LIBC" "$ARCH" "$JDK" "$TESTS" "$EXCLUDED" "$COMMIT" "$GRADLE_EXIT" > "$OUT/.cell.properties.tmp"
mv -f "$OUT/.cell.properties.tmp" "$OUT/cell.properties"
