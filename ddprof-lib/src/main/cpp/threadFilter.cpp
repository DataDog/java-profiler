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
// High-performance lock-free thread filter implementation
//
// PERFORMANCE CONTRACT:
// - add(), remove(), accept() are optimized for signal-safe hot paths
// - These methods assume slot_id comes from registerThread() (undefined behavior otherwise)

#include "threadFilter.h"
#include "arch.h"
#include "counters.h"
#include "log.h"
#include "nativeMem.h"
#include "os.h"
#include "signalSafety.h"
#include "threadLocalData.h"
#include "wallClockBlockTracker.h"
#include <cassert>
#include <new>
#include <cstdlib>
#include <cstdio>
#include <thread>
#include <algorithm>
#include <cstring>

ThreadFilter::ShardHead ThreadFilter::_free_heads[ThreadFilter::kShardCount] {};

ThreadFilter::ThreadFilter()
    : _enabled(false), _registry_active(false), _track_unfiltered_wall(false) {
    // Initialize chunk pointers to null (lazy allocation)
    for (int i = 0; i < kMaxChunks; ++i) {
        _chunks[i].store(nullptr, std::memory_order_relaxed);
    }
    _free_list = std::make_unique<FreeListNode[]>(kFreeListSize);
    NativeMem::record(NM_THREAD_FILTER,
                      (long long)(kFreeListSize * sizeof(FreeListNode)));

    // Initialize the first chunk
    initializeChunk(0);
    // ordering is fine because we are not enabled yet
    initFreeList();
}

// PRECONDITION: the caller guarantees quiescence - no thread may be using this
// filter, or about to use it, when the destructor runs. The lock-free readers
// are not tracked: lookupSlotIdByTid()/lookupByTid(), the
// unregisterThreadByTid() pre-check, retireThreadByTid(), slotForId(),
// accept(), add(), remove() and collect(). There is no grace period by design
// (it would add RMWs to the hot readers). The production instance lives in the
// never-deleted Profiler::_instance and is never destroyed; standalone owners
// (tests) must join every user first.
ThreadFilter::~ThreadFilter() {
#ifndef NDEBUG
    {
        bool locked = _registry_lock.try_lock();
        assert(locked && "~ThreadFilter requires quiescence");
        if (locked) _registry_lock.unlock();
    }
#endif
    // Defensive only: narrows the window, does not make concurrent use safe.
    _enabled.store(false, std::memory_order_release);
    _registry_active.store(false, std::memory_order_release);
    _track_unfiltered_wall.store(false, std::memory_order_release);
    _recording_epoch.store(0, std::memory_order_release);
    // Reset free-list heads and nodes first
    for (int s = 0; s < kShardCount; ++s) {
        _free_heads[s].head.store(-1, std::memory_order_relaxed);
    }
    for (int i = 0; i < kFreeListSize; ++i) {
        _free_list[i].value.store(-1, std::memory_order_relaxed);
        _free_list[i].next.store(-1, std::memory_order_relaxed);
    }
    TidIndex* tid_index = _tid_index.exchange(nullptr, std::memory_order_acquire);
    if (tid_index != nullptr) {
        delete tid_index;
        NativeMem::record(NM_THREAD_FILTER, -(long long)sizeof(TidIndex));
    }
    // Publish 0 chunks to stop range scans (collect)
    _num_chunks.store(0, std::memory_order_release);
    // Detach and delete chunks. Record the decrement after the delete so the
    // gauge reflects the free only once it has happened.
    for (int i = 0; i < kMaxChunks; ++i) {
        ChunkStorage* chunk = _chunks[i].exchange(nullptr, std::memory_order_acquire);
        delete chunk;
        if (chunk != nullptr) {
            NativeMem::record(NM_THREAD_FILTER, -(long long)sizeof(ChunkStorage));
        }
    }
    // Free the FreeListNode[] explicitly before recording, rather than letting
    // the unique_ptr free it after this destructor returns, so the decrement
    // does not lead the actual free.
    _free_list.reset();
    NativeMem::record(NM_THREAD_FILTER,
                      -(long long)(kFreeListSize * sizeof(FreeListNode)));
}

void ThreadFilter::initializeChunk(int chunk_idx) {
    if (chunk_idx >= kMaxChunks) return;

    // Check if chunk already exists
    ChunkStorage* existing = _chunks[chunk_idx].load(std::memory_order_acquire);
    if (existing != nullptr) return;

    // Allocate and initialize new chunk completely before swapping
    ChunkStorage* new_chunk = new ChunkStorage();
    for (auto& slot : new_chunk->slots) {
        slot.tid.store(-1, std::memory_order_relaxed);
        slot.recording_epoch.store(0, std::memory_order_relaxed);
        slot.context_window_state.store(0, std::memory_order_relaxed);
    }

    // Try to install it atomically
    ChunkStorage* expected = nullptr;
    if (_chunks[chunk_idx].compare_exchange_strong(expected, new_chunk, std::memory_order_release)) {
        // Successfully installed
        NativeMem::record(NM_THREAD_FILTER, (long long)sizeof(ChunkStorage));
    } else {
        // Another thread beat us to it - clean up our allocation
        delete new_chunk;
    }
}

