<!-- Copyright 2026, Datadog, Inc. -->

# Code Coverage

`:ddprof-lib:coverageReport` produces two coverage reports from one run:

| Report | Tool | Sources | Output |
|--------|------|---------|--------|
| C++ | gcovr | gtest binaries + Java integration tests | `ddprof-lib/build/reports/coverage/cpp/index.html`, tracefile `.../cpp/coverage.json` |
| Java | JaCoCo | Java integration tests (incl. child JVMs) | `ddprof-lib/build/reports/coverage/java/html/index.html`, `.../java/jacoco.xml` |

Coverage is opt-in. Pass `-PenableCoverage`, or none of the coverage tasks exist.

```bash
./.claude/commands/build-and-summarize :ddprof-lib:coverageReport -PenableCoverage
```

A full run takes about 30 minutes. It builds an instrumented library and gtests,
then runs `gtestCoverage`, `:ddprof-test:testCoverage` and
`:ddprof-test:testSlowCoverage`.

## What the C++ Report Measures

The `coverage` build configuration (`configureCoverage` in `ConfigurationPresets.kt`)
is built on `configureDebug`: `-O0 -g -DDEBUG`, plus `--coverage
-fprofile-update=atomic`. The C++ report therefore covers **only the debug variant**
of the native code:

- Code under `#ifndef DEBUG` is never compiled into the coverage build. It never shows
  as covered, even if the release build runs it on every sample.
- Code under `#ifdef DEBUG` (test seams, `datadog.UnwindFailure` recording,
  `DEBUG_ASSERT_NOT_IN_SIGNAL()`) is compiled in and counts toward coverage, although it does not
  exist in the shipped library.
- Behavior that only differs with optimizations on (inlining, tail calls, frame
  layout seen by the stack walkers) is not exercised.

Read the C++ numbers as "lines the debug build executed", not as coverage of the
release library.

`-fprofile-update=atomic` is required. Plain counter updates race between profiler
threads and signal handlers, and produce negative branch counts (GCC bug 68080) that
gcovr refuses to parse.

## Prerequisites

`checkCoverageTools` runs before any coverage build or test. It reports every missing
tool at once, with an install hint, and fails before the long build starts.

| Tool | Needed for | Checked |
|------|-----------|---------|
| C++ compiler that links `--coverage -fprofile-update=atomic` | Instrumented library and gtests. Clang needs its profile runtime (`compiler-rt` / `libclang-rt-dev`), gcc needs libgcov | Always |
| gcov matching the compiler | gcovr reads `.gcda` files with it: `gcov-<N>` for `g++-<N>`, `llvm-cov-<N> gcov` for `clang++-<N>`, `xcrun llvm-cov gcov` for Apple clang. Clang vs. GCC is decided from the compiler's `--version` banner, not its name; a clang under another name (e.g. `c++` via update-alternatives) uses the `llvm-cov` next to the binary it resolves to, else `llvm-cov` on PATH | Always |
| Google Test | `gtestCoverage`. Without gtest the gtest tasks are skipped with only a warning, and the C++ report silently loses the gtest half | Always |
| make | `buildNativeLibs`, which builds the gtests' helper libraries | Linux only |
| gcovr **8.3+** | The C++ report. Older versions lack flags the report passes (`--gcov-ignore-parse-errors=negative_hits.warn_once_per_file`, `--gcov-suspicious-hits-threshold`, `--merge-mode-functions`). Distro packages are usually too old; install from PyPI | Only when `coverageReport` is in the task graph |

Pick a different compiler with `-Pnative.forceCompiler=<path>`. The gcov tool is
derived from that compiler's path.

## Tasks

All tasks exist only with `-PenableCoverage`.

```
:ddprof-lib:coverageReport          # Both reports; depends on all tasks below
:ddprof-lib:checkCoverageTools      # Preflight tool check; every coverage task depends on it
:ddprof-lib:gtestCoverage           # gtests against the coverage config (gtestCoverage_<test> per binary)
:ddprof-lib:assembleCoverageJar     # Instrumented library JAR (never published)
:ddprof-test:testCoverage           # Java tests against the instrumented library, with JaCoCo
:ddprof-test:testSlowCoverage       # Same, for tests tagged `slow`
:ddprof-test:jacocoTestReport       # Java half of coverageReport
```

`cleanGtestCoverageData` and `:ddprof-test:cleanLibCoverageData` delete old `.gcda`
files before the tests run, because gcov adds to existing counts. The coverage test
tasks therefore never report `UP-TO-DATE`.

JaCoCo instruments only `testCoverage` and `testSlowCoverage`. Other test tasks run
against unmodified bytecode, because JaCoCo's injected methods and probe arrays would
appear in the allocation and stack samples those tests assert on. Child JVMs started
by `AbstractProcessProfilerTest` get the agent through `JACOCO_AGENT_JAR` /
`JACOCO_CHILD_DIR` / `JACOCO_INCLUDES`. On musl, the test tasks are `Exec` tasks; the
agent is attached to them explicitly.

Within those tasks, every agent instruments only ddprof-lib's classes, the only classes
the report covers. The `includes` list names each class, derived from ddprof-lib's
source file names. A package wildcard would not narrow it: the tests share the
`com.datadoghq.profiler` package root, and JaCoCo's `*` also matches `.`.

## Test Failures

