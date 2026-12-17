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
#include <algorithm>
#include "callTraceStorage.h"
#include "context_api.h"
#include "livenessTracker.h"
#include "nativeMem.h"
#include "profiler.h"
#include "threadFilter.h"
#include "threadLocalData.h"
#include "wallClockBlockTracker.h"
#include "wallClock.h"
#include "scopedPreservationCopyFailure.h"
#include "../../main/cpp/gtest_crash_handler.h"
#include <memory>
#include <future>
#include <chrono>
#include <type_traits>
#include <utility>
#include <condition_variable>
#include <mutex>
#include <thread>
#include "counters.h"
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

    void markCurrentGenerationSampled(ThreadFilter::SlotID slot_id) {
        auto* block = tracker->slotForId(slot_id);
        ASSERT_NE(nullptr, block);
        block->markBlockGenerationSampled(block->blockGeneration());
        ASSERT_NE(0ULL, block->sampledBlockGeneration());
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
    markCurrentGenerationSampled(slot_id);
    const u64 prior_generation = tracker->slotForId(slot_id)->blockGeneration();

    filter->unregisterThread(slot_id);
    int reused_id = filter->registerThread(1002);
    ASSERT_EQ(slot_id, reused_id);

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(reused_id);
    EXPECT_GE(block_slot->blockGeneration(), prior_generation);
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_EQ(0ULL, block_slot->sampledBlockGeneration());
    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
}

TEST_F(WallClockBlockTrackerTest, RegisterThreadNewSlotStartsWithClearBlockState) {
    int slot_id = filter->registerThread(2001);
    ASSERT_GE(slot_id, 0);
    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_EQ(0ULL, block_slot->sampledBlockGeneration());
    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
}

TEST_F(WallClockBlockTrackerTest, UnregisterThreadResetsBlockState) {
    int slot_id = filter->registerThread(4001);
    ASSERT_GE(slot_id, 0);
    ASSERT_NE(0ULL, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING));
    markCurrentGenerationSampled(slot_id);

    filter->unregisterThread(slot_id);

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_EQ(0ULL, block_slot->sampledBlockGeneration());
    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
}

TEST_F(WallClockBlockTrackerTest, NewRecordingRefreshesBlockStateLazily) {
    ThreadFilter registry;
    registry.init("", true);
    registry.setBlockTracker(tracker.get());

    int slot_id = registry.registerThread(5001);
    ASSERT_GE(slot_id, 0);
    ASSERT_NE(0u, tracker->enterBlockedRun(&registry, slot_id, OSThreadState::SLEEPING));
    markCurrentGenerationSampled(slot_id);

    ThreadFilter::Slot* identity = registry.slotForId(slot_id);
    ThreadEntry stale{5001, slot_id, identity, identity->lifecycleGeneration(),
                      identity->recordingEpoch()};
    ASSERT_TRUE(tracker->isOwnedBlockSuppressionCandidate(&registry, stale));

    // Epoch invalidation makes retained payload ineligible before its owner
    // refreshes. No other thread resets an owner's live block state on restart.
    registry.init("", true);
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(&registry, stale));
    EXPECT_EQ(identity, registry.lookupByTid(5001));
    EXPECT_EQ(nullptr, registry.activeSlotForId(slot_id, 5001));

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    EXPECT_EQ(OSThreadState::SLEEPING, block_slot->activeBlockState());
    EXPECT_NE(0ULL, block_slot->sampledBlockGeneration());

    ASSERT_EQ(slot_id, registry.registerThread(5001));
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_EQ(0ULL, block_slot->sampledBlockGeneration());
    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
}

TEST_F(WallClockBlockTrackerTest, ClearActiveResetsBlockState) {
    int slot_id = filter->registerThread(6001);
    ASSERT_GE(slot_id, 0);
    filter->add(6001, slot_id);
    ASSERT_NE(0ULL, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING));
    markCurrentGenerationSampled(slot_id);

    filter->clearActive();

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_EQ(0ULL, block_slot->sampledBlockGeneration());
}

// Re-entry clears missed owned exits without losing an unowned origin's fields.
TEST_F(WallClockBlockTrackerTest, ContextEntryClearsStuckActiveBlockRunButPreservesUnownedWeight) {
    constexpr int tid = 7001;
    int slot_id = filter->registerThread(tid);
    ASSERT_GE(slot_id, 0);

    // Simulate blockEnter0 opening a run whose matching blockExit0 never
    // arrives.
    u64 token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0ULL, token);

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    block_slot->markBlockGenerationSampled(block_slot->blockGeneration());
    ASSERT_TRUE((block_slot->sampledBlockGeneration() != 0));

    // Accumulate unowned-blocked fallback weight/state, independent of the
    // owned block run above -- this must survive the context re-entry below.
    EXPECT_TRUE(block_slot->shouldRecordUnownedBlockedSample());
    block_slot->recordUnownedBlockedSample(0xABCDULL, OSThreadState::CONDVAR_WAIT);
    EXPECT_FALSE(block_slot->shouldRecordUnownedBlockedSample());
    EXPECT_FALSE(block_slot->shouldRecordUnownedBlockedSample());

    // The thread re-enters the context window (filterThreadAdd0 -> add())
    // while the stale block run is still "owned".
    EXPECT_TRUE(filter->add(tid, slot_id));

    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_FALSE((block_slot->sampledBlockGeneration() != 0));

    u64 call_trace_id = 0, weight = 0;
    OSThreadState state = OSThreadState::UNKNOWN;
    EXPECT_TRUE(block_slot->flushUnownedBlockedTail(call_trace_id, weight, state));
    EXPECT_EQ(0xABCDULL, call_trace_id);
    EXPECT_EQ(2ULL, weight);
    EXPECT_EQ(OSThreadState::CONDVAR_WAIT, state);
}

TEST_F(WallClockBlockTrackerTest, ZeroWeightUnownedTailTraceRemainsResolvableAcrossRotation) {
    ProfiledThread* current = ProfiledThread::initCurrentThreadSignalSafe();
    ASSERT_NE(nullptr, current);
    int slot_id = filter->registerThread(current->tid());
    ASSERT_GE(slot_id, 0);
    ASSERT_TRUE(filter->add(current->tid(), slot_id));
    ASSERT_FALSE(filter->unfilteredWallTrackingActive());
    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    ASSERT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());

    CallTraceStorage storage;

    ASSERT_TRUE(storage.acquire());
    ASGCT_CallFrame frame{};
    frame.bci = 10;
    frame.method_id = (jmethodID)0x1234;
    ASSERT_TRUE(block_slot->shouldRecordUnownedBlockedSample());
    u64 initial_weight = block_slot->consumeUnownedBlockedWeight();
    ASSERT_EQ(1ULL, initial_weight);
    u64 initial_trace_id = storage.put(1, &frame, false, initial_weight);
    ASSERT_GT(initial_trace_id >> 32, 0ULL);
    tracker->publishUnownedTrace(slot_id, initial_trace_id, OSThreadState::CONDVAR_WAIT);
    storage.registerLivenessChecker(
        [&](CallTraceIdSet& live) { tracker->collectLiveTraceIds(live); },
        [&](const CallTraceIdSet& failed) { tracker->onUnpreservedTraceIds(failed); });

    u64 tail_trace_id = 0, tail_weight = 0;
    OSThreadState tail_state = OSThreadState::UNKNOWN;
    ASSERT_FALSE(block_slot->flushUnownedBlockedTail(tail_trace_id, tail_weight, tail_state));
    ASSERT_EQ(initial_trace_id, tail_trace_id);
    ASSERT_EQ(0ULL, tail_weight);
    ASSERT_EQ(OSThreadState::CONDVAR_WAIT, tail_state);
    ASSERT_EQ(initial_trace_id,
              block_slot->unowned_blocked_call_trace_id.load(std::memory_order_acquire));
    ASSERT_EQ(1ULL, block_slot->unowned_blocked_decision_count.load(std::memory_order_acquire));

    // A separately live trace verifies that rotation preserves real registered IDs.
    ASGCT_CallFrame control_frame{};
    control_frame.bci = 20;
    control_frame.method_id = (jmethodID)0x5678;
    u64 control_trace_id = storage.put(1, &control_frame, false, 1);
    ASSERT_GT(control_trace_id >> 32, 0ULL);
    ASSERT_NE(initial_trace_id, control_trace_id);
    storage.registerLivenessChecker([control_trace_id](CallTraceIdSet& live) {
        live.insert(control_trace_id);
    });

    CallTraceIdSet first_pool;
    storage.processTraces([&](const CallTraceSet& traces) {
        for (CallTrace* trace : traces) {
            first_pool.insert(trace->trace_id);
            if (trace->trace_id == initial_trace_id) {
                ASSERT_EQ(1, trace->num_frames);
                EXPECT_EQ(frame.bci, trace->frames[0].bci);
                EXPECT_EQ(frame.method_id, trace->frames[0].method_id);
            }
        }
    });
    ASSERT_EQ(1U, first_pool.count(initial_trace_id));
    ASSERT_EQ(1U, first_pool.count(control_trace_id));

    // The next blocked observation is suppressed; becoming runnable flushes its weight.
    ASSERT_FALSE(block_slot->shouldRecordUnownedBlockedSample());
    ASSERT_TRUE(block_slot->flushUnownedBlockedTail(tail_trace_id, tail_weight, tail_state));
    ASSERT_GT(tail_trace_id >> 32, 0ULL);
    ASSERT_EQ(1ULL, tail_weight);
    ASSERT_EQ(OSThreadState::CONDVAR_WAIT, tail_state);
    CallTraceIdSet next_references{tail_trace_id};

    // Copy IDs, not CallTrace pointers: processTraces reclaims frames after its callback.
    CallTraceIdSet next_pool;
    storage.processTraces([&](const CallTraceSet& traces) {
        for (CallTrace* trace : traces) {
            next_pool.insert(trace->trace_id);
        }
    });
    ASSERT_EQ(1U, next_pool.count(control_trace_id));
    for (u64 referenced_id : next_references) {
        EXPECT_EQ(1U, next_pool.count(referenced_id))
            << "Deferred unowned wall trace " << referenced_id
            << " has no stack in the next processed pool";
    }
}

TEST_F(WallClockBlockTrackerTest, ContextEntryWithoutActiveBlockRunIsANoop) {
    constexpr int tid = 7002;
    int slot_id = filter->registerThread(tid);
    ASSERT_GE(slot_id, 0);

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());

    EXPECT_TRUE(filter->add(tid, slot_id));

    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_FALSE((block_slot->sampledBlockGeneration() != 0));
}

TEST(WallClockBlockTrackerNativeMemTest, StorageIsAllocatedLazilyAndAccounted) {
    const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    const long long storage_bytes =
        static_cast<long long>(WallClockBlockTracker::storageSize());
    RecordProperty("slot_storage_bytes", static_cast<int>(storage_bytes));
    RecordProperty("block_state_bytes", static_cast<int>(sizeof(WallClockBlockTracker::BlockState)));
    {
        WallClockBlockTracker local_tracker;
        EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        EXPECT_EQ(nullptr, local_tracker.slotForId(0));
        local_tracker.resetAll();                          // null-safe
        local_tracker.resetSlot(0);  // no-op
        EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));

        // Declared after the tracker so it is destroyed first.
        ThreadFilter local_filter;
        local_filter.setBlockTracker(&local_tracker);
        local_filter.init("", true);
        EXPECT_EQ(0ULL, local_tracker.enterBlockedRun(&local_filter, 0, OSThreadState::CONDVAR_WAIT));
        EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));

        ThreadFilter::SlotID slot_id = local_filter.registerThread(1234);
        ASSERT_GE(slot_id, 0);
        EXPECT_EQ(before + storage_bytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        WallClockBlockTracker::BlockState* block_slot = local_tracker.slotForId(slot_id);
        ASSERT_NE(nullptr, block_slot);
        EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
        EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
        EXPECT_FALSE((block_slot->sampledBlockGeneration() != 0));
        EXPECT_EQ(0u, reinterpret_cast<uintptr_t>(block_slot) % DEFAULT_CACHE_LINE_SIZE);
        local_filter.deactivateRecording();
        local_filter.init("", true);
        EXPECT_EQ(slot_id, local_filter.registerThread(1234));
        EXPECT_EQ(block_slot, local_tracker.slotForId(slot_id));
        EXPECT_EQ(nullptr, local_tracker.slotForId(-1));
        EXPECT_EQ(nullptr, local_tracker.slotForId(ThreadFilter::kMaxThreads));

        ThreadFilter::SlotID other = local_filter.registerThread(1235);
        ASSERT_GE(other, 0);
        local_filter.unregisterThread(other, 1235);
        EXPECT_TRUE(local_tracker.ensureAllocated(other));
        EXPECT_EQ(before + storage_bytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        EXPECT_EQ(block_slot, local_tracker.slotForId(slot_id));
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
        EXPECT_EQ(before + static_cast<long long>(WallClockBlockTracker::storageSize()),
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
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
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
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
    EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    ASSERT_EQ(slot_id, filter->registerThread(9002));
    ASSERT_NE(nullptr, tracker->slotForId(slot_id));
    EXPECT_NE(0u, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING));
    EXPECT_EQ(before + static_cast<long long>(WallClockBlockTracker::storageSize()),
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

// One chunk's block states plus its root words, padded to a cache line.
const long long kTrackerChunkBytes = static_cast<long long>(WallClockBlockTracker::storageSize());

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
    tracker->resetSlot(kFirstInSecondChunk);
    tracker->clearActiveBlockRun(kFirstInSecondChunk);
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
            block->markBlockGenerationSampled(1);
        }
        const u64 resets = Block::reset_count_for_test.load();
        local_tracker.resetAll();
        EXPECT_EQ(resets + 2 * ThreadFilter::kChunkSize, Block::reset_count_for_test.load());
        for (Block* block : blocks) {
            EXPECT_EQ(BlockRunOwner::NONE, block->activeBlockOwner());
            EXPECT_EQ(0U, block->sampledBlockGeneration());
        }

        for (Block* block : blocks) {
            ASSERT_NO_FATAL_FAILURE(buildUnownedBlockedTail(block));
        }
        u64 pending = 0;
        for (Block* block : blocks) {
            const u64 weight = block->unowned_blocked_pending_weight.load();
            ASSERT_NE(0U, weight);
            pending += weight;
        }
        // Both chunks' pending weight is reported as dropped.
        EXPECT_EQ(pending, local_tracker.resetUnownedBlockedTails());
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
    const u64 before = WallClockBlockTracker::BlockState::clear_count_for_test.load();
    EXPECT_TRUE(filter->add(9003, slot_id));
    EXPECT_TRUE(filter->add(9003, slot_id));
    filter->remove(slot_id);
    EXPECT_EQ(before, WallClockBlockTracker::BlockState::clear_count_for_test.load());
}

TEST_F(WallClockBlockTrackerTest, ContextBoundariesClearEveryDirtyOwnedPayloadField) {
    const int slot_id = filter->registerThread(9004);
    ASSERT_GE(slot_id, 0);
    auto* block = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block);
    using Block = WallClockBlockTracker::BlockState;
    using Dirty = void (*)(Block*);
    const Dirty dirty_fields[] = {
        [](Block* b) { b->active_block_owner.store(static_cast<int>(BlockRunOwner::JAVA)); },
        [](Block* b) { b->active_block_state.store(OSThreadState::SLEEPING); },
        [](Block* b) { b->sampled_block_generation.store(1); },
    };
    for (size_t field = 0; field < std::size(dirty_fields); ++field) {
        SCOPED_TRACE(field);
        dirty_fields[field](block);
        u64 before = Block::clear_count_for_test.load();
        ASSERT_TRUE(filter->add(9004, slot_id));
        EXPECT_EQ(before + 1, Block::clear_count_for_test.load());
        EXPECT_FALSE(block->needsActiveBlockRunClear());
        dirty_fields[field](block);
        before = Block::clear_count_for_test.load();
        filter->remove(slot_id);
        EXPECT_EQ(before + 1, Block::clear_count_for_test.load());
        EXPECT_FALSE(block->needsActiveBlockRunClear());
    }
}

class UnownedContextSidecarTest : public WallClockBlockTrackerTest {
protected:
    void SetUp() override {
        WallClockBlockTrackerTest::SetUp();
        tracker->setUnownedContextSnapshotsNeeded(true);
    }

    static Context context(u32 first_tag) {
        Context value{};
        value.spanId = 0xfedcba9876543210ULL;
        value.rootSpanId = 0x8123456789abcdefULL;
        for (int i = 0; i < 10; ++i) value.setTag(i, first_tag + i);
        return value;
    }

