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
#ifndef _THREADFILTER_H
#define _THREADFILTER_H

#include <atomic>
#include <array>
#include <vector>
#include <cstdint>
#include <memory>
#include <mutex>
#include <set>

#include "arch.h"
#include "threadState.h"

struct ThreadEntry;  // defined after ThreadFilter; carries a pointer to a ThreadFilter::Slot
class WallClockBlockTracker;  // wall-clock owned/unowned block-run suppression state, see wallClockBlockTracker.h
class ProfiledThread;

class ThreadFilter {
#ifdef UNIT_TEST
    friend class ThreadFilterTestAccessor;
#endif
public:
    using SlotID = int;
    using RecordingEpoch = u64;

    // Optimized limits for reasonable memory usage
    static constexpr int kChunkSize = 256;
    static constexpr int kChunkShift = 8;   // log2(256)
    static constexpr int kChunkMask = kChunkSize - 1;
    static constexpr int kMaxThreads = 2048;
    static constexpr int kMaxChunks = (kMaxThreads + kChunkSize - 1) / kChunkSize;  // = 8 chunks
    // High-performance free list using Treiber stack, 64 shards
    static constexpr int kFreeListSize  = kMaxThreads;
    static constexpr int kShardCount    = 64;          // power-of-two for fast modulo
    static constexpr int kTidIndexSize  = 8192;        // 4x maximum live slots
    static constexpr int kTidIndexMask  = kTidIndexSize - 1;
    static constexpr int kWallPrecheckProbeBudget = 256;

    // One cache line per slot to avoid false sharing. Slot instances are freed
    // only by ~ThreadFilter, which requires quiescence (see the destructor), so a
    // captured Slot* stays dereferenceable while the filter is in use.
    struct alignas(DEFAULT_CACHE_LINE_SIZE) Slot {
        // Unfiltered recordings project the native owner's packed logical
        // (version << 1) | membership source. Filtered recordings use the bit
        // for explicit recording-local selection; restoring logical truth must
        // not undo clearActive(). Both versions invalidate incompatible runs.
        std::atomic<u64>           context_window_state{0};
        std::atomic<u64>           lifecycle_generation{0};
        // Per-recording publication flag. A retained TID mapping is eligible for
        // unfiltered suppression only when this value matches the registry's
        // active recording epoch. Its WallClockBlockTracker::BlockState is reset
        // before the epoch is release-published; logical context membership survives.
        std::atomic<u64>           recording_epoch{0};
        // Native identity and context-window membership are independent so an
        // unfiltered wall recording can retain lifecycle metadata without
        // changing ordinary thread selection.
        std::atomic<int>           tid{-1};
        // Retirement bookkeeping (retireThreadByTid()/drainRetiredLocked()):
        // the tid a retired-pending slot was indexed under, and the intrusive
        // link of the per-instance retired stack. Both are -1 unless the slot
        // is retired-pending.
        std::atomic<int>           retiring_tid{-1};
        // Stored by retireThreadByTid() before it clears `tid`; read only for tid-less slots.
        std::atomic<int>           claiming_tid{-1};
        std::atomic<int>           retire_next{-1};
        char padding[DEFAULT_CACHE_LINE_SIZE
                     - sizeof(std::atomic<u64>)
                     - sizeof(std::atomic<u64>)
                     - sizeof(std::atomic<u64>)
                     - sizeof(std::atomic<int>)
                     - sizeof(std::atomic<int>)
                     - sizeof(std::atomic<int>)
                     - sizeof(std::atomic<int>)];

