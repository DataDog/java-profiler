/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include <atomic>
#include <cstdlib>
#include <new>
#include <pthread.h>
#include <string>
#include <thread>

#include "arguments.h"
#include "referenceChains.h"
#include "referenceChainsTestAccessors.h"
#include "referenceChainsMockHeap.h"
#include "referenceChainsBatchTestSupport.h"
#include "referenceChainsAllocCounting.h"

using rc_alloc_counting::accountingHook;
using rc_alloc_counting::shouldCount;
using rc_alloc_counting::plainAlloc;
using rc_alloc_counting::alignedAlloc;
using rc_alloc_counting::g_pause_depth;
using rc_alloc_counting::g_allocs;
using rc_alloc_counting::g_site_overflow_hits;
using rc_alloc_counting::g_sites;
using rc_alloc_counting::SITE_SLOTS;

// The operator new/delete interpositions come from the shared header
// (referenceChainsAllocCounting.h) so each gtest binary interposes from one
// of its own TUs.

// RAII owner of one counting interval: construction zeroes the count and
// publishes counting, destruction closes it. All callers are serial scopes on
// the gtest thread - it is not a general concurrent/multi-owner utility.
// The full snapshot/byte/histogram surface lives in the shared header; this
// suite only counts.
using AllocCounter = rc_alloc_counting::CountingScope;

class ReferenceChainsAllocationTest : public ::testing::Test,
                                      public ReferenceChainsMockHeap {
protected:
    void SetUp() override {
#if defined(TSAN_ENABLED)
        GTEST_SKIP() << "operator new/delete interposition is compiled out under TSan (runtime owns them); counting is inert";
#endif
        setUp();
        alloc_accounting_hook = &accountingHook;
    }
    void TearDown() override {
        alloc_accounting_hook = nullptr;
        tearDown();
    }
};

// Positive control: explicit operator new/delete calls (a new-expression
// can be elided, these cannot) drive every counting state, so a permanently
// paused or broken hook fails here instead of falsely passing the F1 tests.
TEST_F(ReferenceChainsAllocationTest, ExplicitNewCountsAcrossPauseAndResume) {
    long counted_new, while_paused, while_resumed, while_repaused, after_pause, pause_depth;
    {
        AllocCounter counter;
        ::operator delete(::operator new(16));
        counted_new = counter.count();
        {
            MockAllocPause pause;
            ::operator delete(::operator new(16));
            while_paused = counter.count();
            {
                MockAllocResume resume;
                ::operator delete(::operator new(16));
                while_resumed = counter.count();
            }
            ::operator delete(::operator new(16));
            while_repaused = counter.count();
        }
        ::operator delete(::operator new(16));
        after_pause = counter.count();
        pause_depth = g_pause_depth;
    }
    ::operator delete(::operator new(16));
    EXPECT_GT(counted_new, 0);
    EXPECT_EQ(counted_new, while_paused);
    EXPECT_GT(while_resumed, while_paused);
    EXPECT_EQ(while_resumed, while_repaused);
    EXPECT_GT(after_pause, while_repaused);
    EXPECT_EQ(0, pause_depth);
    EXPECT_EQ(after_pause, g_allocs.load(std::memory_order_relaxed))
        << "an explicit new after the scope must not be counted";
}

// Each guard balances through the hook it captured at construction: swapping
// the global hook mid-scope (null included) can neither redirect nor lose the
// release, and a null-captured guard stays fully inert.
TEST_F(ReferenceChainsAllocationTest, GuardsReleaseThroughCapturedHook) {
    EXPECT_EQ(0, g_pause_depth);
    {
        MockAllocPause pause;
        EXPECT_EQ(1, g_pause_depth);
        {
            MockAllocResume resume;
            EXPECT_EQ(0, g_pause_depth);
            alloc_accounting_hook = nullptr;
        }
        EXPECT_EQ(1, g_pause_depth)
            << "the resume must re-pause through its captured hook";
    }
    EXPECT_EQ(0, g_pause_depth);
    {
        MockAllocPause null_hook_pause;
        alloc_accounting_hook = &accountingHook;
        EXPECT_EQ(0, g_pause_depth)
            << "a guard built with a null hook must not call it";
    }
    EXPECT_EQ(0, g_pause_depth);
}