    static void expectContext(const Context& expected, const Context& actual) {
        EXPECT_EQ(expected.spanId, actual.spanId);
        EXPECT_EQ(expected.rootSpanId, actual.rootSpanId);
        for (int i = 0; i < 10; ++i) EXPECT_EQ(expected.getTag(i), actual.getTag(i));
    }

    u64 realTrace(CallTraceStorage& traces) {
        ASGCT_CallFrame frame{};
        frame.bci = 41;
        frame.method_id = (jmethodID)0x7751;
        return traces.put(1, &frame, false, 1);
    }
};

class ScopedUnownedContextAllocationFailure {
    WallClockBlockTracker& tracker;
    bool previous;
public:
    explicit ScopedUnownedContextAllocationFailure(WallClockBlockTracker& value)
        : tracker(value), previous(value.exchangeUnownedContextAllocationFailureForTest(true)) {}
    ~ScopedUnownedContextAllocationFailure() {
        tracker.exchangeUnownedContextAllocationFailureForTest(previous);
    }
    ScopedUnownedContextAllocationFailure(const ScopedUnownedContextAllocationFailure&) = delete;
    ScopedUnownedContextAllocationFailure& operator=(const ScopedUnownedContextAllocationFailure&) = delete;
};

TEST_F(UnownedContextSidecarTest, EpochStartsSkipSegmentsWithoutCachedRoot) {
    const int rootless = filter->registerThread(7810);
    const int rooted = filter->registerThread(7811);
    ASSERT_GE(rootless, 0);
    ASSERT_GE(rooted, 0);
    constexpr u64 kRootlessEpoch = 0x1000;
    constexpr u64 kRootedEpoch = 0x2000;
    tracker->publishUnownedTrace(rootless, 0x7810, OSThreadState::SLEEPING);
    tracker->publishUnownedTrace(rooted, 0x7811, OSThreadState::SLEEPING);
    ASSERT_TRUE(tracker->deferUnownedWeight(rootless, kRootlessEpoch));
    ASSERT_TRUE(tracker->deferUnownedWeight(rooted, kRootedEpoch));
    // The root bit and segments stay while the cached root id is cleared.
    tracker->slotForId(rootless)->unowned_blocked_call_trace_id.store(0, std::memory_order_release);
    WallClockBlockTracker::WeightSegment segments[WallClockBlockTracker::kMaxWeightSegments];
    ASSERT_EQ(1U, tracker->copyUnownedWeightSegments(rootless, segments));
    WallClockBlockTracker::EpochStarts epochs;
    tracker->collectUnownedEpochStarts(epochs);
    EXPECT_EQ((WallClockBlockTracker::EpochStarts{kRootedEpoch}), epochs);
}

TEST_F(UnownedContextSidecarTest, PendingUnownedWeightForTestResolvesRegisteredTid) {
    const int target = filter->registerThread(7820);
    const int other = filter->registerThread(7821);
    ASSERT_GE(target, 0);
    ASSERT_GE(other, 0);
    ASSERT_TRUE(tracker->deferUnownedWeight(target, 0x1000));
    ASSERT_TRUE(tracker->deferUnownedWeight(target, 0x1000));
    ASSERT_TRUE(tracker->deferUnownedWeight(target, 0x2000));
    ASSERT_TRUE(tracker->deferUnownedWeight(other, 0x1000));
    // Aggregate and largest single-epoch segment differ, so neither can stand in for the other.
    auto weight = tracker->pendingUnownedWeightForTest(*filter, 7820);
    EXPECT_EQ(3ULL, weight.total);
    EXPECT_EQ(2ULL, weight.max_segment);
    weight = tracker->pendingUnownedWeightForTest(*filter, 7821);
    EXPECT_EQ(1ULL, weight.total);
    EXPECT_EQ(1ULL, weight.max_segment);
    weight = tracker->pendingUnownedWeightForTest(*filter, 7899);
    EXPECT_EQ(0ULL, weight.total);
    EXPECT_EQ(0ULL, weight.max_segment);
    filter->unregisterThread(target, 7820);
    weight = tracker->pendingUnownedWeightForTest(*filter, 7820);
    EXPECT_EQ(0ULL, weight.total);
    EXPECT_EQ(0ULL, weight.max_segment);
}

TEST_F(UnownedContextSidecarTest, ContextBoundariesRetainOriginalUnownedTailFields) {
    for (int transition = 0; transition < 3; ++transition) {
        SCOPED_TRACE(transition);
        const int tid = 7800 + transition;
        int id = filter->registerThread(tid);
        ASSERT_GE(id, 0);
        auto* block = tracker->slotForId(id);
        if (transition == 2) ASSERT_TRUE(filter->add(tid, id));
        if (transition == 0) {
            ASSERT_NE(0ULL, tracker->enterBlockedRun(filter.get(), id, OSThreadState::SLEEPING));
            block->markBlockGenerationSampled(block->blockGeneration());
        }
        CallTraceStorage traces;
        ASSERT_TRUE(traces.acquire());
        u64 root = realTrace(traces);
        ASSERT_GT(root >> 32, 0ULL);
        Context original = context(0xA100 + transition);
        ASSERT_TRUE(block->shouldRecordUnownedBlockedSample());
        ASSERT_TRUE(tracker->publishUnownedTrace(id, root, OSThreadState::CONDVAR_WAIT, original));
        ASSERT_FALSE(block->shouldRecordUnownedBlockedSample());
        ASSERT_FALSE(block->shouldRecordUnownedBlockedSample());
        if (transition == 2) filter->remove(id);
        else ASSERT_TRUE(filter->add(tid, id));
        EXPECT_EQ(BlockRunOwner::NONE, block->activeBlockOwner());
        EXPECT_FALSE((block->sampledBlockGeneration() != 0));
        Context retained{};
        u64 publication = 0;
        ASSERT_TRUE(tracker->readUnownedContext(id, retained, publication));
        expectContext(original, retained);
        u64 trace = 0, weight = 0;
        OSThreadState state = OSThreadState::UNKNOWN;
        ASSERT_TRUE(block->flushUnownedBlockedTail(trace, weight, state));
        EXPECT_EQ(root, trace);
        EXPECT_EQ(2ULL, weight);
        EXPECT_EQ(OSThreadState::CONDVAR_WAIT, state);
    }
}

// stop() releases the call-trace storage; deferred epoch segments must not
// survive into the next recording's tail.
// Offsets 128..255 of a chunk must index their own cell (clang 14 aarch64 -O0 sign-extended them).
TEST_F(UnownedContextSidecarTest, UpperHalfChunkOffsetsUseTheirOwnCell) {
    int lower = -1;
    int upper = -1;
    for (int tid = 20000; tid < 20000 + ThreadFilter::kChunkSize && upper < 0; ++tid) {
        const int id = filter->registerThread(tid);
        ASSERT_GE(id, 0);
        const int offset = id & ThreadFilter::kChunkMask;
        if (offset < 128 && lower < 0) lower = id;
        if (offset >= 128 && lower >= 0 && (id >> ThreadFilter::kChunkShift) == (lower >> ThreadFilter::kChunkShift)) upper = id;
    }
    ASSERT_GE(lower, 0);
    ASSERT_GE(upper, 0) << "Registration never reached the upper half of a chunk";
    ASSERT_TRUE(tracker->deferUnownedWeight(upper, 128));
    WallClockBlockTracker::WeightSegment segments[WallClockBlockTracker::kMaxWeightSegments];
    ASSERT_EQ(1U, tracker->copyUnownedWeightSegments(upper, segments));
    EXPECT_EQ(128ULL, segments[0].epoch_start);
    EXPECT_EQ(0U, tracker->copyUnownedWeightSegments(lower, segments));
}

TEST_F(UnownedContextSidecarTest, ResetUnownedBlockedTailsClearsEpochSegments) {
    const int id = filter->registerThread(9011);
    ASSERT_GE(id, 0);
    auto* block = tracker->slotForId(id);
    ASSERT_NE(nullptr, block);
    CallTraceStorage traces;
    ASSERT_TRUE(traces.acquire());
    const u64 root = realTrace(traces);
    ASSERT_TRUE(block->shouldRecordUnownedBlockedSample());
    ASSERT_TRUE(tracker->publishUnownedTrace(id, root, OSThreadState::SLEEPING, context(0xA300)));
    ASSERT_FALSE(block->shouldRecordUnownedBlockedSample(false, false));
    ASSERT_TRUE(tracker->deferUnownedWeight(id, 330));
    WallClockBlockTracker::WeightSegment segments[WallClockBlockTracker::kMaxWeightSegments];
    ASSERT_EQ(1U, tracker->copyUnownedWeightSegments(id, segments));

    filter->resetUnownedBlockedTails();

    EXPECT_EQ(0U, tracker->copyUnownedWeightSegments(id, segments));
    EXPECT_EQ(0ULL, block->unowned_blocked_call_trace_id.load());
    EXPECT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
}

TEST_F(UnownedContextSidecarTest, CleanOwnedPayloadRetainsContextAndEpochSegmentsWithoutWrites) {
    const int id = filter->registerThread(9010);
    ASSERT_GE(id, 0);
    auto* block = tracker->slotForId(id);
    ASSERT_NE(nullptr, block);
    CallTraceStorage traces;
    ASSERT_TRUE(traces.acquire());
    const u64 root = realTrace(traces);
    ASSERT_GT(root >> 32, 0ULL);
    const Context original = context(0xA200);
    ASSERT_TRUE(block->shouldRecordUnownedBlockedSample());
    ASSERT_TRUE(tracker->publishUnownedTrace(id, root, OSThreadState::SLEEPING, original));
    for (u64 epoch : {110ULL, 220ULL}) {
        ASSERT_FALSE(block->shouldRecordUnownedBlockedSample(false, false));
        ASSERT_TRUE(tracker->deferUnownedWeight(id, epoch));
    }
    Context retained{};
    u64 publication = 0;
    ASSERT_TRUE(tracker->readUnownedContext(id, retained, publication));
    const u64 clears = WallClockBlockTracker::BlockState::clear_count_for_test.load();
    ASSERT_TRUE(filter->add(9010, id));
    ASSERT_TRUE(filter->add(9010, id));
    filter->remove(id);
    EXPECT_EQ(clears, WallClockBlockTracker::BlockState::clear_count_for_test.load());
    u64 after = 0;
    ASSERT_TRUE(tracker->readUnownedContext(id, retained, after));
    EXPECT_EQ(publication, after);
    expectContext(original, retained);
    EXPECT_EQ(root, block->unowned_blocked_call_trace_id.load());
    EXPECT_EQ(OSThreadState::SLEEPING, block->unowned_blocked_state.load());
    EXPECT_EQ(2ULL, block->unowned_blocked_pending_weight.load());
    EXPECT_EQ(3ULL, block->unowned_blocked_decision_count.load());
    WallClockBlockTracker::WeightSegment segments[WallClockBlockTracker::kMaxWeightSegments];
    ASSERT_EQ(2U, tracker->copyUnownedWeightSegments(id, segments));
    EXPECT_EQ(110ULL, segments[0].epoch_start);
    EXPECT_EQ(1ULL, segments[0].weight);
    EXPECT_EQ(220ULL, segments[1].epoch_start);
    EXPECT_EQ(1ULL, segments[1].weight);
}

TEST_F(UnownedContextSidecarTest, DeferReusesMatchingEpochSegmentBeforeEmptyOne) {
    const int id = filter->registerThread(9011);
    ASSERT_GE(id, 0);
    CallTraceStorage traces;
    ASSERT_TRUE(traces.acquire());
    ASSERT_TRUE(tracker->publishUnownedTrace(id, realTrace(traces), OSThreadState::SLEEPING, context(0xA400)));
    ASSERT_TRUE(tracker->deferUnownedWeight(id, 110));
    ASSERT_TRUE(tracker->deferUnownedWeight(id, 220));
    WallClockBlockTracker::WeightSegment segments[WallClockBlockTracker::kMaxWeightSegments];
    ASSERT_EQ(2U, tracker->copyUnownedWeightSegments(id, segments));
    ASSERT_EQ(110ULL, segments[0].epoch_start);
    tracker->commitUnownedWeightSegment(id, segments[0]);
    ASSERT_TRUE(tracker->deferUnownedWeight(id, 220));
    ASSERT_EQ(1U, tracker->copyUnownedWeightSegments(id, segments));
    EXPECT_EQ(220ULL, segments[0].epoch_start);
    EXPECT_EQ(2ULL, segments[0].weight);
}

TEST_F(UnownedContextSidecarTest, RoundTripAllTenTags) {
    int id = filter->registerThread(7751);
    ASSERT_GE(id, 0);
    ASSERT_TRUE(tracker->canPublishUnownedContext(id));
    Context actual{};
    u64 sequence = 99;
    EXPECT_FALSE(tracker->readUnownedContext(id, actual, sequence));
    EXPECT_EQ(0ULL, sequence);
    CallTraceStorage traces;
    ASSERT_TRUE(traces.acquire());
    u64 root = realTrace(traces);
    ASSERT_GT(root >> 32, 0ULL);
    Context expected = context(0xf1234560U);
    ASSERT_TRUE(tracker->publishUnownedTrace(id, root, OSThreadState::SLEEPING, expected));
    ASSERT_TRUE(tracker->readUnownedContext(id, actual, sequence));
    EXPECT_EQ(2ULL, sequence);
    expectContext(expected, actual);
    tracker->resetAll();
    EXPECT_FALSE(tracker->readUnownedContext(id, actual, sequence));
    Context empty{};
    ASSERT_TRUE(tracker->publishUnownedTrace(id, root, OSThreadState::SLEEPING, empty));
    ASSERT_TRUE(tracker->readUnownedContext(id, actual, sequence));
    EXPECT_EQ(4ULL, sequence); // Reset invalidates the root, never recycles the sequence.
    expectContext(empty, actual);
    EXPECT_EQ(64U, sizeof(ThreadFilter::Slot));
    EXPECT_EQ(64U, sizeof(WallClockBlockTracker::BlockState));
}

TEST_F(UnownedContextSidecarTest, OddPublicationIsRejectedAtEveryPayloadBoundary) {
    int id = filter->registerThread(7752);
    ASSERT_GE(id, 0);
    CallTraceStorage traces;
    ASSERT_TRUE(traces.acquire());
    u64 root = realTrace(traces);
    Context first = context(100);
    ASSERT_TRUE(tracker->publishUnownedTrace(id, root, OSThreadState::SLEEPING, first));
    struct Probe {
        WallClockBlockTracker* tracker;
        int id;
        unsigned calls = 0;
        static void check(u32 words, void* raw) {
            auto* probe = static_cast<Probe*>(raw);
            EXPECT_EQ(probe->calls++, words);
            Context candidate{};
            u64 sequence = 99;
            EXPECT_FALSE(probe->tracker->readUnownedContext(probe->id, candidate, sequence));
            EXPECT_EQ(0ULL, sequence);
            EXPECT_FALSE(probe->tracker->canPublishUnownedContext(probe->id));
        }
    } probe{tracker.get(), id};
    struct ScopedHook {
        WallClockBlockTracker& tracker;
        ScopedHook(WallClockBlockTracker& value, Probe& probe) : tracker(value) {
            tracker.setUnownedContextPublicationHookForTest(Probe::check, &probe);
        }
        ~ScopedHook() { tracker.setUnownedContextPublicationHookForTest(nullptr, nullptr); }
        ScopedHook(const ScopedHook&) = delete;
        ScopedHook& operator=(const ScopedHook&) = delete;
    } hook(*tracker, probe);
    Context second = context(200);
    ASSERT_TRUE(tracker->publishUnownedTrace(id, root, OSThreadState::CONDVAR_WAIT, second));
    EXPECT_EQ(8U, probe.calls);
    Context actual{};
    u64 sequence = 0;
    ASSERT_TRUE(tracker->readUnownedContext(id, actual, sequence));
    EXPECT_EQ(4ULL, sequence);
    expectContext(second, actual);
}

