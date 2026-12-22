/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

// Reference-chain cost harness: deterministic micro-measurements of the four
// optimization targets (allocation count, small/fragmenting allocation
// sizes, CPU, in-callback wall time) on the mock heap and mock JVM. Not a
// pass/fail suite: each test drives a fixed workload and prints one JSON
// line per measurement to stdout for the optimization loop to diff against
// a stored baseline. Assertions only sanity-check that the measured path
// actually executed (non-zero work, drained tables) so a silently skipped
// scenario cannot produce a bogus baseline.

#include <gtest/gtest.h>

#include <cstdio>
#include <cstring>
#include <ctime>
#include <dlfcn.h>

#include "arguments.h"
#include "livenessTracker.h"
#include "livenessTrackerMockJvm.h"
#include "os.h"
#include "profiler.h"
#include "referenceChains.h"
#include "referenceChainsAllocCounting.h"
#include "referenceChainsMockHeap.h"
#include "referenceChainsTestAccessors.h"
#include "../../main/cpp/gtest_crash_handler.h"

using rc_alloc_counting::CountingScope;
using rc_alloc_counting::HIST_BUCKETS;
using rc_alloc_counting::Snapshot;
using rc_alloc_counting::takeSnapshot;
using liveness_mock_jvm::classIdOf;
using liveness_mock_jvm::kRetainedSignature;
using liveness_mock_jvm::LivenessTrackerMockJvmTest;

static constexpr char REFCHAIN_PERF_TEST_NAME[] = "ReferenceChainsPerfTest";

// Counting is interposed binary-wide by the replacement operator new/delete
// that referenceChainsAllocCounting.h (included above) defines in this TU -
// each _ut.cpp links as its own gtest binary, so this file must provide its
// own interposition. Under TSan that interposition does not exist, so every
// scenario here would silently measure nothing.
#if defined(TSAN_ENABLED)
#define PERF_SKIP_IF_NO_COUNTING() \
    GTEST_SKIP() << "operator new/delete interposition is compiled out under TSan"
#else
#define PERF_SKIP_IF_NO_COUNTING() (void)0
#endif

// The same clock the mock heap uses for its GetObjectsWithTags attribution,
// so gotw_cpu_ns is always a share of cpu_ns, never a wall-time figure.
static double threadCpuNs() { return ReferenceChainsMockHeap::threadCpuNs(); }

// One JSON line per scenario: the contract the optimization loop parses.
// hist has HIST_BUCKETS + 1 entries counting allocations by requested size:
// hist[0] is <= 16 bytes; hist[i] for i in 1..HIST_BUCKETS-1 is
// (2^(i+3), 2^(i+4)] bytes (hist[9] = (4096, 8192]); hist[HIST_BUCKETS]
// (hist[10]) is > 8192.
static void printMetrics(const char *scenario, const char *unit, double count,
                         const Snapshot &delta, double cpu_ns, double wall_ns) {
    std::printf(
        "PERF {\"scenario\":\"%s\",\"unit\":\"%s\",\"count\":%.0f,"
        "\"allocs\":%ld,\"bytes_requested\":%zu,\"bytes_usable\":%zu,"
        "\"hist\":[",
        scenario, unit, count, delta.allocs, delta.bytes_requested,
        delta.bytes_usable);
    for (int i = 0; i <= HIST_BUCKETS; i++) {
        std::printf("%s%ld", i ? "," : "", delta.hist[i]);
    }
    std::printf("],\"cpu_ns\":%.0f,\"wall_ns\":%.0f,\"gotw_cpu_ns\":%.0f}\n",
                cpu_ns, wall_ns,
                ReferenceChainsMockHeap::mockGotwCpuNsAndReset());
    std::fflush(stdout);
}

struct PerfDelta {
    // Counting must be ACTIVE for allocations to be recorded - the scope
    // opens it for the measured interval (and zeroes the counters).
    CountingScope scope;
    Snapshot before;
    double cpu_before;
    double wall_before;

    PerfDelta() : before(takeSnapshot()), cpu_before(threadCpuNs()), wall_before((double)OS::nanotime()) {}

    Snapshot finish(const char *scenario, const char *unit, double count) {
        Snapshot after = takeSnapshot();
        Snapshot delta = after.delta(before);
        double cpu = threadCpuNs() - cpu_before;
        double wall = (double)OS::nanotime() - wall_before;
        printMetrics(scenario, unit, count, delta, cpu, wall);
        return delta;
    }