ThreadFilter::SlotID ThreadFilter::registerThread(int tid, u64 logical_window_state) {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    // A slot's identity is its owner's native tid: add() and activeSlotForId()
    // validate ownership against it, so a slot without one is unusable.
    if (tid < 0 || !_registry_active.load(std::memory_order_acquire)) {
        return -1;
    }
    // Callers retry registration on every hook call while they hold no slot
    // (see ensureOwnerSlot()), so once the
    // registry is full, threads past capacity would otherwise serialize on
    // _registry_lock on every filterThreadAdd0/parkEnter0/blockEnter0 call.
    // Reject them lock-free instead. A tid that is already indexed must still
    // reach the locked path, which returns (and refreshes) its existing slot.
    // The rejection is exact with respect to completed frees and retirements;
    // a racing free is ordered after it (see capacityExhausted()).
    if (unlikely(capacityExhausted()) && lookupSlotIdByTid(tid) < 0) {
        Counters::increment(THREAD_REGISTRY_CAPACITY_EXHAUSTED);
        return -1;
    }
#ifdef UNIT_TEST
    if (_post_active_check_hook != nullptr) {
        _post_active_check_hook(_post_active_check_hook_arg);
    }
#endif
    std::lock_guard<std::mutex> lock(_registry_lock);
    drainRetiredLocked();
    // Re-check under the lock: deactivateRecording()/init() serialize their
    // admission-closing store on this same lock, so this recheck closes the
    // TOCTOU window between the fast-path check above and lock acquisition.
    if (!_registry_active.load(std::memory_order_acquire)) {
        return -1;
    }
    SlotID existing = lookupSlotIdByTid(tid);
    if (existing >= 0) {
        // Retries a chunk whose allocation failed at the first registration.
        ensureBlockStateLocked(existing);
        if (_block_tracker != nullptr) _block_tracker->ensureUnownedContextAllocated(existing);
        RecordingEpoch epoch = recordingEpoch();
        if (epoch != 0) {
            refreshSlotForRecording(existing, slotForId(existing), epoch, logical_window_state);
        }
        return existing;
    }

    RecordingEpoch epoch = recordingEpoch();

    // First, try to get a slot from the free list (lock-free stack)
    SlotID reused_slot = popFromFreeList();
    if (reused_slot >= 0) {
        Slot* slot = slotForId(reused_slot);
        slot->lifecycle_generation.fetch_add(1, std::memory_order_acq_rel);
        slot->recording_epoch.store(0, std::memory_order_relaxed);
        ensureBlockStateLocked(reused_slot);
        if (_block_tracker != nullptr) {
            _block_tracker->resetSlotForReuse(reused_slot);
            _block_tracker->ensureUnownedContextAllocated(reused_slot);
        }
        // Filtered selection is explicitly re-entered, not restored from the
        // native owner's logical membership. Its version may still be copied.
        slot->context_window_state.store(epoch != 0 ? logical_window_state : (logical_window_state & ~1ULL),
                                          std::memory_order_release);
        if (!indexOrRollback(*slot, reused_slot, tid)) {
            pushToFreeList(reused_slot);
            return -1;
        }
        if (epoch != 0) {
            slot->recording_epoch.store(epoch, std::memory_order_release);
        }
        return reused_slot;
    }

    // Allocate a new slot
    SlotID index = _next_index.fetch_add(1, std::memory_order_relaxed);
    if (index >= kMaxThreads) {
        // Revert the increment and return failure
        _next_index.fetch_sub(1, std::memory_order_relaxed);
        Counters::increment(THREAD_REGISTRY_CAPACITY_EXHAUSTED);
        return -1;
    }

    const int chunk_idx = index >> kChunkShift;

    // Ensure the chunk is initialized (lock-free)
    if (chunk_idx >= _num_chunks.load(std::memory_order_acquire)) {
        // Update the chunk count atomically
        int expected_chunks = chunk_idx;
        int desired_chunks = chunk_idx + 1;
        while (!_num_chunks.compare_exchange_weak(expected_chunks, desired_chunks,
                                                   std::memory_order_acq_rel)) {
            if (expected_chunks > chunk_idx) {
                break; // Another thread already updated it
            }
            desired_chunks = expected_chunks + 1;
        }
    }

    // Initialize the chunk if needed
    initializeChunk(chunk_idx);

    Slot* slot = slotForId(index);
    slot->lifecycle_generation.fetch_add(1, std::memory_order_acq_rel);
    slot->recording_epoch.store(0, std::memory_order_relaxed);
    ensureBlockStateLocked(index);
    if (_block_tracker != nullptr) {
        _block_tracker->resetSlot(index);
        _block_tracker->ensureUnownedContextAllocated(index);
    }
    slot->context_window_state.store(epoch != 0 ? logical_window_state : (logical_window_state & ~1ULL),
                                      std::memory_order_release);
    if (!indexOrRollback(*slot, index, tid)) {
        pushToFreeList(index);
        return -1;
    }
    if (epoch != 0) {
        slot->recording_epoch.store(epoch, std::memory_order_release);
    }

    return index;
}

void ThreadFilter::ensureBlockStateLocked(SlotID slot_id) {
    if (_block_tracker != nullptr) {
        // Failure disables suppression for the slot's chunk, not identity registration.
        _block_tracker->ensureAllocated(slot_id);
    }
}

void ThreadFilter::refreshSlotForRecording(SlotID slot_id, Slot* slot, RecordingEpoch epoch,
                                          u64 logical_window_state) {
    if (slot == nullptr || epoch == 0) return;
    // The registry lock excludes mode closure and slot allocation. The caller
    // validates native ownership before any recording payload is torn down.
    if (slot->recordingEpoch() == epoch) {
        if (slot->rawContextWindowState() != logical_window_state) {
            if (_block_tracker != nullptr) {
                _block_tracker->clearActiveBlockRun(slot_id);
            }
            slot->context_window_state.store(logical_window_state, std::memory_order_release);
        }
        return;
    }
    slot->recording_epoch.store(0, std::memory_order_release);

    // Context membership belongs to the live thread, not the recording.
    // Only suppression payload is recording-local; an open context survives refresh.
    if (_block_tracker != nullptr) {
        _block_tracker->resetSlot(slot_id);
    }
    slot->context_window_state.store(logical_window_state, std::memory_order_release);
    // Eligibility is the final publication, after both payload and membership.
    slot->recording_epoch.store(epoch, std::memory_order_release);
}