TEST_F(UnownedContextSidecarTest, ChangingPublicationIsRejected) {
    int id = filter->registerThread(7757);
    ASSERT_GE(id, 0);
    CallTraceStorage traces;
    ASSERT_TRUE(traces.acquire());
    u64 root = realTrace(traces);
    Context first = context(100);
    ASSERT_TRUE(tracker->publishUnownedTrace(id, root, OSThreadState::SLEEPING, first));
    struct Change {
        WallClockBlockTracker* tracker;
        int id;
        u64 root;
        Context replacement;
        static void publish(void* arg) {
            auto* change = static_cast<Change*>(arg);
            EXPECT_TRUE(change->tracker->publishUnownedTrace(change->id, change->root,
                OSThreadState::SLEEPING, change->replacement));
        }
    } change{tracker.get(), id, root, context(200)};
    Context actual{};
    u64 sequence = 99;
    {
        struct ScopedHook {
            WallClockBlockTracker& tracker;
            ScopedHook(WallClockBlockTracker& value, Change& change) : tracker(value) {
                tracker.setUnownedContextReadHookForTest(Change::publish, &change);
            }
            ~ScopedHook() { tracker.setUnownedContextReadHookForTest(nullptr, nullptr); }
            ScopedHook(const ScopedHook&) = delete;
            ScopedHook& operator=(const ScopedHook&) = delete;
        } hook(*tracker, change);
        EXPECT_FALSE(tracker->readUnownedContext(id, actual, sequence));
        EXPECT_EQ(0ULL, sequence);
    }
    ASSERT_TRUE(tracker->readUnownedContext(id, actual, sequence));
    EXPECT_EQ(4ULL, sequence);
    expectContext(change.replacement, actual);
}

TEST_F(WallClockBlockTrackerTest, FilteredRestartAllocatesContextForRetainedSlots) {
    const int id = filter->registerThread(7754);
    ASSERT_GE(id, 0);
    ASSERT_FALSE(tracker->canPublishUnownedContext(id)) << "Snapshots were not needed at registration";
    tracker->setUnownedContextSnapshotsNeeded(true);
    ASSERT_FALSE(tracker->canPublishUnownedContext(id));
    filter->init("0");
    EXPECT_TRUE(tracker->canPublishUnownedContext(id));
    EXPECT_EQ(id, filter->registerThread(7754));
}

TEST_F(WallClockBlockTrackerTest, FilteredRestartSkipsChunksWithoutLiveOwners) {
    for (int i = 0; i <= ThreadFilter::kChunkSize; ++i) {
        ASSERT_EQ(i, filter->registerThread(20000 + i));
    }
    const int retired = ThreadFilter::kChunkSize;
    filter->unregisterThread(retired, 20000 + retired);
    tracker->setUnownedContextSnapshotsNeeded(true);
    const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    filter->init("0");
    EXPECT_TRUE(tracker->canPublishUnownedContext(0));
    EXPECT_FALSE(tracker->canPublishUnownedContext(retired)) << "A chunk without live owners stays unallocated";
    EXPECT_EQ(before + static_cast<long long>(WallClockBlockTracker::unownedContextChunkSizeForTest()),
              NativeMem::live(NM_WALL_BLOCK_TRACKER));
}

TEST_F(WallClockBlockTrackerTest, FilteredRestartRetriesBlockChunksOfRetainedSlots) {
    tracker->setAllocationFailureForTest(true);
    for (int i = 0; i <= ThreadFilter::kChunkSize; ++i) {
        ASSERT_EQ(i, filter->registerThread(21000 + i));
    }
    tracker->setAllocationFailureForTest(false);
    // Only chunk 1 keeps a live owner; chunk 0 must stay unallocated.
    for (int i = 0; i < ThreadFilter::kChunkSize; ++i) {
        filter->unregisterThread(i, 21000 + i);
    }
    const int retained = ThreadFilter::kChunkSize;
    ASSERT_EQ(nullptr, tracker->slotForId(retained));
    filter->init("0");
    EXPECT_NE(nullptr, tracker->slotForId(retained));
    EXPECT_EQ(nullptr, tracker->slotForId(0));
}

TEST_F(WallClockBlockTrackerTest, FilteredRestartCountsContextAllocationFailure) {
    const int id = filter->registerThread(7755);
    ASSERT_GE(id, 0);
    tracker->setUnownedContextSnapshotsNeeded(true);
    const long long failures = Counters::getCounter(WC_UNOWNED_CONTEXT_ALLOCATION_FAILED);
    {
        ScopedUnownedContextAllocationFailure failure(*tracker);
        filter->init("0");
    }
    EXPECT_EQ(failures + 1, Counters::getCounter(WC_UNOWNED_CONTEXT_ALLOCATION_FAILED));
    EXPECT_FALSE(tracker->canPublishUnownedContext(id));
}