When `coverageReport` is in the task graph, failures in `testCoverage` and
`testSlowCoverage` are deferred: each failing task writes a marker file to
`ddprof-test/build/coverage-deferred-failures/`, and both reports are written first.
`:ddprof-test:checkCoverageTestFailures`, a finalizer of `coverageReport`, then fails
and names the failed tasks. As a finalizer it also runs when gcovr fails, so a gcovr
error does not hide test failures. Deferral is decided from the resolved task graph,
so it also applies to abbreviated task names (`covRep`).

Running `testCoverage` without the report fails on test failures as usual.
`gtestCoverage` failures are not deferred: the gtest plugin runs with `failFast`, so a
failing gtest stops the build before the report.

## Containers

`utils/run-containers-tests.sh` base images include gcovr from PyPI, and `llvm` on
glibc for the unversioned `llvm-cov`. The script reuses cached images, so a base image
cached before these packages were added lacks them. Pass `--rebuild-base` once per
libc and architecture. Each JDK image records the ID of the base image it was built
on, and the script rebuilds it when that base image changes.

`--coverage-out=DIR` runs the report for one cell and copies the reports, the JaCoCo
`.exec` files, the classes they were recorded against and a `cell.properties` file to
`DIR` (see [utils/README.md](../../utils/README.md)). A failing gtest stops the build
before the report, so that cell exports no C++ tracefile.

```bash
./utils/run-containers-tests.sh --libc=musl --arch=aarch64 --jdk=21 --test-max-heap=2g --coverage-out=build/cov/musl-aarch64-21
```

## Merging Platforms

One run covers one libc, architecture and test JVM. Code that only runs on another
platform (aarch64 stack walking, musl paths, J9 support) shows as not covered.
`utils/merge-coverage.sh` merges `--coverage-out` directories built from one commit:
gcovr merges the `coverage.json` tracefiles, and the JaCoCo CLI merges the `.exec`
files and reports against one cell's classes. Every container builds with OpenJDK 21
(Temurin on glibc, Liberica on musl), whose class files match in practice; the script warns when they differ. The host's
gcovr must be at least as new as the containers': an older one rejects their
tracefiles with "Wrong format version". A cell whose Gradle was killed by a signal
(`gradle_exit` 128 or more) holds partial data and is left out of both reports. When
gcovr fails, the script leaves out the cells whose tracefile it rejects and merges the
rest. There is no C++ report when gcovr is missing or the rest still fails to merge.
The script still writes the Java report and `summary.md`, then exits with 2. The
`test-coverage` skill runs the host's native architecture on glibc and musl
(the oldest and newest JDK of OpenJ9, GraalVM and HotSpot, no emulation) and merges it.

## CI

The `coverage` GitHub workflow (`.github/workflows/coverage.yml`, manual dispatch) runs the
coverage build natively on 14 cells, each with `-PtestMaxHeap=2g`:

| Runner | JDKs |
|---|---|
| glibc x64 | 8, 25, 8-j9, 17-j9, 17-graal, 25-graal |
| glibc aarch64 | 17, 25, 8-j9, 17-j9, 17-graal, 25-graal |
| musl x64 (Alpine container) | 8-librca, 25-librca |

The aarch64 cells exclude `FrozenVirtualThreadStackTest` and `HighArityVirtualThreadStackTest`
with `-PcoverageExcludeTests` (a comma-separated list of test patterns, applied to the Java
coverage test tasks; the musl tasks reject it). Under the instrumented build their 1 ms sampling takes tens of minutes
or misses the tests' 10 s deadline on that runner (JDK 25). `FrozenVirtualThreadStackTest`
passes in the regular aarch64 jobs. Their coverage is missing from the merged report.

Every cell builds the commit that a `pin` job resolved, exports itself with
`.github/actions/coverage_cell` (`utils/export-coverage-cell.sh`) and uploads a
`coverage-cell-<libc>-<arch>-<jdk>` artifact. A merge job runs `merge-coverage.sh` on the
downloaded cells and uploads the `coverage-merged` artifact. A cell that fails still exports
what it measured. A cell that failed before it could export (for example during JDK setup) is
listed in `summary.md` under "Cells that never exported", and an `excluded tests` column shows
what each cell left out. Musl aarch64 and a
schedule are not wired up.

`release-validated.yml` calls the same workflow on the release commit (`target_sha`) with
`informational: true`, also on a dry run (a dry run creates no release, so it only produces the report); an explicit `skip_tests` skips coverage on a dry run too. `create-release` does not depend on it, and the flag turns a failed
cell or merge into a success, so a coverage failure never blocks the release. The
`cache-jdks` call job cannot take `continue-on-error`: if the JDK cache fails, the run
concludes as failed. The run also stays open until coverage finishes (up to about 3.5 hours, the timeout of a cell plus the merge),
which delays the release train's completion report. The `coverage-merged` artifact of the
run holds the release's coverage.

### Release notes

After a real release, the `coverage-release-notes` job of `release-validated.yml` runs
`utils/post-coverage-release-notes.sh` on the release's `coverage-merged` artifact. It adds a
"Test coverage" section to the GitHub release notes, replacing its own section on a re-run. The
job is informational (`continue-on-error`), so a failure never fails the release run, and it is
skipped on dry runs and emergency releases (`skip_tests`). After a retag it removes the section instead, because the draft keeps its notes while the release moves to another commit. It runs from the dispatched
ref, so a patch branch that predates the script gets no section. The run keeps the report
(artifacts expire after the repository's retention period); the notes keep its numbers.
