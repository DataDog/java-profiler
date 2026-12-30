<!-- Copyright 2026, Datadog, Inc. -->

# Testing Guide

This document describes the complete test strategy for the java-profiler project:
what runs where, what each tier is designed to catch, and how to run each tier
locally.

## Overview

Tests are split across four tiers based on what they detect and what infrastructure
they require. The memory overhead check runs next to them:

| Tier | System | When | Sanitizers | Purpose |
|------|--------|------|-----------|---------|
| **C++ unit tests** | GitLab | Every branch push | ASan + TSan (+ optimised release build) | Data races and memory errors in native internals |
| **Java functional tests** | GitHub Actions | Every PR/push (debug; label opt-ins in `ci-opt-in.yml`); nightly (ASan, slow tests) | ASan (nightly or `test:asan` label) | Correctness + memory errors in JVMTI paths |
| **dd-trace integration** | GitLab | Every branch push (not `release/*`) | None | Compatibility with the tracer agent |
| **Chaos / reliability** | GitLab | Scheduled pipelines; PRs with `test:reliability` label | None | Long-duration stability and probabilistic crash detection |
| **Memory overhead check** | GitLab | Every PR pipeline | None | Native-memory budget of the profiler; see [MemoryOverheadCheck](MemoryOverheadCheck.md) |

---

## Source Checks and Guard Tests

