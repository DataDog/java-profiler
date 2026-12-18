#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc

# Hermetic tests for the coverage paths of utils/run-containers-tests.sh
# (--coverage-out, worktree sources, JDK image reuse), for utils/export-coverage-cell.sh
# and for utils/merge-coverage.sh.
# The container runtime, gcovr and java are stubs that record their arguments.
# Run with: bash utils/tests/test_coverage_scripts.sh

set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
UTILS_DIR="$SCRIPT_DIR/.."
TESTS=0
FAILED=0

TEMP_DIR=$(mktemp -d)
trap 'rm -rf "$TEMP_DIR"' EXIT

pass() { TESTS=$((TESTS + 1)); }
fail() {
  TESTS=$((TESTS + 1))
  FAILED=$((FAILED + 1))
  echo "FAIL: $*" >&2
}

# Usage: expect_contains <name> <haystack> <needle>
expect_contains() {
  if [[ "$2" == *"$3"* ]]; then pass; else fail "$1: expected to contain [$3], got: $2"; fi
}
expect_not_contains() {
  if [[ "$2" != *"$3"* ]]; then pass; else fail "$1: expected not to contain [$3], got: $2"; fi
}

# ---- Stubs ----
STUB_BIN="$TEMP_DIR/bin"
mkdir -p "$STUB_BIN"
# podman: every image exists; the base image ID is ${STUB_BASE_ID-base-1} and a JDK image's
# base-id label is $STUB_LABEL. `run` records one argument per line; with $STUB_EXEC it runs
# the container command on the host, /source, /workspace, /coverage-out mapped to $STUB_*.
cat > "$STUB_BIN/podman" <<'EOF'
#!/usr/bin/env bash
case "$1 $2" in
  "run "*)
    # The source-mount probe (`... test -e /probe/<marker>`) only has to succeed.
    [[ "${*: -3:1}" != test ]] || exit 0
    printf '%s\n' "$@" > "$STUB_LOG"
    prev=
    for a in "$@"; do [[ $prev != -e ]] || export "$a"; prev=$a; done
    if [[ -n "${STUB_EXEC:-}" ]]; then
      cmd=${*: -1}
      # /source is the host clone the script mounts, not the checkout.
      src=$STUB_SRC
      prev=
      for a in "$@"; do [[ $prev != -v || $a != *:/source* ]] || src=${a%%:/source*}; prev=$a; done
      cmd=${cmd//file:\/\/\/source/file://$src}
      cmd=${cmd//\/workspace/$STUB_WS}
      cmd=${cmd//\/coverage-out/$STUB_OUT}
      HOME="$STUB_HOME" bash -c "$cmd"
      exit $?
    fi
    exit "${STUB_RUN_RC:-0}" ;;
  "build "*)
    echo "$*" >> "$STUB_LOG.build" ;;
  "image inspect")
    case "$*" in
      *'{{.Id}}'*) echo "${STUB_BASE_ID-base-1}" ;;
      *java-profiler.base-id*) echo "${STUB_LABEL:-}" ;;
    esac ;;
esac
exit 0
EOF
# gcovr and java record their arguments; java's `report` writes a minimal jacoco.xml.
# gcovr fails on a tracefile path containing $STUB_GCOVR_REJECT, and with
# $STUB_GCOVR_FAIL_MERGE whenever it gets more than one tracefile.
cat > "$STUB_BIN/gcovr" <<'EOF'
#!/usr/bin/env bash
printf '%s\n' "$@" > "$STUB_LOG.gcovr"
n=0
for a in "$@"; do
  [[ "$a" != */reports/cpp/coverage.json ]] || n=$((n + 1))
  if [[ -n "${STUB_GCOVR_REJECT:-}" && "$a" == *"$STUB_GCOVR_REJECT"* ]]; then
    echo "gcovr: Wrong format version" >&2; exit 1
  fi
done
if [[ -n "${STUB_GCOVR_FAIL_MERGE:-}" ]] && (( n > 1 )); then
  echo "gcovr: merge conflict" >&2; exit 1