bool ThreadFilter::refreshOwnerSlotForRecording(const ThreadEntry& owner,
                                                 u64 logical_window_state) {
#ifdef UNIT_TEST
    if (_post_active_check_hook != nullptr) {
        _post_active_check_hook(_post_active_check_hook_arg);
    }
#endif
    std::lock_guard<std::mutex> lock(_registry_lock);
    Slot* slot = slotForId(owner.slot_id);
    if (!registryActive() || owner.recording_epoch == 0 ||
        recordingEpoch() != owner.recording_epoch || slot == nullptr ||
        slot != owner.slot || owner.tid < 0 || slot->nativeTid() != owner.tid ||
        slot->lifecycleGeneration() != owner.lifecycle_generation) {
        return false;
    }
    // Retained owners need the same cold provisioning as registerThread():
    // snapshot mode may have changed, or an earlier allocation may have failed.
    ensureBlockStateLocked(owner.slot_id);
    if (_block_tracker != nullptr) {
        _block_tracker->ensureUnownedContextAllocated(owner.slot_id);
    }
    // Validate under the allocation lock before resetSlot() can clear a run.
    // Native ownership survives recording changes until the owner tears down.
    refreshSlotForRecording(owner.slot_id, slot, owner.recording_epoch, logical_window_state);
    return true;
}

ThreadFilter::SlotID ThreadFilter::ensureOwnerSlot(ProfiledThread& owner) {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    const int tid = owner.tid();
    if (unlikely(tid < 0 || !registryActive())) return -1;
    SlotID id = owner.filterSlotId();
    Slot* slot = activeSlotForId(id, tid);
    if (likely(slot != nullptr)) {
        if (unfilteredWallTrackingActive() &&
            slot->rawContextWindowState() != owner.logicalContextWindowState()) {
            // Context hooks publish their own warm transitions. A mismatching
            // snapshot here is not permission to restore selection: a mode
            // switch may just have cleared a filtered recording's membership.
            // Fail open; the next normal hook can revalidate under the cold lock.
            if (_block_tracker != nullptr) {
                _block_tracker->clearActiveBlockRun(id);
            }
            owner.setFilterSlotId(-1);
            return -1;
        }
        if (activeSlotForId(id, tid) == slot) return id;
        owner.setFilterSlotId(-1);
        return -1;
    }
    slot = slotForId(id);
    if (slot != nullptr && slot->nativeTid() == tid && unfilteredWallTrackingActive()) {
        ThreadEntry request{tid, id, slot, slot->lifecycleGeneration(), recordingEpoch()};
        if (refreshOwnerSlotForRecording(request, owner.logicalContextWindowState()) &&
            activeSlotForId(id, tid) == slot) {
            return id;
        }
        owner.setFilterSlotId(-1);
        return -1;
    }
    owner.setFilterSlotId(-1);
    // Includes capacity rejections, which registerThread() keeps lock-free.
    Counters::increment(THREAD_REGISTRY_HOOK_REREGISTRATION);
    id = registerThread(tid, owner.logicalContextWindowState());
    if (id >= 0 && activeSlotForId(id, tid) != nullptr) {
        owner.setFilterSlotId(id);
        return id;
    }
    return -1;
}

void ThreadFilter::onContextWindowEnter(ProfiledThread& owner) {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    const int tid = owner.tid();
    SlotID id = owner.filterSlotId();
    Slot* slot = activeSlotForId(id, tid);
    if (slot == nullptr && registryActive()) {
        // A missing cache does not imply the indexed owner has no valid run.
        // Look up identity only; cold admission/counters still use ensureOwnerSlot.
        SlotID indexed_id = -1;
        Slot* indexed = lookupByTid(tid, &indexed_id);
        if (indexed != nullptr && activeSlotForId(indexed_id, tid) == indexed) {
            id = indexed_id;
            slot = indexed;
        }
    }
    // End an old owned run before exposing an in-window source/mirror gap.
    // Repeated adds also retain the existing stuck-owned-run cleanup.
    if (slot != nullptr && _block_tracker != nullptr) {
        _block_tracker->clearActiveBlockRun(id);
    }
    owner.enterLogicalContextWindow();
    if (!registryActive()) return;
    if (slot != nullptr && unfilteredWallTrackingActive()) {
        // This is an explicit context entry, not automatic block-hook opt-in.
        // It does not stamp a fresh recording epoch or reset an unowned tail.
        slot->context_window_state.store(owner.logicalContextWindowState(), std::memory_order_release);
    }
    id = ensureOwnerSlot(owner);
    if (id >= 0 && !unfilteredWallTrackingActive()) {
        Slot* projection = activeSlotForId(id, tid);
        if (projection != nullptr) {
            // Do not call add(): cleanup already preceded source publication,
            // or cold registration reset the payload. Preserve intervening samples.
            projection->enterContextWindow();
        } else {
            owner.setFilterSlotId(-1);
        }
    }
}

void ThreadFilter::onContextWindowExit(ProfiledThread& owner) {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    const bool changed = owner.exitLogicalContextWindow();
    const SlotID id = owner.filterSlotId();
    Slot* slot = slotForId(id);
    // A stopped or stale projection still belongs to this native owner until
    // teardown. Close it without allocating or publishing a fresh recording epoch.
    if (slot == nullptr || slot->nativeTid() != owner.tid()) return;
    if (!registryActive() || activeSlotForId(id, owner.tid()) == nullptr ||
        unfilteredWallTrackingActive()) {
        const u64 snapshot = owner.logicalContextWindowState();
        if (changed || slot->rawContextWindowState() != snapshot) {
            if (_block_tracker != nullptr) {
                _block_tracker->clearActiveBlockRun(id);
            }
            slot->context_window_state.store(snapshot, std::memory_order_release);
        }
    } else {
        remove(id);
    }
}