TEST_F(UnownedContextSidecarTest, NormalColdAllocationBalancesMemory) {
    long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    {
        WallClockBlockTracker local;
        local.setUnownedContextSnapshotsNeeded(true);
        ThreadFilter registry;
        registry.setBlockTracker(&local);
        registry.init("0");
        EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        ASSERT_GE(registry.registerThread(7753), 0);
        const long long total = WallClockBlockTracker::storageSize() +
                               WallClockBlockTracker::unownedContextChunkSizeForTest();
        EXPECT_EQ(32768U, WallClockBlockTracker::unownedContextChunkSizeForTest());
        EXPECT_EQ(before + total, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        ASSERT_GE(registry.registerThread(7754), 0);
        local.resetAll();
        EXPECT_EQ(before + total, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        RecordProperty("context_chunk_bytes", static_cast<int>(
            WallClockBlockTracker::unownedContextChunkSizeForTest()));
    }
    EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
}

TEST_F(UnownedContextSidecarTest, ContextChunksAccountOnceAcrossBoundaries) {
    const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    const long long storage_bytes = static_cast<long long>(WallClockBlockTracker::storageSize());
    const long long chunk_bytes = 32768;
    {
        WallClockBlockTracker local;
        local.setUnownedContextSnapshotsNeeded(true);
        ASSERT_TRUE(local.ensureAllocated(0));
        EXPECT_EQ(before + storage_bytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        for (int first = 0; first < ThreadFilter::kMaxThreads; first += ThreadFilter::kChunkSize) {
            SCOPED_TRACE(first);
            ASSERT_TRUE(local.ensureUnownedContextAllocated(first));
            const long long allocated = storage_bytes +
                (first / ThreadFilter::kChunkSize + 1) * chunk_bytes;
            EXPECT_EQ(before + allocated, NativeMem::live(NM_WALL_BLOCK_TRACKER));
            const int last = first + ThreadFilter::kChunkSize - 1;
            ASSERT_TRUE(local.ensureUnownedContextAllocated(last));
            EXPECT_TRUE(local.canPublishUnownedContext(first));
            EXPECT_TRUE(local.canPublishUnownedContext(last));
            EXPECT_TRUE(local.canPublishUnownedContext(first + 128));
            EXPECT_EQ(before + allocated, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        }
        const long long full = before + storage_bytes + ThreadFilter::kMaxChunks * chunk_bytes;
        EXPECT_FALSE(local.ensureUnownedContextAllocated(-1));
        EXPECT_FALSE(local.ensureUnownedContextAllocated(ThreadFilter::kMaxThreads));
        local.resetAll();
        EXPECT_EQ(full, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    }
    EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
}

TEST_F(UnownedContextSidecarTest, AllocatedBackingSurvivesModeToggle) {
    const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    int id = filter->registerThread(7758);
    ASSERT_GE(id, 0);
    ASSERT_LT(id, ThreadFilter::kChunkSize);
    const long long allocated = before + static_cast<long long>(
        WallClockBlockTracker::storageSize()) + 32768;
    ASSERT_EQ(allocated, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    CallTraceStorage traces;
    ASSERT_TRUE(traces.acquire());
    u64 root = realTrace(traces);
    ASSERT_GT(root >> 32, 0ULL);
    Context first = context(500);
    ASSERT_TRUE(tracker->publishUnownedTrace(id, root, OSThreadState::SLEEPING, first));
    Context actual{};
    u64 sequence = 0;
    ASSERT_TRUE(tracker->readUnownedContext(id, actual, sequence));
    const u64 saved_sequence = sequence;
    expectContext(first, actual);

    tracker->setUnownedContextSnapshotsNeeded(false);
    EXPECT_FALSE(tracker->canPublishUnownedContext(id));
    EXPECT_FALSE(tracker->publishUnownedTrace(id, root, OSThreadState::SLEEPING, context(600)));
    EXPECT_TRUE(tracker->ensureUnownedContextAllocated(ThreadFilter::kChunkSize));
    EXPECT_EQ(allocated, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    ASSERT_TRUE(tracker->readUnownedContext(id, actual, sequence));
    EXPECT_EQ(saved_sequence, sequence);
    expectContext(first, actual);

    tracker->setUnownedContextSnapshotsNeeded(true);
    EXPECT_FALSE(tracker->canPublishUnownedContext(ThreadFilter::kChunkSize));
    EXPECT_TRUE(tracker->canPublishUnownedContext(id));
    EXPECT_TRUE(tracker->ensureUnownedContextAllocated(id));
    EXPECT_EQ(allocated, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    tracker->resetAll();
    EXPECT_FALSE(tracker->readUnownedContext(id, actual, sequence));
    Context second = context(700);
    ASSERT_TRUE(tracker->publishUnownedTrace(id, root, OSThreadState::CONDVAR_WAIT, second));
    ASSERT_TRUE(tracker->readUnownedContext(id, actual, sequence));
    EXPECT_GT(sequence, saved_sequence);
    expectContext(second, actual);
    EXPECT_EQ(allocated, NativeMem::live(NM_WALL_BLOCK_TRACKER));
}

TEST_F(UnownedContextSidecarTest, ModeOffDoesNotAllocate) {
    tracker->setUnownedContextSnapshotsNeeded(false);
    long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    EXPECT_TRUE(tracker->ensureUnownedContextAllocated(0));
    EXPECT_EQ(before, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    int id = filter->registerThread(7755);
    ASSERT_GE(id, 0);
    EXPECT_FALSE(tracker->canPublishUnownedContext(id));
    EXPECT_EQ(before + static_cast<long long>(WallClockBlockTracker::storageSize()),
              NativeMem::live(NM_WALL_BLOCK_TRACKER));
    tracker->setUnownedContextSnapshotsNeeded(true);
    // A warm lookup cannot repair backing even after the mode flag changes.
    EXPECT_FALSE(tracker->canPublishUnownedContext(id));
    tracker->setUnownedContextSnapshotsNeeded(false);
}

TEST_F(UnownedContextSidecarTest, AllocationFailureRetainsNativeOwner) {
    std::async(std::launch::async, [&] {
        struct ScopedOwner {
            ThreadFilter& registry;
            ProfiledThread* owner = ProfiledThread::initCurrentThreadSignalSafe();
            explicit ScopedOwner(ThreadFilter& value) : registry(value) {}
            ~ScopedOwner() {
                if (owner != nullptr) registry.unregisterThread(owner->filterSlotId(), owner->tid());
                ProfiledThread::release();
            }
            ScopedOwner(const ScopedOwner&) = delete;
            ScopedOwner& operator=(const ScopedOwner&) = delete;
        } lifetime(*filter);
        ASSERT_NE(nullptr, lifetime.owner);
        auto& owner = *lifetime.owner;
        owner.enterLogicalContextWindow();
        const u64 logical = owner.logicalContextWindowState();
        const long long before = NativeMem::live(NM_WALL_BLOCK_TRACKER);
        const long long storage_bytes = static_cast<long long>(WallClockBlockTracker::storageSize());
        int id;
        {
            ScopedUnownedContextAllocationFailure failure(*tracker);
            id = filter->ensureOwnerSlot(owner);
            ASSERT_GE(id, 0);
            auto* slot = filter->activeSlotForId(id, owner.tid());
            ASSERT_NE(nullptr, slot);
            EXPECT_EQ(owner.tid(), slot->nativeTid());
            EXPECT_EQ(logical, owner.logicalContextWindowState());
            EXPECT_FALSE(tracker->canPublishUnownedContext(id));
            EXPECT_EQ(before + storage_bytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
            // No allocation retry on the successful warm binding path.
            EXPECT_EQ(id, filter->ensureOwnerSlot(owner));
            EXPECT_FALSE(tracker->canPublishUnownedContext(id));
            EXPECT_EQ(before + storage_bytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        }
        EXPECT_FALSE(tracker->canPublishUnownedContext(id));
        EXPECT_EQ(id, filter->registerThread(owner.tid(), logical));
        EXPECT_TRUE(tracker->canPublishUnownedContext(id));
        EXPECT_EQ(logical, owner.logicalContextWindowState());
        const long long allocated = before + storage_bytes + 32768;
        EXPECT_EQ(allocated, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        {
            ScopedUnownedContextAllocationFailure failure(*tracker);
            EXPECT_EQ(id, filter->registerThread(owner.tid(), logical));
            EXPECT_TRUE(tracker->canPublishUnownedContext(id));
            EXPECT_EQ(allocated, NativeMem::live(NM_WALL_BLOCK_TRACKER));
        }
    }).get();
}

TEST_F(UnownedContextSidecarTest, LastEvenSequenceDoesNotWrap) {
    int id = filter->registerThread(7756);
    ASSERT_GE(id, 0);
    CallTraceStorage traces;
    ASSERT_TRUE(traces.acquire());
    u64 root = realTrace(traces);
    tracker->setUnownedContextPublicationForTest(id, UINT64_MAX - 3);
    Context expected = context(300);
    ASSERT_TRUE(tracker->publishUnownedTrace(id, root, OSThreadState::SLEEPING, expected));
    Context actual{};
    u64 sequence = 0;
    ASSERT_TRUE(tracker->readUnownedContext(id, actual, sequence));
    EXPECT_EQ(UINT64_MAX - 1, sequence);
    EXPECT_FALSE(tracker->canPublishUnownedContext(id));
    EXPECT_FALSE(tracker->publishUnownedTrace(id, root, OSThreadState::SLEEPING, context(400)));
    ASSERT_TRUE(tracker->readUnownedContext(id, actual, sequence));
    EXPECT_EQ(UINT64_MAX - 1, sequence);
    expectContext(expected, actual);
    tracker->resetAll();
    EXPECT_FALSE(tracker->readUnownedContext(id, actual, sequence));
    EXPECT_FALSE(tracker->canPublishUnownedContext(id));
}

// Exercise the actual Profiler-owned storage and collector registration, not a
// fixture callback that inserts the expected ID into the preservation set.
TEST(WallClockProductionRootsTest, ZeroWeightRootSurvivesRepeatedDumpsOutsideMembership) {
    ProfiledThread::initCurrentThreadSignalSafe();
    auto profiler = std::make_unique<Profiler>();
    // Call-trace storage is recording-scoped; no start() allocates it here.
    ASSERT_TRUE(profiler->callTraceStorageForTest()->acquire());
    auto* registry = profiler->threadFilter();
    auto* tracker = profiler->blockTracker();
    registry->init("enabled");
    int slot_id = registry->registerThread(7901);
    ASSERT_GE(slot_id, 0);
    ASSERT_TRUE(registry->add(7901, slot_id));
    ASGCT_CallFrame frame{};
    frame.bci = 37;
    frame.method_id = (jmethodID)0x7901;
    const u64 id = profiler->callTraceStorageForTest()->put(1, &frame, false, 1);
    ASSERT_GT(id >> 32, 0ULL);
    auto* block = tracker->slotForId(slot_id);
    ASSERT_TRUE(block->shouldRecordUnownedBlockedSample());
    tracker->publishUnownedTrace(slot_id, id, OSThreadState::CONDVAR_WAIT);
    registry->remove(slot_id);
    for (int dump = 0; dump < 4; ++dump) {
        bool found = false;
        profiler->processCallTraces([&](const CallTraceSet& traces) {
            for (auto* trace : traces) {
                if (trace->trace_id == id) {
                    found = true;
                    ASSERT_EQ(1, trace->num_frames);
                    EXPECT_EQ(frame.method_id, trace->frames[0].method_id);
                    EXPECT_EQ(frame.bci, trace->frames[0].bci);
                }
            }
        });
        EXPECT_TRUE(found) << "dump=" << dump;
        EXPECT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(1ULL, block->unowned_blocked_decision_count.load());
    }
}

TEST(WallClockProductionRootsTest, CopyFailureRetainsWeightStateAndCadence) {
    ProfiledThread::initCurrentThreadSignalSafe();
    auto profiler = std::make_unique<Profiler>();
    // Call-trace storage is recording-scoped; no start() allocates it here.
    ASSERT_TRUE(profiler->callTraceStorageForTest()->acquire());
    auto* registry = profiler->threadFilter();
    auto* tracker = profiler->blockTracker();
    registry->init("enabled");
    int slot_id = registry->registerThread(7902);
    ASSERT_GE(slot_id, 0);
    ASGCT_CallFrame frame{};
    frame.method_id = (jmethodID)0x7902;
    const u64 id = profiler->callTraceStorageForTest()->put(1, &frame, false, 1);
    auto* block = tracker->slotForId(slot_id);
    ASSERT_TRUE(block->shouldRecordUnownedBlockedSample());
    tracker->publishUnownedTrace(slot_id, id, OSThreadState::SLEEPING);
    ASSERT_FALSE(block->shouldRecordUnownedBlockedSample());
    const long long failures_before = Counters::getCounter(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED);
    {
        ScopedPreservationCopyFailure failure(id);
        profiler->processCallTraces([](const CallTraceSet&) {});
    }
    EXPECT_EQ(failures_before + 1,
              Counters::getCounter(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED));
    profiler->processCallTraces([](const CallTraceSet&) {});
    EXPECT_EQ(failures_before + 1,
              Counters::getCounter(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED));
    EXPECT_EQ(CallTraceStorage::DROPPED_TRACE_ID,
              block->unowned_blocked_call_trace_id.load());
    EXPECT_EQ(1ULL, block->unowned_blocked_pending_weight.load());
    EXPECT_EQ(2ULL, block->unowned_blocked_decision_count.load());
    EXPECT_EQ(OSThreadState::SLEEPING, block->unowned_blocked_state.load());
}

TEST(WallClockProductionRootsTest, PrunedRootIsIndexedAgainOnPublication) {
    ProfiledThread::initCurrentThreadSignalSafe();
    auto profiler = std::make_unique<Profiler>();
    // Call-trace storage is recording-scoped; no start() allocates it here.
    ASSERT_TRUE(profiler->callTraceStorageForTest()->acquire());
    auto* registry = profiler->threadFilter();
    auto* tracker = profiler->blockTracker();
    registry->init("enabled");
    int slot_id = registry->registerThread(7903);
    ASSERT_GE(slot_id, 0);
    ASGCT_CallFrame frame{};
    frame.method_id = (jmethodID)0x7903;
    auto* storage = profiler->callTraceStorageForTest();
    const u64 first = storage->put(1, &frame, false, 1);
    tracker->publishUnownedTrace(slot_id, first, OSThreadState::SLEEPING);
    profiler->processCallTraces([](const CallTraceSet&) {});
    tracker->resetSlot(slot_id);
    profiler->processCallTraces([](const CallTraceSet&) {});
    const u64 second = storage->put(1, &frame, false, 1);
    ASSERT_NE(first, second);
    tracker->publishUnownedTrace(slot_id, second, OSThreadState::SLEEPING);
    for (int dump = 0; dump < 3; ++dump) {
        bool found = false;
        profiler->processCallTraces([&](const CallTraceSet& traces) {
            for (auto* trace : traces) {
                if (trace->trace_id == second) found = true;
            }
        });
        EXPECT_TRUE(found) << "dump=" << dump;
    }
}

// Owns the actual singleton preparation inputs on a fresh native thread. All
// overrides are restored before releasing TLS; no engine or signal is started.
class ScopedUnownedAttributionOwner {
public:
    Profiler* profiler = Profiler::instance();
    ProfiledThread* owner;
    WallClockASGCT clock;

    ScopedUnownedAttributionOwner()
        : owner(ProfiledThread::initCurrentThreadSignalSafe()),
          previous_attributes(profiler->exchangeNumContextAttributesForTest(1)),
          previous_reader(BaseWallClock::exchangeThreadStateReaderForTest(sleeping)),
          previous_write(profiler->sampleWriteHookForTest),
          previous_write_arg(profiler->sampleWriteHookArgForTest),
          previous_sampling_epoch(WallClockCounters::samplingEpochStart()),
          acquired_storage(profiler->callTraceStorageForTest()->activeTableForTest() == nullptr) {
        // Call-trace storage is recording-scoped and no start() runs here.
        EXPECT_TRUE(profiler->callTraceStorageForTest()->acquire());
        WallClockCounters::beginSamplingEpoch(TSC::ticks());
        profiler->blockTracker()->setUnownedContextSnapshotsNeeded(true);
        profiler->threadFilter()->init("0");
        if (owner != nullptr) {
            ContextApi::initializeContextTLS(owner);
            profiler->threadFilter()->onContextWindowEnter(*owner);
        }
        profiler->sampleWriteHookForTest = acceptWrite;
        profiler->sampleWriteHookArgForTest = nullptr;
    }

    ~ScopedUnownedAttributionOwner() {
        WallClockCounters::beginSamplingEpoch(previous_sampling_epoch);
        BaseWallClock::setUnownedContextProbeHookForTest(nullptr, nullptr);
        // Cleanup emits retained fixture tails before restoring the external writer.
        profiler->sampleWriteHookForTest = acceptWrite;
        profiler->sampleWriteHookArgForTest = nullptr;
        BaseWallClock::exchangeThreadStateReaderForTest(previous_reader);
        profiler->exchangeNumContextAttributesForTest(previous_attributes);
        if (owner != nullptr) {
            profiler->threadFilter()->unregisterThread(owner->filterSlotId(), owner->tid());
        }
        profiler->threadFilter()->deactivateRecording();
        profiler->sampleWriteHookForTest = previous_write;
        profiler->sampleWriteHookArgForTest = previous_write_arg;
        profiler->blockTracker()->setUnownedContextSnapshotsNeeded(false);
        if (acquired_storage) profiler->callTraceStorageForTest()->release();
        ProfiledThread::release();
    }

    ScopedUnownedAttributionOwner(const ScopedUnownedAttributionOwner&) = delete;
    ScopedUnownedAttributionOwner& operator=(const ScopedUnownedAttributionOwner&) = delete;

    void setTag(u32 encoding) {
        auto* record = owner->getOtelContextRecord();
        __atomic_store_n(&record->valid, 0, __ATOMIC_RELEASE);
        __atomic_store_n(owner->getOtelTagEncodingsPtr(), encoding, __ATOMIC_RELEASE);
        __atomic_store_n(&record->valid, 1, __ATOMIC_RELEASE);
    }

    void setSpan(u64 span) {
        auto* record = owner->getOtelContextRecord();
        __atomic_store_n(&record->valid, 0, __ATOMIC_RELEASE);
        for (int i = 7; i >= 0; --i) {
            __atomic_store_n(&record->span_id[i], static_cast<u8>(span), __ATOMIC_RELEASE);
            span >>= 8;
        }
        __atomic_store_n(&record->valid, 1, __ATOMIC_RELEASE);
    }

    void primeOrigin(u32 tag, u64& id, int decisions = 4) {
        ASSERT_NE(nullptr, owner);
        setTag(tag);
        ASGCT_CallFrame frame{};
        frame.bci = 39;
        frame.method_id = (jmethodID)0x7749;
        id = profiler->callTraceStorageForTest()->put(1, &frame, false, 1);
        ASSERT_NE(0ULL, id);
        ASSERT_NE(CallTraceStorage::DROPPED_TRACE_ID, id);
        bool suppressed = true;
        auto request = clock.prepareWallSampleRequestForTest(owner, suppressed);
        ASSERT_FALSE(suppressed);
        ASSERT_TRUE(request.unowned_sample);
        ExecutionEvent event;
        event._thread_state = OSThreadState::SLEEPING;
        event._execution_mode = ExecutionMode::JAVA;
        event._weight = 1;
        ASSERT_TRUE(profiler->recordWallSample(nullptr, 1, id, &event, request).ordinary_recorded);
        for (int decision = 2; decision <= decisions; ++decision) {
            clock.prepareWallSampleRequestForTest(owner, suppressed);
            ASSERT_TRUE(suppressed) << "decision=" << decision;
        }
    }

private:
    u32 previous_attributes;
    BaseWallClock::ThreadStateReaderForTest previous_reader;
    Profiler::SampleWriteHook previous_write;
    void* previous_write_arg;
    u64 previous_sampling_epoch;
    bool acquired_storage;
    static OSThreadState sleeping() { return OSThreadState::SLEEPING; }
    static bool acceptWrite(u32, u64, Event*, const Context*, void*) { return true; }
};

TEST(UnownedWallAttributionTest, TagOnlyChangeDoesNotSuppressIntoPriorContext) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        auto* owner = scoped.owner;
        ASSERT_NE(nullptr, owner);
        const int slot_id = owner->filterSlotId();
        ASSERT_GE(slot_id, 0);
        ASSERT_TRUE(scoped.profiler->threadFilter()->accept(slot_id));
        auto* block = scoped.profiler->blockTracker()->slotForId(slot_id);
        ASSERT_NE(nullptr, block);
        scoped.setTag(113);
        Context context_a = ContextApi::snapshot();
        ASSERT_EQ(0ULL, context_a.spanId);
        ASSERT_EQ(0ULL, context_a.rootSpanId);
        ASSERT_EQ(113U, context_a.getTag(0));

        ASGCT_CallFrame frame{};
        frame.bci = 39;
        frame.method_id = (jmethodID)0x7749;
        const u64 id = scoped.profiler->callTraceStorageForTest()->put(1, &frame, false, 1);
        ASSERT_NE(0ULL, id);
        ASSERT_NE(CallTraceStorage::DROPPED_TRACE_ID, id);
        bool suppressed = true;
        auto request = scoped.clock.prepareWallSampleRequestForTest(owner, suppressed);
        ASSERT_FALSE(suppressed);
        ASSERT_TRUE(request.unowned_sample);
        ExecutionEvent event;
        event._thread_state = OSThreadState::SLEEPING;
        event._execution_mode = ExecutionMode::JAVA;
        event._weight = 1;
        auto result = scoped.profiler->recordWallSample(nullptr, 1, id, &event, request);
        ASSERT_TRUE(result.ordinary_recorded);
        ASSERT_EQ(id, block->unowned_blocked_call_trace_id.load());
        ASSERT_EQ(1ULL, event._weight);
        for (int decision = 2; decision <= 4; ++decision) {
            scoped.clock.prepareWallSampleRequestForTest(owner, suppressed);
            ASSERT_TRUE(suppressed) << "decision=" << decision;
        }
        ASSERT_EQ(3ULL, block->unowned_blocked_pending_weight.load());
        ASSERT_EQ(4ULL, block->unowned_blocked_decision_count.load());

        scoped.setTag(227);
        Context context_b = ContextApi::snapshot();
        ASSERT_EQ(0ULL, context_b.spanId);
        ASSERT_EQ(0ULL, context_b.rootSpanId);
        ASSERT_EQ(227U, context_b.getTag(0));
        scoped.clock.prepareWallSampleRequestForTest(owner, suppressed);
        EXPECT_FALSE(suppressed) << "Tag B must not add weight to the retained tag A origin";
        EXPECT_EQ(3ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(5ULL, block->unowned_blocked_decision_count.load());
        EXPECT_EQ(id, block->unowned_blocked_call_trace_id.load());
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, KnownSpanLeavesOriginPending) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id));
        auto* block = scoped.profiler->blockTracker()->slotForId(scoped.owner->filterSlotId());
        scoped.setTag(227);
        scoped.setSpan(77);
        bool suppressed = true;
        auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        EXPECT_FALSE(suppressed);
        EXPECT_FALSE(request.unowned_sample);
        EXPECT_FALSE(request.flush_tail);
        EXPECT_FALSE(request.context_captured);
        EXPECT_EQ(3ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(4ULL, block->unowned_blocked_decision_count.load());
        EXPECT_EQ(id, block->unowned_blocked_call_trace_id.load());
        scoped.setSpan(0);
        scoped.setTag(331);
        request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        EXPECT_FALSE(suppressed);
        EXPECT_TRUE(request.force_unowned_ordinary);
        EXPECT_TRUE(request.flush_tail);
        EXPECT_EQ(331U, request.context.getTag(0));
        EXPECT_EQ(3ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(5ULL, block->unowned_blocked_decision_count.load());
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, PeriodicBoundaryKeepsNineOldUnits) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id, 10));
        auto* block = scoped.profiler->blockTracker()->slotForId(scoped.owner->filterSlotId());
        scoped.setTag(227);
        bool suppressed = true;
        auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        ASSERT_FALSE(suppressed);
        ASSERT_TRUE(request.force_unowned_ordinary);
        ASSERT_EQ(9ULL, block->unowned_blocked_pending_weight.load());
        ASSERT_EQ(11ULL, block->unowned_blocked_decision_count.load());
        struct Writes { int ordinary = 0; int tail = 0; } writes;
        scoped.profiler->sampleWriteHookArgForTest = &writes;
        scoped.profiler->sampleWriteHookForTest = +[](u32, u64, Event* event,
                                                     const Context* context, void* arg) {
            auto* writes = static_cast<Writes*>(arg);
            auto* sample = static_cast<ExecutionEvent*>(event);
            EXPECT_NE(nullptr, context);
            if (context == nullptr) return false;
            if (sample->_thread_state == OSThreadState::RUNNABLE) {
                ++writes->ordinary;
                EXPECT_EQ(1ULL, sample->_weight);
                EXPECT_EQ(227U, context->getTag(0));
            } else {
                ++writes->tail;
                EXPECT_EQ(OSThreadState::SLEEPING, sample->_thread_state);
                EXPECT_EQ(9ULL, sample->_weight);
                EXPECT_EQ(113U, context->getTag(0));
            }
            return true;
        };
        ExecutionEvent event;
        event._thread_state = OSThreadState::RUNNABLE;
        event._execution_mode = ExecutionMode::JAVA;
        event._weight = 1;
        auto result = scoped.profiler->recordWallSample(nullptr, 1, id, &event, request);
        EXPECT_TRUE(result.ordinary_recorded);
        EXPECT_TRUE(result.tail_recorded);
        EXPECT_EQ(1, writes.ordinary);
        EXPECT_EQ(1, writes.tail);
        EXPECT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(11ULL, block->unowned_blocked_decision_count.load());
        Context retained{};
        u64 publication = 0;
        ASSERT_TRUE(scoped.profiler->blockTracker()->readUnownedContext(
            scoped.owner->filterSlotId(), retained, publication));
        EXPECT_EQ(227U, retained.getTag(0));
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, MatchingPeriodicConsumesNineOldUnitsOnce) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id, 10));
        bool suppressed = true;
        auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        ASSERT_FALSE(suppressed);
        ASSERT_FALSE(request.force_unowned_ordinary);
        struct Writes { int count = 0; } writes;
        scoped.profiler->sampleWriteHookArgForTest = &writes;
        scoped.profiler->sampleWriteHookForTest = +[](u32, u64, Event* event,
                                                     const Context* context, void* arg) {
            ++static_cast<Writes*>(arg)->count;
            EXPECT_EQ(10ULL, static_cast<ExecutionEvent*>(event)->_weight);
            EXPECT_EQ(WallClockCounters::samplingEpochStart(),
                      static_cast<ExecutionEvent*>(event)->_sample_ticks);
            EXPECT_NE(nullptr, context);
            if (context != nullptr) EXPECT_EQ(113U, context->getTag(0));
            return true;
        };
        ExecutionEvent event;
        event._thread_state = OSThreadState::SLEEPING;
        event._execution_mode = ExecutionMode::JAVA;
        event._weight = 1;
        auto result = scoped.profiler->recordWallSample(nullptr, 1, id, &event, request);
        EXPECT_TRUE(result.ordinary_recorded);
        EXPECT_FALSE(result.tail_recorded);
        EXPECT_EQ(1, writes.count);
        auto* block = scoped.profiler->blockTracker()->slotForId(scoped.owner->filterSlotId());
        EXPECT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(11ULL, block->unowned_blocked_decision_count.load());
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, TerminalSequenceFailsOpenWithoutWrapping) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id));
        auto* tracker = scoped.profiler->blockTracker();
        const int slot_id = scoped.owner->filterSlotId();
        Context origin{};
        u64 previous = 0;
        ASSERT_TRUE(tracker->readUnownedContext(slot_id, origin, previous));
        // This quiescent fixture injects a terminal value into the singleton.
        // Restore only the test override, including on fatal assertion exits.
        struct PublicationOverride {
            WallClockBlockTracker* tracker;
            int slot;
            u64 previous;
            PublicationOverride(WallClockBlockTracker* tracker, int slot, u64 previous)
                : tracker(tracker), slot(slot), previous(previous) {
                tracker->setUnownedContextPublicationForTest(slot, UINT64_MAX - 1);
            }
            ~PublicationOverride() { tracker->setUnownedContextPublicationForTest(slot, previous); }
            PublicationOverride(const PublicationOverride&) = delete;
            PublicationOverride& operator=(const PublicationOverride&) = delete;
        } publication_override(tracker, slot_id, previous);
        const u64 unavailable = Counters::getCounter(WC_UNOWNED_CONTEXT_SNAPSHOT_UNAVAILABLE);
        bool suppressed = true;
        auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        ASSERT_FALSE(suppressed);
        ASSERT_TRUE(request.force_unowned_ordinary);
        EXPECT_EQ(UINT64_MAX - 1, request.context_publication);
        EXPECT_EQ(unavailable + 1, Counters::getCounter(WC_UNOWNED_CONTEXT_SNAPSHOT_UNAVAILABLE));
        ExecutionEvent event;
        event._thread_state = OSThreadState::RUNNABLE;
        event._execution_mode = ExecutionMode::JAVA;
        event._weight = 1;
        auto result = scoped.profiler->recordWallSample(nullptr, 1, id, &event, request);
        EXPECT_TRUE(result.ordinary_recorded);
        EXPECT_TRUE(result.tail_recorded);
        EXPECT_EQ(1ULL, event._weight);
        auto* block = tracker->slotForId(slot_id);
        EXPECT_EQ(0ULL, block->unowned_blocked_call_trace_id.load());
        EXPECT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(5ULL, block->unowned_blocked_decision_count.load());
        EXPECT_FALSE(tracker->canPublishUnownedContext(slot_id));
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, EmptySnapshotIsNotMissing) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        const u64 unavailable = Counters::getCounter(WC_UNOWNED_CONTEXT_SNAPSHOT_UNAVAILABLE);
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(0, id));
        bool suppressed = false;
        scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        EXPECT_TRUE(suppressed);
        auto* block = scoped.profiler->blockTracker()->slotForId(scoped.owner->filterSlotId());
        EXPECT_EQ(4ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(unavailable, Counters::getCounter(WC_UNOWNED_CONTEXT_SNAPSHOT_UNAVAILABLE));
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, ChangedPublicationCannotJustifySuppression) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id));
        struct Probe { ScopedUnownedAttributionOwner* scoped; u64 id; } probe{&scoped, id};
        BaseWallClock::setUnownedContextProbeHookForTest(+[](void* arg) {
            auto* probe = static_cast<Probe*>(arg);
            Context context = ContextApi::snapshot();
            EXPECT_TRUE(probe->scoped->profiler->blockTracker()->publishUnownedTrace(
                probe->scoped->owner->filterSlotId(), probe->id, OSThreadState::SLEEPING, context));
        }, &probe);
        const u64 unavailable = Counters::getCounter(WC_UNOWNED_CONTEXT_SNAPSHOT_UNAVAILABLE);
        bool suppressed = true;
        auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        EXPECT_FALSE(suppressed);
        EXPECT_TRUE(request.force_unowned_ordinary);
        auto* block = scoped.profiler->blockTracker()->slotForId(scoped.owner->filterSlotId());
        EXPECT_EQ(3ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(5ULL, block->unowned_blocked_decision_count.load());
        EXPECT_EQ(unavailable + 1, Counters::getCounter(WC_UNOWNED_CONTEXT_SNAPSHOT_UNAVAILABLE));
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, ReusedIdentityCannotJustifySuppression) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id));
        auto* registry = scoped.profiler->threadFilter();
        const int slot_id = scoped.owner->filterSlotId();
        const u64 generation = registry->slotForId(slot_id)->lifecycleGeneration();
        BaseWallClock::setUnownedContextProbeHookForTest(+[](void* arg) {
            auto* scoped = static_cast<ScopedUnownedAttributionOwner*>(arg);
            auto* registry = scoped->profiler->threadFilter();
            registry->unregisterThread(scoped->owner->filterSlotId(), scoped->owner->tid());
            EXPECT_EQ(scoped->owner->filterSlotId(), registry->registerThread(
                scoped->owner->tid(), scoped->owner->logicalContextWindowState()));
        }, &scoped);
        bool suppressed = true;
        auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        EXPECT_FALSE(suppressed);
        EXPECT_FALSE(request.unowned_sample);
        EXPECT_FALSE(request.flush_tail);
        EXPECT_NE(generation, registry->slotForId(slot_id)->lifecycleGeneration());
        auto* block = scoped.profiler->blockTracker()->slotForId(slot_id);
        EXPECT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(0ULL, block->unowned_blocked_decision_count.load());
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, FreshOwnerRejectsPriorRecordingEncodings) {
    int previous_slot = -1;
    u64 previous_publication = 0;
    auto first = std::async(std::launch::async, [&] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id));
        previous_slot = scoped.owner->filterSlotId();
        Context retained{};
        ASSERT_TRUE(scoped.profiler->blockTracker()->readUnownedContext(
            previous_slot, retained, previous_publication));
        ASSERT_EQ(113U, retained.getTag(0));
    });
    first.get();
    ASSERT_GE(previous_slot, 0);
    ASSERT_GT(previous_publication, 0ULL);

    auto second = std::async(std::launch::async, [&] {
        ScopedUnownedAttributionOwner scoped;
        ASSERT_NE(nullptr, scoped.owner);
        const int slot_id = scoped.owner->filterSlotId();
        ASSERT_EQ(previous_slot, slot_id);
        auto* tracker = scoped.profiler->blockTracker();
        auto* block = tracker->slotForId(slot_id);
        ASSERT_NE(nullptr, block);
        EXPECT_EQ(0ULL, block->unowned_blocked_call_trace_id.load());
        EXPECT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(0ULL, block->unowned_blocked_decision_count.load());
        Context retained{};
        u64 publication = 0;
        EXPECT_FALSE(tracker->readUnownedContext(slot_id, retained, publication));
        EXPECT_EQ(0U, ContextApi::snapshot().getTag(0));

        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(227, id, 1));
        ASSERT_TRUE(tracker->readUnownedContext(slot_id, retained, publication));
        EXPECT_GT(publication, previous_publication);
        EXPECT_EQ(0ULL, retained.spanId);
        EXPECT_EQ(0ULL, retained.rootSpanId);
        EXPECT_EQ(227U, retained.getTag(0));
        EXPECT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(1ULL, block->unowned_blocked_decision_count.load());
    });
    second.get();
}