        inline int nativeTid() const {
            return tid.load(std::memory_order_acquire);
        }
        inline u64 lifecycleGeneration() const {
            return lifecycle_generation.load(std::memory_order_acquire);
        }
        inline RecordingEpoch recordingEpoch() const {
            return recording_epoch.load(std::memory_order_acquire);
        }
        inline bool inContextWindow() const {
            return (context_window_state.load(std::memory_order_acquire) & 1) != 0;
        }
        inline u64 contextWindowEpoch() const {
            return context_window_state.load(std::memory_order_acquire) >> 1;
        }
        // Only the owner sets membership; clearActive() CAS-clears it.
        // An owner exit racing clearActive() stores the same current+1 value.
        // Lifecycle resets require claiming tid; refresh runs on the owner.
        inline bool enterContextWindow() {
            u64 current = context_window_state.load(std::memory_order_relaxed);
            if ((current & 1) != 0) return false;
            context_window_state.store(current + 3, std::memory_order_release);
            return true;
        }
        inline bool exitContextWindow() {
            u64 current = context_window_state.load(std::memory_order_relaxed);
            if ((current & 1) == 0) return false;
            context_window_state.store(current + 1, std::memory_order_release);
            return true;
        }
        // clearActive() uses CAS so it cannot overwrite a racing owner transition.
        inline bool exitContextWindowFromNonOwner() {
            u64 current = context_window_state.load(std::memory_order_acquire);
            while ((current & 1) != 0) {
                if (context_window_state.compare_exchange_weak(
                        current, current + 1, std::memory_order_acq_rel,
                        std::memory_order_acquire)) {
                    return true;
                }
            }
            return false;
        }
        // Exposes the raw packed context-window state to WallClockBlockTracker,
        // which reads it (twice, around its owner CAS) to validate that an owned
        // block run did not span a context-window transition.
        inline u64 rawContextWindowState() const {
            return context_window_state.load(std::memory_order_acquire);
        }
    };
    static_assert(sizeof(Slot) == DEFAULT_CACHE_LINE_SIZE, "Slot must fit exactly one cache line");
    static_assert(std::atomic<u64>::is_always_lock_free,
                  "Slot::recording_epoch must be lock-free for signal-handler safety");

    ThreadFilter();
    // PRECONDITION: quiescence (no concurrent users); see threadFilter.cpp.
    ~ThreadFilter();

    // Retains native ownership across recordings. Unfiltered owners register on
    // their first context/block/park hook; live owners continue to consume capacity
    // until teardown. Their recording payload is refreshed lazily by its owner.
    void init(const char* filter, bool track_unfiltered_wall = false);
    void initFreeList();
    bool enabled() const;
    bool registryActive() const;
    bool unfilteredWallTrackingActive() const;
    RecordingEpoch recordingEpoch() const;
    // Hot path methods - slot_id MUST be from registerThread(), undefined behavior otherwise.
    // add() is lock-free. It returns false, without touching the slot, when the slot no
    // longer belongs to `tid` (the previous owner has exited). On failure, clear any
    // cached slot id so registerThread() re-derives it before assuming membership.
    bool accept(SlotID slot_id) const;
    bool add(int tid, SlotID slot_id);
    void remove(SlotID slot_id);
    void collect(std::vector<int>& tids) const;
    void collect(std::vector<ThreadEntry>& entries) const;
    // Clears per-recording membership and suppression state while keeping
    // native slot ownership intact. Threads must opt in again with add().
    void clearActive();
    // Non-owning, wired before registration so registry lifecycle decisions
    // also update the parallel wall state. Failed teardown writes retain
    // unowned tails and defer slot reuse until a successful flush.
    void setBlockTracker(WallClockBlockTracker* tracker) { _block_tracker = tracker; }
    // Drops every slot's pending unowned-blocked tail, whether or not the filter
    // is enabled: its cached call trace id is meaningless once the storage is released.
    void resetUnownedBlockedTails();

#ifdef UNIT_TEST
    // Expose published bucket state for reclamation tests without timing assertions.
    int tidIndexEntryForTest(int bucket) const;
    // Observation only: counts actual bucket reads, including full identity lookups.
    unsigned tidIndexProbesForTest() const {
        return _tid_index_probes_for_test.load(std::memory_order_relaxed);
    }
    static unsigned tidIndexBucketForTest(int tid) {
        return hashTid(tid) & kTidIndexMask;
    }
    // Makes the next tid-index allocation fail as if new (std::nothrow) returned null.
    void setTidIndexAllocationFailureForTest(bool fail) {
        _tid_index_allocation_failure_for_test = fail;
    }