The `markdown-links` job installs the Markdown parser and runs the link checker
separately from Gradle's `qualityChecks` task. The `guard-tests` job installs both
parsers for the parser-dependent guard suites; `script-tests` runs the hermetic suites.
To run the link checker or guard suites locally, first run the
[guard parser setup](../../utils/README.md#guard-parser-setup).

## Tier 1 — C++ Unit Tests (Every Branch Push)

**Pipeline:** `.gitlab/sanitizer-tests/.gitlab-ci.yml`, `sanitizer` stage

**Jobs:** `gtest-asan-amd64`, `gtest-tsan-amd64`, `gtest-asan-arm64`, `gtest-tsan-arm64`,
`gtest-release-amd64`, `gtest-release-arm64`

**Gradle tasks:** `:ddprof-lib:buildGtestAsan`, `:ddprof-lib:buildGtestTsan`,
`:ddprof-lib:buildGtestRelease` (compile + link only). The CI job then runs the
binaries under `ddprof-lib/build/bin/gtest/<config>_<test>/` directly from the shell
via `.gitlab/scripts/run-gtest-quarantine.sh`, because the Gradle daemon swallows
child-process output when fd 1/2 are not a terminal.

CI build images are pinned by digest (`BUILD_IMAGE_*` variables). A Dockerfile change takes effect only after a `rebuild-images` pipeline (`REBUILD_IMAGES="<image>"`) has built and pushed the image and the resulting digest has been re-pinned in the same PR. A PR that edits an image Dockerfile while still pinning the old or a placeholder digest is incomplete. Before review, check that the pinned digest comes from a rebuild that includes the change (for example, the build log shows the newly installed package).

**Runs on:** amd64 and aarch64, using the standard `BUILD_IMAGE_X64` / `BUILD_IMAGE_ARM64`
images, on every branch push. Skipped for GitLab merge-request pipelines and for
JDK-integration triggers (`JDK_VERSION`/`DEBUG_LEVEL`/`HASH`/`DOWNSTREAM` set).

**Flake handling:** every attempt runs all binaries of the configuration, each with
`--gtest_output=xml:` JUnit XML under `ddprof-lib/build/test-results/gtest/<config>/`.
The run goes through the shared retry/quarantine machinery
(`.github/scripts/run_tests_with_retry.sh`): two attempts, and a failing test only
excuses the job when it is on `ddprof-test/quarantine.txt` for the cell
`glibc-<config>-<arch>`. A binary that exits non-zero without producing its XML —
sanitizer abort or signal — marks the run cut short and gates regardless of the list.

The `release` jobs are not sanitizers: they are the only jobs that compile the gtests
with optimisation, so they catch defects that only appear once the optimiser runs
(e.g. a fixture frame folded away by a tail call). Both sanitizer presets build
without `-O` and with `-fno-optimize-sibling-calls`.

The C++ gtest suite in `ddprof-lib/src/test/cpp/` exercises profiler internals
directly, without a JVM. This makes both ASan and TSan effective:

- **ASan** (`-fsanitize=address,undefined`) detects buffer overflows, use-after-free,
  and pointer arithmetic errors in the signal handler path and native data structures.
- **TSan** (`-fsanitize=thread`) detects data races between signal handlers, profiling
  threads, and class-unload callbacks — exactly the class of bug most likely to
  produce intermittent JVM crashes in the field.

TSan is only viable at this tier. The JVM binary contains intentional unsynchronized
patterns (lock-free GC internals, biased locking) that produce too many false
positives in the Java functional tier. `gradle/sanitizers/tsan.supp` captures
suppressions from earlier attempts. The CI jobs run the gtest binaries directly with
no suppressions (`TSAN_OPTIONS` carries `halt_on_error=1`, set by the runner so
the first race kills the binary before gtest writes a passing JUnit XML — see the
flake-handling note above; any pre-existing `TSAN_OPTIONS` value is preserved, so
an operator setting suppressions in the job would silently re-enable them), so the
suppressions file is not applied there today. Running
`:ddprof-lib:gtestTsan` through Gradle
does pass the tsan config's `TSAN_OPTIONS` (including `suppressions=gradle/sanitizers/tsan.supp`)
to the binaries.

**Why GitLab and not GitHub Actions:** TSan requires `vm.mmap_rnd_bits ≤ 28` and its
re-exec fallback (`personality(ADDR_NO_RANDOMIZE)`) to handle ASLR conflicts. GitHub
Actions' ubuntu-latest runners have `vm.mmap_rnd_bits=32` and their seccomp profile
blocks the `personality` syscall. The Datadog GitLab runners have stable kernel
settings tuned for benchmark workloads.

**Process-wide state.** All tests in one `*_ut.cpp` file run in one binary and share its singletons (`Profiler::instance()`, `JVMThread`, `ThreadLocal` keys). A test that changes such state (e.g. latches `Profiler` into `ERROR`) restores it before each retry attempt and before it returns. State with no reset path (a created pthread key, `JVMThread::_tid`) is never forced from a test; reach the path under test without it, not through a test-only `friend` in a production header.

**Key test files:**

| File | Covers |
|------|--------|
| `dictionary_ut.cpp` / `stringDictionary_ut.cpp` | `Dictionary` / `StringDictionary` lookup, bounded insert, collect and clear |
| `thread_teardown_safety_ut.cpp` | Signal delivery during `ProfiledThread` TLS clear and delete |
| `profiler_null_calltrace_buffer_ut.cpp` | Null calltrace buffer guard in the JVMTI sample path (PROF-14679) |
| `stress_callTraceStorage.cpp` | `CallTraceStorage` under concurrent write pressure |
| `test_callTraceStorage.cpp` | `CallTraceStorage` buffer swap correctness |
| `sigaction_interception_ut.cpp` | `sigaction` interception correctness and re-entrancy |
| `signalOrigin_ut.cpp` | Signal origin detection and classification |
| `spinLock_ut.cpp` | `SpinLock` / `OptionalSharedLockGuard` spin budget and contention |

**Local run:**
```bash
# Individual sanitizer configs (Linux only; asan/tsan are inactive on macOS
# and on musl, so these tasks do not exist there)
./gradlew :ddprof-lib:gtestAsan
./gradlew :ddprof-lib:gtestTsan

# All active configs on this host
./gradlew :ddprof-lib:gtest

# Specific test: gtest<Config>_<file name without .cpp>
./gradlew :ddprof-lib:gtestAsan_dictionary_ut
```

Prerequisites on Ubuntu:
```bash
sudo apt-get install -y libgtest-dev libgmock-dev cmake g++ clang
```

The sanitizer runtimes are bundled with `g++` and `clang` on modern Ubuntu — no
separate `libasan` or `libtsan` package is needed.

On TSan failure the report is written to stderr and appears directly in the GitLab
job log.

---

## Tier 2 — Java Functional Tests (GitHub Actions)

**Workflows:** `.github/workflows/ci.yml` (PRs and pushes) and
`.github/workflows/nightly.yml`, both calling the reusable `test_workflow.yml`

**Action pinning:** pin remote `uses:` references to a full commit SHA, not a mutable
version tag. Local reusable workflows use a relative path with no ref. Pin steps of
one action, such as CodeQL `init` and `analyze`, to the same SHA. The scheduled
`dependabot-automerge.yml` workflow attempts to merge Dependabot PRs.

**Gradle task:** `:ddprof-test:test<Config>` (or `:ddprof-test:testSlow<Config>` for
slow tests), with `-Pskip-gtest` in the nightly runs

**Runs on:** amd64 and aarch64 × glibc and musl ×
HotSpot / OpenJ9 / Zing (17, 21 on glibc; debug/release only) / GraalVM / IBM / Liberica across JDK 8–25. The exact JDK matrix
per platform lives in `test_workflow.yml`; musl jobs drop `asan`/`tsan` configs.

**Triggers:**
- `ci.yml`: every PR and push runs the `debug` config; PR labels add more (below).
- `nightly.yml`: 03:00 UTC (and `workflow_dispatch`) runs `asan`, slow `debug`, slow
  `asan`, and a 120 s fuzz run (`:ddprof-lib:fuzz:fuzz -Pfuzz-duration=120`).

The Java functional tests run the profiler as a JVMTI agent attached to a real JVM
and assert correctness: allocation profiling reports the right classes, CPU samples
land on the right frames, class unloading is handled cleanly, wall-clock profiling
produces expected output.

ASan is applied here even though the JVM is not instrumented, because
`libjavaProfiler.so` is instrumented and ASan intercepts memory errors in JVMTI
callback paths — actual `GetStackTrace` calls, real `SampledObjectAlloc` events, real
class load/unload sequences — that cannot be fully replicated in C++ unit tests.

TSan is not run against the Java functional tests (see Tier 1 rationale above).

C++ gtests are skipped in the nightly (`-Pskip-gtest`) because they already run on
every branch push in Tier 1.

**Test configurations triggered by PR labels** (optional, in addition to the always-on
debug build). The four GitHub Actions opt-ins below run in the separate
`ci-opt-in.yml` workflow, which a label event admits only for its own coverage
and which never cancels the baseline `CI Run` workflow. Each label applied when
the PR is opened fires its own label event, and each new commit re-runs the
coverage the PR's labels request:

| Label | Effect |
|-------|--------|
| `test:release` | Run Java functional tests with release library (`test-release` job) |
| `test:asan` | Run Java functional tests with ASan library on the PR (`test-asan` job) |
| `test:tsan` | Run Java functional tests with TSan library on the PR (`test-tsan` job; expect JVM false positives) |
| `test:fuzz` | Run the libFuzzer targets on the PR (`fuzz` job, GitHub Actions) |

The `test:reliability` label opts into the Tier 4 reliability + chaos matrix
instead, which runs as a GitLab child pipeline rather than in `ci-opt-in.yml`.

**Local run:**
```bash
# Match the nightly configuration
./gradlew :ddprof-test:testAsan -Pskip-gtest

# Run against a specific JDK and libc in a container (close to CI)
./utils/run-containers-tests.sh --config=asan --jdk=21 --libc=glibc

# Run a single test
./gradlew :ddprof-test:testAsan -Ptests=AllocationProfilerTest -Pskip-gtest
```

### CStack template lifecycle

`CStackInjector` retains safe declared modes in order, including duplicates. J9 accepts
only `dwarf`; pre-17 ARM64 accepts `vm*` before CI rules apply. In CI, musl x64 excludes
`vm*` and musl ARM64 excludes `vmx`. Zing separately selects `no` without filtering.

When every declared mode is excluded, one invocation is explicitly disabled with a
reason before `BeforeEachCallback` and inherited profiler setup. JUnit still constructs
the test instance; the cstack constructor value serves only as disabled-invocation metadata.

Keep JUnit execution conditions active. Disabled invocations are unavailable coverage,
not passing workload checks. `CStackInjectorPolicyTest` checks selection and real-engine
lifecycle ordering without starting the profiler or changing host platform properties.

On failure the workflow reports affected scenarios to Slack and uploads test reports
as artifacts.

---

## Tier 3 — dd-trace Integration Tests (GitLab, Every Push)

**Pipeline:** `.gitlab/dd-trace-integration/.gitlab-ci.yml`

**Runtime matrix:** JDK 8, 11, 17, 21 and 25 on HotSpot and OpenJ9; JDK 17 and 21 on Zing.

| Architecture | libc | HotSpot | OpenJ9 | Zing |
|--------------|------|---------|--------|------|
| amd64 | glibc | Scheduled | Scheduled (IBM Semeru) | Scheduled (JDK 17, 21) |
| aarch64 | glibc | Scheduled | Scheduled (IBM Semeru) | Scheduled (JDK 17, 21) |
| amd64 | musl | Scheduled | Not applicable (no upstream runtime) | Not applicable (no upstream runtime) |
| aarch64 | musl | Scheduled | Not applicable (no upstream runtime) | Not applicable (no upstream runtime) |

[Upstream OpenJ9 platform support](https://github.com/eclipse-openj9/openj9-docs/blob/e2f1f05b69b04b45c262ea9ed3527e1bb861df08/docs/openj9_support.md)
and Azul Prime (Zing) both require glibc on Linux; neither publishes a musl runtime.

The musl integration matrices omit OpenJ9 and Zing, and Zing glibc schedules only JDK 17 and 21, so those 26 combinations are not scheduled.
The PR reporter counts them as not applicable, not as passes, failures or missing results.
The other 34 configurations still require validation logs; missing results fail the report.

OpenJ9 glibc cells install pinned IBM Semeru JDKs, and Zing glibc cells install pinned Azul Prime (Zing) tarballs through `utils/install-zing.sh`, not distro OpenJDK packages.
Both installers make up to five download attempts within a shared 300-second deadline.
They retry a curl failure, HTTP 408, 429 or 5xx, and a body that is not a gzip tar archive.
A transfer that stays under 100 KiB/s for 30 seconds is aborted and retried.
Any other HTTP status, or the spent deadline, fails the cell.
Each archive must match its pinned SHA-256. The OpenJ9 installer fails the cell on a mismatch without a retry; the Zing installer treats it like a download failure and retries within the same deadline (asserted by `test_install_zing.sh`).
Direct musl provisioning for OpenJ9 or Zing fails closed, as do failed downloads and invalid JDK archives.

`verify-jvm.sh` checks `java.vm.name` and the JDK major (`25` or `25.*`; `1.8.*` for JDK 8) before prerequisites and tests.
A mismatch or failed identity query fails the cell. The verified identity is in the job log.
Selector and identity regression tests run in `shell-unit-tests`.

**Triggers:** every branch push; skipped on `release/*` branches, when
`CI_PIPELINE_SOURCE` is `merge_request_event` (GitLab merge-request pipeline), or when
JDK integration variables are set (`JDK_VERSION`, `DEBUG_LEVEL`, `HASH`, `DOWNSTREAM`)

This tier patches the latest `dd-java-agent.jar` snapshot with the locally built
`ddprof.jar` and runs integration tests against the combined agent. The patch
replaces the bundled (relocated) profiler classes inside the agent with the version
under test, keeping the classloader/relocation path identical to production.

It tests end-to-end agent startup, profiling data collection, and tracer/profiler
co-existence across the applicable runtime matrix. Failures are posted as PR comments
and published to GitHub Pages as a compatibility matrix.

**Gating and quarantine.** The integration jobs themselves run with `allow_failure`,
so the gate is the exit code of `post-pr-comment.sh`: it fails the pipeline when a
cell's `VALIDATION_FAILED` is not quarantined or when a cell produced no validation
log. Both scenarios of a cell always run (`run-integration-test.sh` collects both
logs before reporting). A flaky cell+scenario gets an entry in
`.gitlab/dd-trace-integration/quarantine.txt` — `<cell-glob>/<scenario> | PROF-<n> |
added | review_by | reason`, same ticket and expiry discipline as
`ddprof-test/quarantine.txt` — rendered as quarantined in the PR comment instead of
turning the pipeline red. `validate-dd-trace-quarantine` validates the list (format,
ticket, dates, cell globs against scheduled cells only, so musl/OpenJ9 entries fail) in the same pipelines and fails
them on a malformed, ticketless, or expired entry.

No sanitizers are applied here. The goal is compatibility verification, not crash
or race detection.

**Manual trigger:** The `DD_TRACE_VERSION` variable can be set to test against a
specific dd-java-agent snapshot version rather than auto-detecting the latest.

---

## Tier 4 — Chaos and Reliability (GitLab)

**Pipelines:** `.gitlab/reliability/.gitlab-ci.yml` (scheduled pipelines only) and
`.gitlab/reliability/pr-child.gitlab-ci.yml` (child pipeline generated for PRs carrying
the `test:reliability` label; same matrix, `RUNTIME=120`)

**Runs on:** amd64 and aarch64

This tier runs long-duration workloads designed to provoke probabilistic crashes and
stability regressions that bounded-time unit tests cannot reliably trigger.

### Reliability variants (`jit` and `memory`)

Runs `renaissance.jar akka-uct` under the profiler for `RUNTIME` seconds (default
3600 in the scheduled pipeline, overridable by a schedule variable; job timeout 6 h).
Tests `profiler` and `profiler+tracer` configurations against `gmalloc`, `jemalloc`,
and `tcmalloc` allocators. Detects crashes that require sustained JIT compilation
churn and GC pressure to manifest.

The `memory` variant additionally monitors RSS over time (via `memwatch.log`) and
runs `memory_trend_check.py` to detect upward memory trends.

### Chaos variant

`.gitlab/reliability/chaos_check.sh` is a thin CI wrapper around
`utils/run-chaos-harness.sh`, which patches a `dd-java-agent.jar` with the ddprof jar
under test and runs the `ddprof-stresstest` chaos harness (`src/chaos`) under
continuous antagonist load. Matrix: `profiler` / `profiler+tracer` × `gmalloc` /
`jemalloc` / `tcmalloc` × `CHAOS_JDK` (`21.0.3-tem`, `25.0.3-tem`, `21-zing`).

Scheduled and PR `chaos:build` jobs share the recipe in `.gitlab/common.yml` and
use the same amd64 Temurin 21 build image. The PR child builds `chaos.jar` from
its own checkout for both chaos matrices. Non-chaos jobs do not download it.

The PR chaos jobs fail before launching the harness if the artifact is missing or
empty. `CHAOS_JDK` selects the workload JVM, not the build JVM. The PR jobs still
get the ddprof snapshot version from `get-versions` and download it from Maven.

Antagonists are implemented in `ddprof-stresstest/src/chaos/java/com/datadoghq/profiler/chaos/`
and selected by name in `Main.create()`. The default set is defined in
`utils/run-chaos-harness.sh` (`DEFAULT_ANTAGONISTS`); `trace-context` is only included
for `profiler+tracer` because `@Trace` is a no-op without the tracer. Examples:

| Antagonist | What it stresses |
|-----------|-----------------|
| `thread-churn` | Batches of short-lived threads (64 by default) racing signal delivery, stack walking and `RefCountGuard` slot allocation/release |
| `classloader-churn` | Rapid class definition and GC, `StringDictionary` insert/collect/clear races |
| `alloc-storm` | Continuous allocation pressure against the allocation profiler |
| `vthread-churn` | Virtual thread mount/unmount lifecycle against wall-clock profiling |
| `trace-context` | Trace context propagation under concurrent profiling (`profiler+tracer` only) |

See `Main.create()` for the complete list (`bounded-pool`, `context-hop`,
`consumer-group`, `hidden-class-churn`, `direct-memory`, `weakref-wave`, `dump-storm`,
`reapply-context-value`, `reference-chain-leak`, ...).

A non-zero harness exit fails the cell. Check `err.log`, and check `hs_err.log` if
Java produced one. If `chaos:build` fails, check the producer log for cells that
never started. Scheduled failures go to Slack; PR results go to the PR comment.

If the JAR artifact has expired, rerun the producer before retrying a chaos cell.

No sanitizers are used. Tier 4 catches races that require hours at production-scale
concurrency to trigger with meaningful probability.

### Shared reliability runner

Scheduled and opt-in PR reliability jobs use the same architecture-specific
[image pins](../../.gitlab/benchmarks/images.yml). The upstream JDK configuration also
references the amd64 pin. Speedlab uses separate images.

The Ubuntu 24.04 recipe installs `build-essential` for inline chaos builds, along
with the system C++ runtime, allocator libraries and Python plotting packages.
A recipe change alone does not change the images CI runs.

Before updating the pins together:

- Build `benchmarks-amd64` and `benchmarks-arm64` with `rebuild-images`. Verify the
  signature for each exact digest; a proposed pin does not establish signing success.
- On each native architecture, run scheduled and opt-in PR chaos against the
  candidate digest. Verify that the PR cells download the prebuilt `chaos.jar`.
  Separately verify an inline `chaos.jar` build from a clean checkout on each image.
- Run the separate JIT and memory workloads on the same candidate digests. Confirm
  the matching native ddprof library loaded and require an explicit memory trend
  verdict; a green job alone is not evidence of either.
- For the upstream JDK benchmark, establish the effective job and image digest
  before using its result as evidence for the replacement amd64 image.

### JDK integration tests

`.gitlab/jdk-integration/.gitlab-ci.yml` handles upstream testing against custom JDK
builds. It is triggered externally (from the `async-profiler-build` pipeline) with
specific `JDK_VERSION`, `DEBUG_LEVEL`, and `HASH` parameters and runs `testDebug`
against that JDK build. This is used to validate compatibility with unreleased JDK
versions.

The job uses the same two-JDK split as `functional-tests.sh`: Gradle runs on a
JDK 17+ installed via SDKMAN (`21.0.3-tem`), because Gradle 9 cannot start on older
JDKs and the JDK under test can be any version. The JDK under test is the custom
build shipped in the `openjdk-build:${JDK_VERSION}-${DEBUG_LEVEL}-${HASH}` image;
`.gitlab/jdk-integration/select_test_jdk.sh` locates it under `/usr/lib/jvm` and the
job exports its home as `JAVA_TEST_HOME`, which is the variable the profiler-test
Gradle plugin resolves the test JVM from (`PlatformUtils.testJavaHome()`). With
several JDKs in the image the selector prefers the one whose path contains
`JDK_VERSION` and fails instead of guessing. The job echoes `java -version` for both
JVMs, so the selected JDK is visible in the job log; shell tests for the selector
run in the `shell-unit-tests` job.

---

## Benchmarks

GitLab CI does not run a Renaissance benchmark pipeline. The `benchmarks` page on GitHub Pages keeps the historical
Renaissance results and receives no new runs.

The reliability jobs still use `renaissance.jar` as a workload, not as a benchmark.

The `benchmarks` stage has optional manual triggers for Speedlab child pipelines that measure
profiling overhead.
See [SpeedlabBenchmarks](SpeedlabBenchmarks.md).

---

## Why the Split

| Bug class | Caught by |
|-----------|-----------|
| Data race in native data structures (signal handler vs. mutator) | Tier 1 — TSan gtest |
| Memory corruption in signal handler path | Tier 1 — ASan gtest |
| Memory error in JVMTI callback path | Tier 2 — ASan Java functional |
| Correctness regression (wrong profiling output) | Tier 2 — Java functional |
| Tracer / profiler incompatibility | Tier 3 — dd-trace integration |
| Probabilistic crash under sustained load | Tier 4 — chaos / reliability |
| JDK-version-specific crash | Tier 4 — JDK integration |

**Tier 1** provides the fastest feedback (every branch push, minutes). TSan without a JVM is
definitive for the class of race that has caused the most production crashes: signal
handlers accessing shared data structures concurrently with writers on other threads.

**Tier 2** covers correctness and integration with real JVM behaviour. Some paths
(actual `GetStackTrace` interleaving with class unload, real `SampledObjectAlloc`
callback ordering) are impractical to replicate in C++ unit tests.

**Tier 3** catches regressions in the tracer/profiler integration boundary that would
otherwise only surface after a combined dd-trace-java release.

**Tier 4** provides long-duration soak coverage at realistic concurrency levels,
catching races with per-second probability too low for any bounded CI window.

---

## Local Development

### Quick feedback cycle

```bash
# C++ unit tests — debug build, fast
./gradlew :ddprof-lib:gtestDebug

# Java functional tests — debug build
./gradlew :ddprof-test:testDebug

# Single test
./gradlew :ddprof-test:testDebug -Ptests=WallclockDumpSmokeTest
```

### Sanitizer builds

```bash
# C++ ASan + TSan (no JVM needed)
./gradlew :ddprof-lib:gtestAsan
./gradlew :ddprof-lib:gtestTsan

# Java functional tests under ASan (JVM required)
./gradlew :ddprof-test:testAsan -Pskip-gtest
```

### Coverage

```bash
# C++ (gcovr) + Java (JaCoCo) reports; needs gcovr 8.3+, gtest, make (Linux)
./gradlew :ddprof-lib:coverageReport -PenableCoverage
```

The C++ report covers only the `-O0 -DDEBUG` build. Prerequisites and limits are in
[CodeCoverage](CodeCoverage.md).

### Using containers to approximate CI

`utils/run-containers-tests.sh` defaults to Podman. On macOS use Docker through colima
(`--container=docker`): podman's credential-helper lookup for the Datadog registries
(ddtool) fails outside the CI network and aborts container commands. Run `./utils/run-containers-tests.sh --help` for the full flag list
(`--tests`, `--gtest`, `--gtest-task`, `--mount`, `--rebuild`, `--matrix`, ...).
Cached images are reused until `--rebuild-base` (or `--rebuild`) is passed. Use it
after the base image's package list changes, e.g. to pick up gcovr for coverage runs:
it rebuilds the base image and the JDK image built on it.
Clone mode (the default) builds the committed HEAD, also from a git worktree. On macOS,
the checkout must be in a host directory that the runtime's VM shares, or the script stops
with an error. See [utils/README.md](../../utils/README.md#run-containers-testssh) for the details.

```bash
# Matches the nightly configuration
./utils/run-containers-tests.sh --config=asan --jdk=21 --libc=glibc

# Debug build against a specific JDK
./utils/run-containers-tests.sh --config=debug --jdk=17-j9 --libc=glibc
./utils/run-containers-tests.sh --config=debug --jdk=21-zing --libc=glibc

# Install Zing on a bare Linux host or workspace (SDKMAN! cannot install Zing)
# and run a focused suite: the full testDebug suite still carries the known
# PROF-17119 Zing failures until that fix lands (CI quarantines them).
zing_env="$(./utils/install-zing.sh --version=21 --env)" && eval "$zing_env" && \
  ./.claude/commands/build-and-summarize :ddprof-test:testDebug -Ptests='ContendedCallTraceStorageTest'

# Musl build
./utils/run-containers-tests.sh --config=debug --jdk=21 --libc=musl

# Cross-architecture
./utils/run-containers-tests.sh --arch=aarch64 --config=asan --libc=glibc --jdk=21

# With C++ gtests enabled (disabled by default)
./utils/run-containers-tests.sh --config=asan --jdk=21 --libc=glibc --gtest

# Drop into a shell inside the container (SYS_PTRACE enabled for gdb)
./utils/run-containers-tests.sh --shell
```

### Running the chaos harness locally

```bash
# Build the ddprof jar under test
./gradlew :ddprof-lib:jar

# Run the harness: <runtime-seconds> [config] [allocator] [antagonists]
# (builds :ddprof-stresstest:chaosJar if missing; downloads dd-java-agent.jar)
./utils/run-chaos-harness.sh 300 profiler+tracer gmalloc
```

`run-chaos-harness.sh` uses `ddprof-lib/build/libs/ddprof-*.jar` when present and only
falls back to downloading from Maven snapshots when it is absent (which requires
`CURRENT_VERSION`). `CHAOS_JDK` selects/downloads a specific JDK; otherwise the `java`
on `PATH` is used. See the script header for the remaining env vars.
