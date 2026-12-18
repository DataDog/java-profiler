/*
 * Copyright 2025, 2026 Datadog, Inc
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
#include "counters.h"
#include "callTraceStorage.h"
#include "nativeMem.h"
#include "profiler.h"
#include "threadFilter.h"
#include "threadLocalData.h"
#include "threadLocalDataPool.h"
#include "wallClockBlockTracker.h"
#include "../../main/cpp/gtest_crash_handler.h"
#include <thread>
#include <vector>
#include <atomic>
#include <algorithm>
#include <set>
#include <chrono>
#include <random>
#include <limits>
#include <memory>
#include <future>

class ThreadFilterTestAccessor {
public:
    static std::unique_lock<std::mutex> lock(ThreadFilter& filter) {
        return std::unique_lock<std::mutex>(filter._registry_lock);
    }
    static int retired(const ThreadFilter& filter) { return filter._retired_count.load(std::memory_order_acquire); }
    static int free(const ThreadFilter& filter) { return filter._free_count.load(std::memory_order_acquire); }
};

// Test name for crash handler
static constexpr char THREAD_FILTER_TEST_NAME[] = "ThreadFilterTest";

class ThreadFilterTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Install crash handler for debugging potential issues
        installGtestCrashHandler<THREAD_FILTER_TEST_NAME>();
        filter = std::make_unique<ThreadFilter>();
        filter->init("enabled");  // Enable filtering with non-empty string
        tracker = std::make_unique<WallClockBlockTracker>();
        filter->setBlockTracker(tracker.get());
    }

    void TearDown() override {
        filter.reset();
        tracker.reset();
        // Restore default signal handlers
        restoreDefaultSignalHandlers();
    }

    std::unique_ptr<ThreadFilter> filter;
    std::unique_ptr<WallClockBlockTracker> tracker;
};

// Basic functionality tests
TEST_F(ThreadFilterTest, BasicRegisterAndAccept) {
    EXPECT_TRUE(filter->enabled());

    int slot_id = filter->registerThread(1234);
    EXPECT_GE(slot_id, 0);

    // Initially should not accept (not yet in the context window)
    EXPECT_FALSE(filter->accept(slot_id));

    // Add tid and test accept
    filter->add(1234, slot_id);
    EXPECT_TRUE(filter->accept(slot_id));

    // Remove and test
    filter->remove(slot_id);
    EXPECT_FALSE(filter->accept(slot_id));
}

TEST_F(ThreadFilterTest, DisabledFilterAcceptsAll) {
    ThreadFilter disabled_filter;
    disabled_filter.init(nullptr);  // Disabled with nullptr

    EXPECT_FALSE(disabled_filter.enabled());
    EXPECT_TRUE(disabled_filter.accept(-1));
    EXPECT_TRUE(disabled_filter.accept(0));
    EXPECT_TRUE(disabled_filter.accept(999999));
}

TEST_F(ThreadFilterTest, EmptyStringDisablesFilter) {
    // Empty string should disable the filter (same as nullptr)
    // This allows 'no-thread-filter' when 'filter' argument is provided without value
    ThreadFilter empty_filter;
    empty_filter.init("");  // Disabled with empty string

    EXPECT_FALSE(empty_filter.enabled());
    EXPECT_TRUE(empty_filter.accept(-1));
    EXPECT_TRUE(empty_filter.accept(0));
    EXPECT_TRUE(empty_filter.accept(999999));

    // When disabled, registerThread() blocks new registrations
    EXPECT_EQ(empty_filter.registerThread(1234), -1);
}

TEST_F(ThreadFilterTest, InvalidSlotHandling) {
    // Test invalid slot IDs for accept() - still safe due to negative check
    EXPECT_FALSE(filter->accept(-1));
    EXPECT_FALSE(filter->accept(-999));

    // These should not crash
    filter->add(1234, -1);
    filter->remove(-1);
    filter->unregisterThread(-1);
    filter->unregisterThread(-999);
}

TEST_F(ThreadFilterTest, ValidSlotIDContract) {
    // Verify that all slot IDs returned by registerThread() are valid
    std::vector<int> slot_ids;

    for (int i = 0; i < 100; i++) {
        int slot_id = filter->registerThread(i + 10000);
        ASSERT_GE(slot_id, 0) << "registerThread() returned invalid slot_id: " << slot_id;
        ASSERT_LT(slot_id, ThreadFilter::kMaxThreads) << "slot_id out of range: " << slot_id;

        slot_ids.push_back(slot_id);

        // These operations should always be safe with slot_ids from registerThread()
        filter->add(i + 10000, slot_id);
        EXPECT_TRUE(filter->accept(slot_id));
        filter->remove(slot_id);
        EXPECT_FALSE(filter->accept(slot_id));
    }

    // Verify slot IDs are unique (no duplicates)
    std::set<int> unique_slots(slot_ids.begin(), slot_ids.end());
    EXPECT_EQ(unique_slots.size(), slot_ids.size()) << "registerThread() returned duplicate slot IDs";
}

// Edge case: Maximum capacity
TEST_F(ThreadFilterTest, MaxCapacityReached) {
    std::vector<int> slot_ids;

    // Register up to the maximum
    for (int i = 0; i < ThreadFilter::kMaxThreads; i++) {
        int slot_id = filter->registerThread(i + 1000);  // Use unique tids
        if (slot_id >= 0) {
            slot_ids.push_back(slot_id);
            filter->add(i + 1000, slot_id);
        }
    }

    fprintf(stderr, "Successfully registered %zu slots (max=%d)\n",
            slot_ids.size(), ThreadFilter::kMaxThreads);

    // Should have registered all slots
    EXPECT_EQ(slot_ids.size(), ThreadFilter::kMaxThreads);

    // Next registration should fail and make capacity loss observable
#ifdef COUNTERS
    long long capacity_failures_before =
        Counters::getCounter(THREAD_REGISTRY_CAPACITY_EXHAUSTED);
#endif
    int overflow_slot = filter->registerThread(1000 + ThreadFilter::kMaxThreads);
    EXPECT_EQ(overflow_slot, -1);
#ifdef COUNTERS
    EXPECT_EQ(capacity_failures_before + 1,
              Counters::getCounter(THREAD_REGISTRY_CAPACITY_EXHAUSTED));
#endif

    // Verify all registered slots work
    std::vector<int> collected_tids;
    filter->collect(collected_tids);
    EXPECT_EQ(collected_tids.size(), ThreadFilter::kMaxThreads);

    // Verify all tids are unique
    std::set<int> unique_tids(collected_tids.begin(), collected_tids.end());
    EXPECT_EQ(unique_tids.size(), ThreadFilter::kMaxThreads);
}

// Edge case: Recovery after max capacity
TEST_F(ThreadFilterTest, RecoveryAfterMaxCapacity) {
    std::vector<int> slot_ids;

    // Fill to capacity
    for (int i = 0; i < ThreadFilter::kMaxThreads; i++) {
        int slot_id = filter->registerThread(i + 2000);
        ASSERT_GE(slot_id, 0);
        slot_ids.push_back(slot_id);
        filter->add(i + 2000, slot_id);
    }

    // Should fail to register more
    EXPECT_EQ(filter->registerThread(100000), -1);

    // Unregister half the slots
    int slots_to_free = ThreadFilter::kMaxThreads / 2;
    for (int i = 0; i < slots_to_free; i++) {
        filter->unregisterThread(slot_ids[i]);
        slot_ids[i] = -1;  // Mark as freed
    }

    // Should be able to register new slots again
    std::vector<int> new_slot_ids;
    for (int i = 0; i < slots_to_free; i++) {
        int slot_id = filter->registerThread(i + 5000);
        EXPECT_GE(slot_id, 0) << "Failed to register slot " << i << " after freeing";
        new_slot_ids.push_back(slot_id);
        // Keep replacement identities disjoint from the still-live 3024..4047
        // range. The registry intentionally rejects two slots for one native TID.
        filter->add(i + 5000, slot_id);
    }

    // Verify we can still register up to capacity
    EXPECT_EQ(new_slot_ids.size(), slots_to_free);

    // Should fail again when at capacity
    EXPECT_EQ(filter->registerThread(100001), -1);

    // Verify collect works correctly
    std::vector<int> collected_tids;
    filter->collect(collected_tids);
    EXPECT_EQ(collected_tids.size(), ThreadFilter::kMaxThreads);
}

// Free list stress test
TEST_F(ThreadFilterTest, FreeListStressTest) {
    const int iterations = 1000;
    const int batch_size = 100;

    for (int iter = 0; iter < iterations; iter++) {
        std::vector<int> slot_ids;

        // Register a batch
        for (int i = 0; i < batch_size; i++) {
            int slot_id = filter->registerThread(iter * batch_size + i);
            ASSERT_GE(slot_id, 0);
            slot_ids.push_back(slot_id);
            filter->add(iter * batch_size + i, slot_id);
        }

        // Verify all work
        for (int slot_id : slot_ids) {
            EXPECT_TRUE(filter->accept(slot_id));
        }

        // Unregister all
        for (int slot_id : slot_ids) {
            filter->unregisterThread(slot_id);
        }

        // Verify cleanup
        std::vector<int> tids;
        filter->collect(tids);
        EXPECT_EQ(tids.size(), 0) << "Iteration " << iter << " left " << tids.size() << " tids";
    }
}

// Multi-threaded edge case testing
TEST_F(ThreadFilterTest, ConcurrentMaxCapacityStress) {
    const int num_threads = 8;
    const int slots_per_thread = ThreadFilter::kMaxThreads / num_threads;

    std::vector<std::thread> threads;
    std::atomic<int> successful_registrations{0};
    std::atomic<int> failed_registrations{0};
    std::vector<std::vector<int>> thread_slots(num_threads);

    // Each thread tries to register its share of slots
    for (int t = 0; t < num_threads; t++) {
        threads.emplace_back([&, t]() {
            for (int i = 0; i < slots_per_thread + 10; i++) {  // Try to over-register
                int slot_id = filter->registerThread(t * 1000 + i);
                if (slot_id >= 0) {
                    thread_slots[t].push_back(slot_id);
                    filter->add(t * 1000 + i, slot_id);
                    successful_registrations++;
                } else {
                    failed_registrations++;
                }
            }
        });
    }

    // Wait for all threads
    for (auto& t : threads) {
        t.join();
    }

    fprintf(stderr, "Successful: %d, Failed: %d, Total attempted: %d\n",
            successful_registrations.load(), failed_registrations.load(),
            num_threads * (slots_per_thread + 10));

    // Should have registered exactly kMaxThreads
    EXPECT_EQ(successful_registrations.load(), ThreadFilter::kMaxThreads);
    EXPECT_GT(failed_registrations.load(), 0);  // Some should have failed

    // Verify collect works
    std::vector<int> collected_tids;
    filter->collect(collected_tids);
    EXPECT_EQ(collected_tids.size(), ThreadFilter::kMaxThreads);
}

// Chunk boundary testing
TEST_F(ThreadFilterTest, ChunkBoundaryBehavior) {
    std::vector<int> slot_ids;

    // Register enough slots to span multiple chunks
    int slots_to_register = ThreadFilter::kChunkSize * 3 + 10;  // 3+ chunks

    for (int i = 0; i < slots_to_register; i++) {
        int slot_id = filter->registerThread(i + 5000);
        ASSERT_GE(slot_id, 0) << "Failed at slot " << i;
        slot_ids.push_back(slot_id);
        filter->add(i + 5000, slot_id);
    }

    // Verify all chunks work correctly
    for (int i = 0; i < slots_to_register; i++) {
        EXPECT_TRUE(filter->accept(slot_ids[i])) << "Slot " << slot_ids[i] << " (index " << i << ") not accepted";
    }

    // Test collect across chunks
    std::vector<int> collected_tids;
    filter->collect(collected_tids);
    EXPECT_EQ(collected_tids.size(), slots_to_register);

    // Verify tids are correct
    std::sort(collected_tids.begin(), collected_tids.end());
    for (int i = 0; i < slots_to_register; i++) {
        EXPECT_EQ(collected_tids[i], i + 5000) << "TID mismatch at position " << i;
    }
}

// Race condition testing for add/remove/accept
TEST_F(ThreadFilterTest, ConcurrentAddRemoveAccept) {
    const int num_threads = 4;
    const int operations_per_thread = 10000;

    // Pre-register slots for each thread
    std::vector<int> slot_ids(num_threads);
    for (int i = 0; i < num_threads; i++) {
        slot_ids[i] = filter->registerThread(i + 6000);
        ASSERT_GE(slot_ids[i], 0);
    }

    std::vector<std::thread> threads;
    std::atomic<int> total_operations{0};

    for (int t = 0; t < num_threads; t++) {
        threads.emplace_back([&, t]() {
            int slot_id = slot_ids[t];
            int tid = t + 6000;

            for (int i = 0; i < operations_per_thread; i++) {
                // Add
                filter->add(tid, slot_id);

                // Should accept
                bool accepted = filter->accept(slot_id);
                if (!accepted) {
                    fprintf(stderr, "Thread %d: accept failed after add (op %d)\n", t, i);
                }

                // Remove
                filter->remove(slot_id);

                // Should not accept
                accepted = filter->accept(slot_id);
                if (accepted) {
                    fprintf(stderr, "Thread %d: accept succeeded after remove (op %d)\n", t, i);
                }

                total_operations++;
            }
        });
    }

    // Wait for all threads
    for (auto& t : threads) {
        t.join();
    }

    EXPECT_EQ(total_operations.load(), num_threads * operations_per_thread);

    // Final state should be empty
    std::vector<int> final_tids;
    filter->collect(final_tids);
    EXPECT_EQ(final_tids.size(), 0);
}

// Free list exhaustion and recovery
TEST_F(ThreadFilterTest, FreeListExhaustionRecovery) {
    // Fill up the free list by registering and unregistering
    std::vector<int> slot_ids;

    // Register many slots
    for (int i = 0; i < ThreadFilter::kFreeListSize + 100; i++) {
        int slot_id = filter->registerThread(i + 7000);
        if (slot_id >= 0) {
            slot_ids.push_back(slot_id);
            filter->add(i + 7000, slot_id);
        }
    }

    fprintf(stderr, "Registered %zu slots\n", slot_ids.size());

    // Unregister all (this should fill the free list)
    for (int slot_id : slot_ids) {
        filter->unregisterThread(slot_id);
    }

    // Try to register new slots - should reuse from free list
    std::vector<int> new_slot_ids;
    for (int i = 0; i < 100; i++) {
        int slot_id = filter->registerThread(i + 8000);
        EXPECT_GE(slot_id, 0) << "Failed to reuse slot " << i;
        new_slot_ids.push_back(slot_id);
        filter->add(i + 8000, slot_id);
    }

    // Verify reused slots work
    for (int slot_id : new_slot_ids) {
        EXPECT_TRUE(filter->accept(slot_id));
    }

    std::vector<int> final_tids;
    filter->collect(final_tids);
    EXPECT_EQ(final_tids.size(), new_slot_ids.size());
}

// Collect behavior with mixed states
TEST_F(ThreadFilterTest, CollectMixedStates) {
    std::vector<int> slot_ids;
    std::vector<int> expected_tids;

    // Register slots and add some tids, leave others empty
    for (int i = 0; i < 50; i++) {
        int slot_id = filter->registerThread(i + 9000);
        ASSERT_GE(slot_id, 0);
        slot_ids.push_back(slot_id);

        if (i % 3 == 0) {  // Add tid to every 3rd slot
            filter->add(i + 9000, slot_id);
            expected_tids.push_back(i + 9000);
        }
        // Leave other slots empty
    }

    // Collect should only return slots with tids
    std::vector<int> collected_tids;
    filter->collect(collected_tids);

    std::sort(expected_tids.begin(), expected_tids.end());
    std::sort(collected_tids.begin(), collected_tids.end());

    EXPECT_EQ(collected_tids.size(), expected_tids.size());
    for (size_t i = 0; i < expected_tids.size(); i++) {
        EXPECT_EQ(collected_tids[i], expected_tids[i]);
    }
}

TEST_F(ThreadFilterTest, ClearActiveDropsPreviousRecordingMembership) {
    int stale_slot = filter->registerThread(1111);
    int current_slot = filter->registerThread(2222);
    ASSERT_GE(stale_slot, 0);
    ASSERT_GE(current_slot, 0);

    filter->add(1111, stale_slot);
    filter->add(2222, current_slot);
    tracker->enterBlockedRun(filter.get(), stale_slot, OSThreadState::SLEEPING);
    WallClockBlockTracker::BlockState *stale = tracker->slotForId(stale_slot);
    ASSERT_NE(nullptr, stale);

    filter->clearActive();

    std::vector<int> collected_tids;
    filter->collect(collected_tids);
    EXPECT_TRUE(collected_tids.empty());
    EXPECT_FALSE(filter->accept(stale_slot));
    EXPECT_FALSE(filter->accept(current_slot));
    EXPECT_EQ(OSThreadState::UNKNOWN, stale->activeBlockState());

    filter->add(2222, current_slot);
    filter->collect(collected_tids);
    ASSERT_EQ(1u, collected_tids.size());
    EXPECT_EQ(2222, collected_tids[0]);
}

// Generation-token, saturation, snapshot and owned-block decision tests live in
// wallClockBlockTracker_ut.cpp - they exercise WallClockBlockTracker behavior
// rather than ThreadFilter identity.

class ThreadRegistryTest : public ::testing::Test {
protected:
    void SetUp() override {
        registry.init("", true);
        registry.setBlockTracker(&tracker);
    }

    ThreadFilter registry;
    WallClockBlockTracker tracker;
};

using RegistryOwner = std::unique_ptr<ProfiledThread, decltype(&ProfiledThread::deleteForTest)>;

static RegistryOwner registryOwner(int tid) {
    return RegistryOwner(ProfiledThread::forTid(tid), ProfiledThread::deleteForTest);
}

class ScopedRegistryToken {
    WallClockBlockTracker& _tracker;
    u64 _token;
public:
    ScopedRegistryToken(WallClockBlockTracker& tracker, u64 token) : _tracker(tracker), _token(token) {}
    ~ScopedRegistryToken() {
        if (_token != 0) {
            _tracker.exitBlockedRun(WallClockBlockTracker::tokenSlotId(_token),
                                    WallClockBlockTracker::tokenGeneration(_token));
        }
    }
    ScopedRegistryToken(const ScopedRegistryToken&) = delete;
    ScopedRegistryToken& operator=(const ScopedRegistryToken&) = delete;
    u64 token() const { return _token; }
};

class ScopedRegistryHook {
    ThreadFilter& _registry;
public:
    ScopedRegistryHook(ThreadFilter& registry, void (*hook)(void*), void* arg)
        : _registry(registry) { registry.setPostActiveCheckHookForTest(hook, arg); }
    ~ScopedRegistryHook() { _registry.setPostActiveCheckHookForTest(nullptr, nullptr); }
    ScopedRegistryHook(const ScopedRegistryHook&) = delete;
    ScopedRegistryHook& operator=(const ScopedRegistryHook&) = delete;
};

TEST_F(ThreadRegistryTest, UnfilteredTrackingSeparatesRegistrationFromContextWindow) {

    EXPECT_TRUE(registry.registryActive());
    EXPECT_TRUE(registry.unfilteredWallTrackingActive());
    EXPECT_FALSE(registry.enabled());

    int slot_id = registry.registerThread(1234);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = registry.slotForId(slot_id);
    ASSERT_NE(nullptr, slot);
    EXPECT_EQ(1234, slot->nativeTid());
    EXPECT_FALSE(slot->inContextWindow());
    EXPECT_EQ(slot, registry.lookupByTid(1234));

    std::vector<ThreadEntry> context;
    registry.collect(context);
    EXPECT_TRUE(context.empty());

    registry.add(1234, slot_id);
    registry.collect(context);
    ASSERT_EQ(1u, context.size());
    EXPECT_EQ(1234, context[0].tid);

    registry.remove(slot_id);
    EXPECT_FALSE(slot->inContextWindow());
    EXPECT_EQ(slot, registry.lookupByTid(1234));
    registry.collect(context);
    EXPECT_TRUE(context.empty());
}

TEST_F(ThreadRegistryTest, LookupThreadEntryDoesNotRegisterUnknownTid) {
    constexpr int tid = 3210;
    ThreadEntry entry{tid, -1, nullptr, 0, 0};

    EXPECT_FALSE(registry.lookupThreadEntry(entry, registry.recordingEpoch()));
    EXPECT_EQ(nullptr, entry.slot);
    EXPECT_EQ(nullptr, registry.lookupByTid(tid));

    int slot_id = registry.registerThread(tid);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = registry.slotForId(slot_id);
    ASSERT_NE(nullptr, slot);

    EXPECT_TRUE(registry.lookupThreadEntry(entry, registry.recordingEpoch()));
    EXPECT_EQ(slot, entry.slot);
    EXPECT_EQ(slot_id, entry.slot_id);
    EXPECT_EQ(slot->lifecycleGeneration(), entry.lifecycle_generation);
    EXPECT_EQ(slot->recordingEpoch(), entry.recording_epoch);
}

TEST_F(ThreadRegistryTest, RegisteringKnownTidReturnsExistingSlotWithoutMutation) {
    constexpr int tid = 4321;
    int slot_id = registry.registerThread(tid);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = registry.slotForId(slot_id);
    ASSERT_NE(nullptr, slot);

    u64 token = tracker.enterBlockedRun(&registry, slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0ULL, token);
    WallClockBlockTracker::BlockState* block_slot = tracker.slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);

    u64 lifecycle_generation = slot->lifecycleGeneration();
    EXPECT_EQ(slot_id, registry.registerThread(tid));
    EXPECT_EQ(slot, registry.lookupByTid(tid));
    EXPECT_EQ(lifecycle_generation, slot->lifecycleGeneration());
    EXPECT_EQ(OSThreadState::SLEEPING, block_slot->activeBlockState());
    EXPECT_EQ(BlockRunOwner::JAVA, block_slot->activeBlockOwner());
    EXPECT_TRUE(tracker.exitBlockedRun(
        slot_id, WallClockBlockTracker::tokenGeneration(token)));
}

TEST_F(ThreadRegistryTest, UnregisterByTidForUnknownTidIsNoOp) {
    constexpr int registered_tid = 1111;
    constexpr int unknown_tid = 2222;
    int slot_id = registry.registerThread(registered_tid);
    ASSERT_GE(slot_id, 0);

    registry.unregisterThreadByTid(unknown_tid);

    // The unrelated, already-registered slot must be untouched.
    EXPECT_NE(nullptr, registry.lookupByTid(registered_tid));
    EXPECT_EQ(nullptr, registry.lookupByTid(unknown_tid));
}

TEST_F(ThreadRegistryTest, UnregisterByTidFreesTheMatchingSlot) {
    constexpr int tid = 3333;
    int slot_id = registry.registerThread(tid);
    ASSERT_GE(slot_id, 0);
    ASSERT_NE(nullptr, registry.lookupByTid(tid));

    registry.unregisterThreadByTid(tid);

    EXPECT_EQ(nullptr, registry.lookupByTid(tid));
    // The freed slot must be available for reuse rather than leaked.
    int reused_slot_id = registry.registerThread(tid + 1);
    EXPECT_EQ(slot_id, reused_slot_id);
}

TEST_F(ThreadRegistryTest, LookupByTidPopulatesOutSlotId) {
    constexpr int tid = 4444;
    int slot_id = registry.registerThread(tid);
    ASSERT_GE(slot_id, 0);

    ThreadFilter::SlotID found_slot_id = -1;
    ThreadFilter::Slot* slot = registry.lookupByTid(tid, &found_slot_id);
    ASSERT_NE(nullptr, slot);
    EXPECT_EQ(slot_id, found_slot_id);

    found_slot_id = -1;
    EXPECT_EQ(nullptr, registry.lookupByTid(tid + 1, &found_slot_id));
    EXPECT_EQ(-1, found_slot_id);
}

// add() validates ownership against the slot's published tid. The two tests
// below cover another thread's slot and a slot retired during thread teardown.
TEST_F(ThreadRegistryTest, AddRejectsSlotOwnedByAnotherTid) {
    constexpr int tid = 5555;
    int slot_a = registry.registerThread(tid);
    int slot_b = registry.registerThread(tid + 1);
    ASSERT_GE(slot_a, 0);
    ASSERT_GE(slot_b, 0);
    ASSERT_NE(slot_a, slot_b);
    ThreadFilter::Slot* slot_b_ptr = registry.slotForId(slot_b);
    ASSERT_NE(nullptr, slot_b_ptr);
    u64 state_before = slot_b_ptr->rawContextWindowState();

    // A stale cached slot id must never let one thread write another
    // thread's context-window state.
    EXPECT_FALSE(registry.add(tid, slot_b));
    EXPECT_FALSE(slot_b_ptr->inContextWindow());
    EXPECT_EQ(state_before, slot_b_ptr->rawContextWindowState());
    EXPECT_EQ(registry.slotForId(slot_a), registry.lookupByTid(tid));
    EXPECT_EQ(slot_b_ptr, registry.lookupByTid(tid + 1));

    EXPECT_TRUE(registry.add(tid + 1, slot_b));
    EXPECT_TRUE(slot_b_ptr->inContextWindow());
}

TEST_F(ThreadRegistryTest, StaleAddAfterTeardownDoesNotResurrectSlot) {
    constexpr int stale_tid = 7001;
    constexpr int new_tid = 7002;
    int stale_slot = registry.registerThread(stale_tid);
    ASSERT_GE(stale_slot, 0);
    ThreadFilter::Slot* slot = registry.slotForId(stale_slot);
    ASSERT_NE(nullptr, slot);

    // Teardown retires the identity; a stale slot ID must not publish it again.
    registry.unregisterThread(stale_slot, stale_tid);
    ASSERT_EQ(-1, slot->nativeTid());

    // The allocator now considers the slot free: add() must not re-publish
    // the stale tid into it.
    EXPECT_FALSE(registry.add(stale_tid, stale_slot));
    EXPECT_EQ(-1, slot->nativeTid());
    EXPECT_EQ(nullptr, registry.lookupByTid(stale_tid));
    EXPECT_FALSE(slot->inContextWindow());

    // Once the slot is handed to another thread, the stale owner still must
    // not mark it in-context.
    int reassigned = registry.registerThread(new_tid);
    ASSERT_EQ(stale_slot, reassigned);
    EXPECT_FALSE(registry.add(stale_tid, stale_slot));
    EXPECT_EQ(new_tid, slot->nativeTid());
    EXPECT_FALSE(slot->inContextWindow());
    EXPECT_EQ(nullptr, registry.lookupByTid(stale_tid));

    // The stale thread re-registers into a slot of its own.
    int fresh = registry.registerThread(stale_tid);
    ASSERT_GE(fresh, 0);
    EXPECT_NE(stale_slot, fresh);
    EXPECT_TRUE(registry.add(stale_tid, fresh));
}

TEST_F(ThreadRegistryTest, RegisterThreadRejectsNegativeTid) {
    EXPECT_EQ(-1, registry.registerThread(-1));
    EXPECT_FALSE(registry.add(-1, 0));
}

TEST_F(ThreadRegistryTest, ConcurrentSameTidRegistrationConvergesOnOneSlot) {
    constexpr int thread_count = 32;
    constexpr int tid = 8765;
    std::atomic<int> ready{0};
    std::atomic<bool> start{false};
    std::vector<int> slots(thread_count, -1);
    std::vector<std::thread> threads;
    threads.reserve(thread_count);

    for (int i = 0; i < thread_count; ++i) {
        threads.emplace_back([&, i] {
            ready.fetch_add(1, std::memory_order_release);
            while (!start.load(std::memory_order_acquire)) {
                std::this_thread::yield();
            }
            slots[i] = registry.registerThread(tid);
        });
    }

    while (ready.load(std::memory_order_acquire) != thread_count) {
        std::this_thread::yield();
    }
    start.store(true, std::memory_order_release);
    for (std::thread& thread : threads) {
        thread.join();
    }

    ASSERT_GE(slots[0], 0);
    for (int slot_id : slots) {
        EXPECT_EQ(slots[0], slot_id);
    }
    ThreadFilter::Slot* slot = registry.slotForId(slots[0]);
    ASSERT_NE(nullptr, slot);
    EXPECT_EQ(tid, slot->nativeTid());
    EXPECT_EQ(slot, registry.lookupByTid(tid));
}

TEST_F(ThreadRegistryTest, ContextWindowTransitionsAreIdempotent) {
    int slot_id = registry.registerThread(5678);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = registry.slotForId(slot_id);
    ASSERT_NE(nullptr, slot);

    u64 initial_epoch = slot->contextWindowEpoch();
    registry.add(5678, slot_id);
    EXPECT_TRUE(slot->inContextWindow());
    EXPECT_EQ(initial_epoch + 1, slot->contextWindowEpoch());

    registry.add(5678, slot_id);
    EXPECT_EQ(initial_epoch + 1, slot->contextWindowEpoch());

    registry.remove(slot_id);
    EXPECT_FALSE(slot->inContextWindow());
    EXPECT_EQ(initial_epoch + 2, slot->contextWindowEpoch());

    registry.remove(slot_id);
    EXPECT_EQ(initial_epoch + 2, slot->contextWindowEpoch());
}

TEST_F(ThreadRegistryTest, SlotReuseChangesLifecycleGenerationAndTidMapping) {
    int slot_id = registry.registerThread(1111);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = registry.slotForId(slot_id);
    ASSERT_NE(nullptr, slot);
    u64 first_generation = slot->lifecycleGeneration();

    registry.unregisterThread(slot_id);
    EXPECT_EQ(nullptr, registry.lookupByTid(1111));

    int reused_id = registry.registerThread(2222);
    ASSERT_EQ(slot_id, reused_id);
    EXPECT_GT(slot->lifecycleGeneration(), first_generation);
    EXPECT_EQ(nullptr, registry.lookupByTid(1111));
    EXPECT_EQ(slot, registry.lookupByTid(2222));
}

TEST_F(ThreadRegistryTest, ContextTransitionInvalidatesOwnedRunSuppression) {
    int slot_id = registry.registerThread(3333);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = registry.slotForId(slot_id);
    ASSERT_NE(nullptr, slot);

    u64 token = tracker.enterBlockedRun(&registry, slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0u, token);
    WallClockBlockTracker::BlockState* block_slot = tracker.slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    EXPECT_TRUE(block_slot->activeBlockRemainedOutsideContextWindow(slot));

    registry.add(3333, slot_id);
    registry.remove(slot_id);
    EXPECT_FALSE(block_slot->activeBlockRemainedOutsideContextWindow(slot));

    ThreadEntry entry{3333, slot_id, slot, slot->lifecycleGeneration(),
                      slot->recordingEpoch()};
    EXPECT_FALSE(tracker.isOwnedBlockSuppressionCandidate(&registry, entry));
}

TEST_F(ThreadRegistryTest, UnfilteredSuppressionValidatesIdentityAndLifecycle) {
    int slot_id = registry.registerThread(4444);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = registry.slotForId(slot_id);
    ASSERT_NE(nullptr, slot);

    u64 token = tracker.enterBlockedRun(&registry, slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0u, token);
    WallClockBlockTracker::BlockState* block_slot = tracker.slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    block_slot->markBlockGenerationSampled(WallClockBlockTracker::tokenGeneration(token));
    ThreadEntry entry{4444, slot_id, slot, slot->lifecycleGeneration(),
                      slot->recordingEpoch()};
    EXPECT_TRUE(tracker.isOwnedBlockSuppressionCandidate(&registry, entry));

    ThreadEntry wrong_tid{4445, slot_id, slot, entry.lifecycle_generation,
                          entry.recording_epoch};
    EXPECT_FALSE(tracker.isOwnedBlockSuppressionCandidate(&registry, wrong_tid));
    ThreadEntry stale_generation{4444, slot_id, slot, entry.lifecycle_generation + 1,
                                 entry.recording_epoch};
    EXPECT_FALSE(tracker.isOwnedBlockSuppressionCandidate(&registry, stale_generation));

    EXPECT_TRUE(tracker.exitBlockedRun(
        slot_id, WallClockBlockTracker::tokenGeneration(token)));
    EXPECT_FALSE(tracker.isOwnedBlockSuppressionCandidate(&registry, entry));
}

TEST_F(ThreadRegistryTest, ContextFilteredSuppressionRemainsDisabled) {
    registry.init("0");
    int slot_id = registry.registerThread(5555);
    ASSERT_GE(slot_id, 0);
    registry.add(5555, slot_id);
    ThreadFilter::Slot* slot = registry.slotForId(slot_id);
    ASSERT_NE(nullptr, slot);

    u64 token = tracker.enterBlockedRun(&registry, slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0u, token);
    WallClockBlockTracker::BlockState* block_slot = tracker.slotForId(slot_id);
    ASSERT_NE(nullptr, block_slot);
    ThreadEntry entry{5555, slot_id, slot, slot->lifecycleGeneration(),
                      slot->recordingEpoch()};
    EXPECT_FALSE(tracker.isOwnedBlockSuppressionCandidate(&registry, entry));
}

TEST_F(ThreadRegistryTest, ConcurrentTidReuseInvalidatesSuppressionSnapshot) {
    constexpr int tid = 5601;
    int slot_id = registry.registerThread(tid);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = registry.slotForId(slot_id);
    ASSERT_NE(nullptr, slot);
    u64 token = tracker.enterBlockedRun(&registry, slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0u, token);
    tracker.slotForId(slot_id)->markBlockGenerationSampled(
        WallClockBlockTracker::tokenGeneration(token));
    ThreadEntry stale{tid, slot_id, slot, slot->lifecycleGeneration(),
                      slot->recordingEpoch()};

    struct SnapshotPause {
        std::atomic<bool> reached{false};
        std::atomic<bool> resume{false};
    } pause;
    tracker.setSuppressionSnapshotHookForTest(
        [](void* raw) {
            SnapshotPause* pause = static_cast<SnapshotPause*>(raw);
            pause->reached.store(true, std::memory_order_release);
            while (!pause->resume.load(std::memory_order_acquire)) {
                std::this_thread::yield();
            }
        },
        &pause);

    std::atomic<bool> suppressed{true};
    std::thread reader([&] {
        suppressed.store(tracker.isOwnedBlockSuppressionCandidate(&registry, stale),
                         std::memory_order_release);
    });
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!pause.reached.load(std::memory_order_acquire) &&
           std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
    }
    if (!pause.reached.load(std::memory_order_acquire)) {
        pause.resume.store(true, std::memory_order_release);
        reader.join();
        tracker.setSuppressionSnapshotHookForTest(nullptr, nullptr);
        GTEST_FAIL() << "Suppression reader did not reach the snapshot barrier";
    }

    registry.unregisterThread(slot_id, tid);
    int reused_id = registry.registerThread(tid);
    ThreadFilter::Slot* reused = registry.slotForId(reused_id);
    u64 new_token = tracker.enterBlockedRun(&registry, reused_id, OSThreadState::SLEEPING);

    pause.resume.store(true, std::memory_order_release);
    reader.join();
    tracker.setSuppressionSnapshotHookForTest(nullptr, nullptr);

    ASSERT_EQ(slot_id, reused_id);
    ASSERT_NE(nullptr, reused);
    ASSERT_NE(0u, new_token);
    EXPECT_FALSE(suppressed.load(std::memory_order_acquire));
}

TEST_F(ThreadRegistryTest, TidIndexRemainsReusableAcrossLongThreadChurn) {
    for (int tid = 1; tid <= ThreadFilter::kTidIndexSize * 3; ++tid) {
        int slot_id = registry.registerThread(tid);
        ASSERT_GE(slot_id, 0) << "tid=" << tid;
        ThreadFilter::Slot* slot = registry.slotForId(slot_id);
        ASSERT_EQ(slot, registry.lookupByTid(tid));
        registry.unregisterThread(slot_id);
        ASSERT_EQ(nullptr, registry.lookupByTid(tid));
    }
}

// The odd multiplicative hash maps tids 1..kTidIndexSize onto every home bucket.
// Construct adversarial probe paths without depending on the hash multiplier.
static std::array<int, ThreadFilter::kTidIndexSize> tidsByIndexBucket() {
    std::array<int, ThreadFilter::kTidIndexSize> tids{};
    for (int tid = 1; tid <= ThreadFilter::kTidIndexSize; ++tid) {
        tids[ThreadFilter::tidIndexBucketForTest(tid)] = tid;
    }
    return tids;
}

TEST_F(ThreadRegistryTest, WallPrecheckBoundsRealWrappedCollisionChain) {
    auto counter_names = Counters::describeCounters();
    ASSERT_LT(static_cast<size_t>(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED), counter_names.size());
    EXPECT_STREQ("wc_precheck_registry_probe_exhausted",
                 counter_names[WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED]);
    auto tids = tidsByIndexBucket();
    int base = tids[ThreadFilter::kTidIndexSize - 2];
    int last_slot = -1;
    for (int i = 0; i < 513; ++i) {
        last_slot = registry.registerThread(base + i * ThreadFilter::kTidIndexSize);
        ASSERT_GE(last_slot, 0);
    }
    int last_tid = base + 512 * ThreadFilter::kTidIndexSize;
    ASSERT_EQ(registry.slotForId(last_slot), registry.lookupByTid(last_tid));
    unsigned probes = registry.tidIndexProbesForTest();
    long long exhausted = Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED);
    ThreadFilter::SlotID found = last_slot;
    EXPECT_EQ(nullptr, registry.lookupForWallPrecheck(last_tid, registry.recordingEpoch(), &found));
    EXPECT_EQ(-1, found);
    EXPECT_EQ(256u, registry.tidIndexProbesForTest() - probes);
    EXPECT_EQ(exhausted + 1, Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED));

    probes = registry.tidIndexProbesForTest();
    EXPECT_EQ(registry.slotForId(last_slot), registry.lookupByTid(last_tid, registry.recordingEpoch()));
    EXPECT_EQ(513u, registry.tidIndexProbesForTest() - probes);
    EXPECT_EQ(last_slot, registry.registerThread(last_tid));
    registry.unregisterThreadByTid(last_tid);
    EXPECT_EQ(nullptr, registry.lookupByTid(last_tid));
    EXPECT_NE(nullptr, registry.lookupByTid(base + 511 * ThreadFilter::kTidIndexSize));
    EXPECT_EQ(exhausted + 1, Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED));
}

TEST_F(ThreadRegistryTest, WallPrecheckIncludesFinalBudgetBucketAndCountsTombstones) {
    auto tids = tidsByIndexBucket();
    int base = tids[ThreadFilter::kTidIndexSize - 2];
    std::array<int, 257> slots{};
    for (int i = 0; i < 257; ++i) {
        slots[i] = registry.registerThread(base + i * ThreadFilter::kTidIndexSize);
        ASSERT_GE(slots[i], 0);
    }
    long long exhausted = Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED);
    for (int position : {1, 255, 256, 257}) {
        unsigned probes = registry.tidIndexProbesForTest();
        ThreadFilter::SlotID found = 99;
        int tid = base + (position - 1) * ThreadFilter::kTidIndexSize;
        auto* slot = registry.lookupForWallPrecheck(tid, registry.recordingEpoch(), &found);
        EXPECT_EQ(position <= 256 ? registry.slotForId(slots[position - 1]) : nullptr, slot);
        EXPECT_EQ(position <= 256 ? slots[position - 1] : -1, found);
        EXPECT_EQ(static_cast<unsigned>(std::min(position, 256)),
                  registry.tidIndexProbesForTest() - probes);
    }
    EXPECT_EQ(exhausted + 1, Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED));
    for (int i = 0; i < 255; ++i) registry.unregisterThread(slots[i]);
    ASSERT_EQ(-1, registry.tidIndexEntryForTest(ThreadFilter::kTidIndexSize - 2));
    unsigned probes = registry.tidIndexProbesForTest();
    EXPECT_EQ(registry.slotForId(slots[255]), registry.lookupForWallPrecheck(
        base + 255 * ThreadFilter::kTidIndexSize, registry.recordingEpoch()));
    EXPECT_EQ(256u, registry.tidIndexProbesForTest() - probes);
    probes = registry.tidIndexProbesForTest();
    EXPECT_EQ(nullptr, registry.lookupForWallPrecheck(
        base + 256 * ThreadFilter::kTidIndexSize, registry.recordingEpoch()));
    EXPECT_EQ(256u, registry.tidIndexProbesForTest() - probes);
    EXPECT_EQ(exhausted + 2, Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED));
    probes = registry.tidIndexProbesForTest();
    EXPECT_EQ(nullptr, registry.lookupForWallPrecheck(
        base + 300 * ThreadFilter::kTidIndexSize, registry.recordingEpoch()));
    EXPECT_EQ(256u, registry.tidIndexProbesForTest() - probes);
    EXPECT_EQ(exhausted + 3, Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED));
}

TEST_F(ThreadRegistryTest, WallPrecheckEmptyFinalBucketIsNotExhaustion) {
    auto tids = tidsByIndexBucket();
    int base = tids.back();
    for (int i = 0; i < 255; ++i) {
        ASSERT_GE(registry.registerThread(base + i * ThreadFilter::kTidIndexSize), 0);
    }
    unsigned probes = registry.tidIndexProbesForTest();
    long long exhausted = Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED);
    ThreadFilter::SlotID found = 99;
    EXPECT_EQ(nullptr, registry.lookupForWallPrecheck(
        base + 255 * ThreadFilter::kTidIndexSize, registry.recordingEpoch(), &found));
    EXPECT_EQ(-1, found);
    EXPECT_EQ(256u, registry.tidIndexProbesForTest() - probes);
    EXPECT_EQ(exhausted, Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED));
}

TEST_F(ThreadRegistryTest, WallPrecheckRejectsAbsentIndexInvalidTidAndEpochWithoutExhaustion) {
    ThreadFilter inactive;
    unsigned probes = inactive.tidIndexProbesForTest();
    long long exhausted = Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED);
    ThreadFilter::SlotID found = 99;
    EXPECT_EQ(nullptr, inactive.lookupForWallPrecheck(123, 1, &found));
    EXPECT_EQ(-1, found);
    EXPECT_EQ(probes, inactive.tidIndexProbesForTest());
    inactive.init("", true);
    probes = inactive.tidIndexProbesForTest();
    EXPECT_EQ(nullptr, inactive.lookupForWallPrecheck(-1, inactive.recordingEpoch(), &found));
    EXPECT_EQ(-1, found);
    EXPECT_EQ(probes, inactive.tidIndexProbesForTest());
    found = 99;
    EXPECT_EQ(nullptr, inactive.lookupForWallPrecheck(123, 0, &found));
    EXPECT_EQ(-1, found);
    EXPECT_EQ(probes, inactive.tidIndexProbesForTest());
    found = 99;
    EXPECT_EQ(nullptr, inactive.lookupForWallPrecheck(123, inactive.recordingEpoch() + 1, &found));
    EXPECT_EQ(-1, found);
    EXPECT_EQ(probes, inactive.tidIndexProbesForTest());
    found = 99;
    EXPECT_EQ(nullptr, inactive.lookupForWallPrecheck(123, inactive.recordingEpoch(), &found));
    EXPECT_EQ(-1, found);
    EXPECT_EQ(probes + 1, inactive.tidIndexProbesForTest());
    EXPECT_EQ(exhausted, Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED));
}

TEST_F(ThreadRegistryTest, WallPrecheckPreservesLazyRecordingRefresh) {
    constexpr int tid = 12345;
    int slot_id = registry.registerThread(tid);
    ASSERT_GE(slot_id, 0);
    auto epoch = registry.recordingEpoch();
    ASSERT_NE(nullptr, registry.lookupForWallPrecheck(tid, epoch));
    registry.deactivateRecording();
    registry.init("", true);
    ASSERT_NE(epoch, registry.recordingEpoch());
    unsigned probes = registry.tidIndexProbesForTest();
    long long exhausted = Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED);
    ThreadFilter::SlotID found = 99;
    EXPECT_EQ(nullptr, registry.lookupForWallPrecheck(tid, epoch, &found));
    EXPECT_EQ(-1, found);
    EXPECT_EQ(probes, registry.tidIndexProbesForTest());
    found = 99;
    EXPECT_EQ(nullptr, registry.lookupForWallPrecheck(tid, registry.recordingEpoch(), &found));
    EXPECT_EQ(-1, found);
    EXPECT_EQ(probes + 1, registry.tidIndexProbesForTest());
    EXPECT_EQ(slot_id, registry.registerThread(tid));
    EXPECT_EQ(registry.slotForId(slot_id),
              registry.lookupForWallPrecheck(tid, registry.recordingEpoch(), &found));
    EXPECT_EQ(slot_id, found);
    EXPECT_EQ(exhausted, Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED));
}

static int emptyIndexBuckets(const ThreadFilter& registry) {
    int empty = 0;
    for (int bucket = 0; bucket < ThreadFilter::kTidIndexSize; ++bucket) {
        empty += registry.tidIndexEntryForTest(bucket) == 0;
    }
    return empty;
}

TEST_F(ThreadRegistryTest, AdjacentHomeBucketsDoNotRequireTombstones) {
    auto tids = tidsByIndexBucket();
    int first = registry.registerThread(tids[0]);
    int second = registry.registerThread(tids[1]);
    ASSERT_GE(first, 0);
    ASSERT_GE(second, 0);

    registry.unregisterThread(first, tids[0]);
    EXPECT_EQ(0, registry.tidIndexEntryForTest(0));
    EXPECT_EQ(registry.slotForId(second), registry.lookupByTid(tids[1]));
    EXPECT_EQ(second + 1, registry.tidIndexEntryForTest(1));

    registry.unregisterThreadByTid(tids[1]);
    EXPECT_EQ(ThreadFilter::kTidIndexSize, emptyIndexBuckets(registry));
}

TEST_F(ThreadRegistryTest, WrappedCollisionChainRetainsOnlyRequiredTombstones) {
    auto tids = tidsByIndexBucket();
    constexpr int home = ThreadFilter::kTidIndexSize - 2;
    std::array<int, 4> slots{};
    for (int i = 0; i < 4; ++i) {
        slots[i] = registry.registerThread(tids[home] + i * ThreadFilter::kTidIndexSize);
        ASSERT_GE(slots[i], 0);
    }
    // Keep the bucket after the chain occupied with an unrelated home entry.
    int neighbor = registry.registerThread(tids[2]);
    ASSERT_GE(neighbor, 0);

    registry.unregisterThread(slots[1]);
    EXPECT_EQ(-1, registry.tidIndexEntryForTest(ThreadFilter::kTidIndexSize - 1));
    EXPECT_EQ(registry.slotForId(slots[2]),
              registry.lookupByTid(tids[home] + 2 * ThreadFilter::kTidIndexSize));
    EXPECT_EQ(slots[2] + 1, registry.tidIndexEntryForTest(0));

    registry.unregisterThread(slots[3]);
    EXPECT_EQ(0, registry.tidIndexEntryForTest(1));
    registry.unregisterThread(slots[0]);
    EXPECT_EQ(-1, registry.tidIndexEntryForTest(home));

    registry.unregisterThreadByTid(tids[home] + 2 * ThreadFilter::kTidIndexSize);
    EXPECT_EQ(nullptr, registry.lookupByTid(tids[home] + 2 * ThreadFilter::kTidIndexSize));
    EXPECT_EQ(ThreadFilter::kTidIndexSize - 1, emptyIndexBuckets(registry));
    EXPECT_EQ(neighbor + 1, registry.tidIndexEntryForTest(2));
    registry.unregisterThread(neighbor);
    EXPECT_EQ(ThreadFilter::kTidIndexSize, emptyIndexBuckets(registry));
}

TEST_F(ThreadRegistryTest, ReusedTombstoneAndDuplicateRegistrationPreserveProbePaths) {
    auto tids = tidsByIndexBucket();
    int first = registry.registerThread(tids[0]);
    int second_tid = tids[0] + ThreadFilter::kTidIndexSize;
    int second = registry.registerThread(second_tid);
    ASSERT_GE(first, 0);
    ASSERT_GE(second, 0);
    registry.unregisterThread(first);
    ASSERT_EQ(-1, registry.tidIndexEntryForTest(0));

    int replacement = registry.registerThread(tids[0] + 2 * ThreadFilter::kTidIndexSize);
    ASSERT_GE(replacement, 0);
    EXPECT_EQ(replacement + 1, registry.tidIndexEntryForTest(0));
    for (int repeat = 0; repeat < 4; ++repeat) {
        EXPECT_EQ(second, registry.registerThread(second_tid));
    }
    registry.unregisterThread(replacement);
    EXPECT_EQ(-1, registry.tidIndexEntryForTest(0));
    EXPECT_EQ(registry.slotForId(second), registry.lookupByTid(second_tid));
    registry.unregisterThreadByTid(second_tid);
    EXPECT_EQ(ThreadFilter::kTidIndexSize, emptyIndexBuckets(registry));
}

TEST_F(ThreadRegistryTest, TwoLiveOwnersCannotSaturateIndexWithDeletedHistory) {
    auto tids = tidsByIndexBucket();
    int previous = -1;
    for (int recording = 0; recording < 2; ++recording) {
        for (int bucket = 0; bucket < ThreadFilter::kTidIndexSize; ++bucket) {
            int current = registry.registerThread(tids[bucket]);
            ASSERT_GE(current, 0);
            if (previous >= 0) registry.unregisterThread(previous);
            previous = current;
        }
        // Retain the final owner across restart; index metadata must remain valid.
        registry.deactivateRecording();
        registry.init("", true);
        EXPECT_EQ(registry.slotForId(previous), registry.lookupByTid(tids.back()));
    }
    registry.unregisterThread(previous);
    EXPECT_EQ(ThreadFilter::kTidIndexSize, emptyIndexBuckets(registry));
    EXPECT_EQ(nullptr, registry.lookupByTid(1000000));
}

TEST_F(ThreadRegistryTest, FullCollisionChainReclaimsPathsAfterLastDependentExits) {
    auto tids = tidsByIndexBucket();
    int base = tids.back();
    std::array<int, ThreadFilter::kMaxThreads> slots{};
    for (int i = 0; i < ThreadFilter::kMaxThreads; ++i) {
        slots[i] = registry.registerThread(base + i * ThreadFilter::kTidIndexSize);
        ASSERT_GE(slots[i], 0);
    }
    int last_tid = base + (ThreadFilter::kMaxThreads - 1) * ThreadFilter::kTidIndexSize;
    for (int i = 0; i < ThreadFilter::kMaxThreads - 1; ++i) {
        registry.unregisterThread(slots[i]);
        ASSERT_EQ(registry.slotForId(slots.back()), registry.lookupByTid(last_tid));
    }
    // Only the last owner remains, but every preceding bucket is still needed
    // to reach it. Its removal must reclaim the entire wrapped probe path.
    EXPECT_EQ(ThreadFilter::kTidIndexSize - ThreadFilter::kMaxThreads,
              emptyIndexBuckets(registry));
    registry.unregisterThreadByTid(last_tid);
    EXPECT_EQ(ThreadFilter::kTidIndexSize, emptyIndexBuckets(registry));
}

TEST_F(ThreadRegistryTest, CollisionChurnMatchesLiveOwnersAcrossRecordingRestarts) {
    auto tids = tidsByIndexBucket();
    std::mt19937 random(663);
    std::vector<std::pair<int, int>> live;
    for (int operation = 0; operation < 10000; ++operation) {
        if (!live.empty() && (live.size() == 32 || (random() & 1) != 0)) {
            size_t selected = random() % live.size();
            registry.unregisterThreadByTid(live[selected].first);
            EXPECT_EQ(nullptr, registry.lookupByTid(live[selected].first));
            live.erase(live.begin() + selected);
        } else {
            // Concentrate home buckets around the wrap boundary and force collisions.
            int bucket = (ThreadFilter::kTidIndexSize - 4 + random() % 8) &
                         ThreadFilter::kTidIndexMask;
            int tid = tids[bucket] + (random() % 64) * ThreadFilter::kTidIndexSize;
            int slot_id = registry.registerThread(tid);
            ASSERT_GE(slot_id, 0);
            auto existing = std::find_if(live.begin(), live.end(),
                                        [tid](const auto& owner) { return owner.first == tid; });
            if (existing == live.end()) {
                live.push_back({tid, slot_id});
            } else {
                EXPECT_EQ(existing->second, slot_id);
            }
        }
        if (operation % 127 == 0) {
            registry.deactivateRecording();
            registry.init("", true);
        }
        for (const auto& owner : live) {
            EXPECT_EQ(registry.slotForId(owner.second), registry.lookupByTid(owner.first));
        }
    }
    for (const auto& owner : live) registry.unregisterThreadByTid(owner.first);
    EXPECT_EQ(ThreadFilter::kTidIndexSize, emptyIndexBuckets(registry));
}

TEST_F(ThreadRegistryTest, ConcurrentChurnDoesNotHideStableDisplacedOwner) {
    auto tids = tidsByIndexBucket();
    int base = tids.back();
    int first = registry.registerThread(base);
    int stable_tid = base + ThreadFilter::kTidIndexSize;
    int stable = registry.registerThread(stable_tid);
    ASSERT_GE(first, 0);
    ASSERT_GE(stable, 0);
    registry.unregisterThread(first);

    std::atomic<bool> stop{false};
    std::atomic<unsigned> reads{0};
    std::atomic<unsigned> misses{0};
    std::thread reader([&] {
        while (!stop.load(std::memory_order_acquire)) {
            if (registry.lookupByTid(stable_tid) != registry.slotForId(stable)) {
                misses.fetch_add(1, std::memory_order_relaxed);
            }
            reads.fetch_add(1, std::memory_order_release);
        }
    });
    while (reads.load(std::memory_order_acquire) == 0) std::this_thread::yield();
    for (int iteration = 0; iteration < 4000; ++iteration) {
        int tid = base + (2 + iteration % 32) * ThreadFilter::kTidIndexSize;
        int slot_id = registry.registerThread(tid);
        // Always join the reader, including when registration unexpectedly fails.
        EXPECT_GE(slot_id, 0);
        if (slot_id >= 0) registry.unregisterThread(slot_id, tid);
    }
    stop.store(true, std::memory_order_release);
    reader.join();
    EXPECT_EQ(0u, misses.load());
    registry.unregisterThreadByTid(stable_tid);
    EXPECT_EQ(ThreadFilter::kTidIndexSize, emptyIndexBuckets(registry));
}

TEST_F(ThreadRegistryTest, ConfigurationSeparatesFilterAndUnfilteredTracking) {
    registry.init("0", false);
    EXPECT_TRUE(registry.enabled());
    EXPECT_TRUE(registry.registryActive());
    EXPECT_FALSE(registry.unfilteredWallTrackingActive());

    registry.init("", false);
    EXPECT_FALSE(registry.enabled());
    EXPECT_FALSE(registry.registryActive());
    EXPECT_FALSE(registry.unfilteredWallTrackingActive());

    registry.init("", true);
    EXPECT_FALSE(registry.enabled());
    EXPECT_TRUE(registry.registryActive());
    EXPECT_TRUE(registry.unfilteredWallTrackingActive());
}

TEST_F(ThreadRegistryTest, NewUnfilteredRecordingRetainsIdentityAndRefreshesPayload) {
    constexpr int tid = 6101;
    int slot_id = registry.registerThread(tid);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = registry.slotForId(slot_id);
    ASSERT_NE(nullptr, slot);
    u64 first_lifecycle_generation = slot->lifecycleGeneration();
    ThreadFilter::RecordingEpoch first_epoch = registry.recordingEpoch();
    ASSERT_NE(0u, first_epoch);
    EXPECT_EQ(slot, registry.lookupByTid(tid, first_epoch));

    u64 token = tracker.enterBlockedRun(&registry, slot_id, OSThreadState::SLEEPING);
    ASSERT_NE(0u, token);
    tracker.slotForId(slot_id)->markBlockGenerationSampled(
        WallClockBlockTracker::tokenGeneration(token));
    ThreadEntry stale{tid, slot_id, slot, slot->lifecycleGeneration(),
                      slot->recordingEpoch()};
    ASSERT_TRUE(tracker.isOwnedBlockSuppressionCandidate(&registry, stale));

    registry.init("", true);
    ThreadFilter::RecordingEpoch second_epoch = registry.recordingEpoch();
    ASSERT_NE(first_epoch, second_epoch);
    EXPECT_EQ(nullptr, registry.lookupByTid(tid, first_epoch));
    EXPECT_EQ(nullptr, registry.lookupByTid(tid, second_epoch));
    EXPECT_EQ(slot, registry.lookupByTid(tid));
    EXPECT_EQ(tid, slot->nativeTid());
    EXPECT_EQ(first_lifecycle_generation, slot->lifecycleGeneration());
    EXPECT_EQ(nullptr, registry.activeSlotForId(slot_id, tid));
    EXPECT_FALSE(tracker.isOwnedBlockSuppressionCandidate(&registry, stale));

    EXPECT_EQ(slot_id, registry.registerThread(tid));
    EXPECT_EQ(slot, registry.lookupByTid(tid, second_epoch));
    WallClockBlockTracker::BlockState* block_slot = tracker.slotForId(slot_id);
    EXPECT_EQ(0ULL, block_slot->sampledBlockGeneration());
    EXPECT_EQ(OSThreadState::UNKNOWN, block_slot->activeBlockState());
    EXPECT_EQ(BlockRunOwner::NONE, block_slot->activeBlockOwner());
}

TEST_F(ThreadRegistryTest, NewUnfilteredRecordingRetainsLiveOwnersAtFullCapacity) {
    for (int i = 0; i < ThreadFilter::kMaxThreads; ++i) {
        ASSERT_GE(registry.registerThread(10000 + i), 0) << "tid index=" << i;
    }
    ASSERT_EQ(-1, registry.registerThread(20000));

    registry.init("", true);

    ThreadFilter::Slot* retained = registry.lookupByTid(10000);
    ASSERT_NE(nullptr, retained);
    EXPECT_EQ(nullptr, registry.activeSlotForId(0, 10000));
    EXPECT_EQ(-1, registry.registerThread(30000));

    // Known owners can still refresh while full; an idle live owner keeps its
    // capacity until teardown, even if it has not opted into this recording.
    for (int i = 0; i < ThreadFilter::kMaxThreads; ++i) {
        ASSERT_EQ(i, registry.registerThread(10000 + i)) << "tid index=" << i;
    }
    EXPECT_EQ(retained, registry.lookupByTid(10000, registry.recordingEpoch()));
    EXPECT_EQ(-1, registry.registerThread(30000));

    registry.deactivateRecording();
    registry.unregisterThreadByTid(10000);
    EXPECT_EQ(nullptr, registry.lookupByTid(10000));
    registry.init("", true);
    EXPECT_EQ(0, registry.registerThread(30000));
    EXPECT_EQ(-1, registry.registerThread(30001));
}

TEST_F(ThreadRegistryTest, ExpectedTidProtectsReusedSlotDuringTeardown) {
    int slot_id = registry.registerThread(6105);
    ASSERT_GE(slot_id, 0);
    registry.unregisterThread(slot_id, 9999);
    EXPECT_NE(nullptr, registry.lookupByTid(6105));

    registry.unregisterThread(slot_id, 6105);
    EXPECT_EQ(nullptr, registry.lookupByTid(6105));
}

TEST_F(ThreadRegistryTest, TeardownResolvesExpectedTidDespiteStaleCachedSlot) {
    constexpr int retained_tid = 6201;
    int retained = registry.registerThread(retained_tid);
    ASSERT_GE(retained, 0);
    for (int cached : {-1, ThreadFilter::kMaxThreads, retained}) {
        constexpr int exiting_tid = 6202;
        int exiting = registry.registerThread(exiting_tid);
        ASSERT_GE(exiting, 0);
        ASSERT_NE(retained, exiting);
        registry.unregisterThread(cached, exiting_tid);
        EXPECT_EQ(nullptr, registry.lookupByTid(exiting_tid));
        EXPECT_EQ(registry.slotForId(retained), registry.lookupByTid(retained_tid));
    }
}

TEST_F(ThreadRegistryTest, DeactivationMakesSlotsIneligibleWithoutClearingStorage) {
    constexpr int tid = 6106;
    int slot_id = registry.registerThread(tid);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::Slot* slot = registry.slotForId(slot_id);
    ASSERT_NE(nullptr, slot);
    ThreadFilter::RecordingEpoch epoch = registry.recordingEpoch();

    registry.deactivateRecording();
    EXPECT_FALSE(registry.registryActive());
    EXPECT_FALSE(registry.unfilteredWallTrackingActive());
    EXPECT_EQ(0u, registry.recordingEpoch());
    EXPECT_EQ(nullptr, registry.lookupByTid(tid, epoch));
    EXPECT_EQ(slot, registry.lookupByTid(tid));
    EXPECT_EQ(-1, registry.registerThread(7777));
}

TEST_F(ThreadRegistryTest, RegisterThreadRechecksActiveAfterLockAcquired) {
    // Simulates a concurrent deactivateRecording() landing in the window
    // between registerThread()'s pre-lock _registry_active check and its
    // acquisition of _registry_lock.
    registry.setPostActiveCheckHookForTest(
        [](void* arg) { static_cast<ThreadFilter*>(arg)->deactivateRecording(); },
        &registry);
    int slot_id = registry.registerThread(8888);
    registry.setPostActiveCheckHookForTest(nullptr, nullptr);

    EXPECT_EQ(-1, slot_id);
}

// Counts registerThread() calls that reach _registry_lock acquisition.
static void countLockAttempt(void* arg) {
    static_cast<std::atomic<int>*>(arg)->fetch_add(1, std::memory_order_relaxed);
}

static void fillRegistry(ThreadFilter& registry, int first_tid, std::vector<int>* slot_ids = nullptr) {
    for (int i = 0; i < ThreadFilter::kMaxThreads; ++i) {
        int slot_id = registry.registerThread(first_tid + i);
        ASSERT_GE(slot_id, 0) << "tid index=" << i;
        if (slot_ids != nullptr) {
            slot_ids->push_back(slot_id);
        }
    }
}

TEST(ThreadFilterRetirementTest, TlsDestructionDoesNotWaitForRegistryMutex) {
    auto& registry = *Profiler::instance()->threadFilter();
    registry.init("", true);
    struct Deactivate {
        ThreadFilter& registry;
        ~Deactivate() { registry.deactivateRecording(); }
    } deactivate{registry};
    std::promise<int> registered;
    std::promise<void> exit;
    auto exit_signal = exit.get_future();
    std::thread owner([&] {
        auto* current = ProfiledThread::initCurrentThreadSignalSafe();
        if (current == nullptr || registry.ensureOwnerSlot(*current) < 0) {
            registered.set_value(-1);
            return;
        }
        registered.set_value(current->tid());
        exit_signal.wait();
        // The pthread-key destructor, not an explicit release, retires this TLS.
    });
    auto joined = std::async(std::launch::async, [&] { owner.join(); });
    const int tid = registered.get_future().get();
    std::future_status status;
    {
        auto lock = ThreadFilterTestAccessor::lock(registry);
        exit.set_value();
        status = joined.wait_for(std::chrono::seconds(5));
    }
    joined.get();
    ASSERT_GE(tid, 0);
    EXPECT_EQ(std::future_status::ready, status) << "TLS destruction blocked on the held registry mutex";
    EXPECT_EQ(nullptr, registry.lookupByTid(tid));
    EXPECT_EQ(1, ThreadFilterTestAccessor::retired(registry));
    registry.unregisterThreadByTid(tid);
    // A fresh lock holder drains even when the old TID is already invisible.
    registry.unregisterThread(-1);
    EXPECT_EQ(0, ThreadFilterTestAccessor::retired(registry));
}

TEST_F(ThreadRegistryTest, RetiredListDrainRecoversEverySlotAtCapacity) {
    ASSERT_NO_FATAL_FAILURE(fillRegistry(registry, 10000));
    ASSERT_EQ(-1, registry.registerThread(20000));
    for (int i = 0; i < ThreadFilter::kMaxThreads; ++i) {
        registry.retireThreadByTid(10000 + i);
        ASSERT_EQ(nullptr, registry.lookupByTid(10000 + i));
    }
    ASSERT_EQ(ThreadFilter::kMaxThreads, ThreadFilterTestAccessor::retired(registry));
    ASSERT_EQ(0, ThreadFilterTestAccessor::free(registry));
    std::vector<int> recovered;
    ASSERT_NO_FATAL_FAILURE(fillRegistry(registry, 20000, &recovered));
    EXPECT_EQ(ThreadFilter::kMaxThreads, std::set<int>(recovered.begin(), recovered.end()).size());
    EXPECT_EQ(0, ThreadFilterTestAccessor::retired(registry));
    EXPECT_EQ(0, ThreadFilterTestAccessor::free(registry));
    EXPECT_EQ(-1, registry.registerThread(30000));
}

TEST_F(ThreadRegistryTest, RetireVersusUnregisterReclaimsEachOwnershipOnce) {
    for (int attempt = 0; attempt < 64; ++attempt) {
        const int tid = 10000 + attempt;
        const int slot = registry.registerThread(tid);
        ASSERT_GE(slot, 0);
        if (attempt == 0) {
            registry.retireThreadByTid(tid);
            registry.unregisterThread(slot, tid);
        } else if (attempt == 1) {
            registry.unregisterThread(slot, tid);
            registry.retireThreadByTid(tid);
        } else {
            std::promise<void> start;
            auto go = start.get_future().share();
            auto retire = std::async(std::launch::async, [&] { go.wait(); registry.retireThreadByTid(tid); });
            auto unregister = std::async(std::launch::async, [&] { go.wait(); registry.unregisterThread(slot, tid); });
            start.set_value();
            EXPECT_EQ(std::future_status::ready, retire.wait_for(std::chrono::seconds(5)));
            EXPECT_EQ(std::future_status::ready, unregister.wait_for(std::chrono::seconds(5)));
            retire.get();
            unregister.get();
        }
        EXPECT_EQ(nullptr, registry.lookupByTid(tid));
        EXPECT_EQ(1, ThreadFilterTestAccessor::retired(registry) + ThreadFilterTestAccessor::free(registry));
        registry.unregisterThread(-1);
        EXPECT_EQ(0, ThreadFilterTestAccessor::retired(registry));
        EXPECT_EQ(1, ThreadFilterTestAccessor::free(registry));
    }
    std::vector<int> slots;
    ASSERT_NO_FATAL_FAILURE(fillRegistry(registry, 20000, &slots));
    EXPECT_EQ(ThreadFilter::kMaxThreads, std::set<int>(slots.begin(), slots.end()).size());
    EXPECT_EQ(-1, registry.registerThread(30000));
}

TEST_F(ThreadRegistryTest, FullRegistryRejectsUnknownTidWithoutLocking) {
    fillRegistry(registry, 10000);

    std::atomic<int> lock_attempts{0};
    registry.setPostActiveCheckHookForTest(countLockAttempt, &lock_attempts);
#ifdef COUNTERS
    long long capacity_failures_before =
        Counters::getCounter(THREAD_REGISTRY_CAPACITY_EXHAUSTED);
#endif
    // Threads past capacity retry on every hook call; none may reach the lock.
    for (int i = 0; i < 100; ++i) {
        EXPECT_EQ(-1, registry.registerThread(20000 + (i % 4)));
    }
    registry.setPostActiveCheckHookForTest(nullptr, nullptr);

    EXPECT_EQ(0, lock_attempts.load());
#ifdef COUNTERS
    // Rejections stay observable even though they skip the locked path.
    EXPECT_EQ(capacity_failures_before + 100,
              Counters::getCounter(THREAD_REGISTRY_CAPACITY_EXHAUSTED));
#endif
}

TEST_F(ThreadRegistryTest, FullRegistryStillReturnsExistingSlotForKnownTid) {
    std::vector<int> slot_ids;
    fillRegistry(registry, 10000, &slot_ids);

    // A thread whose cached slot id was cleared must still recover its own
    // slot through the locked path while the registry is full.
    EXPECT_EQ(slot_ids[5], registry.registerThread(10005));
    EXPECT_EQ(slot_ids[ThreadFilter::kMaxThreads - 1],
              registry.registerThread(10000 + ThreadFilter::kMaxThreads - 1));
}

TEST_F(ThreadRegistryTest, FreedSlotReopensRegistrationAfterExhaustion) {
    fillRegistry(registry, 10000);
    ASSERT_EQ(-1, registry.registerThread(20000));

    registry.unregisterThreadByTid(10000);
    int reused = registry.registerThread(20000);
    EXPECT_GE(reused, 0);
    EXPECT_NE(nullptr, registry.lookupByTid(20000));

    // Full again once the freed slot has been taken.
    std::atomic<int> lock_attempts{0};
    registry.setPostActiveCheckHookForTest(countLockAttempt, &lock_attempts);
    EXPECT_EQ(-1, registry.registerThread(20001));
    registry.setPostActiveCheckHookForTest(nullptr, nullptr);
    EXPECT_EQ(0, lock_attempts.load());
}

TEST_F(ThreadRegistryTest, UnfilteredRestartKeepsCapacityRejectionLockFree) {
    fillRegistry(registry, 10000);
    ASSERT_EQ(-1, registry.registerThread(20000));

    registry.init("", true);

    std::atomic<int> lock_attempts{0};
    registry.setPostActiveCheckHookForTest(countLockAttempt, &lock_attempts);
    EXPECT_EQ(-1, registry.registerThread(20000));
    EXPECT_EQ(0, lock_attempts.load());
    EXPECT_EQ(0, registry.registerThread(10000));
    registry.setPostActiveCheckHookForTest(nullptr, nullptr);
    EXPECT_EQ(1, lock_attempts.load());
}

TEST_F(ThreadFilterTest, FullContextFilterRejectsWithoutLocking) {
    // The default context-filter mode shares the same registry and retry path.
    for (int i = 0; i < ThreadFilter::kMaxThreads; ++i) {
        ASSERT_GE(filter->registerThread(30000 + i), 0) << "tid index=" << i;
    }

    std::atomic<int> lock_attempts{0};
    filter->setPostActiveCheckHookForTest(countLockAttempt, &lock_attempts);
    EXPECT_EQ(-1, filter->registerThread(40000));
    filter->setPostActiveCheckHookForTest(nullptr, nullptr);
    EXPECT_EQ(0, lock_attempts.load());
}

// The tid index lives inside the process-lifetime Profiler's ThreadFilter, so
// embedding it would keep it resident from library load even for recordings
// that never activate the registry (no context filter, no unfiltered precheck).
static constexpr long long kTidIndexBytes =
    (long long)(ThreadFilter::kTidIndexSize * (sizeof(std::atomic<int>) + sizeof(uint16_t)));

TEST(ThreadFilterTidIndexStorageTest, FilterEmbedsNoTidIndex) {
    EXPECT_LT((long long)sizeof(ThreadFilter), kTidIndexBytes);
}

TEST(ThreadFilterTidIndexStorageTest, TidIndexIsAllocatedOnFirstRegistryActivationOnly) {
    ThreadFilter filter;
    const long long constructed = NativeMem::live(NM_THREAD_FILTER);

    filter.init("");  // no context filter, no unfiltered tracking: registry stays inactive
    ASSERT_FALSE(filter.registryActive());
    EXPECT_EQ(constructed, NativeMem::live(NM_THREAD_FILTER));

    filter.init("1");
    ASSERT_TRUE(filter.registryActive());
    EXPECT_EQ(constructed + kTidIndexBytes, NativeMem::live(NM_THREAD_FILTER));

    // Later activations, in either registry mode, reuse the same index.
    filter.init("", true);
    ASSERT_TRUE(filter.registryActive());
    filter.init("1");
    EXPECT_EQ(constructed + kTidIndexBytes, NativeMem::live(NM_THREAD_FILTER));

    ThreadFilter::SlotID slot_id = filter.registerThread(9001);
    ASSERT_GE(slot_id, 0);
    ThreadFilter::SlotID found = -1;
    EXPECT_NE(nullptr, filter.lookupByTid(9001, &found));
    EXPECT_EQ(slot_id, found);
}

TEST(ThreadFilterTidIndexStorageTest, TidLookupsBeforeActivationFindNothing) {
    ThreadFilter filter;
    const long long constructed = NativeMem::live(NM_THREAD_FILTER);
    ThreadFilter::SlotID found = 123;

    EXPECT_EQ(nullptr, filter.lookupByTid(9101, &found));
    EXPECT_EQ(-1, found);
    EXPECT_EQ(nullptr, filter.lookupByTid(9101, 1, &found));
    filter.unregisterThreadByTid(9101);  // ThreadEnd path, runs for every exiting thread
    EXPECT_EQ(-1, filter.registerThread(9101));
    EXPECT_EQ(constructed, NativeMem::live(NM_THREAD_FILTER));
}

TEST(ThreadFilterTidIndexStorageTest, DestructionBalancesIndexAndProbeCountStorage) {
    const long long baseline = NativeMem::live(NM_THREAD_FILTER);
    {
        ThreadFilter filter;
        filter.init("", true);
        EXPECT_GT(NativeMem::live(NM_THREAD_FILTER), baseline);
    }
    EXPECT_EQ(baseline, NativeMem::live(NM_THREAD_FILTER));
}

TEST_F(ThreadRegistryTest, NewUnfilteredRecordingPreservesSurvivingWindowForAdmission) {
    constexpr int tid = 6199;
    auto owner = registryOwner(tid);
    int slot_id = registry.registerThread(tid, owner->logicalContextWindowState());
    ASSERT_GE(slot_id, 0);
    registry.onContextWindowEnter(*owner);
    ASSERT_EQ(slot_id, owner->filterSlotId());
    ASSERT_EQ(3u, owner->logicalContextWindowState());
    auto* slot = registry.slotForId(slot_id);
    const auto generation = slot->lifecycleGeneration();
    const auto epoch = registry.recordingEpoch();
    ASSERT_TRUE(slot->inContextWindow());
    registry.init("", true);
    ASSERT_NE(epoch, registry.recordingEpoch());
    ASSERT_EQ(slot_id, registry.registerThread(tid, owner->logicalContextWindowState()));
    EXPECT_EQ(tid, slot->nativeTid());
    EXPECT_EQ(generation, slot->lifecycleGeneration());
    EXPECT_FALSE((tracker.slotForId(slot_id)->sampledBlockGeneration() != 0));
    EXPECT_EQ(BlockRunOwner::NONE, tracker.slotForId(slot_id)->activeBlockOwner());
    EXPECT_TRUE(slot->inContextWindow());
    ScopedRegistryToken run(tracker, tracker.enterBlockedRun(&registry, slot_id, OSThreadState::SLEEPING));
    EXPECT_EQ(0ULL, run.token());
}

// Construct never-activated registries: ThreadRegistryTest's SetUp() activates
// its index, which would miss allocation caused by a first inactive add.
TEST(ThreadOwnerRegistryTest, ContextEnterWhileInactiveRetainsLogicalSourceWithoutAllocation) {
    ThreadFilter registry;
    WallClockBlockTracker tracker;
    registry.setBlockTracker(&tracker);
    auto owner = registryOwner(6201);
    const auto registry_bytes = NativeMem::live(NM_THREAD_FILTER);
    const auto wall_bytes = NativeMem::live(NM_WALL_BLOCK_TRACKER);
    ASSERT_FALSE(registry.registryActive());
    ASSERT_EQ(nullptr, tracker.slotForId(0));
    registry.onContextWindowEnter(*owner);
    EXPECT_EQ(3u, owner->logicalContextWindowState());
    EXPECT_EQ(-1, owner->filterSlotId());
    EXPECT_EQ(nullptr, registry.lookupByTid(owner->tid()));
    EXPECT_EQ(nullptr, tracker.slotForId(0));
    EXPECT_EQ(registry_bytes, NativeMem::live(NM_THREAD_FILTER));
    EXPECT_EQ(wall_bytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    registry.init("", true);
    int id = registry.ensureOwnerSlot(*owner);
    ASSERT_GE(id, 0);
    EXPECT_TRUE(registry.slotForId(id)->inContextWindow());
    ScopedRegistryToken run(tracker, tracker.enterBlockedRun(&registry, id, OSThreadState::SLEEPING));
    EXPECT_EQ(0u, run.token());
}

TEST(ThreadOwnerRegistryTest, ContextExitWhileInactiveIsPublishedAtActivation) {
    ThreadFilter registry;
    WallClockBlockTracker tracker;
    registry.setBlockTracker(&tracker);
    auto owner = registryOwner(6202);
    registry.onContextWindowEnter(*owner);
    registry.onContextWindowExit(*owner);
    EXPECT_EQ(4u, owner->logicalContextWindowState());
    EXPECT_EQ(-1, owner->filterSlotId());
    EXPECT_EQ(nullptr, tracker.slotForId(0));
    registry.init("", true);
    int id = registry.ensureOwnerSlot(*owner);
    ASSERT_GE(id, 0);
    EXPECT_FALSE(registry.slotForId(id)->inContextWindow());
    EXPECT_EQ(4u, registry.slotForId(id)->rawContextWindowState());
    ScopedRegistryToken run(tracker, tracker.enterBlockedRun(&registry, id, OSThreadState::SLEEPING));
    EXPECT_NE(0u, run.token());
}

TEST_F(ThreadRegistryTest, LogicalWindowReentryInvalidatesOwnedRun) {
    auto owner = registryOwner(6203);
    int id = registry.ensureOwnerSlot(*owner);
    ASSERT_GE(id, 0);
    auto* slot = registry.slotForId(id);
    auto* block = tracker.slotForId(id);
    ThreadEntry entry{owner->tid(), id, slot, slot->lifecycleGeneration(), slot->recordingEpoch()};
    ScopedRegistryToken old_run(tracker, tracker.enterBlockedRun(&registry, id, OSThreadState::SLEEPING));
    ASSERT_NE(0u, old_run.token());
    block->markBlockGenerationSampled(block->blockGeneration());
    ASSERT_TRUE(tracker.isOwnedBlockSuppressionCandidate(&registry, entry));
    registry.onContextWindowEnter(*owner);
    registry.onContextWindowExit(*owner);
    EXPECT_EQ(4u, owner->logicalContextWindowState());
    EXPECT_EQ(4u, slot->rawContextWindowState());
    EXPECT_FALSE((block->sampledBlockGeneration() != 0));
    EXPECT_EQ(BlockRunOwner::NONE, block->activeBlockOwner());
    EXPECT_FALSE(tracker.isOwnedBlockSuppressionCandidate(&registry, entry));
    ScopedRegistryToken next_run(tracker, tracker.enterBlockedRun(&registry, id, OSThreadState::SLEEPING));
    ASSERT_NE(0u, next_run.token());
    EXPECT_NE(old_run.token(), next_run.token());
    EXPECT_FALSE(tracker.exitBlockedRun(WallClockBlockTracker::tokenSlotId(old_run.token()),
                                        WallClockBlockTracker::tokenGeneration(old_run.token())));
    EXPECT_EQ(OSThreadState::SLEEPING, block->activeBlockState());
}

TEST_F(ThreadRegistryTest, RecordingAdmissionRejectsPreviousNativeOwnerBeforeTeardown) {
    auto previous = registryOwner(6250);
    int id = registry.ensureOwnerSlot(*previous);
    ASSERT_GE(id, 0);
    auto* slot = registry.slotForId(id);
    ThreadEntry stale{previous->tid(), id, slot, slot->lifecycleGeneration(),
                      registry.recordingEpoch()};
    registry.unregisterThreadByTid(previous->tid());
    auto next = registryOwner(6251);
    ASSERT_EQ(id, registry.ensureOwnerSlot(*next));
    registry.init("", true);
    ASSERT_EQ(id, registry.ensureOwnerSlot(*next));
    stale.recording_epoch = registry.recordingEpoch();
    ScopedRegistryToken run(tracker, tracker.enterBlockedRun(
        &registry, id, OSThreadState::IO_WAIT, BlockRunOwner::NATIVE));
    ASSERT_NE(0u, run.token());
    auto* block = tracker.slotForId(id);
    EXPECT_FALSE(registry.refreshOwnerSlotForRecording(stale, 3));
    EXPECT_EQ(next->tid(), slot->nativeTid());
    EXPECT_EQ(0u, slot->rawContextWindowState());
    EXPECT_EQ(OSThreadState::IO_WAIT, block->activeBlockState());
    EXPECT_EQ(WallClockBlockTracker::tokenGeneration(run.token()), block->blockGeneration());
}

TEST_F(ThreadRegistryTest, RecordingAdmissionRejectsReusedTidAndOldRecording) {
    auto previous = registryOwner(6252);
    int id = registry.ensureOwnerSlot(*previous);
    ASSERT_GE(id, 0);
    auto* slot = registry.slotForId(id);
    ThreadEntry stale{previous->tid(), id, slot, slot->lifecycleGeneration(),
                      registry.recordingEpoch()};
    registry.unregisterThreadByTid(previous->tid());
    auto next = registryOwner(previous->tid());
    ASSERT_EQ(id, registry.ensureOwnerSlot(*next));
    ScopedRegistryToken run(tracker, tracker.enterBlockedRun(
        &registry, id, OSThreadState::IO_WAIT, BlockRunOwner::NATIVE));
    ASSERT_NE(0u, run.token());
    EXPECT_FALSE(registry.refreshOwnerSlotForRecording(stale, 3));
    EXPECT_EQ(OSThreadState::IO_WAIT, tracker.slotForId(id)->activeBlockState());
    ThreadEntry old_recording{next->tid(), id, slot, slot->lifecycleGeneration(),
                              registry.recordingEpoch()};
    registry.init("", true);
    ASSERT_EQ(id, registry.ensureOwnerSlot(*next));
    EXPECT_FALSE(registry.refreshOwnerSlotForRecording(old_recording, 3));
    EXPECT_EQ(0u, slot->rawContextWindowState());
}

TEST_F(ThreadRegistryTest, RecordingAdmissionProvisionsNewlyEnabledContextSnapshots) {
    tracker.setUnownedContextSnapshotsNeeded(false);
    auto owner = registryOwner(6253);
    int id = registry.ensureOwnerSlot(*owner);
    ASSERT_GE(id, 0);
    ASSERT_NE(nullptr, tracker.slotForId(id));
    ASSERT_FALSE(tracker.canPublishUnownedContext(id));
    auto* slot = registry.slotForId(id);
    ThreadEntry old_recording{owner->tid(), id, slot, slot->lifecycleGeneration(),
                              registry.recordingEpoch()};

    registry.deactivateRecording();
    tracker.setUnownedContextSnapshotsNeeded(true);
    registry.init("", true);
    EXPECT_FALSE(registry.refreshOwnerSlotForRecording(old_recording, 0));
    EXPECT_FALSE(tracker.canPublishUnownedContext(id));
    ASSERT_EQ(id, registry.ensureOwnerSlot(*owner));
    EXPECT_TRUE(tracker.canPublishUnownedContext(id));
}

TEST_F(ThreadRegistryTest, RecordingAdmissionRetriesFailedSuppressionAllocations) {
    tracker.setUnownedContextSnapshotsNeeded(true);
    tracker.setAllocationFailureForTest(true);
    tracker.exchangeUnownedContextAllocationFailureForTest(true);
    auto owner = registryOwner(6254);
    int id = registry.ensureOwnerSlot(*owner);
    ASSERT_GE(id, 0);
    ASSERT_EQ(nullptr, tracker.slotForId(id));
    ASSERT_FALSE(tracker.canPublishUnownedContext(id));

    registry.deactivateRecording();
    tracker.setAllocationFailureForTest(false);
    tracker.exchangeUnownedContextAllocationFailureForTest(false);
    registry.init("", true);
    ASSERT_EQ(id, registry.ensureOwnerSlot(*owner));
    ASSERT_NE(nullptr, tracker.slotForId(id));
    EXPECT_TRUE(tracker.canPublishUnownedContext(id));
    ScopedRegistryToken run(tracker, tracker.enterBlockedRun(
        &registry, id, OSThreadState::IO_WAIT, BlockRunOwner::NATIVE));
    EXPECT_NE(0u, run.token());
}

// Chunk 0 stays unallocated, so the retry must allocate the owner's own chunk.
TEST_F(ThreadRegistryTest, RecordingAdmissionRetriesTheOwnersSuppressionChunk) {
    tracker.setAllocationFailureForTest(true);
    for (int tid = 0; tid < ThreadFilter::kChunkSize; ++tid) {
        ASSERT_EQ(tid, registry.registerThread(30000 + tid));
    }
    auto owner = registryOwner(6255);
    int id = registry.ensureOwnerSlot(*owner);
    ASSERT_EQ(ThreadFilter::kChunkSize, id);
    ASSERT_EQ(nullptr, tracker.slotForId(id));

    registry.deactivateRecording();
    tracker.setAllocationFailureForTest(false);
    registry.init("", true);
    ASSERT_EQ(id, registry.ensureOwnerSlot(*owner));
    EXPECT_NE(nullptr, tracker.slotForId(id));
    EXPECT_EQ(nullptr, tracker.slotForId(0));
}

TEST_F(ThreadRegistryTest, StaleRefreshCannotPublishAfterRecordingCloses) {
    auto owner = registryOwner(6204);
    registry.onContextWindowEnter(*owner);
    int id = owner->filterSlotId();
    ASSERT_GE(id, 0);
    auto* slot = registry.slotForId(id);
    const auto old_epoch = slot->recordingEpoch();
    const auto lifecycle = slot->lifecycleGeneration();
    registry.init("", true);
    const auto requested_epoch = registry.recordingEpoch();
    ASSERT_NE(old_epoch, requested_epoch);
    ScopedRegistryHook hook(registry, [](void* arg) {
        static_cast<ThreadFilter*>(arg)->deactivateRecording();
    }, &registry);
    EXPECT_EQ(-1, registry.ensureOwnerSlot(*owner));
    EXPECT_FALSE(registry.registryActive());
    EXPECT_EQ(0u, registry.recordingEpoch());
    EXPECT_EQ(old_epoch, slot->recordingEpoch());
    EXPECT_EQ(lifecycle, slot->lifecycleGeneration());
    EXPECT_EQ(nullptr, registry.lookupByTid(owner->tid(), requested_epoch));
    EXPECT_EQ(3u, owner->logicalContextWindowState());
}

TEST_F(ThreadRegistryTest, MembershipSurvivesCapacityRejectionWithoutLiveOwnerReclaim) {
    std::vector<RegistryOwner> live_owners;
    live_owners.reserve(ThreadFilter::kMaxThreads);
    for (int i = 0; i < ThreadFilter::kMaxThreads; ++i) {
        live_owners.emplace_back(registryOwner(10000 + i));
        auto& live = *live_owners.back();
        ASSERT_GE(registry.registerThread(live.tid(), live.logicalContextWindowState()), 0);
    }
    auto owner = registryOwner(6205);
    registry.deactivateRecording();
    registry.onContextWindowEnter(*owner);
    EXPECT_EQ(3u, owner->logicalContextWindowState());
    registry.init("", true);
    EXPECT_EQ(-1, registry.ensureOwnerSlot(*owner));
    EXPECT_EQ(3u, owner->logicalContextWindowState());
    EXPECT_NE(nullptr, registry.lookupByTid(10000));
    EXPECT_NE(nullptr, registry.lookupByTid(10001));
    // Explicit retirement, not recording rotation, makes this capacity free.
    registry.unregisterThreadByTid(10000);
    int id = registry.ensureOwnerSlot(*owner);
    ASSERT_GE(id, 0);
    EXPECT_TRUE(registry.slotForId(id)->inContextWindow());
    EXPECT_NE(nullptr, registry.lookupByTid(10001));
    ScopedRegistryToken run(tracker, tracker.enterBlockedRun(&registry, id, OSThreadState::SLEEPING));
    EXPECT_EQ(0u, run.token());
}

TEST_F(ThreadRegistryTest, OwnerReuseStartsOutsideWindow) {
    std::unique_ptr<ThreadLocalDataPool, decltype(&ThreadLocalDataPool::destroyForTest)>
        pool(ThreadLocalDataPool::createForTest(1), ThreadLocalDataPool::destroyForTest);
    ProfiledThread* first = pool->claimForTest(6206);
    ASSERT_NE(nullptr, first);
    int old_id = registry.ensureOwnerSlot(*first);
    ASSERT_GE(old_id, 0);
    ScopedRegistryToken old_run(tracker, tracker.enterBlockedRun(&registry, old_id, OSThreadState::SLEEPING));
    ASSERT_NE(0u, old_run.token());
    registry.onContextWindowEnter(*first);
    auto* old_slot = registry.slotForId(old_id);
    ThreadEntry stale{first->tid(), old_id, old_slot,
                      old_slot->lifecycleGeneration(), old_slot->recordingEpoch()};
    registry.unregisterThread(old_id, first->tid());
    // Explicit release/reclaim observes the same storage between owners;
    // the pool guard owns its allocation across both claims.
    ASSERT_TRUE(pool->unclaimForTest(first));
    ProfiledThread* second = pool->claimForTest(6207);
    ASSERT_EQ(first, second);
    EXPECT_EQ(0u, second->logicalContextWindowState());
    int id = registry.ensureOwnerSlot(*second);
    ASSERT_GE(id, 0);
    EXPECT_EQ(old_id, id);
    EXPECT_NE(stale.lifecycle_generation, registry.slotForId(id)->lifecycleGeneration());
    EXPECT_FALSE(registry.slotForId(id)->inContextWindow());
    EXPECT_FALSE(tracker.isOwnedBlockSuppressionCandidate(&registry, stale));
    ScopedRegistryToken run(tracker, tracker.enterBlockedRun(&registry, id, OSThreadState::SLEEPING));
    ASSERT_NE(0u, run.token());
    EXPECT_FALSE(tracker.exitBlockedRun(WallClockBlockTracker::tokenSlotId(old_run.token()),
                                        WallClockBlockTracker::tokenGeneration(old_run.token())));
    EXPECT_EQ(OSThreadState::SLEEPING, tracker.slotForId(id)->activeBlockState());
}

TEST_F(ThreadRegistryTest, StaleOwnerExitLeavesReassignedSlotUntouched) {
    auto first = registryOwner(6212);
    auto second = registryOwner(6213);
    registry.onContextWindowEnter(*first);
    const int old_id = first->filterSlotId();
    ASSERT_GE(old_id, 0);
    registry.unregisterThread(old_id, first->tid());
    ASSERT_EQ(old_id, first->filterSlotId()) << "Retirement must leave the owner's stale projection";
    const int id = registry.ensureOwnerSlot(*second);
    ASSERT_EQ(old_id, id) << "The retired slot must be reassigned to the second owner";
    auto* slot = registry.slotForId(id);
    ASSERT_EQ(second->tid(), slot->nativeTid());
    ScopedRegistryToken run(tracker, tracker.enterBlockedRun(&registry, id, OSThreadState::SLEEPING));
    ASSERT_NE(0u, run.token());
    const u64 window_state = slot->rawContextWindowState();
    registry.onContextWindowExit(*first);
    EXPECT_EQ(4u, first->logicalContextWindowState());
    EXPECT_EQ(window_state, slot->rawContextWindowState());
    EXPECT_EQ(OSThreadState::SLEEPING, tracker.slotForId(id)->activeBlockState());
}

TEST_F(ThreadRegistryTest, NearWrapLogicalVersionDoesNotReviveOldToken) {
    auto owner = registryOwner(6208);
    int id = registry.ensureOwnerSlot(*owner);
    ASSERT_GE(id, 0);
    auto* slot = registry.slotForId(id);
    auto* block = tracker.slotForId(id);
    ThreadEntry entry{owner->tid(), id, slot, slot->lifecycleGeneration(), slot->recordingEpoch()};
    ScopedRegistryToken old_run(tracker, tracker.enterBlockedRun(&registry, id, OSThreadState::SLEEPING));
    ASSERT_NE(0u, old_run.token());
    block->markBlockGenerationSampled(block->blockGeneration());
    ASSERT_TRUE(tracker.isOwnedBlockSuppressionCandidate(&registry, entry));
    // Seed the last in-window word without concurrent handlers, then exercise
    // the real exit. The wrapped word equals the old run's complete word, not
    // just its membership bit; clearing incompatible ownership prevents ABA.
    owner->setLogicalContextWindowStateForTest(std::numeric_limits<u64>::max());
    registry.onContextWindowExit(*owner);
    EXPECT_EQ(0u, owner->logicalContextWindowState());
    EXPECT_EQ(0u, slot->rawContextWindowState());
    EXPECT_FALSE(tracker.isOwnedBlockSuppressionCandidate(&registry, entry));
    EXPECT_EQ(BlockRunOwner::NONE, block->activeBlockOwner());
    ScopedRegistryToken next_run(tracker, tracker.enterBlockedRun(&registry, id, OSThreadState::SLEEPING));
    ASSERT_NE(0u, next_run.token());
    EXPECT_FALSE(tracker.exitBlockedRun(WallClockBlockTracker::tokenSlotId(old_run.token()),
                                        WallClockBlockTracker::tokenGeneration(old_run.token())));
    EXPECT_EQ(OSThreadState::SLEEPING, block->activeBlockState());
}

TEST_F(ThreadRegistryTest, ContextEntryPreservesResolvableTailAndCadence) {
    registry.init("0");
    auto owner = registryOwner(6209);
    registry.onContextWindowEnter(*owner);
    int id = owner->filterSlotId();
    ASSERT_GE(id, 0);
    auto* block = tracker.slotForId(id);
    ASSERT_NE(nullptr, block);
    CallTraceStorage storage;
    ASSERT_TRUE(storage.acquire());
    ASGCT_CallFrame frame;
    frame.bci = 39;
    frame.method_id = reinterpret_cast<jmethodID>(0x7747);
    u64 trace_id = storage.put(1, &frame, false, 0);
    ASSERT_GT(trace_id, CallTraceStorage::DROPPED_TRACE_ID);
    ASSERT_TRUE(block->shouldRecordUnownedBlockedSample());
    tracker.publishUnownedTrace(id, trace_id, OSThreadState::SLEEPING);
    ASSERT_FALSE(block->shouldRecordUnownedBlockedSample());
    ScopedRegistryToken run(tracker, tracker.enterBlockedRun(&registry, id, OSThreadState::SLEEPING));
    ASSERT_NE(0u, run.token());
    registry.onContextWindowEnter(*owner);
    EXPECT_EQ(trace_id, block->unowned_blocked_call_trace_id.load(std::memory_order_acquire));
    EXPECT_EQ(1u, block->unowned_blocked_pending_weight.load(std::memory_order_acquire));
    EXPECT_EQ(2u, block->unowned_blocked_decision_count.load(std::memory_order_acquire));
    EXPECT_EQ(OSThreadState::SLEEPING, block->unowned_blocked_state.load(std::memory_order_acquire));
    EXPECT_EQ(BlockRunOwner::NONE, block->activeBlockOwner());
    CallTraceIdSet roots;
    tracker.collectLiveTraceIds(roots);
    EXPECT_EQ(1u, roots.count(trace_id));
}

TEST_F(ThreadRegistryTest, RepeatedOutsideRemovePreservesOwnedRun) {
    auto owner = registryOwner(6210);
    int id = registry.ensureOwnerSlot(*owner);
    ASSERT_GE(id, 0);
    auto* slot = registry.slotForId(id);
    ThreadEntry entry{owner->tid(), id, slot, slot->lifecycleGeneration(), slot->recordingEpoch()};
    ScopedRegistryToken run(tracker, tracker.enterBlockedRun(&registry, id, OSThreadState::SLEEPING));
    ASSERT_NE(0u, run.token());
    tracker.slotForId(id)->markBlockGenerationSampled(tracker.slotForId(id)->blockGeneration());
    registry.onContextWindowExit(*owner);
    EXPECT_EQ(0u, owner->logicalContextWindowState());
    EXPECT_TRUE(tracker.isOwnedBlockSuppressionCandidate(&registry, entry));
    EXPECT_EQ(OSThreadState::SLEEPING, tracker.slotForId(id)->activeBlockState());
}

TEST_F(ThreadRegistryTest, FilteredResetDoesNotRestoreLogicalMembershipFromBlockHook) {
    auto owner = registryOwner(6211);
    registry.onContextWindowEnter(*owner);
    ASSERT_EQ(3u, owner->logicalContextWindowState());
    registry.init("0");
    registry.clearActive();
    int id = registry.ensureOwnerSlot(*owner);
    ASSERT_GE(id, 0);
    EXPECT_EQ(3u, owner->logicalContextWindowState());
    EXPECT_FALSE(registry.slotForId(id)->inContextWindow());
    ScopedRegistryToken run(tracker, tracker.enterBlockedRun(&registry, id, OSThreadState::SLEEPING));
    EXPECT_NE(0u, run.token());
    std::vector<ThreadEntry> selected;
    registry.collect(selected);
    EXPECT_TRUE(selected.empty());
    registry.onContextWindowEnter(*owner);
    registry.collect(selected);
    ASSERT_EQ(1u, selected.size());
    EXPECT_EQ(owner->tid(), selected[0].tid);
}

TEST_F(ThreadFilterTest, OwnedNativeIoSuppressesBeforeAnyWallSample) {
    filter->init(nullptr, true);
    int slot_id = filter->registerThread(1234);
    ASSERT_GE(slot_id, 0);
    auto* slot = tracker->slotForId(slot_id);
    auto* identity = filter->slotForId(slot_id);
    ASSERT_NE(nullptr, slot);
    u64 token = tracker->enterBlockedRun(filter.get(),
        slot_id, OSThreadState::IO_WAIT, BlockRunOwner::NATIVE);
    ASSERT_NE(0ULL, token);

    ThreadEntry entry{1234, slot_id, identity, identity->lifecycleGeneration(),
                      identity->recordingEpoch()};
    u64 generation = WallClockBlockTracker::tokenGeneration(token);
    EXPECT_EQ(0u, slot->sampledBlockGeneration());
    EXPECT_TRUE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(),
        {1235, slot_id, identity, identity->lifecycleGeneration(), identity->recordingEpoch()}));
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(),
        {1234, slot_id, identity, identity->lifecycleGeneration() + 1,
         identity->recordingEpoch()}));

    ASSERT_TRUE(tracker->exitBlockedRun(slot_id, generation));
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
}

TEST_F(ThreadFilterTest, ConcurrentNativeExitInvalidatesSuppressionSnapshot) {
    filter->init(nullptr, true);
    int slot_id = filter->registerThread(1234);
    ASSERT_GE(slot_id, 0);
    auto* slot = tracker->slotForId(slot_id);
    auto* identity = filter->slotForId(slot_id);
    ASSERT_NE(nullptr, slot);
    u64 token = tracker->enterBlockedRun(filter.get(),
        slot_id, OSThreadState::IO_WAIT, BlockRunOwner::NATIVE);
    ASSERT_NE(0ULL, token);

    ThreadEntry entry{1234, slot_id, identity, identity->lifecycleGeneration(),
                      identity->recordingEpoch()};
    struct SnapshotPause {
        std::atomic<bool> reached{false};
        std::atomic<bool> resume{false};
    } pause;
    tracker->setSuppressionSnapshotHookForTest(
        [](void* raw) {
            SnapshotPause* pause = static_cast<SnapshotPause*>(raw);
            pause->reached.store(true, std::memory_order_release);
            while (!pause->resume.load(std::memory_order_acquire)) {
                std::this_thread::yield();
            }
        },
        &pause);

    std::atomic<bool> suppressed{true};
    std::thread reader([&] {
        suppressed.store(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry),
                         std::memory_order_release);
    });
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!pause.reached.load(std::memory_order_acquire) &&
           std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
    }
    if (!pause.reached.load(std::memory_order_acquire)) {
        pause.resume.store(true, std::memory_order_release);
        reader.join();
        tracker->setSuppressionSnapshotHookForTest(nullptr, nullptr);
        GTEST_FAIL() << "Suppression reader did not reach the snapshot barrier";
    }

    EXPECT_TRUE(tracker->exitBlockedRun(
        slot_id, WallClockBlockTracker::tokenGeneration(token)));
    pause.resume.store(true, std::memory_order_release);
    reader.join();
    tracker->setSuppressionSnapshotHookForTest(nullptr, nullptr);

    EXPECT_FALSE(suppressed.load(std::memory_order_acquire));
}

TEST_F(ThreadFilterTest, OwnedJvmtiBlockSuppressesOnlyAfterSuccessfulWallSample) {
    filter->init(nullptr, true);
    int slot_id = filter->registerThread(1234);
    ASSERT_GE(slot_id, 0);
    auto* slot = tracker->slotForId(slot_id);
    auto* identity = filter->slotForId(slot_id);
    ASSERT_NE(nullptr, slot);
    u64 token = tracker->enterBlockedRun(filter.get(),
        slot_id, OSThreadState::MONITOR_WAIT, BlockRunOwner::JVMTI);
    ASSERT_NE(0ULL, token);

    ThreadEntry entry{1234, slot_id, identity, identity->lifecycleGeneration(),
                      identity->recordingEpoch()};
    u64 generation = WallClockBlockTracker::tokenGeneration(token);
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));

    slot->markBlockGenerationSampled(generation);
    EXPECT_TRUE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));

    ASSERT_TRUE(tracker->exitBlockedRun(slot_id, generation));
    EXPECT_FALSE(tracker->isOwnedBlockSuppressionCandidate(filter.get(), entry));
}

TEST(ThreadFilterTidIndexTest, AllocationFailureKeepsRegistryInactive) {
    ThreadFilter filter;
    filter.setTidIndexAllocationFailureForTest(true);
    filter.init("1");
    EXPECT_FALSE(filter.registryActive());
    EXPECT_EQ(-1, filter.registerThread(1234));
    filter.init("", true);
    EXPECT_FALSE(filter.registryActive());
    EXPECT_FALSE(filter.unfilteredWallTrackingActive());
    EXPECT_EQ(0u, filter.recordingEpoch());

    // A later start retries the allocation.
    filter.setTidIndexAllocationFailureForTest(false);
    filter.init("", true);
    EXPECT_TRUE(filter.registryActive());
    EXPECT_TRUE(filter.unfilteredWallTrackingActive());
    EXPECT_GE(filter.registerThread(1234), 0);
}