class WallClockSampleTransactionTest : public ::testing::Test {
public:
    std::unique_ptr<Profiler> profiler;
    WallSampleRequest request;
    u64 id = 0;
    int writes = 0;
    bool ordinary_ok = true;
    bool tail_ok = true;
    u64 previous_sampling_epoch = WallClockCounters::samplingEpochStart();
    u64 emitted_weight = 0;
    void (*during_write)(WallClockSampleTransactionTest*) = nullptr;

    static bool write(u32 stripe, u64 trace_id, Event* event, const Context* context, void* arg) {
        auto* self = static_cast<WallClockSampleTransactionTest*>(arg);
        auto* sample = static_cast<ExecutionEvent*>(event);
        ++self->writes;
        if (self->during_write != nullptr) self->during_write(self);
        if (sample->_thread_state == OSThreadState::SLEEPING) {
            EXPECT_EQ(self->id, trace_id);
            EXPECT_EQ(2ULL, sample->_weight);
            if (self->tail_ok) self->emitted_weight += sample->_weight;
            return self->tail_ok;
        }
        return self->ordinary_ok;
    }

    void SetUp() override {
        ProfiledThread::initCurrentThreadSignalSafe();
        profiler = std::make_unique<Profiler>();
        ASSERT_TRUE(profiler->callTraceStorageForTest()->acquire());
        profiler->blockTracker()->setUnownedContextSnapshotsNeeded(true);
        auto* registry = profiler->threadFilter();
        registry->init("enabled");
        request.tid = 7991;
        request.slot_id = registry->registerThread(request.tid);
        ASSERT_GE(request.slot_id, 0);
        auto* identity = registry->slotForId(request.slot_id);
        request.lifecycle_generation = identity->lifecycleGeneration();
        request.registry_epoch = registry->recordingEpoch();
        request.trace_epoch = profiler->recordingEpoch();
        request.sampling_epoch_start = TSC::ticks();
        WallClockCounters::beginSamplingEpoch(request.sampling_epoch_start);
        request.flush_tail = true;
        request.context_captured = true;
        ASGCT_CallFrame frame{};
        frame.method_id = (jmethodID)0x7991;
        id = profiler->callTraceStorageForTest()->put(1, &frame, false, 1);
        ASSERT_TRUE(profiler->blockTracker()->publishUnownedTrace(
            request.slot_id, id, OSThreadState::SLEEPING, request.context));
        Context retained{};
        ASSERT_TRUE(profiler->blockTracker()->readUnownedContext(
            request.slot_id, retained, request.context_publication));
        auto* block = profiler->blockTracker()->slotForId(request.slot_id);
        ASSERT_TRUE(block->shouldRecordUnownedBlockedSample());
        ASSERT_FALSE(block->shouldRecordUnownedBlockedSample(false, false));
        ASSERT_TRUE(profiler->blockTracker()->deferUnownedWeight(
            request.slot_id, request.sampling_epoch_start));
        ASSERT_FALSE(block->shouldRecordUnownedBlockedSample(false, false));
        ASSERT_TRUE(profiler->blockTracker()->deferUnownedWeight(
            request.slot_id, request.sampling_epoch_start));
        profiler->sampleWriteHookForTest = write;
        profiler->sampleWriteHookArgForTest = this;
    }

    void TearDown() override {
        WallClockCounters::beginSamplingEpoch(previous_sampling_epoch);
    }

    WallSampleResult sample() {
        ExecutionEvent event;
        event._thread_state = OSThreadState::RUNNABLE;
        event._execution_mode = ExecutionMode::JAVA;
        event._weight = 1;
        return profiler->recordWallSample(nullptr, 1, id, &event, request);
    }

    WallClockBlockTracker::BlockState* block() {
        return profiler->blockTracker()->slotForId(request.slot_id);
    }

    void expectTailRetained() {
        auto* block = profiler->blockTracker()->slotForId(request.slot_id);
        EXPECT_EQ(id, block->unowned_blocked_call_trace_id.load());
        EXPECT_EQ(2ULL, block->unowned_blocked_pending_weight.load());
        EXPECT_EQ(3ULL, block->unowned_blocked_decision_count.load());
        EXPECT_EQ(OSThreadState::SLEEPING, block->unowned_blocked_state.load());
    }
};

class UnownedAttributionRotationTest : public WallClockSampleTransactionTest {
public:
    static constexpr u32 ORIGIN_TAGS[3] = {113, 130, 147};
    static constexpr u32 CURRENT_TAGS[3] = {227, 256, 285};
    Context origin{};
    Context current{};
    u64 current_id = 0;
    u64 expected_tail_id = 0;
    u64 expected_tail_weight = 0;
    u64 origin_publication = 0;
    int ordinary_writes = 0;
    int tail_writes = 0;

    void SetUp() override {
        ASSERT_NO_FATAL_FAILURE(WallClockSampleTransactionTest::SetUp());
        for (int i = 0; i < 3; ++i) {
            origin.setTag(i, ORIGIN_TAGS[i]);
            current.setTag(i, CURRENT_TAGS[i]);
        }
        request.context = current;
        request.unowned_sample = true;
        request.observed_state = OSThreadState::RUNNABLE;
        profiler->sampleWriteHookForTest = writeAttribution;
        profiler->sampleWriteHookArgForTest = this;
    }

    static void expectFields(const Context& context, const u32 (&tags)[3]) {
        EXPECT_EQ(0ULL, context.spanId);
        EXPECT_EQ(0ULL, context.rootSpanId);
        for (int i = 0; i < DD_TAGS_CAPACITY; ++i) {
            EXPECT_EQ(i < 3 ? tags[i] : 0U, context.getTag(i)) << "tag=" << i;
        }
    }

    void primeRoot(int observations) {
        auto* tracker = profiler->blockTracker();
        tracker->resetSlot(request.slot_id);
        ASSERT_TRUE(block()->shouldRecordUnownedBlockedSample());
        ASSERT_TRUE(tracker->publishUnownedTrace(
            request.slot_id, id, OSThreadState::SLEEPING, origin));
        for (int observation = 1; observation < observations; ++observation) {
            ASSERT_FALSE(block()->shouldRecordUnownedBlockedSample(false, false));
        ASSERT_TRUE(profiler->blockTracker()->deferUnownedWeight(
            request.slot_id, request.sampling_epoch_start));
        }
        Context retained{};
        ASSERT_TRUE(tracker->readUnownedContext(
            request.slot_id, retained, origin_publication));
        expectFields(retained, ORIGIN_TAGS);
        request.context_publication = origin_publication;
        expected_tail_id = id;
        expected_tail_weight = observations - 1;
    }

    WallSampleResult boundary() {
        ASGCT_CallFrame frame{};
        frame.bci = 40;
        frame.method_id = (jmethodID)0x7992;
        current_id = profiler->callTraceStorageForTest()->put(1, &frame, false, 1);
        if (current_id == 0 || current_id == CallTraceStorage::DROPPED_TRACE_ID || current_id == id) {
            ADD_FAILURE() << "Current observation needs a fresh resolvable trace";
            return {};
        }
        ExecutionEvent event;
        event._thread_state = OSThreadState::RUNNABLE;
        event._execution_mode = ExecutionMode::JAVA;
        event._weight = 1;
        return profiler->recordWallSample(nullptr, 1, current_id, &event, request);
    }

    static bool writeAttribution(u32, u64 trace_id, Event* event,
                                 const Context* context, void* arg) {
        auto* self = static_cast<UnownedAttributionRotationTest*>(arg);
        auto* sample = static_cast<ExecutionEvent*>(event);
        EXPECT_NE(nullptr, context);
        if (context == nullptr) return false;
        if (sample->_thread_state == OSThreadState::SLEEPING) {
            ++self->tail_writes;
            EXPECT_EQ(self->expected_tail_id, trace_id);
            EXPECT_EQ(self->expected_tail_weight, sample->_weight);
            expectFields(*context, ORIGIN_TAGS);
        } else {
            ++self->ordinary_writes;
            EXPECT_EQ(OSThreadState::RUNNABLE, sample->_thread_state);
            EXPECT_EQ(self->current_id, trace_id);
            EXPECT_EQ(1ULL, sample->_weight);
            expectFields(*context, CURRENT_TAGS);
        }
        return true;
    }
};

class LivenessTrackerTestAccessor {
public:
    static void collectLiveTraceIds(CallTraceIdSet& live) {
        LivenessTracker::instance()->getLiveTraceIds(live);
    }
};

TEST_F(UnownedAttributionRotationTest, ZeroWeightOriginKeepsFieldsAcrossThreeRotations) {
    ASSERT_NO_FATAL_FAILURE(primeRoot(1));
    profiler->registerLivenessChecker([](CallTraceIdSet& live) {
        LivenessTrackerTestAccessor::collectLiveTraceIds(live);
    });
    for (int dump = 0; dump < 3; ++dump) {
        bool found = false;
        profiler->processCallTraces([&](const CallTraceSet& traces) {
            for (auto* trace : traces) {
                if (trace->trace_id != id) continue;
                found = true;
                ASSERT_EQ(1, trace->num_frames);
                EXPECT_EQ((jmethodID)0x7991, trace->frames[0].method_id);
            }
        });
        ASSERT_TRUE(found) << "dump=" << dump;
        EXPECT_EQ(id, block()->unowned_blocked_call_trace_id.load());
        EXPECT_EQ(0ULL, block()->unowned_blocked_pending_weight.load());
        EXPECT_EQ(1ULL, block()->unowned_blocked_decision_count.load());
        Context retained{};
        u64 publication = 0;
        ASSERT_TRUE(profiler->blockTracker()->readUnownedContext(
            request.slot_id, retained, publication));
        EXPECT_EQ(origin_publication, publication);
        expectFields(retained, ORIGIN_TAGS);
    }
    ASSERT_FALSE(block()->shouldRecordUnownedBlockedSample(false, false));
        ASSERT_TRUE(profiler->blockTracker()->deferUnownedWeight(
            request.slot_id, request.sampling_epoch_start));
    EXPECT_EQ(1ULL, block()->unowned_blocked_pending_weight.load());
    EXPECT_EQ(2ULL, block()->unowned_blocked_decision_count.load());
    expected_tail_weight = 1;
    const auto result = boundary();
    EXPECT_TRUE(result.ordinary_recorded);
    EXPECT_TRUE(result.tail_recorded);
    EXPECT_EQ(1, ordinary_writes);
    EXPECT_EQ(1, tail_writes);
    EXPECT_EQ(0ULL, block()->unowned_blocked_pending_weight.load());
}