    // Invoked by registerThread() immediately before _registry_lock is
    // acquired, once the pre-lock _registry_active and capacity checks have
    // passed - lets tests inject a deactivation between the lock-free
    // _registry_active check and the in-lock recheck, and observe whether a
    // call reached the lock at all.
    using PostActiveCheckHook = void (*)(void*);
    using AfterRetireClaimHook = void (*)(void*);
    void setPostActiveCheckHookForTest(PostActiveCheckHook hook, void* arg) {
        _post_active_check_hook = hook;
        _post_active_check_hook_arg = arg;
    }
    // Runs in retireThreadByTid() right after the tid claim, before the remaining
    // retirement steps, so a test can observe the window a concurrent dump sees.
    void setAfterRetireClaimHookForTest(AfterRetireClaimHook hook, void* arg) {
        _after_retire_claim_hook = hook;
        _after_retire_claim_hook_arg = arg;
    }
#endif

    // Returns nullptr if slot_id is invalid or its chunk has not been allocated.
    inline Slot* slotForId(SlotID slot_id) const {
        if (slot_id < 0) return nullptr;
        int chunk_idx = slot_id >> kChunkShift;
        int slot_idx  = slot_id & kChunkMask;
        if (chunk_idx >= kMaxChunks) return nullptr;
        ChunkStorage* chunk = _chunks[chunk_idx].load(std::memory_order_acquire);
        return chunk != nullptr ? &chunk->slots[slot_idx] : nullptr;
    }

    // Returns the slot owned by native thread `tid` (allocating one if needed),
    // or -1 if tid < 0, the registry is inactive, or it is full.
    SlotID registerThread(int tid, u64 logical_window_state);
    // Normal-owner JNI/context hooks only. No remote TLS lookup or signal-side
    // registration. An inactive registry does not allocate or reserve a slot.
    SlotID ensureOwnerSlot(ProfiledThread& owner);
    // Lazy recording admission accepts only the captured native ownership.
    bool refreshOwnerSlotForRecording(const ThreadEntry& owner, u64 logical_window_state);
    void onContextWindowEnter(ProfiledThread& owner);
    void onContextWindowExit(ProfiledThread& owner);
#ifdef UNIT_TEST
    // Synthetic legacy registry fixtures have no ProfiledThread. Production
    // callers must supply the actual owner's explicit logical source instead.
    SlotID registerThread(int tid) {
        Slot* slot = lookupByTid(tid);
        return registerThread(tid, slot != nullptr ? slot->rawContextWindowState() : 0);
    }
#endif
    // An expected TID re-resolves a stale slot cache before retiring ownership.
    void unregisterThread(SlotID slot_id, int expected_tid = -1);
    void unregisterThreadByTid(int tid);
    // TLS teardown never waits for the registry mutex or a recording stripe.
    // Tail writes may flush JFR output; failed writes defer reclamation.
    // Unknown/already-retired tids are inert; drains finish locked bookkeeping.
    void retireThreadByTid(int tid);
    Slot* lookupByTid(int tid, SlotID* out_slot_id = nullptr) const;
    Slot* lookupByTid(int tid, RecordingEpoch epoch, SlotID* out_slot_id = nullptr) const;
    // Timer-only metadata lookup inspects at most 256 buckets; exhaustion counts
    // wc_precheck_registry_probe_exhausted and leaves ordinary sampling eligible.
    Slot* lookupForWallPrecheck(int tid, RecordingEpoch epoch, SlotID* out_slot_id = nullptr) const;
    Slot* activeSlotForId(SlotID slot_id, int tid) const;
    // Populates lifecycle metadata from an existing mapping without registering
    // the TID. Timer-side observation must remain read-only.
    bool lookupThreadEntry(ThreadEntry& entry, RecordingEpoch epoch) const;
    // Stop calls this after draining sampling signals, before JFR teardown.
    // Failed writes retain both live and retired tail custody for a retry.
    // blocking=true waits for each exact stripe; the caller must hold none of them.
    bool flushUnownedTails(bool blocking = false);
    // Adds the exited TIDs whose retained tail still awaits a successful write.
    // Their thread metadata must outlive dump cleanup until that write lands.
    void collectRetainedTailTids(std::set<int>& tids);
    void deactivateRecording();
    SlotID slotIdByTid(int tid) const { return lookupSlotIdByTid(tid); }

private:

    // Lock-free free list using a stack-like structure
    struct FreeListNode {
        std::atomic<int> value{-1};
        std::atomic<int> next{-1};
    };

    // Pre-allocated chunk storage to eliminate mutex contention
    struct ChunkStorage {
        std::array<Slot, kChunkSize> slots;
    };

    struct TidIndex {
        std::array<std::atomic<int>, kTidIndexSize> entries;
        // Number of live entries whose home-to-destination probe path crosses
        // each bucket, excluding the destination itself. Writers alone access
        // these counts, under _registry_lock. A tombstone is needed exactly
        // while its count is nonzero; readers only inspect entries.
        std::array<uint16_t, kTidIndexSize> probe_through{};
    };
    static_assert(kMaxThreads <= UINT16_MAX, "TID probe counts must fit in uint16_t");

    std::atomic<bool> _enabled{false};
    std::atomic<bool> _registry_active{false};
    std::atomic<bool> _track_unfiltered_wall{false};
    std::atomic<RecordingEpoch> _recording_epoch{0};
    std::atomic<RecordingEpoch> _next_recording_epoch{0};

    // Lazily allocated storage for chunks
    std::atomic<ChunkStorage*> _chunks[kMaxChunks];
    std::atomic<int> _num_chunks{1};

    // Lock-free slot allocation
    std::atomic<SlotID> _next_index{0};
    std::unique_ptr<FreeListNode[]> _free_list;
    // Number of slots currently linked into the free list. Maintained only by
    // pushToFreeList()/popFromFreeList()/initFreeList(), all of which run under
    // _registry_lock (or single-threaded construction), so it is exact under
    // the lock; outside it may lag an in-flight push or lead an in-flight pop,
    // but never misses a completed push - see capacityExhausted(). Together
    // with _next_index and _retired_count it lets registerThread() reject
    // registrations against a full registry without taking _registry_lock.
    std::atomic<int> _free_count{0};
    // Per-instance intrusive Treiber stack of retired-pending slots linked via
    // Slot::retire_next (capacity == kMaxThreads, nothing can be dropped).
    // Pushed lock-free by retireThreadByTid(); consumed whole (exchange) by
    // drainRetiredLocked() under _registry_lock, so there is no ABA.
    std::atomic<SlotID> _retired_head{-1};
    // Retired slots count before queue publication; drains remove detached
    // entries only after freeing or re-enqueueing them. Capacity checks thus
    // cannot miss a completed retirement, including a retained failed tail.
    std::atomic<int> _retired_count{0};
    // Entries contain slot_id + 1. Zero terminates a lookup probe; -1 is a
    // tombstone left by unregister. The slot's published TID is the key.
    // Entries and probe counts share one allocation made by the first init()
    // that activates the registry and kept until destruction (requires
    // quiescence; no grace period for lock-free readers), so processes that never use a
    // context filter or unfiltered precheck don't pay for it. Null until then:
    // lookups find nothing, and nothing can be indexed while it is null because
    // registration requires an active registry.
    // Retired-but-undrained entries stay occupied; readers and indexSlot skip
    // them because slot->tid is -1; unindexSlot later matches on
    // value == slot_id+1.
    std::atomic<TidIndex*> _tid_index{nullptr};
    // Registration and teardown never run in a signal handler. Serializing
    // writers prevents duplicate TID mappings while lookups remain lock-free.
    std::mutex _registry_lock;