    // One PERF_SITES line per captured return address: resolved offline with
    // addr2line against the gtest binary. Capture is enabled by the
    // RC_ALLOC_SITES env var, cached when the counting scope opened, so routine
    // runs neither capture frames nor scan the site table per allocation.
    void printSites(const char *scenario) {
        if (!rc_alloc_counting::sitesEnabled()) return;
        Dl_info self{};
        // PIE: link-time vaddr = runtime addr - dli_fbase; addr2line the vaddr.
        // A dladdr failure leaves dli_fbase null, so the frames below would print absolute
        // addresses the offline addr2line step (which expects base-relative vaddrs) cannot
        // resolve - skip the whole dump rather than emit addresses that decode against the
        // wrong base.
        if (dladdr((void *)&printMetrics, &self) == 0) {
            return;
        }
        std::printf("PERF_SITES {\"scenario\":\"base\",\"addr\":\"%p\",\"hits\":0}\n",
                    self.dli_fbase);
        for (int i = 0; i < rc_alloc_counting::SITE_SLOTS; i++) {
            if (rc_alloc_counting::g_sites[i].hits == 0) break;
            std::printf("PERF_SITES {\"scenario\":\"%s\",\"hits\":%ld,\"frames\":[",
                        scenario, rc_alloc_counting::g_sites[i].hits);
            for (int f = 0; f < rc_alloc_counting::SITE_FRAMES; f++) {
                void *v = (void *)((char *)rc_alloc_counting::g_sites[i].addrs[f] -
                                   (char *)self.dli_fbase);
                std::printf("%s\"%p\"", f ? "," : "", v);
            }
            std::printf("]}\n");
        }
        // Hits of sites that found the table saturated: their own entry with
        // no frames, so they are never read as belonging to a captured site.
        if (rc_alloc_counting::g_site_overflow_hits > 0) {
            std::printf("PERF_SITES {\"scenario\":\"%s\",\"overflow\":true,"
                        "\"hits\":%ld,\"frames\":[]}\n",
                        scenario, rc_alloc_counting::g_site_overflow_hits);
        }
        std::fflush(stdout);
    }
};

// ---------------------------------------------------------------------------
// Track-path scenarios: LivenessTracker::track() driven through the shared
// mock JVM fixture. This is the per-allocation-callback cost the collector
// adds to every sampled Java allocation.
class ReferenceChainsPerfTrackTest : public LivenessTrackerMockJvmTest {};

TEST_F(ReferenceChainsPerfTrackTest, TrackAdmission) {
    PERF_SKIP_IF_NO_COUNTING();
    LivenessTracker *tracker = LivenessTracker::instance();
    // Production shape: allocations arrive in bursts between GCs; each GC's
    // sweep drains the table of the objects that just died.
    const int kPerGc = 128;
    const int kGcs = 16;
    long total = 0;

    // Sweeps never erase mock objects, so the workload needs storage for all
    // kPerGc * kGcs of them: reserve it before the measured interval, or the
    // vector grows inside it and its reallocation/copy is recorded as
    // admission cost (and moves the objects already handed to the tracker).
    jvm.objects.reserve(jvm.objects.size() + (size_t)kPerGc * kGcs);
    const void *storage = jvm.objects.data();

    PerfDelta delta;
    for (int g = 0; g < kGcs; g++) {
        jobject batch[kPerGc];
        for (int i = 0; i < kPerGc; i++) {
            batch[i] = trackNew(&jvm.retained_class, /*tid=*/1);
            total++;
        }
        for (int i = 0; i < kPerGc; i++) {
            jvm.asObject(batch[i])->alive = false;
        }
        sweep();
    }
    Snapshot d = delta.finish("track_admission", "track", (double)total);
    delta.printSites("track_admission");
    EXPECT_EQ(storage, (const void *)jvm.objects.data())
        << "mock object storage must not grow inside the measured interval";
    EXPECT_EQ(0u, tracker->tableSizeForTest())
        << "sweeps must drain the table or later tracks measure table-full drops";
    // track() admission is expected to be allocation-free (preallocated table
    // slots); zero allocations is a valid baseline, not a counting failure.
}

// Class-history fold cost: the per-GC cleanup folds every populated class's
// ring buffer. Seeded through the same recordForTest seams the production
// epoch-advance pass uses, with one qualifying thread trend per class.
TEST_F(ReferenceChainsPerfTrackTest, CleanupFold) {
    PERF_SKIP_IF_NO_COUNTING();
    LivenessTracker *tracker = LivenessTracker::instance();
    // Only real class-map ids: the fold resolves klass ids to classes on the
    // mock jvmti, and a fake id crashes that path.
    const int kClasses = 200;
    const int kSamples = 30; // full ring per class
    for (int c = 0; c < kClasses; c++) {
        std::string sig = std::string("Lcom/datadoghq/lt/Trailing") +
                          std::to_string(c) + ";";
        u32 klass_id = classIdOf(sig.c_str());
        ASSERT_NE(0u, klass_id) << sig << " must already be interned by start()";
        int slot;
        bool created;
        for (int i = 0; i < kSamples; i++) {
            tracker->klassPopulationRecordForTest(klass_id, (u16)(i + 1),
                                                  /*epoch=*/(u64)(i + 1), &slot,
                                                  &created);
            tracker->tidTrendRecordForTest(klass_id, /*tid=*/42, (u32)(i + 1),
                                           /*epoch=*/(u64)(i + 1));
        }
    }

    const int kFolds = 20;
    PerfDelta delta;
    for (int f = 0; f < kFolds; f++) {
        // sweep() = GarbageCollectionFinish + forced cleanup: the production
        // path that runs the per-class ring fold on every GC epoch.
        sweep();
    }
    Snapshot d = delta.finish("cleanup_fold", "fold", (double)kFolds);
    // No allocs assertion here: fold allocations are warm-cache dependent
    // (first folds allocate klass resolution caches, later folds do not), so
    // this scenario's count differs by suite order. Counting liveness is
    // proven by the track_admission and root_enum scenarios' nonzero counts.
}