TEST_F(UnownedAttributionRotationTest, ConfirmedDroppedRootKeepsOriginalFieldsAndWeight) {
    ASSERT_NO_FATAL_FAILURE(primeRoot(4));
    const u64 failures = Counters::getCounter(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED);
    {
        ScopedPreservationCopyFailure failure(id);
        profiler->processCallTraces([](const CallTraceSet&) {});
    }
    EXPECT_EQ(failures + 1, Counters::getCounter(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED));
    EXPECT_EQ(CallTraceStorage::DROPPED_TRACE_ID,
              block()->unowned_blocked_call_trace_id.load());
    EXPECT_EQ(3ULL, block()->unowned_blocked_pending_weight.load());
    EXPECT_EQ(4ULL, block()->unowned_blocked_decision_count.load());
    Context retained{};
    u64 publication = 0;
    ASSERT_TRUE(profiler->blockTracker()->readUnownedContext(
        request.slot_id, retained, publication));
    EXPECT_EQ(origin_publication, publication);
    UnownedAttributionRotationTest::expectFields(retained, ORIGIN_TAGS);
    profiler->processCallTraces([](const CallTraceSet&) {});
    EXPECT_EQ(failures + 1, Counters::getCounter(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED));
    expected_tail_id = CallTraceStorage::DROPPED_TRACE_ID;
    const auto result = boundary();
    EXPECT_TRUE(result.ordinary_recorded);
    EXPECT_TRUE(result.tail_recorded);
    EXPECT_EQ(1, ordinary_writes);
    EXPECT_EQ(1, tail_writes);
    EXPECT_EQ(0ULL, block()->unowned_blocked_pending_weight.load());
}

TEST_F(WallClockSampleTransactionTest, OrdinaryNoSlotCacheReuseWritesEveryWeightOneTick) {
    auto* retained = block();
    request = WallSampleRequest{};
    request.tid = 7991;
    request.trace_epoch = profiler->recordingEpoch();
    profiler->sampleWriteHookForTest =
        +[](u32, u64 trace_id, Event* event, const Context* context, void* arg) {
            auto* self = static_cast<WallClockSampleTransactionTest*>(arg);
            auto* sample = static_cast<ExecutionEvent*>(event);
            EXPECT_EQ(self->id, trace_id);
            EXPECT_EQ(nullptr, context);
            EXPECT_EQ(OSThreadState::RUNNABLE, sample->_thread_state);
            EXPECT_EQ(1ULL, sample->_weight);
            ++self->writes;
            self->emitted_weight += sample->_weight;
            return true;
        };
    for (int tick = 0; tick < 2; ++tick) {
        const auto result = sample();
        EXPECT_TRUE(result.ordinary_recorded);
        EXPECT_FALSE(result.tail_recorded);
    }
    EXPECT_EQ(2, writes);
    EXPECT_EQ(2ULL, emitted_weight);
    EXPECT_EQ(id, retained->unowned_blocked_call_trace_id.load());
    EXPECT_EQ(2ULL, retained->unowned_blocked_pending_weight.load());
    EXPECT_EQ(3ULL, retained->unowned_blocked_decision_count.load());
}

TEST_F(WallClockSampleTransactionTest, StripeExhaustionKeepsTail) {
    WallSampleResult result;
    {
        auto locks = profiler->recordingLocksForTest();
        result = sample();
    }
    EXPECT_FALSE(result.ordinary_recorded);
    EXPECT_FALSE(result.tail_recorded);
    EXPECT_EQ(0, writes);
    expectTailRetained();
}

TEST_F(WallClockSampleTransactionTest, OrdinaryWriteSuccessDoesNotConsumeRejectedTail) {
    tail_ok = false;
    const auto result = sample();
    EXPECT_TRUE(result.ordinary_recorded);
    EXPECT_FALSE(result.tail_recorded);
    expectTailRetained();
    tail_ok = true;
    EXPECT_TRUE(sample().tail_recorded);
    EXPECT_FALSE(sample().tail_recorded);
    EXPECT_EQ(2ULL, emitted_weight);
}

TEST_F(WallClockSampleTransactionTest, TailSuccessAfterOrdinaryRejectionCommitsOnce) {
    ordinary_ok = false;
    const auto result = sample();
    EXPECT_FALSE(result.ordinary_recorded);
    EXPECT_TRUE(result.tail_recorded);
    EXPECT_FALSE(sample().tail_recorded);
    EXPECT_EQ(2ULL, emitted_weight);
}

TEST_F(WallClockSampleTransactionTest, RejectedWritesKeepTail) {
    ordinary_ok = false;
    tail_ok = false;
    const auto result = sample();
    EXPECT_FALSE(result.ordinary_recorded);
    EXPECT_FALSE(result.tail_recorded);
    expectTailRetained();
}

TEST_F(WallClockSampleTransactionTest, FailedBlockedWriteRestoresOnlySuppressedWeight) {
    request.flush_tail = false;
    request.unowned_sample = true;
    request.observed_state = OSThreadState::CONDVAR_WAIT;
    ordinary_ok = false;
    EXPECT_FALSE(sample().ordinary_recorded);
    expectTailRetained();
    ordinary_ok = true;
    EXPECT_TRUE(sample().ordinary_recorded);
    EXPECT_EQ(0ULL, block()->unowned_blocked_pending_weight.load());
    EXPECT_EQ(id, block()->unowned_blocked_call_trace_id.load());
    EXPECT_EQ(OSThreadState::CONDVAR_WAIT, block()->unowned_blocked_state.load());
}

class UnownedBoundaryTransactionTest : public WallClockSampleTransactionTest,
                                       public ::testing::WithParamInterface<int> {
public:
    u64 current_id = 0;
    unsigned ordinary_writes = 0;
    unsigned tail_writes = 0;
    static bool writeBoundary(u32, u64 trace_id, Event* event, const Context* context, void* arg) {
        auto* self = static_cast<UnownedBoundaryTransactionTest*>(arg);
        auto* sample = static_cast<ExecutionEvent*>(event);
        EXPECT_NE(nullptr, context);
        if (sample->_thread_state == OSThreadState::SLEEPING) {
            ++self->tail_writes;
            EXPECT_EQ(self->id, trace_id);
            EXPECT_EQ(3ULL, sample->_weight);
            if (context != nullptr) EXPECT_EQ(113U, context->getTag(0));
            return self->tail_ok;
        }
        ++self->ordinary_writes;
        EXPECT_EQ(self->current_id, trace_id);
        EXPECT_EQ(1ULL, sample->_weight);
        if (context != nullptr) EXPECT_EQ(227U, context->getTag(0));
        return self->ordinary_ok;
    }
    void SetUp() override {
        WallClockSampleTransactionTest::SetUp();
        Context original{};
        original.setTag(0, 113);
        ASSERT_TRUE(profiler->blockTracker()->publishUnownedTrace(
            request.slot_id, id, OSThreadState::SLEEPING, original));
        ASSERT_FALSE(block()->shouldRecordUnownedBlockedSample(false, false));
        ASSERT_TRUE(profiler->blockTracker()->deferUnownedWeight(
            request.slot_id, request.sampling_epoch_start));
        ASSERT_EQ(3ULL, block()->unowned_blocked_pending_weight.load());
        request.unowned_sample = true;
        request.observed_state = OSThreadState::CONDVAR_WAIT;
        request.force_unowned_ordinary = true;
        request.context.setTag(0, 227);
        ASGCT_CallFrame frame{};
        frame.bci = 49;
        frame.method_id = (jmethodID)0x7993;
        current_id = profiler->callTraceStorageForTest()->put(1, &frame, false, 1);
        ASSERT_GT(current_id >> 32, 0ULL);
        ASSERT_NE(id, current_id);
        profiler->sampleWriteHookForTest = writeBoundary;
        profiler->sampleWriteHookArgForTest = this;
    }
};

TEST_P(UnownedBoundaryTransactionTest, BoundaryWriteOutcomes) {
    ordinary_ok = (GetParam() & 1) != 0;
    tail_ok = (GetParam() & 2) != 0;
    ExecutionEvent event;
    event._thread_state = OSThreadState::CONDVAR_WAIT;
    event._execution_mode = ExecutionMode::JAVA;
    event._weight = 1;
    auto result = profiler->recordWallSample(nullptr, 1, current_id, &event, request);
    EXPECT_EQ(ordinary_ok, result.ordinary_recorded);
    EXPECT_EQ(tail_ok, result.tail_recorded);
    EXPECT_EQ(1U, ordinary_writes);
    EXPECT_EQ(1U, tail_writes);
    EXPECT_EQ(tail_ok ? 0ULL : 3ULL, block()->unowned_blocked_pending_weight.load());
    EXPECT_EQ(4ULL, block()->unowned_blocked_decision_count.load());
    EXPECT_EQ(tail_ok ? (ordinary_ok ? current_id : 0ULL) : id,
              block()->unowned_blocked_call_trace_id.load());
    Context retained{};
    u64 sequence = 0;
    if (!tail_ok || ordinary_ok) {
        ASSERT_TRUE(profiler->blockTracker()->readUnownedContext(request.slot_id, retained, sequence));
        EXPECT_EQ(tail_ok ? 227U : 113U, retained.getTag(0));
    }
}

INSTANTIATE_TEST_SUITE_P(IndependentWrites, UnownedBoundaryTransactionTest, ::testing::Values(0, 1, 2, 3));

TEST_F(WallClockSampleTransactionTest, FreshRecordingClearsRootsButKeepsCollector) {
    ASSERT_EQ(0ULL, request.registry_epoch);
    ASSERT_EQ(0, profiler->resetRecordingStateForTest());
    // The reset releases the storage; start() acquires it again before engines run.
    ASSERT_TRUE(profiler->callTraceStorageForTest()->acquire());
    EXPECT_EQ(0ULL, block()->unowned_blocked_call_trace_id.load());
    EXPECT_EQ(0ULL, block()->unowned_blocked_pending_weight.load());
    EXPECT_EQ(0ULL, block()->unowned_blocked_decision_count.load());
    bool old_root_found = false;
    profiler->processCallTraces([&](const CallTraceSet& traces) {
        for (auto* trace : traces) if (trace->trace_id == id) old_root_found = true;
    });
    EXPECT_FALSE(old_root_found);
    ASGCT_CallFrame frame{};
    frame.bci = 47;
    frame.method_id = (jmethodID)0x7992;
    const u64 fresh = profiler->callTraceStorageForTest()->put(1, &frame, false, 1);
    ASSERT_GT(fresh >> 32, 0ULL);
    ASSERT_NE(id, fresh);
    profiler->blockTracker()->publishUnownedTrace(request.slot_id, fresh, OSThreadState::SLEEPING);
    for (int dump = 0; dump < 3; ++dump) {
        bool found = false;
        profiler->processCallTraces([&](const CallTraceSet& traces) {
            for (auto* trace : traces) {
                if (trace->trace_id == fresh) {
                    found = true;
                    EXPECT_EQ(47, trace->frames[0].bci);
                    EXPECT_EQ(frame.method_id, trace->frames[0].method_id);
                }
            }
        });
        EXPECT_TRUE(found);
    }
}

TEST_F(WallClockSampleTransactionTest, AbsentRootKeepsWeightWithResolvableDroppedMarker) {
    const long long failures_before =
        Counters::getCounter(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED);
    {
        auto locks = profiler->recordingLocksForTest();
        // Quiescent fault injection: no source table now contains the cached ID.
        profiler->callTraceStorageForTest()->clear();
        profiler->processCallTraces([](const CallTraceSet&) {});
    }
    EXPECT_EQ(failures_before + 1,
              Counters::getCounter(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED));
    id = CallTraceStorage::DROPPED_TRACE_ID;
    expectTailRetained();
    bool marker_resolves = false;
    profiler->processCallTraces([&](const CallTraceSet& traces) {
        for (auto* trace : traces) if (trace->trace_id == id) marker_resolves = true;
    });
    EXPECT_TRUE(marker_resolves);
    EXPECT_EQ(failures_before + 1,
              Counters::getCounter(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED));
    EXPECT_TRUE(sample().tail_recorded);
    EXPECT_FALSE(sample().tail_recorded);
    EXPECT_EQ(2ULL, emitted_weight);
}

TEST_F(WallClockSampleTransactionTest, StaleIdentityCannotConsumeOrPublish) {
    profiler->threadFilter()->unregisterThread(request.slot_id, request.tid);
    ASSERT_EQ(request.slot_id, profiler->threadFilter()->registerThread(request.tid + 1));
    profiler->blockTracker()->publishUnownedTrace(request.slot_id, id, OSThreadState::SLEEPING);
    ASSERT_TRUE(block()->shouldRecordUnownedBlockedSample());
    ASSERT_FALSE(block()->shouldRecordUnownedBlockedSample(false, false));
        ASSERT_TRUE(profiler->blockTracker()->deferUnownedWeight(
            request.slot_id, request.sampling_epoch_start));
    const auto result = sample();
    EXPECT_TRUE(result.ordinary_recorded);
    EXPECT_FALSE(result.tail_recorded);
    EXPECT_EQ(1ULL, block()->unowned_blocked_pending_weight.load());
    EXPECT_EQ(id, block()->unowned_blocked_call_trace_id.load());
}

TEST_F(WallClockSampleTransactionTest, TeardownDuringFailedWriteRetainsPredecessorUntilFlushed) {
    request.flush_tail = false;
    request.unowned_sample = true;
    ordinary_ok = false;
    during_write = +[](WallClockSampleTransactionTest* self) {
        auto* registry = self->profiler->threadFilter();
        registry->unregisterThread(self->request.slot_id, self->request.tid);
        EXPECT_NE(self->request.slot_id, registry->registerThread(self->request.tid + 1));
    };
    EXPECT_FALSE(sample().ordinary_recorded);
    expectTailRetained();
    EXPECT_EQ(0ULL, emitted_weight);
    during_write = nullptr;
    ASSERT_TRUE(profiler->threadFilter()->flushUnownedTails());
    EXPECT_EQ(2ULL, emitted_weight);
    ASSERT_EQ(request.slot_id, profiler->threadFilter()->registerThread(request.tid + 2));
    EXPECT_EQ(0ULL, block()->unowned_blocked_pending_weight.load());
    EXPECT_EQ(0ULL, block()->unowned_blocked_call_trace_id.load());
    EXPECT_EQ(0ULL, block()->unowned_blocked_decision_count.load());
}

// This hook runs on an ordinary native test thread, never in a signal handler.
// The dump thread announces its attempt before trying all production stripes.
TEST_F(WallClockSampleTransactionTest, PublishedRootPrecedesDumpSnapshot) {
    request.flush_tail = false;
    request.unowned_sample = true;
    request.observed_state = OSThreadState::CONDVAR_WAIT;
    block()->resetUnownedBlockedSampling();
    std::mutex mutex;
    std::condition_variable cv;
    bool write_entered = false;
    bool dump_attempted = false;
    bool snapshot_taken = false;
    struct Schedule {
        std::mutex* mutex;
        std::condition_variable* cv;
        bool* write_entered;
        bool* dump_attempted;
        bool* snapshot_taken;
    } schedule{&mutex, &cv, &write_entered, &dump_attempted, &snapshot_taken};
    // Reuse the actual serializer boundary, not a fixture transaction model.
    profiler->sampleWriteHookArgForTest = &schedule;
    profiler->sampleWriteHookForTest = +[](u32, u64, Event*, const Context*, void* arg) {
        auto* s = static_cast<Schedule*>(arg);
        std::unique_lock<std::mutex> lock(*s->mutex);
        *s->write_entered = true;
        s->cv->notify_all();
        s->cv->wait(lock, [&] { return *s->dump_attempted; });
        EXPECT_FALSE(*s->snapshot_taken);
        return true;
    };
    std::thread dump([&] {
        ProfiledThread::initCurrentThreadSignalSafe();
        {
            std::unique_lock<std::mutex> lock(mutex);
            cv.wait(lock, [&] { return write_entered; });
            dump_attempted = true;
            cv.notify_all();
        }
        auto locks = profiler->recordingLocksForTest();
        {
            std::lock_guard<std::mutex> lock(mutex);
            snapshot_taken = true;
        }
        profiler->processCallTraces([](const CallTraceSet&) {});
    });
    const auto result = sample();
    dump.join();
    EXPECT_TRUE(result.ordinary_recorded);
    EXPECT_TRUE(snapshot_taken);
    bool found = false;
    profiler->processCallTraces([&](const CallTraceSet& traces) {
        for (auto* trace : traces) if (trace->trace_id == id) found = true;
    });
    EXPECT_TRUE(found);
}

