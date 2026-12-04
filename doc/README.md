<!-- Copyright 2026, Datadog, Inc. -->

# Java Profiler Documentation

<!-- Copyright 2026, Datadog, Inc -->

## Directory Structure

| Directory | Purpose |
|-----------|---------|
| `architecture/` | Profiler internal architecture and design documents |
| `building/` | Build system documentation (Gradle, native compilation) |
| `reference/` | Reference documentation for profiler features |
| `performance/` | Benchmark and performance reports |

## Naming Convention

All documentation files use **PascalCase** naming (e.g., `BuildSystemGuide.md`).

## Quick Navigation

### Architecture
- [CallTraceStorage](architecture/CallTraceStorage.md) - Triple-buffer rotation, recording-scoped tables (release/acquire), isolated liveness collectors, reusable unowned wall-stack roots, exact-copy failure handling and ASan-safe chunk reclamation
- [CriticalPathAnalysis](architecture/CriticalPathAnalysis.md) - `cpa=true`: ActiveRootTable `activeCount` and `taskId` on samples, `datadog.LogicalTask`/`LogicalEdge` events, traced `datadog.TaskBlock` waits with task ids
- [DemoJavaLeakApp](architecture/DemoJavaLeakApp.md) - Self-contained leak-demo app (`demo-java-leak`): unbounded strong-ref cache, self-traffic, watermark flush, no profiler dependency
- [JfrIntegration](architecture/JfrIntegration.md) - Native JFR writer and independent DEBUG TaskBlock receipts: wall-window settlement before sealing, stripe-owned deferred tails and originating epoch replay, bounded stop-time thread-table capacity recovery, recordings, buffers, metadata, constant pools, terminal output quarantine and [delivery custody](architecture/JfrIntegration.md#delivery-custody)
- [LiveHeapReferenceChainsImplementation](architecture/LiveHeapReferenceChainsImplementation.md) - Current reference-chain implementation, including root-anchor indexing and rotation, and deferred updates after JVMTI traversal
- [MallocArenaWarning](architecture/MallocArenaWarning.md) - glibc malloc arena detector: arena walk, rule, and JFR events
- [Native I/O Hooks](architecture/NativeIoHooks.md) — shared JDK poll-adapter/validated Netty epoll import ownership, alias-safe retention, FD reuse, exiting-thread timeout-probe bypass, cancellation cleanup and synchronous native TaskBlocks.
- [NativeMemoryProfiling](architecture/NativeMemoryProfiling.md) - malloc interception, startup admission, per-recording restoration, reuse-aware exit admission and allocation sampling
- [ProfilingEngines](architecture/ProfilingEngines.md) - CPU, monotonic wall-clock cadence, allocation, native-memory and liveness engines; gated thread registration; the persistent `pthread_create` hook (loader-binding rule, pending entries, foreign wrappers left alone); recording-scoped liveness; wall reservoir, retained-weight epoch provenance and retryable/terminal teardown-tail flush; bounded timer TID prechecks; lazy wall-block backing; [TaskBlock producer contract](architecture/ProfilingEngines.md#taskblock-producer-contract); allocation/liveness stack capture, JVMTI retry, depth-limit truncation and verification scratch (`allocstack`)
- [RefCountGuard](architecture/RefCountGuard.md) - Lock-free RAII reference-counting primitive used to drain readers before resource reclamation
- [ReferenceChainsSignalsExplained](architecture/ReferenceChainsSignalsExplained.md) - Reference-chain scheduling and cost control
- [JvmSupportLayer](architecture/JvmSupportLayer.md) - JVM-implementation abstraction (HotSpot, J9, Zing), owner-side housekeeping, paired TaskBlock platform-thread classification, continuation completeness and vtable receiver frames
- [SanityChecks](architecture/SanityChecks.md) - Startup sanity checks
- [SigsegvPatching](architecture/SigsegvPatching.md) - SIGSEGV-safe library patching (persistent sigaction/pthread_create hooks); crash-handler bootstrap (fault-PC prefilter, raw-identity thread-exit registry, Linux-only fault/profiling-mask fence)
- [StringDictionary](architecture/StringDictionary.md) - Concurrency model: RefCountGuard, clearAll, release, and rotation protocols; lazy storage
- [TLSContext](architecture/TLSContext.md) - Thread-local tracing, owner context-window membership, paired TaskBlock interval recovery and retained filtered/unfiltered unowned wall context

### Build System
- [BuildSystemGuide](building/BuildSystemGuide.md) - Build conventions, Java formatting, TestKit verification and independent JDK 21 build-logic CI
- [CodeCoverage](building/CodeCoverage.md) - Opt-in C++ (gcovr) and Java (JaCoCo) coverage reports, prerequisites, debug-only scope
- [GradleTasks](building/GradleTasks.md) - Available Gradle tasks reference
- [JdkUpgrades](building/JdkUpgrades.md) - Two-JDK pattern, JDK upgrade touchpoints and the pinned JDK URL check
- [MemoryOverheadCheck](building/MemoryOverheadCheck.md) - Per-PR native-memory budget check on GitLab and how to recalibrate it
- [NativeBuildPlugin](building/NativeBuildPlugin.md) - Native C++ compilation plugin
- [ReleaseTrain](building/ReleaseTrain.md) - Automated release train: nightly certification, Friday minor release, dd-trace-java bump
- [TestingGuide](building/TestingGuide.md) - Test strategy: tiers, sanitizers, CI layout, integration runtime applicability and JVM identity checks, real-VM qualification, and local workflows
- [Versioning](building/Versioning.md) - Version computation from git tags
  - [Bounded local container runs](building/TestingGuide.md#bounded-local-container-runs) - Exact Git worktrees, offline cache-only execution, worker limits, and retained test artifacts

### Reference
- [ProfilerMemoryRequirements](reference/ProfilerMemoryRequirements.md) - Memory usage and limits, including what an idle profiler holds
- [EventTypeSystem](reference/EventTypeSystem.md) - Profiler event types
- [RemoteSymbolication](reference/RemoteSymbolication.md) - Symbol resolution
- [RemoteSymbolicationFrameTypes](reference/RemoteSymbolicationFrameTypes.md) - Frame type design for symbolication
- [SamplerPerfCounters](reference/SamplerPerfCounters.md) - Wall-timer cadence/phase diagnostics and opt-in per-sampler timing counters and the stop-time report
- [TestFlakinessAnalysis](reference/TestFlakinessAnalysis.md) - Test flakiness investigation results

### Design

- [BitsReviewMergeGateDesign](BitsReviewMergeGateDesign.md) - Bits PASS merge gate: policy, implementation, trusted status publisher, and enforcement proposal pending separate approval
- [BitsReviewRedReviewRunbook](BitsReviewRedReviewRunbook.md) - Developer procedure for a red Bits review: what clears FAIL, what does not, and how to get a fresh review
- [NativeMemoryProfilerExclusionDesign](NativeMemoryProfilerExclusionDesign.md) - Admission check design for conflicting native-memory profilers: decision, rationale and lifecycle limits
- [ReferenceChainsCollectionSummary](ReferenceChainsCollectionSummary.md) - Short reference-chain overview and limits
- [ReferenceChainsDesign](ReferenceChainsDesign.md) - Reference-chain design decision and trade-offs
- [WorkTracking](WorkTracking.md) - Work-tracking phases: Intent, Design, Build and Test, Deploy

### Reports

- [ThreadContextBenchmark](performance/reports/ThreadContextBenchmark.md) - Thread-context tracking benchmark results