// Sets RC_ALLOC_SITES for one test and restores the previous value on exit, so
// the site-capture tests never leak the diagnostic option into other tests.
struct ScopedAllocSitesEnv {
    bool had_value;
    std::string saved;
    explicit ScopedAllocSitesEnv(bool enable) {
        const char *v = std::getenv("RC_ALLOC_SITES");
        had_value = v != nullptr;
        if (had_value) saved = v;
        if (enable) {
            setenv("RC_ALLOC_SITES", "1", 1);
        } else {
            unsetenv("RC_ALLOC_SITES");
        }
    }
    ~ScopedAllocSitesEnv() {
        if (had_value) {
            setenv("RC_ALLOC_SITES", saved.c_str(), 1);
        } else {
            unsetenv("RC_ALLOC_SITES");
        }
    }
    ScopedAllocSitesEnv(const ScopedAllocSitesEnv &) = delete;
    ScopedAllocSitesEnv &operator=(const ScopedAllocSitesEnv &) = delete;
};

// Site capture is diagnostic tracing: without RC_ALLOC_SITES at scope open no
// replacement operator may capture frames or touch the site table, so routine
// cpu/wall measurements carry no tracing cost. Setting the variable after the
// scope opened must not switch capture on mid-interval.
TEST_F(ReferenceChainsAllocationTest, SiteCaptureOffUnlessRequestedAtScopeOpen) {
    ScopedAllocSitesEnv env(false);
    long counted;
    bool enabled;
    {
        AllocCounter counter;
        setenv("RC_ALLOC_SITES", "1", 1);
        enabled = rc_alloc_counting::sitesEnabled();
        const std::align_val_t al{64};
        ::operator delete(::operator new(16));
        ::operator delete[](::operator new[](16));
        ::operator delete(::operator new(16, std::nothrow));
        ::operator delete[](::operator new[](16, std::nothrow));
        ::operator delete(::operator new(64, al), al);
        ::operator delete[](::operator new[](64, al), al);
        ::operator delete(::operator new(64, al, std::nothrow), al);
        ::operator delete[](::operator new[](64, al, std::nothrow), al);
        counted = counter.count();
    }
    EXPECT_FALSE(enabled) << "the option must be cached when the scope opens";
    EXPECT_GE(counted, 8) << "every replacement operator must still count";
    for (int i = 0; i < SITE_SLOTS; i++) {
        EXPECT_EQ(0, g_sites[i].hits) << "site slot " << i << " filled with capture disabled";
    }
}

static void __attribute__((noinline)) allocateFromOneSite() {
    ::operator delete(::operator new(24));
}

// With RC_ALLOC_SITES set, a counted allocation is attributed to its caller
// and the call path above it, captured by the bounded table-driven unwinder
// (never by walking frame-pointer links).
TEST_F(ReferenceChainsAllocationTest, SiteCaptureRecordsCallPathWhenRequested) {
    ScopedAllocSitesEnv env(true);
    bool enabled;
    {
        AllocCounter counter;
        enabled = rc_alloc_counting::sitesEnabled();
        allocateFromOneSite();
        allocateFromOneSite();
    }
    ASSERT_TRUE(enabled);
    // Optimizer-sensitive attribution: with inlining (or loop unrolling, or
    // IPA cloning) one source-level call site captures as several frame sets,
    // because the anchor is a return address of a machine-level call site.
    // Config-honest invariant: every counted allocation lands in some slot
    // whose frames are its own, none in overflow. Full-path matching records
    // one slot per distinct captured stack: the two invocations share the
    // allocator-helper frame (the anchor) but differ in the frame above it
    // (the test body's call-site line), so even an unoptimized build pins a
    // slot per invocation, never a shared slot with merged hits.
    int total = 0;
    int filled = 0;
    for (int i = 0; i < SITE_SLOTS; i++) {
        if (g_sites[i].hits == 0) continue;
        total += g_sites[i].hits;
        filled++;
        EXPECT_NE(nullptr, g_sites[i].addrs[0]);
    }
    EXPECT_EQ(2, total) << "every counted allocation must be attributed to a slot";
    EXPECT_EQ(0, g_site_overflow_hits) << "two hits of one site must not overflow";
#if !defined(__OPTIMIZE__)
#if defined(__x86_64__) || defined(__APPLE__)
    // Platforms where the unwinder's IP and __builtin_return_address(0) agree
    // bit-for-bit (no return-address signing), so the walk must anchor. Each
    // invocation then captures its own full call path: the two slots share
    // the allocator-helper frame but differ in the frame above it (the
    // test body's call-site line).
    EXPECT_EQ(2, filled) << "each invocation captures its own full call path";
    EXPECT_NE(nullptr, g_sites[0].addrs[0]);
    EXPECT_NE(nullptr, g_sites[0].addrs[1])
        << "the unwinder must capture frames beyond the immediate caller";
    EXPECT_EQ(g_sites[0].addrs[0], g_sites[1].addrs[0])
        << "both invocations share the allocator-helper frame";
    EXPECT_NE(g_sites[0].addrs[1], g_sites[1].addrs[1])
        << "the invocations differ in the frame above the helper (distinct test-body call sites)";
#else
    // Without a guaranteed anchor the site degrades to the immediate caller
    // alone, and both invocations collapse into one slot - still their own
    // frames, never overflow.
    EXPECT_GE(filled, 1) << "each invocation must land in some slot";
#endif
#endif
}