TEST_F(WallClockSampleTransactionTest, DumpExcludesDeferredConsumeAndEmission) {
    bool found = false;
    {
        auto locks = profiler->recordingLocksForTest();
        const auto excluded = sample();
        EXPECT_FALSE(excluded.tail_recorded);
        expectTailRetained();
        profiler->processCallTraces([&](const CallTraceSet& traces) {
            for (auto* trace : traces) if (trace->trace_id == id) found = true;
        });
    }
    EXPECT_TRUE(found);
    during_write = +[](WallClockSampleTransactionTest* self) { self->expectTailRetained(); };
    EXPECT_TRUE(sample().tail_recorded);
    during_write = nullptr;
    EXPECT_EQ(0ULL, block()->unowned_blocked_call_trace_id.load());
    EXPECT_FALSE(sample().tail_recorded);
    EXPECT_EQ(2ULL, emitted_weight);
}

TEST_F(WallClockBlockTrackerTest, SameIdentityExitAndReentryInvalidatesFinalValidation) {
    filter->init(nullptr, true);
    int slot_id = filter->registerThread(8001);
    u64 token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0u, token);
    auto* block = tracker->slotForId(slot_id);
    block->markBlockGenerationSampled(block->blockGeneration());
    auto* identity = filter->slotForId(slot_id);
    ThreadEntry entry{8001, slot_id, identity, identity->lifecycleGeneration(),
                      identity->recordingEpoch()};
    ASSERT_TRUE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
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
            auto* block = self->tracker->slotForId(self->slot_id);
            block->markBlockGenerationSampled(block->blockGeneration());
        }
    } reentry{filter.get(), tracker.get(), slot_id, token};
    tracker->setSuppressionSnapshotHookForTest(Reentry::replace, &reentry);
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
    tracker->setSuppressionSnapshotHookForTest(nullptr, nullptr);
    EXPECT_NE(token, reentry.token);
    EXPECT_EQ(identity->lifecycleGeneration(), entry.lifecycle_generation);
    EXPECT_TRUE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
}

// Derive each scale from the actual filtered population and production reservoir.
TEST(UnownedWallAttributionTest, RetainedTailKeepsEffectiveWeightAcrossPopulationChanges) {
    for (const auto& pools : {std::pair<int, int>{16, 160}, {160, 16}}) {
        auto worker = std::async(std::launch::async, [pools] {
            ScopedUnownedAttributionOwner scoped;
            auto* registry = scoped.profiler->threadFilter();
            std::vector<int> extras;
            auto populate = [&](int count) {
                for (int id : extras) registry->unregisterThread(id);
                extras.clear();
                for (int i = 1; i < count; ++i) {
                    int tid = 9000000 + i;
                    int id = registry->registerThread(tid);
                    ASSERT_GE(id, 0);
                    ASSERT_TRUE(registry->add(tid, id));
                    extras.push_back(id);
                }
            };
            auto scale = [&] {
                std::vector<ThreadEntry> entries;
                registry->collect(entries);
                ReservoirSampler<ThreadEntry> reservoir(16, 1);
                return static_cast<double>(entries.size()) / reservoir.sample(entries).size();
            };
            populate(pools.first);
            double original_scale = scale();
            const u64 original_time = TSC::ticks();
            WallClockCounters::beginSamplingEpoch(original_time);
            u64 id = 0;
            ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id, 10));
            registry->onContextWindowExit(*scoped.owner);
            populate(pools.second);
            registry->onContextWindowEnter(*scoped.owner);
            scoped.setTag(227);
            const u64 boundary = TSC::ticks();
            WallClockCounters::beginSamplingEpoch(boundary);
            ASSERT_GT(boundary, original_time);
            double later_scale = scale();
            struct Writes {
                u64 boundary;
                double original_scale, later_scale, effective = 0;
                int tails = 0;
            } writes{boundary, original_scale, later_scale};
            scoped.profiler->sampleWriteHookArgForTest = &writes;
            scoped.profiler->sampleWriteHookForTest = +[](u32, u64, Event* raw,
                                                         const Context* context, void* arg) {
                auto* sample = static_cast<ExecutionEvent*>(raw);
                auto* writes = static_cast<Writes*>(arg);
                if (sample->_thread_state != OSThreadState::SLEEPING) return true;
                ++writes->tails;
                EXPECT_NE(nullptr, context);
                if (context != nullptr) EXPECT_EQ(113U, context->getTag(0));
                u64 timestamp = sample->_sample_ticks != 0 ? sample->_sample_ticks : TSC::ticks();
                EXPECT_LT(timestamp, writes->boundary) << "Tail must retain its original epoch timestamp";
                writes->effective += sample->_weight * (timestamp < writes->boundary
                    ? writes->original_scale : writes->later_scale);
                return true;
            };
            bool suppressed = false;
            auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
            request.unowned_sample = false;
            request.flush_tail = true;
            ExecutionEvent event;
            event._thread_state = OSThreadState::RUNNABLE;
            auto result = scoped.profiler->recordWallSample(nullptr, 1, id, &event, request);
            EXPECT_TRUE(result.tail_recorded);
            EXPECT_EQ(1, writes.tails);
            EXPECT_DOUBLE_EQ(9 * original_scale, writes.effective)
                << "pool " << pools.first << " -> " << pools.second;
            for (int extra : extras) registry->unregisterThread(extra);
        });
        worker.get();
    }
}

TEST(UnownedWallAttributionTest, BoundedEpochSegmentsFailOpenAndCommitOnlySuccessfulWrites) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id));
        u64 epochs[WallClockBlockTracker::kMaxWeightSegments];
        epochs[0] = WallClockCounters::samplingEpochStart();
        bool suppressed = false;
        for (size_t i = 1; i < WallClockBlockTracker::kMaxWeightSegments; ++i) {
            epochs[i] = TSC::ticks();
            ASSERT_GT(epochs[i], epochs[i - 1]);
            WallClockCounters::beginSamplingEpoch(epochs[i]);
            scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
            ASSERT_TRUE(suppressed);
        }
        WallClockCounters::beginSamplingEpoch(TSC::ticks());
        auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        ASSERT_FALSE(suppressed) << "Full provenance storage must record the current observation";
        auto* block = scoped.profiler->blockTracker()->slotForId(scoped.owner->filterSlotId());
        ASSERT_EQ(6ULL, block->unowned_blocked_pending_weight.load());
        const u64 recorded_before = Counters::getCounter(WC_UNOWNED_BLOCKED_TAIL_RECORDED);
        struct Writes { u64 rejected; bool fail = true; u64 emitted = 0; int tails = 0; } writes{epochs[1]};
        scoped.profiler->sampleWriteHookArgForTest = &writes;
        scoped.profiler->sampleWriteHookForTest = +[](u32, u64, Event* raw, const Context* context, void* arg) {
            auto* writes = static_cast<Writes*>(arg);
            auto* event = static_cast<ExecutionEvent*>(raw);
            if (event->_execution_mode != ExecutionMode::UNKNOWN) {
                EXPECT_EQ(1ULL, event->_weight);
                return true;
            }
            ++writes->tails;
            EXPECT_NE(0ULL, event->_sample_ticks);
            EXPECT_NE(nullptr, context);
            if (context != nullptr) EXPECT_EQ(113U, context->getTag(0));
            if (writes->fail && event->_sample_ticks == writes->rejected) return false;
            writes->emitted += event->_weight;
            return true;
        };
        ExecutionEvent event;
        event._thread_state = OSThreadState::SLEEPING;
        event._execution_mode = ExecutionMode::JAVA;
        auto result = scoped.profiler->recordWallSample(nullptr, 1, id, &event, request);
        EXPECT_TRUE(result.ordinary_recorded);
        EXPECT_FALSE(result.tail_recorded);
        EXPECT_EQ(4, writes.tails);
        EXPECT_EQ(5ULL, writes.emitted);
        EXPECT_EQ(recorded_before + 3, Counters::getCounter(WC_UNOWNED_BLOCKED_TAIL_RECORDED));
        EXPECT_EQ(1ULL, block->unowned_blocked_pending_weight.load());
        scoped.setTag(227);
        request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        ASSERT_FALSE(suppressed);
        writes.fail = false;
        result = scoped.profiler->recordWallSample(nullptr, 1, id, &event, request);
        EXPECT_TRUE(result.tail_recorded);
        EXPECT_EQ(5, writes.tails) << "Already committed segments must not be written again";
        EXPECT_EQ(6ULL, writes.emitted);
        EXPECT_EQ(recorded_before + 4, Counters::getCounter(WC_UNOWNED_BLOCKED_TAIL_RECORDED));
        EXPECT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, MissingSamplingEpochCannotAccumulateUnscaledWeight) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id, 1));
        WallClockCounters::beginSamplingEpoch(0);
        bool suppressed = true;
        auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        EXPECT_FALSE(suppressed);
        EXPECT_TRUE(request.unowned_sample);
        auto* block = scoped.profiler->blockTracker()->slotForId(scoped.owner->filterSlotId());
        EXPECT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
    });
    worker.get();
}


TEST_F(WallClockBlockTrackerTest, SaturatedGenerationIsCountedAndRecoversAfterSlotReuse) {
    int slot_id = filter->registerThread(3333);
    ASSERT_GE(slot_id, 0);
    filter->add(3333, slot_id);

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    block_slot->setBlockGenerationForTest(WallClockBlockTracker::kMaxBlockRunGeneration);

#ifdef COUNTERS
    long long saturated_before =
        Counters::getCounter(THREAD_REGISTRY_BLOCK_GENERATION_SATURATED);
#endif
    EXPECT_EQ(0ULL, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING));
#ifdef COUNTERS
    EXPECT_EQ(saturated_before + 1,
              Counters::getCounter(THREAD_REGISTRY_BLOCK_GENERATION_SATURATED));
#endif

    filter->unregisterThread(slot_id);
    int reused_slot_id = filter->registerThread(3334);
    ASSERT_EQ(slot_id, reused_slot_id)
        << "test relies on the free list handing back the just-freed slot";
    filter->add(3334, reused_slot_id);

    EXPECT_EQ(0ULL, tracker->slotForId(reused_slot_id)->blockGeneration());

    u64 token = tracker->enterBlockedRun(filter.get(), reused_slot_id, OSThreadState::SLEEPING);
    EXPECT_NE(0ULL, token);
    EXPECT_TRUE(tracker->exitBlockedRun(reused_slot_id,
                                        WallClockBlockTracker::tokenGeneration(token)));
}


TEST_F(WallClockBlockTrackerTest, UnregisterWhileBlockRunActiveIsCounted) {
    int slot_id = filter->registerThread(4444);
    ASSERT_GE(slot_id, 0);
    filter->add(4444, slot_id);

    u64 token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0ULL, token);

#ifdef COUNTERS
    long long before =
        Counters::getCounter(THREAD_REGISTRY_UNREGISTER_ACTIVE_BLOCK_RUN);
#endif
    filter->unregisterThread(slot_id);
#ifdef COUNTERS
    EXPECT_EQ(before + 1,
              Counters::getCounter(THREAD_REGISTRY_UNREGISTER_ACTIVE_BLOCK_RUN));
#endif
}


TEST_F(WallClockBlockTrackerTest, TokenRoundTripPreservesNegativeJavaLongBitPattern) {
    ThreadFilter::SlotID slot_id = 7;
    u64 generation = 1ULL << 52;
    u64 token = WallClockBlockTracker::encodeBlockRunToken(slot_id, generation);
    int64_t java_token = static_cast<int64_t>(token);

    EXPECT_LT(java_token, 0);
    ThreadFilter::SlotID decoded_slot = -1;
    u64 decoded_generation = 0;
    EXPECT_TRUE(WallClockBlockTracker::decodeBlockRunToken(
        static_cast<u64>(java_token), decoded_slot, decoded_generation));
    EXPECT_EQ(slot_id, decoded_slot);
    EXPECT_EQ(generation, decoded_generation);
}


TEST_F(WallClockBlockTrackerTest, TokenRoundTripCoversSlotAndGenerationBoundaries) {
    ThreadFilter::SlotID decoded_slot = -1;
    u64 decoded_generation = 0;

    u64 first = WallClockBlockTracker::encodeBlockRunToken(0, 1);
    ASSERT_TRUE(WallClockBlockTracker::decodeBlockRunToken(
        first, decoded_slot, decoded_generation));
    EXPECT_EQ(0, decoded_slot);
    EXPECT_EQ(1ULL, decoded_generation);

    u64 last = WallClockBlockTracker::encodeBlockRunToken(
        ThreadFilter::kMaxThreads - 1, WallClockBlockTracker::kMaxBlockRunGeneration);
    EXPECT_EQ(UINT64_MAX, last);
    ASSERT_TRUE(WallClockBlockTracker::decodeBlockRunToken(
        last, decoded_slot, decoded_generation));
    EXPECT_EQ(ThreadFilter::kMaxThreads - 1, decoded_slot);
    EXPECT_EQ(WallClockBlockTracker::kMaxBlockRunGeneration, decoded_generation);

    EXPECT_FALSE(WallClockBlockTracker::decodeBlockRunToken(
        0, decoded_slot, decoded_generation));
    EXPECT_FALSE(WallClockBlockTracker::decodeBlockRunToken(
        static_cast<u64>(ThreadFilter::kMaxThreads - 1),
        decoded_slot, decoded_generation));
}


TEST_F(WallClockBlockTrackerTest, SaturatedGenerationRefusesEntryWithoutClaimingSlot) {
    int slot_id = filter->registerThread(8001);
    ASSERT_GE(slot_id, 0);
    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    block_slot->setBlockGenerationForTest(WallClockBlockTracker::kMaxBlockRunGeneration - 1);

    u64 token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0ULL, token);
    EXPECT_EQ(WallClockBlockTracker::kMaxBlockRunGeneration,
              WallClockBlockTracker::tokenGeneration(token));
    ASSERT_TRUE(tracker->exitBlockedRun(
        slot_id, WallClockBlockTracker::tokenGeneration(token)));

    EXPECT_EQ(0ULL, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING));
    EXPECT_EQ(0ULL, tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING));
    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_EQ(WallClockBlockTracker::kMaxBlockRunGeneration, block_slot->blockGeneration());
}


TEST_F(WallClockBlockTrackerTest, SnapshotCapturesOwnedLifecycle) {
    int slot_id = filter->registerThread(8002);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* identity_slot = filter->slotForId(slot_id);
    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, identity_slot);
    ASSERT_NE(nullptr, block_slot);
    u64 token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0ULL, token);

    BlockRunSnapshot snapshot = block_slot->snapshotBlockRun(identity_slot);
    EXPECT_EQ(OSThreadState::SLEEPING, snapshot.active_state);

    ASSERT_TRUE(tracker->snapshotAndExitBlockedRun(
        filter.get(), slot_id, WallClockBlockTracker::tokenGeneration(token), &snapshot));
    EXPECT_EQ(OSThreadState::SLEEPING, snapshot.active_state);
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->snapshotBlockRun(identity_slot).active_state);
}


TEST_F(WallClockBlockTrackerTest, OwnedBlockSuppressesOnlyAfterSuccessfulWallSample) {
    filter->init(nullptr, true);
    int slot_id = filter->registerThread(1234);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = filter->slotForId(slot_id);
    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, slot);
    u64 token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0ULL, token);

    ThreadEntry entry{1234, slot_id, slot, slot->lifecycleGeneration(),
                      slot->recordingEpoch()};
    u64 generation = 0;
    bool already_sampled = true;
    EXPECT_TRUE(tracker->ownedBlockDecision(filter.get(), entry, already_sampled, generation));
    EXPECT_FALSE(already_sampled);
    EXPECT_EQ(WallClockBlockTracker::tokenGeneration(token), generation);
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));

    block_slot->markBlockGenerationSampled(generation);
    EXPECT_TRUE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(
        filter.get(),
        {1235, slot_id, slot, slot->lifecycleGeneration(), slot->recordingEpoch()}));
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(
        filter.get(),
        {1234, slot_id, slot, slot->lifecycleGeneration() + 1, slot->recordingEpoch()}));

    ASSERT_TRUE(tracker->exitBlockedRun(
        slot_id, WallClockBlockTracker::tokenGeneration(token)));
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
}


TEST_F(WallClockBlockTrackerTest, ExitingOwnedBlockReenablesUnownedBlockedFallback) {
    filter->init(nullptr, true);
    int slot_id = filter->registerThread(1234);
    ASSERT_GE(slot_id, 0);
    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    ASSERT_TRUE(block_slot->unownedBlockedFallbackEnabled());

    u64 token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0ULL, token);
    EXPECT_FALSE(block_slot->unownedBlockedFallbackEnabled());

    ASSERT_TRUE(tracker->exitBlockedRun(
        slot_id, WallClockBlockTracker::tokenGeneration(token)));
    EXPECT_TRUE(block_slot->unownedBlockedFallbackEnabled());
}