// TidIndex::entries is an open-addressing hash table mapping tid -> slot_id, used to
// dedupe registrations and support fast tid -> slot lookups (lookupSlotIdByTid).
// Each entry is one of:
//   0            empty — no live entry's probe path needs to cross this bucket
//  -1            tombstone (previously occupied, now deleted; probing must
//                continue past it, since a live entry may have landed
//                further along the same probe chain while this slot was
//                still occupied)
//  slot_id + 1   occupied (offset by 1 so slot_id 0 doesn't collide with the
//                "empty" sentinel)
// probe_through counts live probe paths through each bucket, excluding each
// path's destination. Writers maintain it under _registry_lock, clearing an
// unoccupied bucket as soon as no live path needs it. This avoids retaining
// tombstones merely because the next bucket holds an unrelated home entry.
// Entries never move, so reclaiming a tombstone cannot hide another live TID
// from lock-free readers, including unregisterThreadByTid()'s pre-check.
// indexSlot/unindexSlot/lookupSlotIdByTid all
// linearly probe from hashTid(tid) & kTidIndexMask, wrapping around the
// kTidIndexSize-slot table, but stop differently: indexSlot inserts at the
// first free slot it meets (value <= 0, i.e. empty or tombstone — it doesn't
// need to search past a tombstone, since callers already deduped via
// lookupSlotIdByTid under the same lock); lookupSlotIdByTid/unindexSlot must
// instead treat tombstones as transparent and keep probing past them,
// stopping only at a true empty slot (value == 0, by the invariant above) or
// a match.
bool ThreadFilter::indexSlot(SlotID slot_id, int tid) {
    TidIndex* tid_index = _tid_index.load(std::memory_order_acquire);
    if (tid_index == nullptr) return false;
    unsigned start = hashTid(tid) & kTidIndexMask;
    for (int probe = 0; probe < kTidIndexSize; ++probe) {
        int index = (start + probe) & kTidIndexMask;
        int value = tid_index->entries[index].load(std::memory_order_acquire);
        if (value <= 0) {
            // Account for the full path before publishing its destination.
            // The destination itself does not need a continuation count.
            for (int step = 0; step < probe; ++step) {
                int bucket = (start + step) & kTidIndexMask;
                assert(tid_index->probe_through[bucket] < kMaxThreads);
                ++tid_index->probe_through[bucket];
            }
            tid_index->entries[index].store(slot_id + 1, std::memory_order_release);
            return true;
        }
        if (value > 0) {
            Slot* slot = slotForId(value - 1);
            if (slot != nullptr && slot->nativeTid() == tid) {
                return value - 1 == slot_id;
            }
        }
    }
    return false;
}

void ThreadFilter::unindexSlot(SlotID slot_id, int tid) {
    TidIndex* tid_index = _tid_index.load(std::memory_order_acquire);
    if (tid < 0 || tid_index == nullptr) return;
    unsigned start = hashTid(tid) & kTidIndexMask;
    for (int probe = 0; probe < kTidIndexSize; ++probe) {
        int index = (start + probe) & kTidIndexMask;
        int value = tid_index->entries[index].load(std::memory_order_acquire);
        if (value == 0) return;
        if (value == slot_id + 1) {
            tid_index->entries[index].store(
                tid_index->probe_through[index] == 0 ? 0 : -1,
                std::memory_order_release);
            // Retract this entry's path. Only its last dependent's removal
            // can turn a preceding tombstone into an empty bucket; surviving
            // paths retain their counts and remain visible to readers.
            for (int step = 0; step < probe; ++step) {
                int bucket = (start + step) & kTidIndexMask;
                assert(tid_index->probe_through[bucket] > 0);
                if (--tid_index->probe_through[bucket] == 0 &&
                    tid_index->entries[bucket].load(std::memory_order_acquire) == -1) {
                    tid_index->entries[bucket].store(0, std::memory_order_release);
                }
            }
            return;
        }
    }
}

void ThreadFilter::rollbackFailedIndex(Slot& slot) {
    // Never indexed, so no concurrent tid CAS can race this store.
    slot.tid.store(-1, std::memory_order_release);
    Counters::increment(THREAD_REGISTRY_INDEX_FAILURES);
}

bool ThreadFilter::indexOrRollback(Slot& slot, SlotID slot_id, int tid) {
    slot.tid.store(tid, std::memory_order_release);
    if (!indexSlot(slot_id, tid)) {
        rollbackFailedIndex(slot);
        return false;
    }
    return true;
}

ThreadFilter::SlotID ThreadFilter::lookupSlotIdByTid(int tid, int probe_budget) const {
    TidIndex* tid_index = _tid_index.load(std::memory_order_acquire);
    if (tid < 0 || tid_index == nullptr) return -1;
    unsigned start = hashTid(tid) & kTidIndexMask;
    for (int probe = 0; probe < probe_budget; ++probe) {
        int index = (start + probe) & kTidIndexMask;
        int value = tid_index->entries[index].load(std::memory_order_acquire);
#ifdef UNIT_TEST
        _tid_index_probes_for_test.fetch_add(1, std::memory_order_relaxed);
#endif
        if (value == 0) return -1;
        if (value > 0) {
            Slot* slot = slotForId(value - 1);
            if (slot != nullptr && slot->nativeTid() == tid) {
                return value - 1;
            }
        }
    }
    if (probe_budget == kWallPrecheckProbeBudget) {
        Counters::increment(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED);
    }
    return -1;
}

#ifdef UNIT_TEST
int ThreadFilter::tidIndexEntryForTest(int bucket) const {
    assert(bucket >= 0 && bucket < kTidIndexSize);
    TidIndex* tid_index = _tid_index.load(std::memory_order_acquire);
    return tid_index == nullptr ? 0 : tid_index->entries[bucket].load(std::memory_order_acquire);
}
#endif