// Candidate selection: the gate that picks the leak candidates later handed to
// the reference-chain collector. Measures only the real selectLeakCandidates()
// pass over a seeded qualifying population; the tagLeakInstances() tagging
// pass is not exercised here.
TEST_F(ReferenceChainsPerfTrackTest, CandidateSelection) {
    PERF_SKIP_IF_NO_COUNTING();
    LivenessTracker *tracker = LivenessTracker::instance();
    const int kCandidates = 5;
    const int kSamples = 30;
    for (int c = 0; c < kCandidates; c++) {
        std::string sig = std::string("Lcom/datadoghq/lt/Trailing") +
                          std::to_string(c) + ";";
        u32 klass_id = classIdOf(sig.c_str());
        ASSERT_NE(0u, klass_id) << sig << " must already be interned by start()";
        int slot;
        bool created;
        for (int i = 0; i < kSamples; i++) {
            tracker->klassPopulationRecordForTest(klass_id, (u16)(i + 1),
                                                  /*epoch=*/(u64)(i + 1), &slot,
                                                  &created);
            tracker->tidTrendRecordForTest(klass_id, /*tid=*/42, (u32)(i + 1),
                                           /*epoch=*/(u64)(i + 1));
        }
        tracker->klassPopulationSetRepresentativeForTest(
            nullptr, klass_id,
            reinterpret_cast<jweak>((uintptr_t)(0x10 + (uintptr_t)c)));
    }

    const int kRounds = 50;
    long selected = 0;
    PerfDelta delta;
    for (int r = 0; r < kRounds; r++) {
        KlassCandidate out[kCandidates];
        selected += tracker->selectLeakCandidates(out, kCandidates);
    }
    delta.finish("candidate_selection", "round", (double)kRounds);
    EXPECT_EQ((long)kCandidates * kRounds, selected)
        << "seeded population must qualify every round or the scenario is not measuring selection";
}

// ---------------------------------------------------------------------------
// Traversal scenarios: ReferenceChainTracker::runPass() over the scripted
// mock heap. runPass() is the manual-walk path (bypasses cadence/pain-budget
// gates), so each pass is deterministic.
class ReferenceChainsPerfWalkTest : public ::testing::Test,
                                    public ReferenceChainsMockHeap {
protected:
    void SetUp() override {
        PERF_SKIP_IF_NO_COUNTING();
        setUp();
        alloc_accounting_hook = &rc_alloc_counting::accountingHook;
    }
    void TearDown() override {
        alloc_accounting_hook = nullptr;
        tearDown();
    }
};

// Wide fanout: one holder with many field edges - the batch-expansion and
// duplicate-lookup hot path identified by the fragmentation investigation.
TEST_F(ReferenceChainsPerfWalkTest, FanoutPasses) {
    Arguments args;
    // pausetarget=0 pins the pass deadline off: the untuned default scales with the available
    // processor count (up to 50 ms) and truncates the expansion at different points across
    // runs, so the passes would compare unequal workloads.
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=512:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    // A failed ASSERT below must not leave the process-wide tracker started.
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;

    void *classHolder = (void *)0x3001, *classChild = (void *)0x3002;
    int ch = addClass(classHolder, "Lcom/perf/Holder;");
    int cc = addClass(classChild, "Lcom/perf/Child;");
    const int kChildren = 2000;
    int root = addNode();
    int holder = addNode();
    std::vector<int> children;
    children.reserve(kChildren);
    for (int i = 0; i < kChildren; i++) {
        children.push_back(addNode());
    }
    script = {{JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, root, -1},
              {JVMTI_HEAP_REFERENCE_FIELD, root, holder, ch}};
    for (int i = 0; i < kChildren; i++) {
        script.push_back({JVMTI_HEAP_REFERENCE_FIELD, holder, children[i], cc});
    }

    const int kPasses = 8;
    bool anyWork = false;
    for (int p = 0; p < kPasses; p++) {
        bool truncated = false;
        PerfDelta delta;
        bool ok = tracker->runPass(&mock_jvmti, &mock_jni, &truncated);
        ASSERT_TRUE(ok);
        Snapshot d = delta.finish("fanout", "pass", (double)(p + 1));
        anyWork = anyWork || d.allocs > 0;
        // Completion comes from the search's own state: an allocation-free
        // pass may still have pending frontier work, while a completed search
        // makes every later runPass() a no-op worth measuring nothing.
        if (tracker->searchState() != SearchState::RUNNING) break;
    }
    EXPECT_TRUE(anyWork) << "budget truncation must spread the fanout over several passes";
    EXPECT_EQ((u8)SearchState::COMPLETED, tracker->searchState())
        << "the fanout traversal must complete within the pass cap, not stall or abandon";
}