// Once every slot holds a distinct site, hits of further new sites must be
// counted as overflow and never charged to an existing slot, whose frames
// belong to a different site; repeat hits of a tabled site still match it.
TEST_F(ReferenceChainsAllocationTest, SiteTableOverflowIsNotAttributedToASlot) {
    // Capture off: real allocations must not touch the table, so only the
    // synthetic sites below fill it.
    ScopedAllocSitesEnv env(false);
    void *site_frames[SITE_SLOTS + 1][rc_alloc_counting::SITE_FRAMES] = {};
    for (int s = 0; s <= SITE_SLOTS; s++) {
        for (int f = 0; f < rc_alloc_counting::SITE_FRAMES; f++) {
            site_frames[s][f] =
                reinterpret_cast<void *>((uintptr_t)(0x1000 * (s + 1) + 0x10 * f));
        }
    }
    long overflow;
    {
        AllocCounter counter;
        for (int s = 0; s < SITE_SLOTS; s++) {
            rc_alloc_counting::noteSite(site_frames[s]);
        }
        for (int r = 0; r < 3; r++) {
            rc_alloc_counting::noteSite(site_frames[SITE_SLOTS]);
        }
        rc_alloc_counting::noteSite(site_frames[SITE_SLOTS - 1]);
        overflow = rc_alloc_counting::g_site_overflow_hits;
    }
    EXPECT_EQ(3, overflow) << "hits of an untabled site must count as overflow";
    for (int s = 0; s < SITE_SLOTS - 1; s++) {
        EXPECT_EQ(1, g_sites[s].hits) << "site slot " << s;
    }
    EXPECT_EQ(2, g_sites[SITE_SLOTS - 1].hits)
        << "the last slot must count only its own site's hits";
    for (int f = 0; f < rc_alloc_counting::SITE_FRAMES; f++) {
        EXPECT_EQ(site_frames[SITE_SLOTS - 1][f], g_sites[SITE_SLOTS - 1].addrs[f])
            << "the last slot's frames must stay its own site's, frame " << f;
    }

    // The next counting interval starts with an empty overflow counter.
    {
        AllocCounter counter;
        overflow = rc_alloc_counting::g_site_overflow_hits;
    }
    EXPECT_EQ(0, overflow) << "CountingScope must reset the overflow counter";
}

// Distinct deeper call paths that share the immediate allocator-helper return
// address (frame 0) must occupy separate slots: matching frame 0 alone would
// merge their hits and report the combined count against whichever stack was
// captured first, so the slot's frames would not describe every hit.
TEST_F(ReferenceChainsAllocationTest, SiteMatchingComparesFullCallPath) {
    // Capture off: only the synthetic sites below touch the table.
    ScopedAllocSitesEnv env(false);
    void *site_helper_a[rc_alloc_counting::SITE_FRAMES] = {};
    void *site_helper_b[rc_alloc_counting::SITE_FRAMES] = {};
    // Same frame 0 (the shared allocator-helper return address) and same
    // frames above the differing one; the deeper frame differs per path.
    constexpr int kDivergingFrame = 2;
    for (int f = 0; f < rc_alloc_counting::SITE_FRAMES; f++) {
        site_helper_a[f] =
            reinterpret_cast<void *>((uintptr_t)(0x6000 + 0x10 * f));
        site_helper_b[f] = site_helper_a[f];
    }
    site_helper_b[kDivergingFrame] = reinterpret_cast<void *>((uintptr_t)0x9000);

    long overflow;
    {
        AllocCounter counter;
        rc_alloc_counting::noteSite(site_helper_a);
        // Same frame 0, different deeper path: must NOT merge into slot 0.
        rc_alloc_counting::noteSite(site_helper_b);
        // Repeat hits of each path must count in their own slot.
        rc_alloc_counting::noteSite(site_helper_a);
        rc_alloc_counting::noteSite(site_helper_b);
        overflow = rc_alloc_counting::g_site_overflow_hits;
    }
    EXPECT_EQ(0, overflow) << "two sites never saturate the table";
    ASSERT_EQ(2, g_sites[0].hits) << "the first path's slot must count only its own hits";
    ASSERT_EQ(2, g_sites[1].hits)
        << "a path sharing frame 0 must take its own slot, not merge into the first";
    for (int f = 0; f < rc_alloc_counting::SITE_FRAMES; f++) {
        EXPECT_EQ(site_helper_a[f], g_sites[0].addrs[f])
            << "slot 0's frames must stay the first path's, frame " << f;
        EXPECT_EQ(site_helper_b[f], g_sites[1].addrs[f])
            << "slot 1's frames must stay the second path's, frame " << f;
    }
}

