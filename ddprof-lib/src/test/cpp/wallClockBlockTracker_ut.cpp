/*
 * Copyright 2026, Datadog, Inc
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>
#include "nativeMem.h"
#include "threadFilter.h"
#include "wallClockBlockTracker.h"
#include "../../main/cpp/gtest_crash_handler.h"
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

template <typename T, typename = void>
struct HasUncheckedExit : std::false_type {};

template <typename T>
struct HasUncheckedExit<T, std::void_t<decltype(std::declval<T&>().exitBlockedRun(
                               std::declval<ThreadFilter::SlotID>()))>> : std::true_type {};

static_assert(!HasUncheckedExit<WallClockBlockTracker>::value,
              "Block exits require a generation; unconditional cleanup uses resetSlot");

// Test name for crash handler
static constexpr char WALLCLOCK_BLOCK_TRACKER_TEST_NAME[] = "WallClockBlockTrackerTest";

class WallClockBlockTrackerTest : public ::testing::Test {
protected:
    void SetUp() override {
        installGtestCrashHandler<WALLCLOCK_BLOCK_TRACKER_TEST_NAME>();
        filter = std::make_unique<ThreadFilter>();
        filter->init("enabled");
        tracker = std::make_unique<WallClockBlockTracker>();
        filter->setBlockTracker(tracker.get());
    }

    void TearDown() override {
        filter.reset();
        tracker.reset();
        restoreDefaultSignalHandlers();
    }

    std::unique_ptr<ThreadFilter> filter;
    std::unique_ptr<WallClockBlockTracker> tracker;
};

TEST_F(WallClockBlockTrackerTest, GenerationCheckedExitDoesNotClearAnotherOwner) {
    int slot_id = filter->registerThread(1234);
    ASSERT_GE(slot_id, 0);

    u64 first_token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0ULL, first_token);
    EXPECT_EQ(0ULL, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::CONDVAR_WAIT));

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    EXPECT_EQ(OSThreadState::SLEEPING, block_slot->activeBlockState());

    EXPECT_FALSE(tracker->exitBlockedRun(slot_id, 0));
    EXPECT_EQ(OSThreadState::SLEEPING, block_slot->activeBlockState());
    EXPECT_FALSE(tracker->exitBlockedRun(slot_id, WallClockBlockTracker::tokenGeneration(first_token) + 1));
    EXPECT_EQ(OSThreadState::SLEEPING, block_slot->activeBlockState());

    EXPECT_TRUE(tracker->exitBlockedRun(slot_id, WallClockBlockTracker::tokenGeneration(first_token)));
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
}

TEST_F(WallClockBlockTrackerTest, NewGenerationRejectsStaleToken) {
    int slot_id = filter->registerThread(1234);
    ASSERT_GE(slot_id, 0);

    u64 stale_token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0ULL, stale_token);
    EXPECT_TRUE(tracker->exitBlockedRun(slot_id, WallClockBlockTracker::tokenGeneration(stale_token)));

    u64 current_token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::CONDVAR_WAIT);
    ASSERT_NE(0ULL, current_token);
    EXPECT_NE(WallClockBlockTracker::tokenGeneration(stale_token),
              WallClockBlockTracker::tokenGeneration(current_token));

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    EXPECT_FALSE(tracker->exitBlockedRun(slot_id, WallClockBlockTracker::tokenGeneration(stale_token)));
    EXPECT_EQ(OSThreadState::CONDVAR_WAIT, block_slot->activeBlockState());
    EXPECT_TRUE(tracker->exitBlockedRun(slot_id, WallClockBlockTracker::tokenGeneration(current_token)));
}

// The four tests below verify that ThreadFilter's registry-lifecycle reset
// points each clear the wired WallClockBlockTracker's parallel per-slot
// state, since the two classes coordinate via one non-owning pointer
// (ThreadFilter::setBlockTracker()) rather than a shared struct.
//
// A recording restart retains identities and invalidates their payload by
// epoch. The retained owner resets its payload through refreshSlotForRecording()
// when it next registers, covered by NewRecordingRefreshesBlockStateLazily.

TEST_F(WallClockBlockTrackerTest, RegisterThreadReuseResetsBlockState) {
    int slot_id = filter->registerThread(1001);
    ASSERT_GE(slot_id, 0);
    ASSERT_NE(0ULL, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING));
    tracker->slotForId(slot_id)->markSampledThisRun(OSThreadState::SLEEPING);

    filter->unregisterThread(slot_id);
    int reused_id = filter->registerThread(1002);
    ASSERT_EQ(slot_id, reused_id);

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(reused_id);
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_FALSE(block_slot->sampledThisRun());
    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
}

TEST_F(WallClockBlockTrackerTest, RegisterThreadNewSlotStartsWithClearBlockState) {
    int slot_id = filter->registerThread(2001);
    ASSERT_GE(slot_id, 0);
    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_FALSE(block_slot->sampledThisRun());
    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
}

TEST_F(WallClockBlockTrackerTest, UnregisterThreadResetsBlockState) {
    int slot_id = filter->registerThread(4001);
    ASSERT_GE(slot_id, 0);
    ASSERT_NE(0ULL, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING));
    tracker->slotForId(slot_id)->markSampledThisRun(OSThreadState::SLEEPING);

    filter->unregisterThread(slot_id);

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_FALSE(block_slot->sampledThisRun());
    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
}

TEST_F(WallClockBlockTrackerTest, NewRecordingRefreshesBlockStateLazily) {
    ThreadFilter registry;
    registry.init("", true);
    registry.setBlockTracker(tracker.get());

    int slot_id = registry.registerThread(5001);
    ASSERT_GE(slot_id, 0);
    ASSERT_NE(0u, tracker->enterBlockedRun(&registry, slot_id, OSThreadState::SLEEPING));
    tracker->slotForId(slot_id)->markSampledThisRun(OSThreadState::SLEEPING);

    ThreadFilter::Slot* identity = registry.slotForId(slot_id);
    ThreadEntry stale{5001, slot_id, identity, identity->lifecycleGeneration(),
                      identity->recordingEpoch()};
    ASSERT_TRUE(tracker->shouldSuppressOwnedBlock(&registry, stale));

    // Epoch invalidation makes retained payload ineligible before its owner
    // refreshes. No other thread resets an owner's live block state on restart.
    registry.init("", true);
    EXPECT_FALSE(tracker->shouldSuppressOwnedBlock(&registry, stale));
    EXPECT_EQ(identity, registry.lookupByTid(5001));
    EXPECT_EQ(nullptr, registry.activeSlotForId(slot_id, 5001));

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    EXPECT_EQ(OSThreadState::SLEEPING, block_slot->activeBlockState());
    EXPECT_TRUE(block_slot->sampledThisRun());

    ASSERT_EQ(slot_id, registry.registerThread(5001));
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_FALSE(block_slot->sampledThisRun());
    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
}

TEST_F(WallClockBlockTrackerTest, ClearActiveResetsBlockState) {
    int slot_id = filter->registerThread(6001);
    ASSERT_GE(slot_id, 0);
    filter->add(6001, slot_id);
    ASSERT_NE(0ULL, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING));
    tracker->slotForId(slot_id)->markSampledThisRun(OSThreadState::SLEEPING);

    filter->clearActive();

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_FALSE(block_slot->sampledThisRun());
}

// Context transitions discard deferred stacks because their original attributes
// are not retained. They also clear owned runs whose exit hook was missed.
TEST_F(WallClockBlockTrackerTest, ContextEntryClearsStuckRunAndUnownedTail) {
    constexpr int tid = 7001;
    int slot_id = filter->registerThread(tid);
    ASSERT_GE(slot_id, 0);

    // Simulate blockEnter0 opening a run whose matching blockExit0 never
    // arrives.
    u64 token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0ULL, token);

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    block_slot->markSampledThisRun(OSThreadState::SLEEPING);
    ASSERT_TRUE(block_slot->sampledThisRun());

    // A deferred tail must not acquire the next context's attributes.
    EXPECT_TRUE(block_slot->shouldRecordUnownedBlockedSample());
    block_slot->recordUnownedBlockedSample(0xABCDULL, OSThreadState::CONDVAR_WAIT);
    EXPECT_FALSE(block_slot->shouldRecordUnownedBlockedSample());
    EXPECT_FALSE(block_slot->shouldRecordUnownedBlockedSample());

    // The thread re-enters the context window (filterThreadAdd0 -> add())
    // while the stale block run is still "owned".
    EXPECT_TRUE(filter->add(tid, slot_id));

    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_FALSE(block_slot->sampledThisRun());
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->lastSampledState());

    u64 call_trace_id = 0, weight = 0;
    OSThreadState state = OSThreadState::UNKNOWN;
    EXPECT_FALSE(block_slot->flushUnownedBlockedTail(call_trace_id, weight, state));
    EXPECT_EQ(0u, call_trace_id);
    EXPECT_EQ(0u, weight);
    EXPECT_EQ(OSThreadState::UNKNOWN, state);
}

TEST_F(WallClockBlockTrackerTest, ContextEntryWithoutOwnedRunResetsUnownedTail) {
    constexpr int tid = 7002;
    int slot_id = filter->registerThread(tid);
    ASSERT_GE(slot_id, 0);

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    u64 token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0u, token);
    ASSERT_TRUE(tracker->exitBlockedRun(slot_id, WallClockBlockTracker::tokenGeneration(token)));
    ASSERT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
    ASSERT_EQ(OSThreadState::RUNNABLE, block_slot->lastSampledState());
    EXPECT_TRUE(block_slot->shouldRecordUnownedBlockedSample());
    block_slot->recordUnownedBlockedSample(123, OSThreadState::SLEEPING);
    EXPECT_FALSE(block_slot->shouldRecordUnownedBlockedSample());

    EXPECT_TRUE(filter->add(tid, slot_id));

    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_FALSE(block_slot->sampledThisRun());
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->lastSampledState());
    u64 trace = 0, weight = 0;
    OSThreadState state = OSThreadState::UNKNOWN;
    EXPECT_FALSE(block_slot->flushUnownedBlockedTail(trace, weight, state));
}

TEST(WallClockBlockTrackerNativeMemTest, LazyBackingIsAccountedOnceAndSurvivesResets) {
    const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    {
        WallClockBlockTracker local_tracker;
        ThreadFilter registry;
        registry.setBlockTracker(&local_tracker);
        EXPECT_LT(sizeof(local_tracker), DEFAULT_CACHE_LINE_SIZE * 2u);
        EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        EXPECT_EQ(nullptr, local_tracker.slotForId(0));
        registry.init("");
        local_tracker.resetAll();
        local_tracker.resetSlot(0, OSThreadState::UNKNOWN);
        local_tracker.resetAtContextBoundary(0);
        EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        EXPECT_EQ(nullptr, local_tracker.slotForId(0));

        registry.init("enabled");
        EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        int slot_id = registry.registerThread(9001);
        ASSERT_GE(slot_id, 0);
        auto* block = local_tracker.slotForId(slot_id);
        ASSERT_NE(nullptr, block);
        EXPECT_EQ(0u, reinterpret_cast<uintptr_t>(block) % DEFAULT_CACHE_LINE_SIZE);
        EXPECT_EQ(OSThreadState::UNKNOWN, block->activeBlockState());
        EXPECT_EQ(BlockRunOwner::NONE, block->activeBlockOwner());
        EXPECT_FALSE(block->sampledThisRun());
        const long long allocated = before + sizeof(WallClockBlockTracker::BlockState) *
                                                ThreadFilter::kChunkSize;
        EXPECT_EQ(allocated, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        EXPECT_TRUE(local_tracker.ensureAllocated(slot_id));
        EXPECT_EQ(slot_id, registry.registerThread(9001));
        local_tracker.resetAll();
        registry.deactivateRecording();
        registry.init("enabled");
        EXPECT_EQ(slot_id, registry.registerThread(9001));
        registry.unregisterThread(slot_id);
        EXPECT_EQ(block, local_tracker.slotForId(slot_id));
        EXPECT_EQ(allocated, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        EXPECT_EQ(nullptr, local_tracker.slotForId(-1));
        EXPECT_EQ(nullptr, local_tracker.slotForId(ThreadFilter::kMaxThreads));
    }
    EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
}

TEST(WallClockBlockTrackerNativeMemTest, ConcurrentBackingPublicationAccountsOnlyTheWinner) {
    const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    {
        WallClockBlockTracker local_tracker;
        struct Allocations {
            std::mutex mutex;
            std::condition_variable ready;
            int arrived = 0;
            static void meet(void* arg) {
                auto* self = static_cast<Allocations*>(arg);
                std::unique_lock<std::mutex> lock(self->mutex);
                ++self->arrived;
                self->ready.notify_all();
                EXPECT_TRUE(self->ready.wait_for(lock, std::chrono::seconds(5),
                                                [&] { return self->arrived == 2; }));
            }
        } allocations;
        local_tracker.setAllocationHookForTest(Allocations::meet, &allocations);
        WallClockBlockTracker::BlockState* first = nullptr;
        WallClockBlockTracker::BlockState* second = nullptr;
        std::thread a([&] {
            EXPECT_TRUE(local_tracker.ensureAllocated(0));
            first = local_tracker.slotForId(0);
        });
        std::thread b([&] {
            EXPECT_TRUE(local_tracker.ensureAllocated(0));
            second = local_tracker.slotForId(0);
        });
        a.join();
        b.join();
        local_tracker.setAllocationHookForTest(nullptr, nullptr);
        EXPECT_EQ(2, allocations.arrived);
        ASSERT_NE(nullptr, first);
        EXPECT_EQ(first, second);
        EXPECT_EQ(before + static_cast<long long>(sizeof(WallClockBlockTracker::BlockState)) *
                               ThreadFilter::kChunkSize,
                  NativeMem::live(NM_WALL_BLOCK_TRACKER));
    }
    EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
}

TEST_F(WallClockBlockTrackerTest, AllocationFailureKeepsRegistrationAndSuppressionFailOpen) {
    const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    tracker->setAllocationFailureForTest(true);
    int slot_id = filter->registerThread(9002);
    ASSERT_GE(slot_id, 0);
    EXPECT_EQ(nullptr, tracker->slotForId(slot_id));
    EXPECT_EQ(0u, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING));
    auto* identity = filter->slotForId(slot_id);
    ThreadEntry entry{9002, slot_id, identity, identity->lifecycleGeneration(),
                      identity->recordingEpoch()};
    EXPECT_FALSE(tracker->shouldSuppressOwnedBlock(filter.get(), entry));
    EXPECT_FALSE(tracker->exitBlockedRun(slot_id, 1));
    EXPECT_TRUE(filter->add(9002, slot_id));
    filter->remove(slot_id);
    tracker->resetAll();
    EXPECT_EQ(nullptr, tracker->slotForId(slot_id));
    EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));

    tracker->setAllocationFailureForTest(false);
    // Hot lookups must stay allocation-free even when allocation could succeed.
    EXPECT_EQ(nullptr, tracker->slotForId(slot_id));
    EXPECT_EQ(0u, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING));
    EXPECT_FALSE(tracker->shouldSuppressOwnedBlock(filter.get(), entry));
    EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    ASSERT_EQ(slot_id, filter->registerThread(9002));
    ASSERT_NE(nullptr, tracker->slotForId(slot_id));
    EXPECT_NE(0u, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING));
    EXPECT_EQ(before + static_cast<long long>(sizeof(WallClockBlockTracker::BlockState)) *
                           ThreadFilter::kChunkSize,
              NativeMem::live(NM_WALL_BLOCK_TRACKER));
    filter.reset();
    tracker.reset();
    EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
}

namespace {
// Leaves a flushable tail on the tracker slot: a recorded stack plus pending weight.
void buildUnownedBlockedTail(WallClockBlockTracker::BlockState* slot) {
    ASSERT_NE(nullptr, slot);
    ASSERT_TRUE(slot->shouldRecordUnownedBlockedSample());
    slot->consumeUnownedBlockedWeight();
    slot->recordUnownedBlockedSample(42, OSThreadState::SLEEPING);
    ASSERT_FALSE(slot->shouldRecordUnownedBlockedSample());
}

constexpr long long kTrackerChunkBytes =
    static_cast<long long>(sizeof(WallClockBlockTracker::BlockState)) * ThreadFilter::kChunkSize;

// Registers fresh tids until the registry hands out slot `last`; slots are sequential.
void registerThroughSlot(ThreadFilter* filter, int first_tid, ThreadFilter::SlotID last) {
    for (ThreadFilter::SlotID expected = 0; expected <= last; ++expected) {
        ASSERT_EQ(expected, filter->registerThread(first_tid + expected));
    }
}
} // namespace

TEST_F(WallClockBlockTrackerTest, RegistrationAllocatesOnlyTheChunkOfItsSlot) {
    const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    constexpr ThreadFilter::SlotID kLastInFirstChunk = ThreadFilter::kChunkSize - 1;
    constexpr ThreadFilter::SlotID kFirstInSecondChunk = ThreadFilter::kChunkSize;
    ASSERT_NO_FATAL_FAILURE(registerThroughSlot(filter.get(), 20000, 3));
    EXPECT_EQ(before + kTrackerChunkBytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    auto* first = tracker->slotForId(0);
    ASSERT_NE(nullptr, first);
    EXPECT_EQ(first + kLastInFirstChunk, tracker->slotForId(kLastInFirstChunk));

    // The neighbouring chunk is unallocated: every lookup path stays inert.
    EXPECT_EQ(nullptr, tracker->slotForId(kFirstInSecondChunk));
    EXPECT_EQ(nullptr, tracker->slotForId(ThreadFilter::kMaxThreads - 1));
    EXPECT_FALSE(tracker->exitBlockedRun(kFirstInSecondChunk, 1));
    tracker->resetSlot(kFirstInSecondChunk, OSThreadState::UNKNOWN);
    tracker->resetAtContextBoundary(kFirstInSecondChunk);
    EXPECT_EQ(before + kTrackerChunkBytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));

    filter->unregisterThread(2);
    ASSERT_EQ(2, filter->registerThread(29999));
    EXPECT_EQ(before + kTrackerChunkBytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));

    for (ThreadFilter::SlotID id = 4; id <= kFirstInSecondChunk; ++id) {
        ASSERT_EQ(id, filter->registerThread(20000 + id));
    }
    EXPECT_EQ(before + 2 * kTrackerChunkBytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    auto* second = tracker->slotForId(kFirstInSecondChunk);
    ASSERT_NE(nullptr, second);
    EXPECT_EQ(0u, reinterpret_cast<uintptr_t>(second) % DEFAULT_CACHE_LINE_SIZE);
    EXPECT_EQ(first, tracker->slotForId(0));
    EXPECT_NE(0u, tracker->enterBlockedRun(filter.get(), kFirstInSecondChunk,
                                           OSThreadState::SLEEPING));
    EXPECT_EQ(nullptr, tracker->slotForId(2 * ThreadFilter::kChunkSize));
}

TEST_F(WallClockBlockTrackerTest, LaterChunkAllocationFailureKeepsEarlierChunkAndRetries) {
    const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    constexpr ThreadFilter::SlotID kFirstInSecondChunk = ThreadFilter::kChunkSize;
    ASSERT_NO_FATAL_FAILURE(registerThroughSlot(filter.get(), 30000, kFirstInSecondChunk - 1));
    auto* first = tracker->slotForId(0);
    ASSERT_NE(nullptr, first);

    tracker->setAllocationFailureForTest(true);
    const int tid = 30000 + kFirstInSecondChunk;
    ASSERT_EQ(kFirstInSecondChunk, filter->registerThread(tid));
    EXPECT_EQ(nullptr, tracker->slotForId(kFirstInSecondChunk));
    EXPECT_EQ(0u, tracker->enterBlockedRun(filter.get(), kFirstInSecondChunk,
                                           OSThreadState::SLEEPING));
    EXPECT_EQ(first, tracker->slotForId(0));
    EXPECT_NE(0u, tracker->enterBlockedRun(filter.get(), 0, OSThreadState::SLEEPING));
    EXPECT_EQ(before + kTrackerChunkBytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));

    tracker->setAllocationFailureForTest(false);
    ASSERT_EQ(kFirstInSecondChunk, filter->registerThread(tid));
    ASSERT_NE(nullptr, tracker->slotForId(kFirstInSecondChunk));
    EXPECT_NE(0u, tracker->enterBlockedRun(filter.get(), kFirstInSecondChunk,
                                           OSThreadState::SLEEPING));
    EXPECT_EQ(before + 2 * kTrackerChunkBytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
}

TEST_F(WallClockBlockTrackerTest, ReusedSlotRetriesItsFailedChunk) {
    const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    constexpr ThreadFilter::SlotID kFirstInSecondChunk = ThreadFilter::kChunkSize;
    ASSERT_NO_FATAL_FAILURE(registerThroughSlot(filter.get(), 40000, kFirstInSecondChunk - 1));
    tracker->setAllocationFailureForTest(true);
    ASSERT_EQ(kFirstInSecondChunk, filter->registerThread(40000 + kFirstInSecondChunk));
    ASSERT_EQ(nullptr, tracker->slotForId(kFirstInSecondChunk));
    filter->unregisterThread(kFirstInSecondChunk);

    tracker->setAllocationFailureForTest(false);
    ASSERT_EQ(kFirstInSecondChunk, filter->registerThread(49999));
    EXPECT_NE(nullptr, tracker->slotForId(kFirstInSecondChunk));
    EXPECT_EQ(before + 2 * kTrackerChunkBytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
}

TEST(WallClockBlockTrackerChunkTest, EnsureAllocatedRejectsOutOfRangeSlots) {
    const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    WallClockBlockTracker local_tracker;
    EXPECT_FALSE(local_tracker.ensureAllocated(-1));
    EXPECT_FALSE(local_tracker.ensureAllocated(ThreadFilter::kMaxThreads));
    EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    EXPECT_TRUE(local_tracker.ensureAllocated(ThreadFilter::kMaxThreads - 1));
    EXPECT_NE(nullptr, local_tracker.slotForId(ThreadFilter::kMaxThreads - 1));
    EXPECT_EQ(nullptr, local_tracker.slotForId(0));
    EXPECT_EQ(before + kTrackerChunkBytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
}

TEST(WallClockBlockTrackerChunkTest, FullResetsVisitOnlyAllocatedChunks) {
    using Block = WallClockBlockTracker::BlockState;
    const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    {
        WallClockBlockTracker local_tracker;
        constexpr ThreadFilter::SlotID kSparse = 2 * ThreadFilter::kChunkSize + 7;
        ASSERT_TRUE(local_tracker.ensureAllocated(0));
        ASSERT_TRUE(local_tracker.ensureAllocated(kSparse));
        ASSERT_EQ(nullptr, local_tracker.slotForId(ThreadFilter::kChunkSize));
        EXPECT_EQ(before + 2 * kTrackerChunkBytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));

        Block* blocks[] = {local_tracker.slotForId(0), local_tracker.slotForId(kSparse)};
        for (Block* block : blocks) {
            ASSERT_NE(nullptr, block);
            block->active_block_owner.store(static_cast<int>(BlockRunOwner::JAVA));
            block->markSampledThisRun(OSThreadState::SLEEPING);
        }
        const u64 resets = Block::reset_count_for_test.load();
        local_tracker.resetAll();
        EXPECT_EQ(resets + 2 * ThreadFilter::kChunkSize, Block::reset_count_for_test.load());
        for (Block* block : blocks) {
            EXPECT_EQ(BlockRunOwner::NONE, block->activeBlockOwner());
            EXPECT_FALSE(block->sampledThisRun());
        }

        for (Block* block : blocks) {
            ASSERT_NO_FATAL_FAILURE(buildUnownedBlockedTail(block));
        }
        local_tracker.resetUnownedBlockedTails();
        for (Block* block : blocks) {
            u64 trace_id = 0, weight = 0;
            OSThreadState state = OSThreadState::UNKNOWN;
            EXPECT_FALSE(block->flushUnownedBlockedTail(trace_id, weight, state));
        }
        EXPECT_EQ(nullptr, local_tracker.slotForId(ThreadFilter::kChunkSize));
        EXPECT_EQ(before + 2 * kTrackerChunkBytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    }
    EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
}

TEST_F(WallClockBlockTrackerTest, ContextEntryWithCleanTrackerPerformsNoResetWrites) {
    const int slot_id = filter->registerThread(9003);
    ASSERT_GE(slot_id, 0);
    const u64 before = WallClockBlockTracker::BlockState::reset_count_for_test.load();
    EXPECT_TRUE(filter->add(9003, slot_id));
    EXPECT_TRUE(filter->add(9003, slot_id));
    filter->remove(slot_id);
    EXPECT_EQ(before, WallClockBlockTracker::BlockState::reset_count_for_test.load());
}

TEST_F(WallClockBlockTrackerTest, ContextBoundariesResetEveryDirtyPayloadField) {
    const int slot_id = filter->registerThread(9004);
    ASSERT_GE(slot_id, 0);
    auto* block = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block);
    using Block = WallClockBlockTracker::BlockState;
    using Dirty = void (*)(Block*);
    const Dirty dirty_fields[] = {
        [](Block* b) { b->active_block_owner.store(static_cast<int>(BlockRunOwner::JAVA)); },
        [](Block* b) { b->active_block_state.store(OSThreadState::SLEEPING); },
        [](Block* b) { b->sampled_this_run.store(true); },
        [](Block* b) { b->last_sampled_state.store(OSThreadState::RUNNABLE); },
        [](Block* b) { b->unowned_blocked_pending_weight.store(1); },
        [](Block* b) { b->unowned_blocked_decision_count.store(1); },
        [](Block* b) { b->unowned_blocked_call_trace_id.store(123); },
        [](Block* b) { b->unowned_blocked_state.store(OSThreadState::SLEEPING); },
    };
    for (size_t field = 0; field < std::size(dirty_fields); ++field) {
        SCOPED_TRACE(field);
        dirty_fields[field](block);
        u64 before = Block::reset_count_for_test.load();
        ASSERT_TRUE(filter->add(9004, slot_id));
        EXPECT_EQ(before + 1, Block::reset_count_for_test.load());
        EXPECT_FALSE(block->needsContextBoundaryReset());
        dirty_fields[field](block);
        before = Block::reset_count_for_test.load();
        filter->remove(slot_id);
        EXPECT_EQ(before + 1, Block::reset_count_for_test.load());
        EXPECT_FALSE(block->needsContextBoundaryReset());
    }
}

TEST_F(WallClockBlockTrackerTest, ContextExitResetsUnownedTail) {
    int slot_id = filter->registerThread(7003);
    ASSERT_TRUE(filter->add(7003, slot_id));
    auto* block = tracker->slotForId(slot_id);
    ASSERT_TRUE(block->shouldRecordUnownedBlockedSample());
    block->recordUnownedBlockedSample(456, OSThreadState::SLEEPING);
    ASSERT_FALSE(block->shouldRecordUnownedBlockedSample());
    filter->remove(slot_id);
    u64 trace = 0, weight = 0;
    OSThreadState state = OSThreadState::UNKNOWN;
    EXPECT_FALSE(block->flushUnownedBlockedTail(trace, weight, state));
}

TEST_F(WallClockBlockTrackerTest, SameIdentityExitAndReentryInvalidatesFinalValidation) {
    int slot_id = filter->registerThread(8001);
    u64 token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0u, token);
    auto* block = tracker->slotForId(slot_id);
    block->markSampledThisRun(OSThreadState::SLEEPING);
    auto* identity = filter->slotForId(slot_id);
    ThreadEntry entry{8001, slot_id, identity, identity->lifecycleGeneration(),
                      identity->recordingEpoch()};
    ASSERT_TRUE(tracker->shouldSuppressOwnedBlock(filter.get(), entry));
    struct Reentry {
        ThreadFilter* registry;
        WallClockBlockTracker* tracker;
        int slot_id;
        u64 token;
        static void replace(void* arg) {
            auto* self = static_cast<Reentry*>(arg);
            EXPECT_TRUE(self->tracker->exitBlockedRun(
                self->slot_id, WallClockBlockTracker::tokenGeneration(self->token)));
            self->token = self->tracker->enterBlockedRun(
                self->registry, self->slot_id, OSThreadState::SLEEPING);
            self->tracker->slotForId(self->slot_id)->markSampledThisRun(OSThreadState::SLEEPING);
        }
    } reentry{filter.get(), tracker.get(), slot_id, token};
    tracker->setSuppressionSnapshotHookForTest(Reentry::replace, &reentry);
    EXPECT_FALSE(tracker->shouldSuppressOwnedBlock(filter.get(), entry));
    tracker->setSuppressionSnapshotHookForTest(nullptr, nullptr);
    EXPECT_NE(token, reentry.token);
    EXPECT_EQ(identity->lifecycleGeneration(), entry.lifecycle_generation);
    EXPECT_TRUE(tracker->shouldSuppressOwnedBlock(filter.get(), entry));
}

namespace {

// Slots span more than one registry chunk, so the reset must cover every slot.
void expectResetDropsTails(ThreadFilter* filter, WallClockBlockTracker* tracker,
                           bool disable_first) {
    std::vector<ThreadFilter::SlotID> ids;
    for (int i = 0; i < ThreadFilter::kChunkSize + 2; i++) {
        ThreadFilter::SlotID id = filter->registerThread(5000 + i);
        ASSERT_GE(id, 0);
        ids.push_back(id);
        buildUnownedBlockedTail(tracker->slotForId(id));
    }
    ASSERT_GT(ids.back() >> ThreadFilter::kChunkShift, ids.front() >> ThreadFilter::kChunkShift);
    if (disable_first) {
        filter->init("");
        ASSERT_FALSE(filter->enabled());
    }

    filter->resetUnownedBlockedTails();

    for (ThreadFilter::SlotID id : ids) {
        u64 trace_id, weight;
        OSThreadState state;
        EXPECT_FALSE(tracker->slotForId(id)->flushUnownedBlockedTail(trace_id, weight, state))
            << "slot " << id;
        EXPECT_EQ(0u, trace_id) << "slot " << id;
    }
}
} // namespace

TEST_F(WallClockBlockTrackerTest, ResetUnownedBlockedTailsDropsTailsInEveryChunk) {
    expectResetDropsTails(filter.get(), tracker.get(), false);
}

// The reset runs at stop() even when the thread filter is disabled.
TEST_F(WallClockBlockTrackerTest, ResetUnownedBlockedTailsDropsTailsWhenFilterDisabled) {
    expectResetDropsTails(filter.get(), tracker.get(), true);
}