ThreadFilter::Slot* ThreadFilter::lookupByTid(int tid, SlotID* out_slot_id) const {
    SlotID slot_id = lookupSlotIdByTid(tid);
    if (out_slot_id != nullptr) {
        *out_slot_id = slot_id;
    }
    return slot_id < 0 ? nullptr : slotForId(slot_id);
}

ThreadFilter::Slot* ThreadFilter::lookupByTid(int tid, RecordingEpoch epoch,
                                             SlotID* out_slot_id) const {
    return lookupByTid(tid, epoch, out_slot_id, kTidIndexSize);
}

ThreadFilter::Slot* ThreadFilter::lookupByTid(int tid, RecordingEpoch epoch,
                                             SlotID* out_slot_id, int probe_budget) const {
    if (out_slot_id != nullptr) {
        *out_slot_id = -1;
    }
    if (epoch == 0 || recordingEpoch() != epoch) {
        return nullptr;
    }
    SlotID slot_id = lookupSlotIdByTid(tid, probe_budget);
    Slot* slot = slot_id < 0 ? nullptr : slotForId(slot_id);
    if (slot == nullptr || slot->recordingEpoch() != epoch) {
        return nullptr;
    }
    if (out_slot_id != nullptr) {
        *out_slot_id = slot_id;
    }
    return slot;
}

ThreadFilter::Slot* ThreadFilter::lookupForWallPrecheck(int tid, RecordingEpoch epoch,
                                                       SlotID* out_slot_id) const {
    return lookupByTid(tid, epoch, out_slot_id, kWallPrecheckProbeBudget);
}

ThreadFilter::Slot* ThreadFilter::activeSlotForId(SlotID slot_id,
                                                  int tid) const {
    Slot* slot = slotForId(slot_id);
    if (slot == nullptr || slot->nativeTid() != tid) {
        return nullptr;
    }
    RecordingEpoch epoch = recordingEpoch();
    if (epoch != 0 && slot->recordingEpoch() != epoch) {
        return nullptr;
    }
    return slot;
}

bool ThreadFilter::lookupThreadEntry(ThreadEntry& entry,
                                     RecordingEpoch epoch) const {
    SlotID slot_id = -1;
    Slot* slot = epoch != 0 ? lookupByTid(entry.tid, epoch, &slot_id)
                            : lookupByTid(entry.tid, &slot_id);
    if (slot == nullptr) {
        return false;
    }
    entry.slot = slot;
    entry.slot_id = slot_id;
    entry.lifecycle_generation = slot->lifecycleGeneration();
    entry.recording_epoch = slot->recordingEpoch();
    return true;
}

void ThreadFilter::initFreeList() {
    // Initialize the free list storage
    for (int i = 0; i < kFreeListSize; ++i) {
        _free_list[i].value.store(-1, std::memory_order_relaxed);
        _free_list[i].next.store(-1, std::memory_order_relaxed);
    }

    // Reset the free heads for each shard
    for (int s = 0; s < kShardCount; ++s) {
        _free_heads[s].head.store(-1, std::memory_order_relaxed);
    }
    _free_count.store(0, std::memory_order_release);
}

bool ThreadFilter::accept(SlotID slot_id) const {
    // Fast path: if disabled, accept everything (relaxed to avoid fences on hot path)
    if (unlikely(!_enabled.load(std::memory_order_relaxed))) {
        return true;
    }
    if (unlikely(slot_id < 0)) return false;

    int chunk_idx = slot_id >> kChunkShift;
    int slot_idx = slot_id & kChunkMask;

    // This is not a fast path like the add operation.
    ChunkStorage* chunk = _chunks[chunk_idx].load(std::memory_order_acquire);
    if (likely(chunk != nullptr)) {
        return chunk->slots[slot_idx].inContextWindow();
    }
    return false;
}

bool ThreadFilter::add(int tid, SlotID slot_id) {
    // PRECONDITION: slot_id must be from registerThread() or negative
    // Undefined behavior for invalid positive slot_ids (performance optimization)
    if (slot_id < 0) return false;

    int chunk_idx = slot_id >> kChunkShift;
    int slot_idx = slot_id & kChunkMask;

    // Fast path: assume valid slot_id from registerThread()
    ChunkStorage* chunk = _chunks[chunk_idx].load(std::memory_order_acquire);
    if (likely(chunk != nullptr)) {
        Slot& slot = chunk->slots[slot_idx];
        // Never publish a TID here or write another owner's context state.
        // Ownership lasts until thread teardown, so a recording restart cannot
        // reassign this slot while its owner's hook is still using it.
        if (unlikely(tid < 0 || slot.nativeTid() != tid)) {
            return false;
        }
        // Clear missed owned exits; retained unowned tails carry their original fields.
        if (_block_tracker != nullptr) {
            _block_tracker->clearActiveBlockRun(slot_id);
        }
        slot.enterContextWindow();
        return true;
    }
    return false;
}

void ThreadFilter::remove(SlotID slot_id) {
    // PRECONDITION: slot_id must be from registerThread() or negative
    // Undefined behavior for invalid positive slot_ids (performance optimization)
    if (slot_id < 0) return;

    int chunk_idx = slot_id >> kChunkShift;
    int slot_idx = slot_id & kChunkMask;

    if (unlikely(chunk_idx >= kMaxChunks)) {
        assert(false && "Invalid slot_id in ThreadFilter::remove - should not happen after wall clock fix");
        return;
    }

    ChunkStorage* chunk = _chunks[chunk_idx].load(std::memory_order_acquire);
    if (unlikely(chunk == nullptr)) {
        return;
    }

    if (chunk->slots[slot_idx].exitContextWindow() && _block_tracker != nullptr) {
        _block_tracker->clearActiveBlockRun(slot_id);
    }
}