static void *foreignAllocator(void *) {
    ::operator delete(::operator new(32));
    ::operator delete(::operator new[](32));
    return nullptr;
}

struct ForeignPauseState {
    std::atomic<bool> paused{false};
    std::atomic<bool> resume{false};
};

static void *foreignMockPause(void *arg) {
    auto *state = static_cast<ForeignPauseState *>(arg);
    ReferenceChainsMockHeap::MockAllocPause pause;
    state->paused.store(true, std::memory_order_release);
    while (!state->resume.load(std::memory_order_acquire)) {
        std::this_thread::yield();
    }
    return nullptr;
}

// The interceptor also runs on foreign threads (any library code); with the
// one-time-published identity their allocations must never be counted.
TEST_F(ReferenceChainsAllocationTest, ForeignThreadAllocationsDoNotCount) {
    pthread_t tid;
    ASSERT_EQ(0, pthread_create(&tid, nullptr, foreignAllocator, nullptr));
    ASSERT_EQ(0, pthread_join(tid, nullptr));
    long owner_count, after_foreign;
    {
        AllocCounter counter;
        ::operator delete(::operator new(32));
        owner_count = counter.count();
        ASSERT_EQ(0, pthread_create(&tid, nullptr, foreignAllocator, nullptr));
        ASSERT_EQ(0, pthread_join(tid, nullptr));
        after_foreign = counter.count();
    }
    EXPECT_GE(owner_count, 1);
    EXPECT_EQ(owner_count, after_foreign)
        << "only the constructing thread's operator new calls may count";
}

TEST_F(ReferenceChainsAllocationTest, ForeignThreadPauseDoesNotSuppressOwnerAllocations) {
    ForeignPauseState state;
    pthread_t tid;
    long owner_count = 0;
    {
        AllocCounter counter;
        ASSERT_EQ(0, pthread_create(&tid, nullptr, foreignMockPause, &state));
        while (!state.paused.load(std::memory_order_acquire)) {
            std::this_thread::yield();
        }
        ::operator delete(::operator new(32));
        owner_count = counter.count();
        state.resume.store(true, std::memory_order_release);
        EXPECT_EQ(0, pthread_join(tid, nullptr));
    }
    EXPECT_GT(owner_count, 0)
        << "mock bookkeeping paused on another thread must not pause owner counting";
}

TEST_F(ReferenceChainsAllocationTest, TrackLeakAccumulationRecordedAncestorDoesNotAllocate) {
    BatchTrackerGuard guard("referencechains=true:hops=64:budget=64");
    ReferenceChainTracker *tracker = guard.tracker();
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987, kParentKlass = 100, kMidKlass = 200, kRootKlass = 300;
    jlong rootTag = 1, midTag = 2, parentTag = 3;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, rootTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kRootKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, midTag, rootTag, 1, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kMidKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parentTag, midTag, 2, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kParentKlass));

    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parentTag, 10);

    long counted = 0;
    {
        AllocCounter counter;
        ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parentTag, 11);
        counted = counter.count();
    }
    // The counted call updates in place the fanout entry the warm-up call
    // created, and the walk stops at the first already-recorded ancestor
    // (midTag): no node is inserted, so zero allocations on any STL.
    EXPECT_EQ(0, counted);

    EXPECT_EQ(2u, ReferenceChainsTestAccessor::leakParentFanout(parentTag));
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(midTag));
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(rootTag));
}