TEST_F(WallClockBlockTrackerTest, StaleSampleCompletionCannotSuppressNewBlockGeneration) {
    filter->init(nullptr, true);
    int slot_id = filter->registerThread(1234);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = filter->slotForId(slot_id);
    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, slot);

    u64 first_token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0ULL, first_token);
    u64 first_generation = WallClockBlockTracker::tokenGeneration(first_token);
    ASSERT_TRUE(tracker->exitBlockedRun(slot_id, first_generation));

    u64 second_token =
        tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::CONDVAR_WAIT);
    ASSERT_NE(0ULL, second_token);
    u64 second_generation = WallClockBlockTracker::tokenGeneration(second_token);
    ASSERT_GT(second_generation, first_generation);

    ThreadEntry entry{1234, slot_id, slot, slot->lifecycleGeneration(),
                      slot->recordingEpoch()};
    block_slot->markBlockGenerationSampled(first_generation);
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));

    block_slot->markBlockGenerationSampled(second_generation);
    EXPECT_TRUE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));

    // A delayed completion from the first run must not overwrite the newer mark.
    block_slot->markBlockGenerationSampled(first_generation);
    EXPECT_EQ(second_generation, block_slot->sampledBlockGeneration());
    EXPECT_TRUE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
}


TEST_F(WallClockBlockTrackerTest, ContextScopeNeverSuppressesOwnedBlock) {
    filter->init("0", false);
    int slot_id = filter->registerThread(1234);
    ASSERT_GE(slot_id, 0);
    filter->add(1234, slot_id);
    ThreadFilter::Slot* slot = filter->slotForId(slot_id);
    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, slot);
    ASSERT_NE(0ULL, tracker->enterBlockedRun(
        filter.get(), slot_id, OSThreadState::CONDVAR_WAIT));

    ThreadEntry entry{1234, slot_id, slot, slot->lifecycleGeneration(),
                      slot->recordingEpoch()};
    block_slot->markBlockGenerationSampled(block_slot->blockGeneration());
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
}


TEST_F(WallClockBlockTrackerTest, ContextEpochDisablesOwnedBlockSuppression) {
    filter->init(nullptr, true);
    int slot_id = filter->registerThread(1234);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = filter->slotForId(slot_id);
    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, slot);
    ASSERT_NE(0ULL, tracker->enterBlockedRun(
        filter.get(), slot_id, OSThreadState::CONDVAR_WAIT));
    ThreadEntry entry{1234, slot_id, slot, slot->lifecycleGeneration(),
                      slot->recordingEpoch()};
    block_slot->markBlockGenerationSampled(block_slot->blockGeneration());
    ASSERT_TRUE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));

    filter->add(1234, slot_id);
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
    filter->remove(slot_id);
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
}


TEST_F(WallClockBlockTrackerTest, ContextEntryPreservesActiveTaskBlockRunForCrossingDetection) {
    constexpr int tid = 7003;
    int slot_id = filter->registerThread(tid);
    ASSERT_GE(slot_id, 0);

    u64 token = tracker->enterBlockedRun(filter.get(), slot_id, OSThreadState::SLEEPING,
                                         BlockRunOwner::TASK_BLOCK);
    ASSERT_NE(0ULL, token);
    u64 generation = WallClockBlockTracker::tokenGeneration(token);

    WallClockBlockTracker::BlockState* block_slot = tracker->slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);

    EXPECT_TRUE(filter->add(tid, slot_id));
    EXPECT_EQ(BlockRunOwner::TASK_BLOCK, block_slot->activeBlockOwner())
        << "context entry must not clear an in-flight TASK_BLOCK run";
    EXPECT_EQ(OSThreadState::SLEEPING, block_slot->activeBlockState());
    filter->remove(slot_id);

    BlockRunSnapshot snapshot;
    EXPECT_TRUE(tracker->snapshotAndExitBlockedRun(filter.get(), slot_id, generation,
                                                   &snapshot));
    EXPECT_FALSE(snapshot.context_eligible)
        << "a run that crossed a context-window entry/exit must be reported "
           "ineligible instead of silently discarded";
    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
}

TEST(UnownedWallAttributionTest, StripeContentionFailsOpenWithoutDeferringWeight) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id));
        auto* block = scoped.profiler->blockTracker()->slotForId(scoped.owner->filterSlotId());
        const u64 pending = block->unowned_blocked_pending_weight.load();
        bool suppressed = true;
        {
            auto locks = scoped.profiler->recordingLocksForTest();
            auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
            EXPECT_FALSE(suppressed);
            EXPECT_TRUE(request.unowned_sample);
            EXPECT_EQ(pending, block->unowned_blocked_pending_weight.load());
        }
        scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        EXPECT_TRUE(suppressed);
        EXPECT_EQ(pending + 1, block->unowned_blocked_pending_weight.load());
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, FailedDeferralPreparationKeepsZeroPendingWriteOrdinaryAfterEpochChange) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id, 1));
        auto* tracker = scoped.profiler->blockTracker();
        auto* block = tracker->slotForId(scoped.owner->filterSlotId());
        bool suppressed = true;
        WallSampleRequest request;
        {
            auto locks = scoped.profiler->recordingLocksForTest();
            request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        }
        ASSERT_FALSE(suppressed);
        ASSERT_TRUE(request.unowned_sample);
        ASSERT_FALSE(request.force_unowned_ordinary);
        ASSERT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
        const u64 next_epoch = TSC::ticks();
        ASSERT_GT(next_epoch, request.sampling_epoch_start);
        {
            auto locks = scoped.profiler->recordingLocksForTest();
            WallClockBlockTracker::EpochStarts pending;
            tracker->collectUnownedEpochStarts(pending);
            ASSERT_EQ(pending.end(), std::find(pending.begin(), pending.end(), request.sampling_epoch_start));
            WallClockCounters::beginSamplingEpoch(next_epoch);
        }
        int writes = 0;
        scoped.profiler->sampleWriteHookArgForTest = &writes;
        scoped.profiler->sampleWriteHookForTest = +[](u32, u64, Event* raw, const Context*, void* arg) {
            ++*static_cast<int*>(arg);
            auto* sample = static_cast<ExecutionEvent*>(raw);
            EXPECT_EQ(1ULL, sample->_weight);
            EXPECT_EQ(0ULL, sample->_sample_ticks);
            return true;
        };
        ExecutionEvent event;
        EXPECT_TRUE(scoped.profiler->recordWallSample(nullptr, 1, id, &event, request).ordinary_recorded);
        EXPECT_EQ(1, writes);
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, UnsuppressedZeroPendingPeriodicPreparationKeepsOrdinaryTimestamp) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id, 1));
        auto* block = scoped.profiler->blockTracker()->slotForId(scoped.owner->filterSlotId());
        block->unowned_blocked_decision_count.store(
            WallClockBlockTracker::BlockState::kUnownedBlockedFallbackRatio, std::memory_order_release);
        bool suppressed = true;
        auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        ASSERT_FALSE(suppressed);
        ASSERT_TRUE(request.unowned_sample);
        ASSERT_FALSE(request.force_unowned_ordinary);
        ASSERT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
        ExecutionEvent event;
        ASSERT_TRUE(scoped.profiler->recordWallSample(nullptr, 1, id, &event, request).ordinary_recorded);
        EXPECT_EQ(1ULL, event._weight);
        EXPECT_EQ(0ULL, event._sample_ticks) << "No pending roll-up means no epoch-start timestamp override";
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, StripeEpochRereadKeepsOlderPendingSegmentsSeparate) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id));
        const u64 origin_epoch = WallClockCounters::samplingEpochStart();
        auto* block = scoped.profiler->blockTracker()->slotForId(scoped.owner->filterSlotId());
        block->unowned_blocked_decision_count.store(
            WallClockBlockTracker::BlockState::kUnownedBlockedFallbackRatio, std::memory_order_release);
        bool suppressed = true;
        auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        ASSERT_FALSE(suppressed);
        ASSERT_FALSE(request.force_unowned_ordinary);
        ASSERT_EQ(3ULL, block->unowned_blocked_pending_weight.load());
        const u64 next_epoch = TSC::ticks();
        ASSERT_GT(next_epoch, origin_epoch);
        WallClockCounters::beginSamplingEpoch(next_epoch);
        struct Writes { u64 origin; int ordinary = 0, tail = 0; } writes{origin_epoch};
        scoped.profiler->sampleWriteHookArgForTest = &writes;
        scoped.profiler->sampleWriteHookForTest = +[](u32, u64, Event* raw, const Context*, void* arg) {
            auto* writes = static_cast<Writes*>(arg);
            auto* sample = static_cast<ExecutionEvent*>(raw);
            if (sample->_execution_mode == ExecutionMode::JAVA) {
                ++writes->ordinary;
                EXPECT_EQ(1ULL, sample->_weight);
                EXPECT_EQ(0ULL, sample->_sample_ticks);
            } else {
                ++writes->tail;
                EXPECT_EQ(3ULL, sample->_weight);
                EXPECT_EQ(writes->origin, sample->_sample_ticks);
            }
            return true;
        };
        ExecutionEvent event;
        event._execution_mode = ExecutionMode::JAVA;
        auto result = scoped.profiler->recordWallSample(nullptr, 1, id, &event, request);
        EXPECT_TRUE(result.ordinary_recorded);
        EXPECT_TRUE(result.tail_recorded);
        EXPECT_EQ(1, writes.ordinary);
        EXPECT_EQ(1, writes.tail);
        EXPECT_EQ(0ULL, block->unowned_blocked_pending_weight.load());
    });
    worker.get();
}

TEST(UnownedWallAttributionTest, PreStripeEpochSnapshotCannotResurrectPrunedMetadata) {
    auto worker = std::async(std::launch::async, [] {
        ScopedUnownedAttributionOwner scoped;
        u64 id = 0;
        ASSERT_NO_FATAL_FAILURE(scoped.primeOrigin(113, id, 1));
        struct Rotation {
            Profiler* profiler;
            u64 old_epoch;
            u64 next_epoch;
            bool reached = false;
        } rotation{scoped.profiler, WallClockCounters::samplingEpochStart(), TSC::ticks()};
        ASSERT_GT(rotation.next_epoch, rotation.old_epoch);
        BaseWallClock::setUnownedContextProbeHookForTest(+[](void* arg) {
            auto* rotation = static_cast<Rotation*>(arg);
            auto locks = rotation->profiler->recordingLocksForTest();
            WallClockBlockTracker::EpochStarts pending;
            rotation->profiler->blockTracker()->collectUnownedEpochStarts(pending);
            EXPECT_EQ(pending.end(), std::find(pending.begin(), pending.end(), rotation->old_epoch));
            // The precheck has already captured old_epoch. Rotation may prune it
            // because this owner has not published any deferred segment yet.
            WallClockCounters::beginSamplingEpoch(rotation->next_epoch);
            rotation->reached = true;
        }, &rotation);
        bool suppressed = false;
        auto request = scoped.clock.prepareWallSampleRequestForTest(scoped.owner, suppressed);
        BaseWallClock::setUnownedContextProbeHookForTest(nullptr, nullptr);
        ASSERT_TRUE(rotation.reached);
        ASSERT_TRUE(suppressed);
        EXPECT_EQ(rotation.next_epoch, request.sampling_epoch_start);
        WallClockBlockTracker::WeightSegment segments[WallClockBlockTracker::kMaxWeightSegments];
        ASSERT_EQ(1U, scoped.profiler->blockTracker()->copyUnownedWeightSegments(
            scoped.owner->filterSlotId(), segments));
        EXPECT_EQ(rotation.next_epoch, segments[0].epoch_start);
        EXPECT_EQ(1ULL, segments[0].weight);
    });
    worker.get();
}

TEST(WallClockEpochRootsTest, EmptyBackingDoesNotInventEpochs) {
    WallClockBlockTracker tracker;
    WallClockBlockTracker::EpochStarts epochs;
    tracker.collectUnownedEpochStarts(epochs);
    EXPECT_TRUE(epochs.empty());
}

// kLow and kHigh share a chunk offset, so a walk that dropped the chunk index
// would read kLow's state for kHigh's root.
TEST(WallClockEpochRootsTest, RootsInLaterChunksUseTheirGlobalSlot) {
    constexpr ThreadFilter::SlotID kLow = 7;
    constexpr ThreadFilter::SlotID kUnallocated = ThreadFilter::kChunkSize + 7;
    constexpr ThreadFilter::SlotID kHigh = 2 * ThreadFilter::kChunkSize + 7;
    constexpr u64 kLowTrace = 0x1001;
    constexpr u64 kHighTrace = 0x2002;
    EXPECT_EQ(22592U, WallClockBlockTracker::storageSize());
    WallClockBlockTracker tracker;
    tracker.setUnownedContextSnapshotsNeeded(true);
    for (ThreadFilter::SlotID id : {kLow, kHigh}) {
        ASSERT_TRUE(tracker.ensureAllocated(id));
        ASSERT_TRUE(tracker.ensureUnownedContextAllocated(id));
    }
    // A block chunk left unallocated holds neither a trace nor a root, even with a context chunk.
    ASSERT_TRUE(tracker.ensureUnownedContextAllocated(kUnallocated));
    EXPECT_FALSE(tracker.publishUnownedTrace(kUnallocated, 0x3003, OSThreadState::SLEEPING, Context{}));
    tracker.publishUnownedTrace(kUnallocated, 0x3003, OSThreadState::SLEEPING);
    EXPECT_EQ(nullptr, tracker.slotForId(kUnallocated));

    tracker.publishUnownedTrace(kLow, kLowTrace, OSThreadState::SLEEPING);
    ASSERT_TRUE(tracker.publishUnownedTrace(kHigh, kHighTrace, OSThreadState::SLEEPING, Context{}));
    ASSERT_TRUE(tracker.deferUnownedWeight(kLow, 0x1000));
    ASSERT_TRUE(tracker.deferUnownedWeight(kHigh, 0x2000));
    WallClockBlockTracker::EpochStarts epochs;
    tracker.collectUnownedEpochStarts(epochs);
    EXPECT_EQ((WallClockBlockTracker::EpochStarts{0x1000, 0x2000}), epochs);

    CallTraceIdSet live;
    tracker.collectLiveTraceIds(live);
    EXPECT_EQ(2U, live.size());
    EXPECT_EQ(1U, live.count(kLowTrace));
    EXPECT_EQ(1U, live.count(kHighTrace));

    // Pruning kHigh's root must clear chunk 2's bit only.
    auto& high_trace = tracker.slotForId(kHigh)->unowned_blocked_call_trace_id;
    high_trace.store(0, std::memory_order_release);
    live.clear();
    tracker.collectLiveTraceIds(live);
    high_trace.store(kHighTrace, std::memory_order_release);
    live.clear();
    tracker.collectLiveTraceIds(live);
    EXPECT_EQ(1U, live.size());
    EXPECT_EQ(1U, live.count(kLowTrace));

    const long long failures = Counters::getCounter(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED);
    CallTraceIdSet failed;
    failed.insert(kLowTrace);
    tracker.onUnpreservedTraceIds(failed);
    EXPECT_EQ(CallTraceStorage::DROPPED_TRACE_ID,
              tracker.slotForId(kLow)->unowned_blocked_call_trace_id.load());
    EXPECT_EQ(failures + 1, Counters::getCounter(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED));

    tracker.resetUnownedBlockedTails();
    WallClockBlockTracker::WeightSegment segments[WallClockBlockTracker::kMaxWeightSegments];
    EXPECT_EQ(0U, tracker.copyUnownedWeightSegments(kHigh, segments));
    EXPECT_EQ(0U, tracker.copyUnownedWeightSegments(kLow, segments));
    EXPECT_EQ(0U, tracker.slotForId(kHigh)->unowned_blocked_call_trace_id.load());
}

TEST_F(WallClockSampleTransactionTest, StaleIdentityCannotDeferWeight) {
    auto* retained = block();
    const u64 pending = retained->unowned_blocked_pending_weight.load();
    auto stale = request;
    stale.lifecycle_generation++;
    EXPECT_FALSE(profiler->deferUnownedWallSample(stale));
    EXPECT_EQ(pending, retained->unowned_blocked_pending_weight.load());
    stale.slot_id = -1;
    EXPECT_FALSE(profiler->deferUnownedWallSample(stale));
    EXPECT_EQ(pending, retained->unowned_blocked_pending_weight.load());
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