void ThreadFilter::unregisterThread(SlotID slot_id, int expected_tid) {
    std::lock_guard<std::mutex> lock(_registry_lock);
    drainRetiredLocked();
    if (expected_tid >= 0) {
        Slot* cached = slotForId(slot_id);
        if (cached == nullptr || cached->nativeTid() != expected_tid) {
            // A stale cache must not retire its new owner or strand the exiting TID.
            slot_id = lookupSlotIdByTid(expected_tid);
        }
    }
    unregisterThreadLocked(slot_id, expected_tid);
}

void ThreadFilter::unregisterThreadLocked(SlotID slot_id, int expected_tid) {
    if (slot_id < 0) return;
    Slot* slot = slotForId(slot_id);
    if (slot == nullptr) return;
    int tid = slot->nativeTid();
    if (tid < 0) return;  // free, or retired-pending-drain
    if (expected_tid >= 0 && tid != expected_tid) return;
    // Retirement bypasses the mutex; the tid CAS gives one reclaimer ownership.
    // Index readers reject a mismatched tid, so claiming before unindexing is safe.
    if (!slot->tid.compare_exchange_strong(tid, -1, std::memory_order_acq_rel,
                                           std::memory_order_acquire)) {
        return;  // retire (or another claim) won
    }
    unindexSlot(slot_id, tid);  // tid == the value we claimed
    if (_block_tracker != nullptr && _block_tracker->hasActiveBlockRun(slot_id)) {
        // A thread should never unregister while still holding an active block
        // run (its own synchronous begin/end pair must complete on the same
        // still-live thread first). If this ever fires, block_generation resets
        // on the next reuse of this slot are relying on an invariant that just
        // broke -- investigate immediately rather than trusting the reset is safe.
        Counters::increment(THREAD_REGISTRY_UNREGISTER_ACTIVE_BLOCK_RUN);
    }
    slot->recording_epoch.store(0, std::memory_order_release);
    slot->context_window_state.store(0, std::memory_order_release);
    if (_block_tracker != nullptr && !_block_tracker->retireSlot(slot_id, tid)) {
        slot->retiring_tid.store(tid, std::memory_order_release);
        enqueueRetired(slot_id, slot);
        return;
    }
    pushToFreeList(slot_id);
}

void ThreadFilter::unregisterThreadByTid(int tid) {
    // Lock-free pre-check: avoids the mutex for the common case where this tid
    // was never registered (e.g. the registry was never activated, so
    // _tid_index is null, or registration failed because the registry was
    // full). A hit here is always re-confirmed under the lock before anything
    // is mutated.
    if (lookupSlotIdByTid(tid) < 0) {
        return;
    }
    std::lock_guard<std::mutex> lock(_registry_lock);
    drainRetiredLocked();
    SlotID slot_id = lookupSlotIdByTid(tid);
    if (slot_id >= 0) {
        unregisterThreadLocked(slot_id);
    }
}

void ThreadFilter::retireThreadByTid(int tid) {
    SlotID slot_id = lookupSlotIdByTid(tid);
    if (slot_id < 0) return;
    Slot* slot = slotForId(slot_id);
    if (slot == nullptr) return;
    // Claim the ownership. The slot becomes invisible immediately:
    // lookups, add(), collect(), activeSlotForId() and the wall-clock
    // suppression check all compare nativeTid().
    slot->claiming_tid.store(tid, std::memory_order_release);
    int expected = tid;
    if (!slot->tid.compare_exchange_strong(expected, -1, std::memory_order_acq_rel,
                                           std::memory_order_acquire)) {
        return;  // already retired/unregistered/reassigned
    }
#ifdef UNIT_TEST
    if (_after_retire_claim_hook != nullptr) {
        _after_retire_claim_hook(_after_retire_claim_hook_arg);
    }
#endif
    slot->retiring_tid.store(tid, std::memory_order_release);
    slot->recording_epoch.store(0, std::memory_order_release);
    slot->context_window_state.store(0, std::memory_order_release);
    if (_block_tracker != nullptr) {
        _block_tracker->retireSlot(slot_id, tid);
    }
    enqueueRetired(slot_id, slot);
}

void ThreadFilter::enqueueRetired(SlotID slot_id, Slot* slot) {
    // Count before the push: over-reporting only sends registrations to
    // the locked (exact) path; see capacityExhausted().
    _retired_count.fetch_add(1, std::memory_order_release);
    SlotID head = _retired_head.load(std::memory_order_relaxed);
    do {
        slot->retire_next.store(head, std::memory_order_relaxed);
    } while (!_retired_head.compare_exchange_weak(head, slot_id,
                                                  std::memory_order_release,
                                                  std::memory_order_relaxed));
}

void ThreadFilter::drainRetiredLocked() {
    // Take the whole list; the consumer never pops single nodes, so no ABA.
    // Reclaiming retired slots is correct whether or not admission is open.
    SlotID slot_id = _retired_head.exchange(-1, std::memory_order_acq_rel);
    while (slot_id >= 0) {
        Slot* slot = slotForId(slot_id);
        assert(slot != nullptr);
        // Read the link and tid before resetting them: the intrusive list is
        // consumed while it is unlinked.
        SlotID next = slot->retire_next.load(std::memory_order_relaxed);
        int retiring_tid = slot->retiring_tid.load(std::memory_order_relaxed);
        unindexSlot(slot_id, retiring_tid);
        if (_block_tracker != nullptr && !_block_tracker->retireSlot(slot_id, retiring_tid)) {
            enqueueRetired(slot_id, slot);
        } else {
            slot->retire_next.store(-1, std::memory_order_relaxed);
            slot->retiring_tid.store(-1, std::memory_order_release);
            pushToFreeList(slot_id);
        }
        _retired_count.fetch_sub(1, std::memory_order_release);  // after free or requeue
        slot_id = next;
    }
}