    WallClockBlockTracker* _block_tracker = nullptr;

#ifdef UNIT_TEST
    // Test-only observation has no dependent data or publication ordering.
    mutable std::atomic<unsigned> _tid_index_probes_for_test{0};
    PostActiveCheckHook _post_active_check_hook = nullptr;
    void* _post_active_check_hook_arg = nullptr;
    AfterRetireClaimHook _after_retire_claim_hook = nullptr;
    void* _after_retire_claim_hook_arg = nullptr;
    bool _tid_index_allocation_failure_for_test = false;
#endif

    // Cache line aligned to prevent false sharing between shards
    struct alignas(DEFAULT_CACHE_LINE_SIZE) ShardHead { std::atomic<int> head{-1}; };
    static ShardHead _free_heads[kShardCount];         // one cache-line each

    static inline int shardOf(int tid)  { return tid & (kShardCount - 1); }
    static inline int shardOfSlot(int s){ return s  & (kShardCount - 1); }
    // Helper methods for lock-free operations
    void initializeChunk(int chunk_idx);
    bool pushToFreeList(SlotID slot_id);
    SlotID popFromFreeList();
    // Read retired before free: reclaimed slots are counted free before their
    // retirement is removed; failed tails stay retired. Count-before-push may
    // over-report capacity, so locked admission rechecks pending retirements.
    inline bool capacityExhausted() const {
        return _next_index.load(std::memory_order_acquire) >= kMaxThreads &&
               _retired_count.load(std::memory_order_acquire) == 0 &&
               _free_count.load(std::memory_order_acquire) == 0;
    }
    // Caller holds _registry_lock. Failed tail writes stay retired; only
    // successfully flushed slots are reset and moved to the free list.
    void drainRetiredLocked();
    // Allocates unowned context chunks that hold a live owner; caller holds _registry_lock.
    void ensureLiveOwnerContextsLocked();
    bool indexSlot(SlotID slot_id, int tid);
    void unindexSlot(SlotID slot_id, int tid);
    void rollbackFailedIndex(Slot& slot);
    bool indexOrRollback(Slot& slot, SlotID slot_id, int tid);
    void refreshSlotForRecording(SlotID slot_id, Slot* slot, RecordingEpoch epoch,
                                  u64 logical_window_state);
    // Allocates the tracker chunk holding slot_id; called under _registry_lock.
    void ensureBlockStateLocked(SlotID slot_id);
    // False if the index could not be allocated; it then stays null.
    bool ensureTidIndexLocked();
    void enqueueRetired(SlotID slot_id, Slot* slot);
    void unregisterThreadLocked(SlotID slot_id, int expected_tid = -1);
    SlotID lookupSlotIdByTid(int tid, int probe_budget = kTidIndexSize) const;
    Slot* lookupByTid(int tid, RecordingEpoch epoch, SlotID* out_slot_id, int probe_budget) const;
    static inline unsigned hashTid(int tid) {
        return static_cast<unsigned>(tid) * 2654435761u;
    }
};

// Native ownership snapshot for timer observation and lazy recording admission.
// The two ints lead so the entry packs into 32 bytes with no padding.
struct ThreadEntry {
    int tid;
    ThreadFilter::SlotID slot_id;
    ThreadFilter::Slot* slot;
    u64 lifecycle_generation;
    ThreadFilter::RecordingEpoch recording_epoch;
};
static_assert(sizeof(ThreadEntry) == 32, "ThreadEntry must stay padding-free");

#endif // _THREADFILTER_H