TEST_F(ReferenceChainsAllocationTest, TrackLeakAccumulationSeededAncestorsDoNotAllocate) {
    BatchTrackerGuard guard("referencechains=true:hops=64:budget=64");
    ReferenceChainTracker *tracker = guard.tracker();
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987, kParentKlass = 100, kMidKlass = 200, kRootKlass = 300;
    jlong rootTag = 1, midTag = 2, parentTag = 3;
    jlong leafUnderParentTag = 4, leafUnderMidTag = 5, leafUnderRootTag = 6;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, rootTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kRootKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, midTag, rootTag, 1, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kMidKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parentTag, midTag, 2, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kParentKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, leafUnderParentTag, parentTag, 3, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kLeafKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, leafUnderMidTag, midTag, 2, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kLeafKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, leafUnderRootTag, rootTag, 1, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kLeafKlass));

    // Seeding inserts parent, mid and root with ancestors_recorded=false.
    ReferenceChainsTestAccessor::seedLeakAccumulationForNewlyWatchedKlass(kLeafKlass);
    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});

    long counted = 0;
    {
        AllocCounter counter;
        ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parentTag, 10);
        counted = counter.count();
    }
    // Seeded mid and root already exist with ancestors_recorded=false, so the
    // walk finds both without inserting: zero allocations on any STL - an
    // emplace-first revert may allocate a node per duplicate visited.
    EXPECT_EQ(0, counted);

    u64 key = 0;
    u32 mid_fanout = 0, root_fanout = 0, parent_fanout = 0;
    bool mid_recorded = false, root_recorded = false, parent_recorded = false;
    ASSERT_TRUE(ReferenceChainsTestAccessor::leakParentFanoutEntry(
        midTag, &key, &mid_fanout, &mid_recorded));
    ASSERT_TRUE(ReferenceChainsTestAccessor::leakParentFanoutEntry(
        rootTag, &key, &root_fanout, &root_recorded));
    ASSERT_TRUE(ReferenceChainsTestAccessor::leakParentFanoutEntry(
        parentTag, &key, &parent_fanout, &parent_recorded));
    EXPECT_EQ(1u, mid_fanout);
    EXPECT_TRUE(mid_recorded);
    EXPECT_EQ(1u, root_fanout);
    EXPECT_TRUE(root_recorded);
    EXPECT_EQ(2u, parent_fanout);
    EXPECT_TRUE(parent_recorded);
}

TEST_F(ReferenceChainsAllocationTest, ExpandFrontierBatchBookkeepingDoesNotScaleWithBatchSize) {
    BatchTrackerGuard guard("referencechains=true:hops=64:budget=1000");
    ReferenceChainTracker *tracker = guard.tracker();
    ReferenceChainsTestAccessor::setPassDeadlineNs(0);
    FrontierTable *frontier = tracker->frontierTable();
    // Empty-queue warm-up: exercises expandFrontier()'s first-call setup (the
    // holder-array element class cache) so both counted calls take an identical path.
    int edges = 0;
    ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti, &mock_jni, &edges);

    std::vector<jlong> small_tags;
    for (int i = 0; i < 8; i++) {
        small_tags.push_back(seedBatchEntry(tracker, *this, frontier, addNode()));
    }
    ReferenceChainsTestAccessor::setGotwBatchSize(256);
    long small = 0;
    int small_gotw_calls = gotw_calls_;
    {
        AllocCounter counter;
        ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti, &mock_jni, &edges);
        small = counter.count();
    }
    int small_gotw_delta = gotw_calls_ - small_gotw_calls;
    EXPECT_EQ(1, small_gotw_delta);
    for (jlong tag : small_tags) {
        FrontierEntry entry{};
        ASSERT_TRUE(frontier->lookup(tag, &entry));
        EXPECT_EQ(FrontierEntryState::EXPANDED, entry.state);
    }

    std::vector<jlong> large_tags;
    for (int i = 0; i < 256; i++) {
        large_tags.push_back(seedBatchEntry(tracker, *this, frontier, addNode()));
    }
    // The counted call above re-calibrated the adaptive batch size, so pin it again.
    ReferenceChainsTestAccessor::setGotwBatchSize(256);
    long large = 0;
    int large_gotw_calls = gotw_calls_;
    {
        AllocCounter counter;
        ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti, &mock_jni, &edges);
        large = counter.count();
    }
    int large_gotw_delta = gotw_calls_ - large_gotw_calls;
    EXPECT_EQ(1, large_gotw_delta);
    for (jlong tag : large_tags) {
        FrontierEntry entry{};
        ASSERT_TRUE(frontier->lookup(tag, &entry));
        EXPECT_EQ(FrontierEntryState::EXPANDED, entry.state);
    }
    EXPECT_TRUE(ReferenceChainsTestAccessor::pendingExpandContents().empty());
    // Mock allocations are paused; the remaining per-call allocation is the
    // candidate_tags vector (one block per call), independent of batch size.
    EXPECT_LE(large - small, 2);
}