bool ThreadFilter::ensureTidIndexLocked() {
    if (_tid_index.load(std::memory_order_acquire) != nullptr) return true;
    TidIndex* tid_index = nullptr;
#ifdef UNIT_TEST
    if (!_tid_index_allocation_failure_for_test)
#endif
    {
        tid_index = new (std::nothrow) TidIndex();
    }
    if (tid_index == nullptr) return false;
    for (int i = 0; i < kTidIndexSize; ++i) {
        tid_index->entries[i].store(0, std::memory_order_relaxed);
    }
    // Pairs with the acquire loads in the lock-free lookups, which must see
    // the zeroed entries rather than uninitialized memory.
    _tid_index.store(tid_index, std::memory_order_release);
    NativeMem::record(NM_THREAD_FILTER, (long long)sizeof(TidIndex));
    return true;
}

bool ThreadFilter::pushToFreeList(SlotID slot_id) {
    // Lock-free sharded Treiber stack push
    const int shard = shardOfSlot(slot_id);
    auto& head      = _free_heads[shard].head; // private cache-line

    for (int i = 0; i < kFreeListSize; ++i) {
        int expected = -1;
        if (_free_list[i].value.compare_exchange_strong(
                expected, slot_id, std::memory_order_acq_rel)) {
            // Link node into this shard’s Treiber stack
            int old_head;
            do {
                old_head = head.load(std::memory_order_acquire);
                _free_list[i].next.store(old_head, std::memory_order_relaxed);
            } while (!head.compare_exchange_weak(old_head, i,
                       std::memory_order_release, std::memory_order_relaxed));
            _free_count.fetch_add(1, std::memory_order_release);
            return true;
        }
    }
    return false; // Free list full, slot is lost but this is rare
}

ThreadFilter::SlotID ThreadFilter::popFromFreeList() {
    // Lock-free sharded Treiber stack pop
    int hash = static_cast<int>(std::hash<std::thread::id>{}(std::this_thread::get_id()));
    int start = shardOf(hash);

    for (int pass = 0; pass < kShardCount; ++pass) {
        int s      = (start + pass) & (kShardCount - 1);
        auto& head = _free_heads[s].head;

        while (true) {
            int node = head.load(std::memory_order_acquire);
            if (node == -1) break;                 // shard empty → try next

            int next = _free_list[node].next.load(std::memory_order_relaxed);
            if (head.compare_exchange_weak(node, next,
                                           std::memory_order_release,
                                           std::memory_order_relaxed))
            {
                int id = _free_list[node].value.exchange(-1,
                              std::memory_order_relaxed);
                _free_list[node].next.store(-1, std::memory_order_relaxed);
                _free_count.fetch_sub(1, std::memory_order_release);
                return id;
            }
        }
    }
    return -1; // Empty list
}

void ThreadFilter::collect(std::vector<int>& tids) const {
    tids.clear();

    // Reserve space for efficiency
    // The eventual resize is not the bottleneck, so we reserve a reasonable size
    tids.reserve(512);

    // Scan only initialized chunks
    int num_chunks = _num_chunks.load(std::memory_order_relaxed);
    for (int chunk_idx = 0; chunk_idx < num_chunks; ++chunk_idx) {
        ChunkStorage* chunk = _chunks[chunk_idx].load(std::memory_order_acquire);
        if (chunk == nullptr) {
            continue;  // Skip unallocated chunks
        }

        for (const auto& slot : chunk->slots) {
            int slot_tid = slot.nativeTid();
            if (slot_tid != -1 && slot.inContextWindow()) {
                tids.push_back(slot_tid);
            }
        }
    }

    // Optional: shrink if we over-reserved significantly
    if (tids.capacity() > tids.size() * 2) {
        tids.shrink_to_fit();
    }
}

void ThreadFilter::collect(std::vector<ThreadEntry>& entries) const {
    entries.clear();
    entries.reserve(512);

    int num_chunks = _num_chunks.load(std::memory_order_relaxed);
    for (int chunk_idx = 0; chunk_idx < num_chunks; ++chunk_idx) {
        ChunkStorage* chunk = _chunks[chunk_idx].load(std::memory_order_acquire);
        if (chunk == nullptr) {
            continue;
        }

        for (int slot_idx = 0; slot_idx < kChunkSize; ++slot_idx) {
            Slot& slot = chunk->slots[slot_idx];
            int slot_tid = slot.nativeTid();
            if (slot_tid != -1 && slot.inContextWindow()) {
                SlotID slot_id = (chunk_idx << kChunkShift) | slot_idx;
                entries.push_back({slot_tid, slot_id, &slot, slot.lifecycleGeneration(),
                                   slot.recordingEpoch()});
            }
        }
    }
}

void ThreadFilter::clearActive() {
    int num_chunks = _num_chunks.load(std::memory_order_acquire);
    for (int chunk_idx = 0; chunk_idx < num_chunks; ++chunk_idx) {
        ChunkStorage* chunk = _chunks[chunk_idx].load(std::memory_order_acquire);
        if (chunk == nullptr) {
            continue;
        }

        for (auto& slot : chunk->slots) {
            // Cross-thread writer while owners are live: CAS.
            slot.exitContextWindowFromNonOwner();
        }
    }
    if (_block_tracker != nullptr) {
        _block_tracker->resetAll();
    }
}

void ThreadFilter::resetUnownedBlockedTails() {
    if (_block_tracker != nullptr) {
        _block_tracker->resetUnownedBlockedTails();
    }
}