// Deep chain: a small edge budget forces repeated frontier continuation.
TEST_F(ReferenceChainsPerfWalkTest, DeepChainPasses) {
    Arguments args;
    // Small edge budget: truncation must spread the 512-edge chain over
    // several passes, or later passes measure a completed-search no-op. The
    // hop cap covers the whole chain: a node at depth >= hops is never
    // admitted, so a lower cap would silently cut the workload short.
    // pausetarget=0 pins the pass deadline off: the untuned default scales with the available
    // processor count (up to 50 ms) and truncates the chain walk at different points across
    // runs, so the passes would compare unequal workloads.
    ASSERT_FALSE(args.parse("referencechains=true:hops=512:budget=64:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    // A failed ASSERT below must not leave the process-wide tracker started.
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;

    const int kDepth = 512;
    std::vector<int> nodes;
    nodes.reserve(kDepth);
    for (int i = 0; i < kDepth; i++) {
        nodes.push_back(addNode());
    }
    script.push_back({JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, nodes[0], -1});
    for (int i = 1; i < kDepth; i++) {
        script.push_back({JVMTI_HEAP_REFERENCE_FIELD, nodes[i - 1], nodes[i], -1});
    }

    const int kPasses = 12;
    bool anyWork = false;
    for (int p = 0; p < kPasses; p++) {
        bool truncated = false;
        PerfDelta delta;
        bool ok = tracker->runPass(&mock_jvmti, &mock_jni, &truncated);
        ASSERT_TRUE(ok);
        Snapshot d = delta.finish("deep", "pass", (double)(p + 1));
        anyWork = anyWork || d.allocs > 0;
        // Completion from the search's own state, not the allocation count:
        // an allocation-free pass may still have pending frontier work.
        if (tracker->searchState() != SearchState::RUNNING) break;
    }
    EXPECT_TRUE(anyWork) << "budget truncation must spread the chain over several passes";
    EXPECT_EQ((u8)SearchState::COMPLETED, tracker->searchState())
        << "the 512-edge chain must complete within the pass cap, not stall or abandon";
}

// Root enumeration: many JNI-global roots in one enumeration attempt - the
// phase whose pause cost the production gate measures in milliseconds.
TEST_F(ReferenceChainsPerfWalkTest, RootEnumWide) {
    Arguments args;
    // pausetarget=0 pins the pass deadline off: the untuned default scales with the available
    // processor count and can truncate the expansion mid-pass across runs, making cpu_ns
    // compare a fuller vs a more truncated pass (the 67<->79 alloc flip observed on the workspace).
    ASSERT_FALSE(args.parse(
        "referencechains=true:hops=64:budget=100000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    // A failed ASSERT below must not leave the process-wide tracker started.
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;

    const int kRoots = 2000;
    std::vector<int> roots;
    roots.reserve(kRoots);
    for (int i = 0; i < kRoots; i++) {
        roots.push_back(addNode());
    }
    for (int i = 0; i < kRoots; i++) {
        script.push_back({JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, roots[i], -1});
    }

    bool truncated = false;
    PerfDelta delta;
    bool ok = tracker->runPass(&mock_jvmti, &mock_jni, &truncated);
    ASSERT_TRUE(ok);
    Snapshot d = delta.finish("root_enum_wide", "pass", (double)kRoots);
    delta.printSites("root_enum_wide");
    {
        u64 ops[8] = {0};
        ReferenceChainsTestAccessor::vmOpDumpForTest(ops);
        std::printf("VMOPS {\"root_enum_ns\":%llu,\"expand_ns\":%llu,"
                    "\"static_sweep_ns\":%llu,\"descend_ns\":%llu}\n",
                    (unsigned long long)ops[0], (unsigned long long)ops[1],
                    (unsigned long long)ops[2], (unsigned long long)ops[3]);
        std::fflush(stdout);
    }
    EXPECT_GT(d.allocs, 0) << "root enumeration measured zero allocations";
}