fi
while [[ $# -gt 0 ]]; do
  if [[ "$1" == "-o" ]]; then touch "$2"; fi
  shift
done
echo "lines: 50.0% (1 out of 2)"
EOF
cat > "$STUB_BIN/java" <<'EOF'
#!/usr/bin/env bash
printf '%s\n' "$@" >> "$STUB_LOG.java"
if [[ "$3" == "report" ]]; then
  while [[ $# -gt 0 ]]; do
    if [[ "$1" == "--html" ]]; then mkdir -p "$2"; touch "$2/index.html"; fi
    if [[ "$1" == "--xml" ]]; then
      printf '%s\n' "${STUB_XML:-<report name=\"r\"><counter type=\"LINE\" missed=\"1\" covered=\"3\"/></report>}" > "$2"
    fi
    shift
  done
fi
EOF
chmod +x "$STUB_BIN"/*
export PATH="$STUB_BIN:$PATH"
export STUB_LOG="$TEMP_DIR/stub.log"

# ---- Fake repository with a worktree ----
# run-containers-tests.sh derives the mounted source from its own location.
REPO="$TEMP_DIR/repo"
mkdir -p "$REPO/utils" "$REPO/gradle"
cp "$UTILS_DIR/run-containers-tests.sh" "$REPO/utils/"
touch "$REPO/gradle/wrapper.properties"
# Gradle stand-in for executed container commands: writes the outputs the export copies.
cat > "$REPO/gradlew" <<'EOF'
#!/usr/bin/env bash
mkdir -p ddprof-lib/build/reports/coverage/cpp ddprof-test/build/jacoco ddprof-lib/build/classes/java/main
echo '{}' > ddprof-lib/build/reports/coverage/cpp/coverage.json
touch ddprof-test/build/jacoco/testCoverage.exec ddprof-lib/build/classes/java/main/A.class
# An unreadable class file makes the export's copy of classes/ fail part-way.
[[ -z "${STUB_UNREADABLE_CLASS:-}" ]] || chmod 000 ddprof-lib/build/classes/java/main/A.class
exit "${STUB_GRADLE_RC:-0}"
EOF
chmod +x "$REPO/gradlew"
git init --quiet "$REPO"
git -C "$REPO" -c user.name=T -c user.email=t@t.invalid -c commit.gpgsign=false \
  commit --quiet --allow-empty -m init
git -C "$REPO" add -A
git -C "$REPO" -c user.name=T -c user.email=t@t.invalid -c commit.gpgsign=false \
  commit --quiet -m files
WORKTREE="$TEMP_DIR/wt"
git -C "$REPO" worktree add --quiet --detach "$WORKTREE"
COMMON_DIR=$(git -C "$WORKTREE" rev-parse --path-format=absolute --git-common-dir)

run_script() {
  local root=$1
  shift
  rm -f "$STUB_LOG"
  "$root/utils/run-containers-tests.sh" --container=podman --arch=aarch64 "$@" 2>&1
}

# ---- run-containers-tests.sh: coverage command and export ----
out_dir="$TEMP_DIR/cell-out"
output=$(run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$out_dir")
log=$(cat "$STUB_LOG")
expect_contains "coverage task" "$log" "./gradlew -PCI -PenableCoverage :ddprof-lib:coverageReport --no-daemon"
expect_not_contains "coverage skips no gtests" "$log" "-Pskip-gtest"
expect_not_contains "coverage run does not use the Gradle build cache" "$log" "--build-cache"
run_script "$REPO" --libc=glibc --jdk=21 >/dev/null
expect_contains "a regular run keeps the Gradle build cache" "$(cat "$STUB_LOG")" "--no-daemon --parallel --no-watch-fs --build-cache"
expect_contains "coverage out mount" "$log" "$out_dir:/coverage-out"
expect_contains "coverage env" "$log" "SANITIZER=coverage"
expect_contains "export reports" "$log" "cp -r ddprof-lib/build/reports/coverage /coverage-out/reports"
expect_contains "export jacoco" "$log" "cp -r ddprof-test/build/jacoco /coverage-out/jacoco"
expect_contains "export classes" "$log" "cp -r ddprof-lib/build/classes/java/main /coverage-out/classes"
expect_contains "gradle exit preserved" "$log" "|| rc=\$?;"
expect_contains "export clears previous data" "$log" "rm -rf /coverage-out/cell.properties /coverage-out/.cell.properties.tmp /coverage-out/reports /coverage-out/jacoco /coverage-out/classes"
expect_contains "export publishes properties last" "$log" "> /coverage-out/.cell.properties.tmp && mv -f /coverage-out/.cell.properties.tmp /coverage-out/cell.properties"
expect_not_contains "plain repo has no common-dir mount" "$log" "$COMMON_DIR:$COMMON_DIR"
expect_contains "plain repo trusts only the mounted .git" "$log" "git config --global --add safe.directory /source/.git"
[[ -d "$out_dir" ]] && pass || fail "--coverage-out directory was not created"

output=$(run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$out_dir" --tests=FooTest)
expect_contains "coverage honours --tests" "$(cat "$STUB_LOG")" ":ddprof-lib:coverageReport -Ptests=\"\$TESTS_FILTER\""
expect_contains "coverage passes the pattern as env" "$(cat "$STUB_LOG")" "TESTS_FILTER=FooTest"

# --test-max-heap reaches Gradle as -PtestMaxHeap in coverage and plain test runs, and only then.
output=$(run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$out_dir" --test-max-heap=2g)
expect_contains "coverage test heap" "$(cat "$STUB_LOG")" ":ddprof-lib:coverageReport -PtestMaxHeap=2g --no-daemon"
output=$(run_script "$REPO" --libc=glibc --jdk=21 --test-max-heap=1536m)
expect_contains "plain run test heap" "$(cat "$STUB_LOG")" "-PtestMaxHeap=1536m"
output=$(run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$out_dir")
expect_not_contains "no heap by default" "$(cat "$STUB_LOG")" "testMaxHeap"
for bad in "2x" "0g" "g" "2g;id" '2g"' "-1m" ""; do
  if output=$(run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$out_dir" "--test-max-heap=$bad"); then
    fail "--test-max-heap=$bad was accepted"
  else
    expect_contains "--test-max-heap=$bad rejected" "$output" "--test-max-heap must be a JVM heap size"
  fi
done

if STUB_RUN_RC=7 run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$out_dir" >/dev/null; then
  fail "container failure exit code was swallowed"
else
  pass
fi

# ---- run-containers-tests.sh: the container command itself ----
export STUB_SRC="$REPO" STUB_HOME="$TEMP_DIR/home"
mkdir -p "$STUB_HOME"
exec_out="$TEMP_DIR/exec-out"
exec_cell() {
  rm -rf "$TEMP_DIR/ws"
  STUB_EXEC=1 STUB_WS="$TEMP_DIR/ws" STUB_OUT="$exec_out" run_script "$REPO" --libc=glibc --jdk=21 \
    --coverage-out="$exec_out" "$@" >/dev/null
}
# A directory that is not an earlier export is refused, not wiped.
mkdir -p "$exec_out/reports/stale"
rc=0
exec_cell --tests=FooTest 2>/dev/null || rc=$?
[[ $rc -ne 0 && -d "$exec_out/reports/stale" ]] && pass || fail "--coverage-out accepted a directory that is not an export (rc=$rc)"
touch "$exec_out/.coverage-cell"
rc=0
STUB_GRADLE_RC=3 exec_cell --tests=FooTest || rc=$?
[[ $rc -eq 3 ]] && pass || fail "cell exit code $rc is not Gradle's 3"
props=$(cat "$exec_out/cell.properties" 2>/dev/null || true)
expect_contains "properties fields" "$props" $'libc=glibc\narch=aarch64\njdk=21\ntests=FooTest\n'
expect_contains "properties commit" "$props" "commit=$(git -C "$REPO" rev-parse HEAD)"
expect_contains "properties gradle exit" "$props" "gradle_exit=3"
[[ -f "$exec_out/reports/cpp/coverage.json" && -f "$exec_out/jacoco/testCoverage.exec" && -f "$exec_out/classes/A.class" ]] \
  && pass || fail "export did not copy reports, jacoco and classes: $(find "$exec_out" | sort)"
[[ ! -e "$exec_out/reports/stale" && ! -e "$exec_out/reports/coverage" ]] \
  && pass || fail "export kept or nested the previous export: $(find "$exec_out" | sort)"
rc=0
exec_cell || rc=$?
[[ $rc -eq 0 ]] && pass || fail "clean cell exited $rc"
expect_contains "unfiltered tests" "$(cat "$exec_out/cell.properties")" $'tests=\n'
# The export fails when its target vanished (a missing parent fails for root too).
rc=0
rm -rf "$TEMP_DIR/ws"
STUB_EXEC=1 STUB_WS="$TEMP_DIR/ws" STUB_OUT="$TEMP_DIR/missing/out" run_script "$REPO" \
  --libc=glibc --jdk=21 --coverage-out="$exec_out" >/dev/null || rc=$?
[[ $rc -eq 70 ]] && pass || fail "failed export exited $rc, expected 70"
# A run that fails before the export leaves no earlier export behind.
STUB_RUN_RC=125 run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$exec_out" >/dev/null || true
[[ ! -e "$exec_out/cell.properties" && ! -e "$exec_out/reports" ]] \
  && pass || fail "a failed run left the previous export: $(find "$exec_out" | sort)"
[[ -f "$exec_out/.coverage-cell" ]] && pass || fail "a failed run removed the export marker"
# A partial export publishes no cell.properties, so the cell is not merged.
# root reads a mode-000 file, so the failing copy needs a non-root user.
if [[ $(id -u) -ne 0 ]]; then
  rc=0
  STUB_UNREADABLE_CLASS=1 exec_cell || rc=$?
  [[ $rc -eq 70 ]] && pass || fail "partial export exited $rc, expected 70"
  [[ ! -e "$exec_out/cell.properties" ]] && pass || fail "a partial export published cell.properties"
  chmod -R u+rwX "$TEMP_DIR/ws" "$exec_out" 2>/dev/null || true
fi
# Files a host cleanup could not remove (root-owned in a rootful container) do not block
# a retry: the marker, not cell.properties, identifies the directory as an export.
rm -rf "$exec_out"; mkdir -p "$exec_out/reports/stale"; touch "$exec_out/.coverage-cell"
rc=0
exec_cell || rc=$?
[[ $rc -eq 0 && -f "$exec_out/cell.properties" && ! -e "$exec_out/reports/stale" ]] \
  && pass || fail "a leftover export without cell.properties blocked the retry (rc=$rc)"
for mode in --coverage-out="$exec_out" --gtest; do
  if output=$(run_script "$REPO" --libc=glibc --jdk=21 "$mode" --tests=$'A\nB'); then
    fail "--tests with a newline was accepted ($mode)"
  else
    expect_contains "--tests newline rejected ($mode)" "$output" "--tests must not contain a newline"
  fi
done
output=$(run_script "$REPO" --libc=glibc --jdk=21 --tests='com.Foo*Test#run,Bar-1_x')
expect_contains "test pattern passed as env" "$(cat "$STUB_LOG")" "TESTS_FILTER=com.Foo*Test#run,Bar-1_x"
# Shell metacharacters stay literal: the pattern reaches Gradle and cell.properties intact.
rm -rf "$exec_out"; mkdir -p "$exec_out"
exec_cell --tests='Outer$Inner;x "y"' || true
expect_contains "metacharacter pattern in cell.properties" "$(cat "$exec_out/cell.properties" 2>/dev/null)" 'tests=Outer$Inner;x "y"'

# The non-coverage command is unchanged.
output=$(run_script "$REPO" --libc=glibc --jdk=21)
log=$(cat "$STUB_LOG")
expect_contains "default task" "$log" "./gradlew -PCI -PkeepJFRs :ddprof-test:testDebug -Pskip-gtest"
expect_not_contains "default has no export" "$log" "/coverage-out"

# ---- run-containers-tests.sh: worktree sources ----
output=$(run_script "$WORKTREE" --libc=musl --jdk=17 --coverage-out="$out_dir")
log=$(cat "$STUB_LOG")
expect_not_contains "worktree has no common-dir mount" "$log" "$COMMON_DIR:$COMMON_DIR"
expect_contains "worktree trusts only the mounted host clone" "$log" "git config --global --add safe.directory /source/.git"
expect_not_contains "worktree does not trust everything" "$log" 'safe.directory "*"'

# A dirty tracked file and a colon in a mounted path are refused.
git -C "$REPO" ls-files | head -1 > "$TEMP_DIR/tracked"
tracked=$(cat "$TEMP_DIR/tracked")
echo dirty >> "$REPO/$tracked"
if output=$(run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$TEMP_DIR/dirty-out"); then
  fail "a dirty tree was accepted"
else
  expect_contains "dirty tree rejected" "$output" "uncommitted or untracked files"
fi
git -C "$REPO" checkout -q -- "$tracked"
# An earlier export inside the checkout is not a source change; other untracked files are.
in_tree_out="$REPO/coverage-results"
mkdir -p "$in_tree_out/reports"; touch "$in_tree_out/.coverage-cell" "$in_tree_out/cell.properties"
output=$(run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$in_tree_out") \
  && pass || fail "an earlier export inside the checkout was rejected: $output"
touch "$REPO/stray"
if output=$(run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$in_tree_out"); then
  fail "an untracked file beside an in-tree --coverage-out was accepted"
else
  expect_contains "untracked file beside in-tree output" "$output" "uncommitted or untracked files"
fi
rm -f "$REPO/stray"
# The same directory reached through a symlinked alias of the checkout is still excluded.
ln -s "$REPO" "$TEMP_DIR/repo-alias"
output=$(run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$TEMP_DIR/repo-alias/coverage-results") \
  && pass || fail "an earlier export reached through a symlink was rejected: $output"
rm -rf "$in_tree_out" "$TEMP_DIR/repo-alias"
if output=$(run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$TEMP_DIR/a:b"); then
  fail "a colon in --coverage-out was accepted"
else
  expect_contains "colon rejected" "$output" "must not contain a colon"
fi

# ---- run-containers-tests.sh: rejected combinations ----
for bad in "--shell" "--mount" "--matrix" "--config=debug" "--gtest-task=foo_ut"; do
  if output=$(run_script "$REPO" --libc=glibc --jdk=21 --coverage-out="$out_dir" "$bad"); then
    fail "--coverage-out with $bad was accepted"
  else
    expect_contains "--coverage-out with $bad" "$output" "--coverage-out cannot be combined"
  fi
done
if output=$(run_script "$REPO" --libc=glibc --jdk=21 --coverage-out=); then
  fail "empty --coverage-out was accepted"
else
  expect_contains "empty --coverage-out" "$output" "--coverage-out needs a directory"
fi
if run_script "$REPO" --libc=glibc,musl --jdk=21 --coverage-out="$TEMP_DIR/never" >/dev/null; then
  fail "--coverage-out with two cells was accepted"
else
  [[ ! -e "$TEMP_DIR/never" ]] && pass || fail "rejected run created its --coverage-out directory"
fi
if output=$(run_script "$REPO" --libc=glibc,musl --jdk=21 --coverage-out="$out_dir"); then
  fail "--coverage-out with two cells was accepted"
else
  expect_contains "--coverage-out multi-cell" "$output" "--coverage-out runs a single cell"
fi
if output=$(run_script "$REPO" --libc=musl --jdk=21-j9 --coverage-out="$out_dir"); then
  fail "musl J9 coverage cell was accepted"
else
  expect_contains "musl J9 skipped" "$output" "no runnable cells"
fi

# ---- run-containers-tests.sh: JDK image reuse follows the base image ID ----
rm -f "$STUB_LOG.build"
STUB_LABEL=base-1 run_script "$REPO" --libc=glibc --jdk=21 >/dev/null
if [[ -f "$STUB_LOG.build" ]]; then
  fail "JDK image built on the current base was rebuilt: $(cat "$STUB_LOG.build")"
else
  pass
fi
output=$(STUB_LABEL=base-0 run_script "$REPO" --libc=glibc --jdk=21)
expect_contains "stale JDK image rebuilt" "$(cat "$STUB_LOG.build")" "--label java-profiler.base-id=base-1 -t java-profiler-test:glibc-jdk21-aarch64"
expect_contains "stale JDK image message" "$output" "was not built on the current java-profiler-base:glibc-aarch64"
rm -f "$STUB_LOG.build"
STUB_LABEL= run_script "$REPO" --libc=glibc --jdk=21 >/dev/null
expect_contains "unlabeled JDK image rebuilt" "$(cat "$STUB_LOG.build")" "-t java-profiler-test:glibc-jdk21-aarch64"

rm -f "$STUB_LOG.build"
STUB_LABEL=base-1 run_script "$REPO" --libc=glibc --jdk=21 --rebuild-base >/dev/null
expect_contains "--rebuild-base rebuilds the JDK image" "$(cat "$STUB_LOG.build" 2>/dev/null)" "-t java-profiler-test:glibc-jdk21-aarch64"
rm -f "$STUB_LOG.build"
STUB_BASE_ID= STUB_LABEL= run_script "$REPO" --libc=glibc --jdk=21 >/dev/null
expect_contains "unknown base ID rebuilds the JDK image" "$(cat "$STUB_LOG.build" 2>/dev/null)" "-t java-profiler-test:glibc-jdk21-aarch64"

# ---- run-containers-tests.sh: CI-matched cells the test-coverage skill runs ----
output=$(run_script "$REPO" --libc=glibc --jdk=21-graal --coverage-out="$out_dir")
expect_contains "graal coverage image" "$(cat "$STUB_LOG")" "java-profiler-test:glibc-jdk21-graal-aarch64"
if output=$(run_script "$REPO" --libc=glibc --jdk=8 --coverage-out="$out_dir"); then
  fail "glibc aarch64 HotSpot 8 coverage cell was accepted"
else
  expect_contains "glibc aarch64 HotSpot 8 skipped" "$output" "no runnable cells"
fi

# ---- merge-coverage.sh ----
MERGE="$UTILS_DIR/merge-coverage.sh"
SRC="$TEMP_DIR/src"
mkdir -p "$SRC/ddprof-lib/src/main/cpp" "$SRC/ddprof-lib/src/main/java"
git init --quiet "$SRC"
git -C "$SRC" -c user.name=T -c user.email=t@t.invalid -c commit.gpgsign=false \
  commit --quiet --allow-empty -m src
SRC_COMMIT=$(git -C "$SRC" rev-parse HEAD)

# Usage: make_cell <dir> <commit> <jdk> [classes-content]
make_cell() {
  mkdir -p "$1/reports/cpp" "$1/jacoco/children" "$1/classes"
  printf 'libc=glibc\narch=aarch64\njdk=%s\ncommit=%s\ngradle_exit=0\n' "$3" "$2" > "$1/cell.properties"
  echo '{}' > "$1/reports/cpp/coverage.json"
  touch "$1/jacoco/testCoverage.exec" "$1/jacoco/children/child-1.exec"
  echo "${4:-same}" > "$1/classes/A.class"
}
make_cell "$TEMP_DIR/c1" "$SRC_COMMIT" 21
make_cell "$TEMP_DIR/c2" "$SRC_COMMIT" 25-graal
export JACOCO_CLI="$TEMP_DIR/jacococli.jar"
touch "$JACOCO_CLI"

rm -f "$STUB_LOG.gcovr" "$STUB_LOG.java"
output=$("$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged" "$TEMP_DIR/c1" "$TEMP_DIR/c2" 2>&1)
gcovr_args=$(cat "$STUB_LOG.gcovr")
java_args=$(cat "$STUB_LOG.java")
expect_contains "gcovr tracefile 1" "$gcovr_args" "$TEMP_DIR/c1/reports/cpp/coverage.json"
expect_contains "gcovr tracefile 2" "$gcovr_args" "$TEMP_DIR/c2/reports/cpp/coverage.json"
expect_contains "gcovr root" "$gcovr_args" "$SRC/ddprof-lib/src/main/cpp"
expect_contains "gcovr merge mode" "$gcovr_args" "--merge-mode-functions=separate"
expect_contains "jacoco merges child exec" "$java_args" "$TEMP_DIR/c2/jacoco/children/child-1.exec"
expect_contains "jacoco merges task exec" "$java_args" "$TEMP_DIR/c1/jacoco/testCoverage.exec"
expect_contains "jacoco report classes" "$java_args" "$TEMP_DIR/c1/classes"
summary=$(cat "$TEMP_DIR/merged/summary.md")
expect_contains "summary cells" "$summary" "| glibc | aarch64 | 25-graal |  |  | 0 | yes | yes |"
expect_not_contains "unfiltered run has no banner" "$summary" "Filtered run"
expect_contains "summary cpp" "$summary" "lines: 50.0% (1 out of 2)"
expect_contains "summary java" "$summary" "line: 75.0% (3 out of 4)"
expect_not_contains "identical classes do not warn" "$output" "differ from"

make_cell "$TEMP_DIR/c3" "$SRC_COMMIT" 17 other
output=$("$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged3" "$TEMP_DIR/c1" "$TEMP_DIR/c3" 2>&1)
expect_contains "differing classes warn" "$output" "classes in $TEMP_DIR/c3 differ"
expect_contains "differing classes in summary" "$(cat "$TEMP_DIR/merged3/summary.md")" "| 17 |  |  | 0 | yes | partial (classes differ) |"

# The reference is the classes most cells share, not the first cell's.
output=$("$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged3b" "$TEMP_DIR/c3" "$TEMP_DIR/c1" "$TEMP_DIR/c2" 2>&1)
expect_contains "majority classes are the reference" "$(cat "$STUB_LOG.java")" "$TEMP_DIR/c1/classes"
expect_contains "outlier cell is partial" "$(cat "$TEMP_DIR/merged3b/summary.md")" "| 17 |  |  | 0 | yes | partial (classes differ) |"
expect_contains "majority cell is complete" "$(cat "$TEMP_DIR/merged3b/summary.md")" "| 25-graal |  |  | 0 | yes | yes |"

rm -f "$TEMP_DIR/c3/reports/cpp/coverage.json"
output=$("$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged4" "$TEMP_DIR/c1" "$TEMP_DIR/c3" 2>&1)
expect_contains "missing tracefile warns" "$output" "$TEMP_DIR/c3 has no C++ tracefile"
expect_contains "missing tracefile in summary" "$(cat "$TEMP_DIR/merged4/summary.md")" "| 0 | no (no tracefile) |"

make_cell "$TEMP_DIR/c4" "0000000000000000000000000000000000000000" 11
if output=$("$MERGE" --source-root="$SRC" --out="$TEMP_DIR/m" "$TEMP_DIR/c1" "$TEMP_DIR/c4" 2>&1); then
  fail "cells from different commits were merged"
else
  expect_contains "commit mismatch" "$output" "other cells from $SRC_COMMIT"
fi
if output=$("$MERGE" --source-root="$SRC" --out="$TEMP_DIR/m" "$TEMP_DIR/c4" 2>&1); then
  fail "source root at another commit was accepted"
else
  expect_contains "source mismatch" "$output" "--source-root is at $SRC_COMMIT"
fi
mkdir -p "$TEMP_DIR/empty"
if output=$("$MERGE" --source-root="$SRC" --out="$TEMP_DIR/m" "$TEMP_DIR/empty" 2>&1); then
  fail "cell without cell.properties was accepted"
else
  expect_contains "missing properties" "$output" "has no cell.properties"
fi
if output=$("$MERGE" --source-root="$TEMP_DIR" --out="$TEMP_DIR/m" "$TEMP_DIR/c1" 2>&1); then
  fail "non-checkout source root was accepted"
else
  expect_contains "bad source root" "$output" "is not a java-profiler checkout"
fi

# Filtered cells, stale output, empty commit, zero counters, zero cells.
make_cell "$TEMP_DIR/c5" "$SRC_COMMIT" 21
echo "tests=FooTest" >> "$TEMP_DIR/c5/cell.properties"
mkdir -p "$TEMP_DIR/merged5/cpp"
touch "$TEMP_DIR/merged5/cpp/stale.html" "$TEMP_DIR/merged5/.merge-coverage-output"
"$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged5" "$TEMP_DIR/c5" >/dev/null 2>&1
summary=$(cat "$TEMP_DIR/merged5/summary.md")
expect_contains "filtered banner" "$summary" "Filtered run"
expect_contains "filter column" "$summary" "| 21 | FooTest |"
[[ ! -e "$TEMP_DIR/merged5/cpp/stale.html" ]] && pass || fail "--out kept an earlier merge's report"

# Java column: no .exec files, and .exec files but no classes in any cell.
make_cell "$TEMP_DIR/c9" "$SRC_COMMIT" 11
rm -f "$TEMP_DIR/c9/jacoco/testCoverage.exec" "$TEMP_DIR/c9/jacoco/children/child-1.exec"
"$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged9" "$TEMP_DIR/c1" "$TEMP_DIR/c9" >/dev/null 2>&1
expect_contains "no exec column" "$(cat "$TEMP_DIR/merged9/summary.md")" "| 11 |  |  | 0 | yes | no (no JaCoCo data) |"
rm -rf "$TEMP_DIR/c10"
make_cell "$TEMP_DIR/c10" "$SRC_COMMIT" 8
rm -rf "$TEMP_DIR/c10/classes"
"$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged10" "$TEMP_DIR/c10" >/dev/null 2>&1
summary=$(cat "$TEMP_DIR/merged10/summary.md")
expect_contains "no classes column" "$summary" "| 8 |  |  | 0 | yes | no (no classes in any cell) |"
expect_contains "no classes summary" "$summary" "(no cell exported classes)"

# A cell whose Gradle was killed is left out of both reports.
make_cell "$TEMP_DIR/c11" "$SRC_COMMIT" 17
sed -i.bak 's/^gradle_exit=0$/gradle_exit=137/' "$TEMP_DIR/c11/cell.properties"
rm -f "$STUB_LOG.java"
output=$("$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged11" "$TEMP_DIR/c1" "$TEMP_DIR/c11" 2>&1)
expect_contains "killed cell warns" "$output" "Gradle was killed in $TEMP_DIR/c11 (exit 137)"
expect_contains "killed cell column" "$(cat "$TEMP_DIR/merged11/summary.md")" \
  "| 17 |  |  | 137 | no (Gradle killed, exit 137) | no (Gradle killed, exit 137) |"
expect_not_contains "killed cell tracefile" "$(cat "$STUB_LOG.gcovr")" "$TEMP_DIR/c11/"
# A cell's excluded tests and the cells that never exported are shown in summary.md.
make_cell "$TEMP_DIR/c12" "$SRC_COMMIT" 25
echo "excluded_tests=a.B,c.D" >> "$TEMP_DIR/c12/cell.properties"
"$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged12" --missing="musl x64 8-librca" --missing="glibc aarch64 17" \
  "$TEMP_DIR/c1" "$TEMP_DIR/c12" >/dev/null 2>&1
sum12=$(cat "$TEMP_DIR/merged12/summary.md")
expect_contains "excluded tests column header" "$sum12" "| excluded tests |"
expect_contains "excluded tests value" "$sum12" "| 25 |  | a.B,c.D | 0 |"
expect_contains "missing cells heading" "$sum12" "Cells that never exported (not in the totals):"
expect_contains "missing cell listed" "$sum12" "- musl x64 8-librca"
expect_contains "second missing cell listed" "$sum12" "- glibc aarch64 17"
"$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged13" "$TEMP_DIR/c1" >/dev/null 2>&1
expect_not_contains "no missing section without --missing" "$(cat "$TEMP_DIR/merged13/summary.md")" "never exported"
expect_not_contains "killed cell exec" "$(cat "$STUB_LOG.java")" "$TEMP_DIR/c11/"

# A tracefile gcovr rejects is named and left out; the rest and the Java report are still written.
rc=0
output=$(STUB_GCOVR_REJECT=c2/reports "$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged12" \
  "$TEMP_DIR/c1" "$TEMP_DIR/c2" 2>&1) || rc=$?
[[ $rc -eq 2 ]] && pass || fail "rejected tracefile exited $rc, expected 2"
expect_contains "rejected tracefile named" "$output" "gcovr rejected the tracefile of $TEMP_DIR/c2"
summary=$(cat "$TEMP_DIR/merged12/summary.md" 2>/dev/null || true)
expect_contains "rejected tracefile column" "$summary" "| 25-graal |  |  | 0 | no (gcovr rejected tracefile) | yes |"
expect_contains "other cell still in C++ report" "$summary" "| 21 |  |  | 0 | yes | yes |"
expect_contains "rejected tracefile keeps cpp report" "$summary" "- C++ report:"
expect_contains "rejected tracefile keeps java report" "$summary" "- Java report:"
# Tracefiles gcovr accepts alone but cannot merge: no C++ report, Java still written.
rc=0
output=$(STUB_GCOVR_FAIL_MERGE=1 "$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged13" \
  "$TEMP_DIR/c1" "$TEMP_DIR/c2" 2>&1) || rc=$?
[[ $rc -eq 2 ]] && pass || fail "failed gcovr merge exited $rc, expected 2"
summary=$(cat "$TEMP_DIR/merged13/summary.md" 2>/dev/null || true)
expect_contains "failed merge column" "$summary" "| 21 |  |  | 0 | no (gcovr merge failed) | yes |"
expect_contains "failed merge summary" "$summary" "(gcovr failed:"
expect_not_contains "failed merge has no cpp link" "$summary" "- C++ report:"
expect_contains "failed merge keeps java report" "$summary" "- Java report:"

# Every tracefile rejected points at the host gcovr, not at each cell.
rc=0
output=$(STUB_GCOVR_REJECT=reports/cpp "$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged14" \
  "$TEMP_DIR/c1" "$TEMP_DIR/c2" 2>&1) || rc=$?
[[ $rc -eq 2 ]] && pass || fail "all tracefiles rejected exited $rc, expected 2"
expect_contains "all rejected blames host gcovr" "$output" "gcovr rejected every tracefile; check the host gcovr"
expect_contains "all rejected still names the cells" "$output" "rejected the tracefile of $TEMP_DIR/c2"
expect_not_contains "all rejected lists no cpp report" "$output" "cpp/index.html"
summary=$(cat "$TEMP_DIR/merged14/summary.md" 2>/dev/null || true)
expect_contains "all rejected column" "$summary" "| 21 |  |  | 0 | no (gcovr rejected tracefile) | yes |"
expect_contains "all rejected summary" "$summary" "(gcovr failed:"
expect_not_contains "all rejected has no cpp link" "$summary" "- C++ report:"
[[ -z "$(ls -A "$TEMP_DIR/merged14/cpp")" ]] && pass || fail "all rejected left files in cpp/: $(ls "$TEMP_DIR/merged14/cpp")"
# One cell's rejected tracefile is that cell's problem, not the host gcovr's.
output=$(STUB_GCOVR_REJECT=reports/cpp "$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged15" \
  "$TEMP_DIR/c1" 2>&1) || true
expect_contains "single rejected cell named" "$output" "rejected the tracefile of $TEMP_DIR/c1"
expect_not_contains "single rejected cell does not blame host" "$output" "check the host gcovr"
# Without gcovr the Java report and summary.md are still written.
if [[ ! -x /usr/bin/gcovr && ! -x /bin/gcovr ]]; then
  mv "$STUB_BIN/gcovr" "$STUB_BIN/gcovr.off"
  rc=0
  output=$(PATH="$STUB_BIN:/usr/bin:/bin" "$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged16" \
    "$TEMP_DIR/c1" 2>&1) || rc=$?
  mv "$STUB_BIN/gcovr.off" "$STUB_BIN/gcovr"
  [[ $rc -eq 2 ]] && pass || fail "missing gcovr exited $rc, expected 2: $output"
  expect_contains "missing gcovr reported" "$output" "gcovr not found"
  summary=$(cat "$TEMP_DIR/merged16/summary.md" 2>/dev/null || true)
  expect_contains "missing gcovr column" "$summary" "| 21 |  |  | 0 | no (gcovr not found) | yes |"
  expect_contains "missing gcovr keeps java report" "$summary" "- Java report:"
fi

# --out must be empty or an earlier merge output.
mkdir -p "$TEMP_DIR/notmerge/cpp"
touch "$TEMP_DIR/notmerge/cpp/keep.cpp"
if output=$("$MERGE" --source-root="$SRC" --out="$TEMP_DIR/notmerge" "$TEMP_DIR/c1" 2>&1); then
  fail "a non-merge --out was accepted"
else
  expect_contains "non-merge out" "$output" "neither empty nor an earlier merge output"
fi
[[ -f "$TEMP_DIR/notmerge/cpp/keep.cpp" ]] && pass || fail "a rejected --out lost its files"

make_cell "$TEMP_DIR/c6" "" 21
if output=$("$MERGE" --source-root="$SRC" --out="$TEMP_DIR/m" "$TEMP_DIR/c6" "$TEMP_DIR/c1" 2>&1); then
  fail "cell without a commit was merged"
else
  expect_contains "empty commit" "$output" "$TEMP_DIR/c6 has no commit in cell.properties"
fi

if output=$("$MERGE" --source-root="$SRC" --out="$TEMP_DIR/m" 2>&1); then
  fail "merge without cells was accepted"
else
  expect_contains "no cells" "$output" "no cell directories given"
fi

STUB_XML='<report name="r"><counter type="BRANCH" missed="0" covered="0"/></report>' \
  "$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged7" "$TEMP_DIR/c1" >/dev/null 2>&1
expect_contains "zero-total counter" "$(cat "$TEMP_DIR/merged7/summary.md")" "branch: 0.0% (0 out of 0)"

# JaCoCo CLI download: the jar must match the pinned SHA-256.
cat > "$STUB_BIN/curl" <<'EOF'
#!/usr/bin/env bash
while [[ $# -gt 0 ]]; do
  if [[ "$1" == "-o" ]]; then printf '%s' "${STUB_JAR:-jar}" > "$2"; fi
  shift
done
EOF
chmod +x "$STUB_BIN/curl"
pinned=$(sed -n 's/^JACOCO_CLI_SHA256="\(.*\)"$/\1/p' "$MERGE")
if output=$(env -u JACOCO_CLI "$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged8" "$TEMP_DIR/c1" 2>&1); then
  fail "JaCoCo CLI with a wrong checksum was used"
else
  expect_contains "checksum mismatch" "$output" "SHA-256 mismatch"
  [[ ! -e "$TEMP_DIR/merged8/tools/org.jacoco.cli-0.8.14-nodeps.jar" ]] && pass || fail "mismatched jar was kept"
fi
[[ ${#pinned} -eq 64 ]] && pass || fail "merge-coverage.sh has no pinned SHA-256"
# A merge that failed midway (merged8, checksum mismatch) can be rerun into the same --out.
if "$MERGE" --source-root="$SRC" --out="$TEMP_DIR/merged8" "$TEMP_DIR/c1" >/dev/null 2>&1; then
  pass
else
  fail "rerun into a failed merge's --out was rejected"
fi
summary=$(cat "$TEMP_DIR/merged8/summary.md" 2>/dev/null || true)
expect_contains "cpp link when written" "$summary" "- C++ report:"
expect_contains "java link when written" "$summary" "- Java report:"
expect_not_contains "no java link without report" "$(cat "$TEMP_DIR/merged10/summary.md")" "- Java report:"
merge_version=$(sed -n 's/^JACOCO_VERSION="\(.*\)"$/\1/p' "$MERGE")
build_version=$(sed -n 's/^ *toolVersion = "\(.*\)"$/\1/p' "$UTILS_DIR/../ddprof-test/build.gradle.kts")
[[ -n "$merge_version" && "$merge_version" == "$build_version" ]] \
  && pass || fail "JACOCO_VERSION $merge_version differs from ddprof-test toolVersion $build_version"

# --help prints the whole option list, down to its last line.
help_out=$("$UTILS_DIR/run-containers-tests.sh" --help)
expect_contains "--help lists --test-max-heap" "$help_out" "--test-max-heap=SIZE"
expect_contains "--help lists --coverage-out" "$help_out" "--coverage-out=DIR"
expect_contains "--help ends with --help" "$help_out" "--help                   (show this help)"

# ---- export-coverage-cell.sh ----
EXP="$TEMP_DIR/exp"
mkdir -p "$EXP/utils" "$EXP/ddprof-lib/src/main/cpp" "$EXP/ddprof-lib/src/main/java"
cp "$UTILS_DIR/export-coverage-cell.sh" "$EXP/utils/"
touch "$EXP/ddprof-lib/src/main/cpp/a.cpp" "$EXP/ddprof-lib/src/main/java/A.java"
git init --quiet "$EXP"
git -C "$EXP" add -A
git -C "$EXP" -c user.name=T -c user.email=t@t.invalid -c commit.gpgsign=false commit --quiet -m exp
EXP_COMMIT=$(git -C "$EXP" rev-parse HEAD)
mkdir -p "$EXP/ddprof-lib/build/reports/coverage/cpp" "$EXP/ddprof-test/build/jacoco" "$EXP/ddprof-lib/build/classes/java/main"
echo '{}' > "$EXP/ddprof-lib/build/reports/coverage/cpp/coverage.json"
touch "$EXP/ddprof-test/build/jacoco/testCoverage.exec" "$EXP/ddprof-lib/build/classes/java/main/A.class"
export_cell() { "$EXP/utils/export-coverage-cell.sh" --libc=glibc --arch=x64 --jdk=25 "$@" 2>&1; }

exp_out="$TEMP_DIR/exp-out"
export_cell --out="$exp_out" --gradle-exit=3 --tests='Foo$Bar' --excluded=a.B,c.D >/dev/null
props=$(cat "$exp_out/cell.properties")
expect_contains "export properties" "$props" $'libc=glibc\narch=x64\njdk=25\ntests=Foo$Bar\nexcluded_tests=a.B,c.D\ncommit='"$EXP_COMMIT"$'\ngradle_exit=3'
[[ -f "$exp_out/reports/cpp/coverage.json" && -f "$exp_out/jacoco/testCoverage.exec" && -f "$exp_out/classes/A.class" ]] \
  && pass || fail "export did not copy reports, jacoco and classes"
[[ ! -e "$exp_out/.cell.properties.tmp" ]] && pass || fail "export left its temporary properties file"

# A later export replaces the earlier one, and skips outputs the run did not produce.
touch "$exp_out/jacoco/stale.exec"
rm -rf "$EXP/ddprof-lib/build/classes"
export_cell --out="$exp_out" --gradle-exit=0 >/dev/null
[[ ! -e "$exp_out/jacoco/stale.exec" && ! -e "$exp_out/classes" && -f "$exp_out/jacoco/testCoverage.exec" ]] \
  && pass || fail "re-export kept stale data or invented classes"
expect_contains "re-export properties" "$(cat "$exp_out/cell.properties")" $'tests=\nexcluded_tests=\ncommit='

# --since: data older than the run's start marker is left out, newer data is exported.
since_out="$TEMP_DIR/exp-since"
touch -t 201001010000 "$EXP/run-start"
touch -t 200001010000 "$EXP/ddprof-lib/build/reports/coverage/cpp/coverage.json" "$EXP/ddprof-test/build/jacoco/testCoverage.exec"
export_cell --out="$since_out" --gradle-exit=1 --since="$EXP/run-start" >/dev/null
[[ ! -e "$since_out/reports" && ! -e "$since_out/jacoco" ]] \
  && pass || fail "--since exported reports or JaCoCo data from before the run"
[[ -f "$since_out/cell.properties" ]] && pass || fail "--since export has no cell.properties"
echo '{"fresh":1}' > "$EXP/ddprof-lib/build/reports/coverage/cpp/fresh.json"
echo fresh > "$EXP/ddprof-test/build/jacoco/testSlowCoverage.exec"
export_cell --out="$since_out" --gradle-exit=0 --since="$EXP/run-start" >/dev/null
[[ -f "$since_out/reports/cpp/fresh.json" && -f "$since_out/jacoco/testSlowCoverage.exec" ]] \
  && pass || fail "--since left out data written after the start marker"
[[ ! -e "$since_out/reports/cpp/coverage.json" && ! -e "$since_out/jacoco/testCoverage.exec" ]] \
  && pass || fail "--since exported an old file next to a fresh one"
# CI passes a path relative to the checkout: it must resolve from where the script was started.
rel_out="$TEMP_DIR/exp-since-rel"
(cd "$EXP" && ./utils/export-coverage-cell.sh --libc=glibc --arch=x64 --jdk=25 --out="$rel_out" --gradle-exit=0 --since=run-start >/dev/null 2>&1)
[[ -f "$rel_out/reports/cpp/fresh.json" && -f "$rel_out/jacoco/testSlowCoverage.exec" && ! -e "$rel_out/reports/cpp/coverage.json" ]] \
  && pass || fail "a relative --since path did not select the fresh data"
# A fresh file whose name contains a newline is copied whole.
nl_name=$'new\nline.json'
echo '{"nl":1}' > "$EXP/ddprof-lib/build/reports/coverage/cpp/$nl_name"
export_cell --out="$TEMP_DIR/exp-newline" --gradle-exit=0 --since="$EXP/run-start" >/dev/null 2>&1
[[ -f "$TEMP_DIR/exp-newline/reports/cpp/$nl_name" ]] && pass || fail "a fresh file with a newline in its name was not exported"
rm -f "$EXP/ddprof-lib/build/reports/coverage/cpp/$nl_name"
nl_dir=$'dir\n'
mkdir -p "$EXP/ddprof-lib/build/reports/coverage/cpp/$nl_dir"
echo '{"nl":2}' > "$EXP/ddprof-lib/build/reports/coverage/cpp/$nl_dir/in.json"
export_cell --out="$TEMP_DIR/exp-newline-dir" --gradle-exit=0 --since="$EXP/run-start" >/dev/null 2>&1
[[ -f "$TEMP_DIR/exp-newline-dir/reports/cpp/$nl_dir/in.json" ]] && pass || fail "a fresh file under a directory with a trailing newline was not exported"
rm -r "$EXP/ddprof-lib/build/reports/coverage/cpp/$nl_dir"
[[ -z "$(ls -A "$TEMP_DIR/exp-newline" | grep fresh-list)" ]] && pass || fail "the scan list was left in the export"
# A directory find cannot read stops the export: incomplete data must not get a cell.properties.
mkdir -p "$EXP/ddprof-lib/build/reports/coverage/cpp/locked"
echo x > "$EXP/ddprof-lib/build/reports/coverage/cpp/locked/hidden.json"
chmod 000 "$EXP/ddprof-lib/build/reports/coverage/cpp/locked"
if [[ -r "$EXP/ddprof-lib/build/reports/coverage/cpp/locked/hidden.json" ]]; then
  echo "SKIP: unreadable-directory export case (permissions are ignored for this user)"
else
  if out=$(export_cell --out="$TEMP_DIR/exp-locked" --gradle-exit=0 --since="$EXP/run-start"); then
    fail "an unreadable report directory did not stop the export"
  else
    expect_contains "unreadable directory is reported" "$out" "could not list the files of ddprof-lib/build/reports/coverage"
    [[ ! -e "$TEMP_DIR/exp-locked/cell.properties" ]] && pass || fail "an incomplete export got a cell.properties"
  fi
fi
chmod 755 "$EXP/ddprof-lib/build/reports/coverage/cpp/locked"
rm -r "$EXP/ddprof-lib/build/reports/coverage/cpp/locked"

if out=$(export_cell --out="$TEMP_DIR/exp-since2" --gradle-exit=0 --since="$EXP/no-such-file"); then fail "a missing --since file was accepted"; else expect_contains "since must exist" "$out" "--since must name an existing file"; fi

# The exported cell is what merge-coverage.sh reads.
mkdir -p "$EXP/ddprof-lib/build/classes/java/main"
touch "$EXP/ddprof-lib/build/classes/java/main/A.class"
export_cell --out="$exp_out" --gradle-exit=0 >/dev/null
output=$("$MERGE" --source-root="$EXP" --out="$TEMP_DIR/exp-merged" "$exp_out" 2>&1) && pass || fail "merge rejected an exported cell: $output"
expect_contains "merged export" "$(cat "$TEMP_DIR/exp-merged/summary.md")" "| glibc | x64 | 25 |  |  | 0 | yes | yes |"

# A directory that is not an earlier export is refused and left intact.
mkdir -p "$TEMP_DIR/not-export/jacoco"
touch "$TEMP_DIR/not-export/jacoco/keep.exec"
if output=$(export_cell --out="$TEMP_DIR/not-export" --gradle-exit=0); then
  fail "export into a foreign directory was accepted"
else
  expect_contains "foreign directory refused" "$output" "neither empty nor an earlier coverage export"
fi
[[ -f "$TEMP_DIR/not-export/jacoco/keep.exec" && ! -e "$TEMP_DIR/not-export/cell.properties" ]] \
  && pass || fail "export into a foreign directory changed it"

for bad in "--out=$TEMP_DIR/never-exp" "--out=$TEMP_DIR/never-exp --gradle-exit=x" "--out=$TEMP_DIR/never-exp --gradle-exit=" \
           "--gradle-exit=0" "--out=$TEMP_DIR/never-exp --gradle-exit=0 --bogus=1"; do
  # shellcheck disable=SC2086
  if export_cell $bad >/dev/null; then fail "export accepted: $bad"; else pass; fi
done
[[ ! -e "$TEMP_DIR/never-exp/cell.properties" ]] && pass || fail "rejected export wrote cell.properties"
if output=$(export_cell --out="$TEMP_DIR/never-exp" --gradle-exit=0 --tests=$'a\nb'); then
  fail "a newline in --tests was accepted"
else
  expect_contains "newline rejected" "$output" "must not contain a newline"
fi

# ---- Workflow wiring: the conditions that keep coverage informational and the report uploaded ----
WF_DIR="$SCRIPT_DIR/../../.github/workflows"
COVERAGE_WF=$(cat "$WF_DIR/coverage.yml")
RELEASE_WF=$(cat "$WF_DIR/release-validated.yml")
informational='continue-on-error: ${{ inputs.informational || false }}'
[[ $(grep -cF "$informational" "$WF_DIR/coverage.yml") -eq 5 ]] \
  && pass || fail "pin, three cell jobs and merge must all carry the informational continue-on-error"
expect_contains "merge runs after failed cells" "$COVERAGE_WF" "if: \${{ !cancelled() && needs.pin.outputs.sha != '' }}"
expect_contains "cells need a pinned commit" "$COVERAGE_WF" "if: \${{ needs.pin.outputs.sha != '' }}"
expect_not_contains "a failed jobs lookup is not swallowed" "$COVERAGE_WF" "could not list the matrix jobs"
expect_contains "jobs lookup goes to a file so its failure stops the step" "$COVERAGE_WF" "--jq '.jobs[].name' > jobs.txt"
expect_contains "an empty expected set stops the step" "$COVERAGE_WF" "[ -s expected.txt ] || {"
expect_contains "C++ report uploaded without summary" "$COVERAGE_WF" "hashFiles('merged/cpp/index.html') != ''"
expect_not_contains "no run cancels another" "$COVERAGE_WF" "cancel-in-progress"
expect_not_contains "no temporary pull_request trigger" "$COVERAGE_WF" "pull_request"
expect_contains "release calls coverage informationally" "$RELEASE_WF" "informational: true"
expect_contains "release coverage honors skip_tests, dry run or not" "$RELEASE_WF" "if: \${{ inputs.release_type != 'retag' && inputs.skip_tests != true }}"
notes_job=$(sed -n '/^  coverage-release-notes:/,/^  create-release:/p' "$WF_DIR/release-validated.yml")
expect_contains "release notes job waits for the release and coverage" "$notes_job" "needs: [validate-inputs, create-release, coverage]"
expect_contains "release notes only after a real release" "$notes_job" "needs.create-release.result == 'success' && inputs.dry_run != true && (inputs.release_type == 'retag' || needs.coverage.result == 'success')"
expect_contains "release notes job is informational" "$notes_job" "continue-on-error: true"
expect_contains "release notes skip a missing report" "$notes_job" "hashFiles('merged/summary.md') != ''"
expect_contains "release notes use the script" "$notes_job" "./utils/post-coverage-release-notes.sh --tag=\"v_\${RELEASE_VERSION}\""
expect_contains "a retag removes the stale coverage section" "$notes_job" "if: \${{ inputs.release_type == 'retag' }}"
expect_contains "retag removal uses --remove" "$notes_job" '--tag="v_${RELEASE_VERSION}" --remove'
expect_contains "notes verify the release commit" "$notes_job" '--commit="$RELEASE_COMMIT"'
expect_contains "merge retry sees every attempt" "$COVERAGE_WF" "jobs?filter=all"
expect_contains "no-export runs still list the missing cells" "$COVERAGE_WF" 'no cell exported'
expect_contains "cell exports only data written by its run" "$(cat "$SCRIPT_DIR/../../.github/actions/coverage_cell/action.yml")" "--since=coverage-run-start"
expect_contains "cell marks the start of its run" "$(cat "$SCRIPT_DIR/../../.github/actions/coverage_cell/action.yml")" "touch coverage-run-start"
expect_contains "cell artifacts are replaceable on re-run" "$(cat "$SCRIPT_DIR/../../.github/actions/coverage_cell/action.yml")" "overwrite: true"
expect_contains "merged artifact is replaceable on re-run" "$COVERAGE_WF" "overwrite: true"
create_needs=$(grep -F 'needs: [validate-inputs, pre-release-tests, pre-release-slow-tests]' "$WF_DIR/release-validated.yml" || true)
[[ -n "$create_needs" ]] && pass || fail "create-release needs list changed; update this test"
expect_not_contains "create-release does not wait for coverage" "$create_needs" "coverage"

# ---- post-coverage-release-notes.sh ----
NOTES="$UTILS_DIR/post-coverage-release-notes.sh"
rn="$TEMP_DIR/relnotes"
mkdir -p "$rn/merged" "$rn/bin"
cat > "$rn/merged/summary.md" <<'SUMMARY'
# Merged coverage

- Commit: `0123456789abcdef0123456789abcdef01234567`

| libc | arch | jdk |
|---|---|---|
| glibc | x64 | 25 |

## C++ (debug build)

```text
lines: 87.0% (29711 out of 34160)
```

## Java

```text
line: 78.0% (400 out of 513)
```
SUMMARY
# gh stub: the release exists once $RN_STATE/body does (or after $RN_APPEAR view calls).
cat > "$rn/bin/gh" <<'STUB'
#!/usr/bin/env bash
printf '%s\n' "$*" >> "$RN_STATE/calls"
case "$1 $2" in
  "release view")
    if [[ "$*" == *--json* ]]; then cat "$RN_STATE/body"; exit 0; fi
    if [[ -n "${RN_APPEAR:-}" ]]; then
      n=$(cat "$RN_STATE/views" 2>/dev/null || echo 0); echo $((n + 1)) > "$RN_STATE/views"
      (( n + 1 >= RN_APPEAR )) || exit 1
    fi
    [[ -f "$RN_STATE/body" ]] ;;
  api\ repos/*) echo "${RN_TAG_SHA:-0123456789abcdef0123456789abcdef01234567}" ;;
  "release edit")
    while [[ $# -gt 0 ]]; do [[ "$1" == --notes-file ]] && cp "$2" "$RN_STATE/body"; shift; done ;;
esac
STUB
chmod +x "$rn/bin/gh"
export RN_STATE="$rn/state"
mkdir -p "$RN_STATE"
printf '## What is Changed\n* a fix\n' > "$RN_STATE/body"
RN_SHA=0123456789abcdef0123456789abcdef01234567
run_notes() { PATH="$rn/bin:$PATH" "$NOTES" "$@" 2>&1; }

out=$(run_notes --commit="$RN_SHA" --tag=v_1.2.3 --merged-dir="$rn/merged" --run-url=https://github.com/o/r/actions/runs/9 --poll=1 --timeout=2)
body=$(cat "$RN_STATE/body")
expect_contains "notes keep the generated body" "$body" "* a fix"
expect_contains "notes get a coverage section" "$body" "## Test coverage"
expect_contains "notes link the run" "$body" "([workflow run](https://github.com/o/r/actions/runs/9))"
expect_contains "summary sections become subsections" "$body" "### C++ (debug build)"
expect_contains "summary totals are included" "$body" "lines: 87.0% (29711 out of 34160)"
expect_not_contains "summary title is dropped" "$body" "# Merged coverage"
expect_contains "edit targets the tag" "$(cat "$RN_STATE/calls")" "release edit v_1.2.3 --notes-file"

run_notes --commit="$RN_SHA" --tag=v_1.2.3 --merged-dir="$rn/merged" --poll=1 --timeout=2 >/dev/null
body=$(cat "$RN_STATE/body")
[[ $(grep -c 'coverage-report:start' <<< "$body") -eq 1 && $(grep -c '^## Test coverage' <<< "$body") -eq 1 ]] \
  && pass || fail "a second run did not replace the coverage section"
expect_contains "a second run keeps the generated body" "$body" "* a fix"
expect_not_contains "a second run drops the old run link" "$body" "workflow run"

printf '' > "$RN_STATE/body"
run_notes --commit="$RN_SHA" --tag=v_1.2.3 --merged-dir="$rn/merged" --poll=1 --timeout=2 >/dev/null
[[ "$(head -n 1 "$RN_STATE/body")" == "<!-- coverage-report:start -->" ]] && pass || fail "empty notes did not start with the section"

# A report of another commit is refused, and so are a short or missing commit.
printf '## What is Changed\n* a fix\n' > "$RN_STATE/body"; : > "$RN_STATE/calls"
if out=$(run_notes --tag=v_1.2.3 --commit=ffffffffffffffffffffffffffffffffffffffff --merged-dir="$rn/merged" --poll=1 --timeout=1); then
  fail "a report of another commit was accepted"
else
  expect_contains "report of another commit is refused" "$out" "not on ffffffffffffffffffffffffffffffffffffffff"
  expect_not_contains "no edit for another commit" "$(cat "$RN_STATE/calls")" "release edit"
fi
if out=$(run_notes --tag=v_1.2.3 --commit=0123456 --merged-dir="$rn/merged"); then fail "a short commit was accepted"; else expect_contains "commit must be a full SHA" "$out" "--commit must be the full 40-character SHA"; fi
if out=$(run_notes --tag=v_1.2.3 --merged-dir="$rn/merged"); then fail "a missing commit was accepted"; else expect_contains "commit is required" "$out" "--commit must be the full 40-character SHA"; fi

# A start marker without an end marker (hand-edited notes) aborts instead of cutting the text after it.
printf 'intro\n<!-- coverage-report:start -->\nhand-written text\n' > "$RN_STATE/body"; : > "$RN_STATE/calls"
if out=$(run_notes --tag=v_1.2.3 --commit="$RN_SHA" --merged-dir="$rn/merged" --poll=1 --timeout=1); then
  fail "notes with an unclosed marker were edited"
else
  expect_contains "unclosed marker is reported" "$out" "without a matching end marker"
  expect_not_contains "unclosed marker leaves the notes alone" "$(cat "$RN_STATE/calls")" "release edit"
  expect_contains "unclosed marker keeps the text" "$(cat "$RN_STATE/body")" "hand-written text"
fi

# The tag moved (a retag) since the run measured the report: refuse, and edit nothing.
printf '## What is Changed\n* a fix\n' > "$RN_STATE/body"; : > "$RN_STATE/calls"
if out=$(RN_TAG_SHA=fedcba9876543210fedcba9876543210fedcba98 run_notes --tag=v_1.2.3 --commit="$RN_SHA" --merged-dir="$rn/merged" --poll=1 --timeout=1); then
  fail "a report for a moved tag was accepted"
else
  expect_contains "moved tag is reported" "$out" "points to fedcba9876543210fedcba9876543210fedcba98 now"
  expect_not_contains "moved tag is not edited" "$(cat "$RN_STATE/calls")" "release edit"
fi

# A second start marker inside an open block would let the first end marker hide the text between.
printf 'intro\n<!-- coverage-report:start -->\nlost?\n<!-- coverage-report:start -->\nnew\n<!-- coverage-report:end -->\n' > "$RN_STATE/body"; : > "$RN_STATE/calls"
if out=$(run_notes --tag=v_1.2.3 --remove --poll=1 --timeout=1); then
  fail "notes with a nested start marker were edited"
else
  expect_contains "nested start marker is reported" "$out" "without a matching end marker"
  expect_not_contains "nested start marker leaves the notes alone" "$(cat "$RN_STATE/calls")" "release edit"
fi

# --remove cuts the section out and keeps the rest; it needs no report.
printf '## What is Changed\n* a fix\n' > "$RN_STATE/body"
run_notes --tag=v_1.2.3 --commit="$RN_SHA" --merged-dir="$rn/merged" --poll=1 --timeout=1 >/dev/null
out=$(run_notes --tag=v_1.2.3 --remove --poll=1 --timeout=1)
expect_contains "remove reports" "$out" "Coverage section removed from the notes of v_1.2.3"
expect_not_contains "remove drops the section" "$(cat "$RN_STATE/body")" "Test coverage"
expect_not_contains "remove drops the markers" "$(cat "$RN_STATE/body")" "coverage-report"
expect_contains "remove keeps the generated body" "$(cat "$RN_STATE/body")" "* a fix"

# The release appears after two polls: the script waits for it.
mkdir -p "$rn/state2"
printf 'notes\n' > "$rn/state2/body"
out=$(RN_STATE="$rn/state2" RN_APPEAR=3 run_notes --commit="$RN_SHA" --tag=v_1.2.4 --merged-dir="$rn/merged" --poll=1 --timeout=10)
expect_contains "waits for the release" "$out" "Coverage report added to the notes of v_1.2.4"
[[ $(cat "$rn/state2/views") -ge 3 ]] && pass || fail "did not poll until the release existed"

# No release within the timeout: fail, and do not edit anything.
mkdir -p "$rn/state3"
if out=$(RN_STATE="$rn/state3" run_notes --commit="$RN_SHA" --tag=v_1.2.5 --merged-dir="$rn/merged" --poll=1 --timeout=1); then
  fail "a missing release was accepted"
else
  expect_contains "times out on a missing release" "$out" "release v_1.2.5 did not exist after 1s"
  expect_not_contains "no edit without a release" "$(cat "$rn/state3/calls")" "release edit"
fi

for bad in "1.2.3" "v_1.2" "v_1.2.3;x" "v_1.2.3 --draft" ""; do
  if run_notes --commit="$RN_SHA" --tag="$bad" --merged-dir="$rn/merged" --poll=1 --timeout=1 >/dev/null; then fail "tag [$bad] was accepted"; else pass; fi
done
mkdir -p "$rn/empty"
if out=$(run_notes --commit="$RN_SHA" --tag=v_1.2.3 --merged-dir="$rn/empty"); then fail "dir without summary was accepted"; else expect_contains "needs summary.md" "$out" "must hold the summary.md"; fi
if out=$(run_notes --commit="$RN_SHA" --tag=v_1.2.3 --merged-dir="$rn/merged" --run-url="javascript:x"); then fail "non-https run url was accepted"; else expect_contains "run url must be https" "$out" "must be an https URL"; fi
if out=$(run_notes --commit="$RN_SHA" --tag=v_1.2.3 --merged-dir="$rn/merged" --poll=0); then fail "zero poll was accepted"; else expect_contains "poll must be positive" "$out" "--poll at least 1"; fi

echo "$TESTS tests, $FAILED failed"
[[ $FAILED -eq 0 ]]