void ThreadFilter::init(const char* filter, bool track_unfiltered_wall) {
    // Preserve the legacy filter contract: every non-empty value, including
    // "0", enables context filtering. Empty filter disables filtering; the
    // extra flag only retains metadata for unfiltered wall prechecks.
    bool context_filter = filter != nullptr && strlen(filter) > 0;
    bool unfiltered_tracking = track_unfiltered_wall && !context_filter;
    // Keep native ownership until thread teardown: an in-flight owner hook
    // can still carry its slot ID across this recording transition. The new
    // recording epoch makes old payload ineligible until its owner refreshes it.
    // Close registration while switching modes, serialized against the
    // in-lock admission check in registerThread().
    // Idle live owners still count against kMaxThreads between recordings;
    // reclaiming them here would allow a paused hook to write a new owner's slot.
    bool registry_active = unfiltered_tracking || context_filter;
    {
        std::lock_guard<std::mutex> lock(_registry_lock);
        drainRetiredLocked();
        _registry_active.store(false, std::memory_order_release);
        // Without an index no thread can register: keep the registry and
        // unfiltered tracking off, as when every registration fails.
        if (registry_active && !ensureTidIndexLocked()) {
            registry_active = false;
            unfiltered_tracking = false;
        }
        if (context_filter && _block_tracker != nullptr) {
            ensureLiveOwnerContextsLocked();
        }
    }
    RecordingEpoch epoch = 0;
    if (unfiltered_tracking) {
        epoch = _next_recording_epoch.fetch_add(1, std::memory_order_acq_rel) + 1;
        if (epoch == 0) {
            // Zero is reserved for inactive state. This can occur only after
            // 2^64 recording starts; skip it rather than publishing ambiguity.
            epoch = _next_recording_epoch.fetch_add(1, std::memory_order_acq_rel) + 1;
        }
    }
    _recording_epoch.store(epoch, std::memory_order_release);
    _track_unfiltered_wall.store(unfiltered_tracking,
                                 std::memory_order_release);
    _registry_active.store(registry_active, std::memory_order_release);
    _enabled.store(context_filter, std::memory_order_release);
}

void ThreadFilter::ensureLiveOwnerContextsLocked() {
    // Retained owners reuse slots through ensureOwnerSlot() without registering,
    // so a block chunk whose allocation failed is retried here, not by later registrations.
    const SlotID assigned = std::min<SlotID>(_next_index.load(std::memory_order_acquire), kMaxThreads);
    bool failed = false;
    for (SlotID first = 0; first < assigned; first += kChunkSize) {
        const SlotID end = std::min<SlotID>(first + kChunkSize, assigned);
        for (SlotID id = first; id < end; ++id) {
            if (slotForId(id)->nativeTid() >= 0) {
                ensureBlockStateLocked(first);
                failed |= !_block_tracker->ensureUnownedContextAllocated(first);
                break;
            }
        }
    }
    if (failed) Log::warn("Unowned wall context unavailable for some retained threads");
}

bool ThreadFilter::enabled() const {
    return _enabled.load(std::memory_order_acquire);
}

bool ThreadFilter::registryActive() const {
    return _registry_active.load(std::memory_order_acquire);
}

bool ThreadFilter::unfilteredWallTrackingActive() const {
    return _track_unfiltered_wall.load(std::memory_order_acquire);
}

ThreadFilter::RecordingEpoch ThreadFilter::recordingEpoch() const {
    return _recording_epoch.load(std::memory_order_acquire);
}

bool ThreadFilter::flushUnownedTails(bool blocking) {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    std::lock_guard<std::mutex> lock(_registry_lock);
    if (_block_tracker == nullptr) return true;
    bool flushed = true;
    int count = std::min(_next_index.load(std::memory_order_acquire), kMaxThreads);
    for (SlotID id = 0; id < count; ++id) {
        Slot* slot = slotForId(id);
        if (slot == nullptr) continue;
        int tid = slot->nativeTid();
        if (tid < 0) tid = slot->retiring_tid.load(std::memory_order_acquire);
        if (!_block_tracker->flushUnownedTail(id, tid, blocking)) flushed = false;
    }
    drainRetiredLocked();
    return flushed;
}

void ThreadFilter::collectRetainedTailTids(std::set<int>& tids) {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    std::lock_guard<std::mutex> lock(_registry_lock);
    if (_block_tracker == nullptr) return;
    int count = std::min(_next_index.load(std::memory_order_acquire), kMaxThreads);
    for (SlotID id = 0; id < count; ++id) {
        Slot* slot = slotForId(id);
        if (slot == nullptr) continue;
        if (!_block_tracker->hasPendingUnownedTail(id)) continue;
        int tid = slot->retiring_tid.load(std::memory_order_acquire);
        // retireThreadByTid() clears the native tid before it publishes retiring_tid; it stored
        // claiming_tid before the claim, so that names the tid in the gap. Locked unregistration
        // completes both steps under the lock this scan holds.
        if (tid < 0 && slot->nativeTid() < 0) tid = slot->claiming_tid.load(std::memory_order_acquire);
        if (tid >= 0) tids.insert(tid);
    }
}

void ThreadFilter::deactivateRecording() {
    // Close producer admission before invalidating the recording epoch.
    // Identities remain owned until thread teardown, including stopped gaps.
    // A new unfiltered epoch invalidates their old recording state. Serialize
    // against registerThread()'s in-lock recheck of _registry_active so a thread can't
    // publish a slot after this admission-closing store has been observed.
    std::lock_guard<std::mutex> lock(_registry_lock);
    drainRetiredLocked();
    _registry_active.store(false, std::memory_order_release);
    _enabled.store(false, std::memory_order_release);
    _track_unfiltered_wall.store(false, std::memory_order_release);
    _recording_epoch.store(0, std::memory_order_release);
}
