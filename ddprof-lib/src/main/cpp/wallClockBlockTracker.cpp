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
#include "wallClockBlockTracker.h"
#include "nativeMem.h"
#include "callTraceStorage.h"
#include "counters.h"
#include "signalSafety.h"
#include "tsc.h"
#include <algorithm>
#include <memory>
#include <new>

WallClockBlockTracker::~WallClockBlockTracker() {
    for (auto& slot_chunk : _chunks) {
        SlotChunk* chunk = slot_chunk.exchange(nullptr, std::memory_order_acq_rel);
        if (chunk != nullptr) {
            delete chunk;
            NativeMem::record(NM_WALL_BLOCK_TRACKER, -static_cast<long long>(sizeof(SlotChunk)));
        }
    }
    for (auto& pointer : _context_chunks) {
        UnownedContextChunk* chunk = pointer.exchange(nullptr, std::memory_order_acq_rel);
        if (chunk != nullptr) {
            delete chunk;
            NativeMem::record(NM_WALL_BLOCK_TRACKER, -static_cast<long long>(sizeof(UnownedContextChunk)));
        }
    }
}

bool WallClockBlockTracker::ensureAllocated(ThreadFilter::SlotID slot_id) {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    if (slot_id < 0 || slot_id >= ThreadFilter::kMaxThreads) {
        return false;
    }
    std::atomic<SlotChunk*>& slot_chunk = _chunks[slot_id >> ThreadFilter::kChunkShift];
    if (slot_chunk.load(std::memory_order_acquire) != nullptr) {
        return true;
    }
    std::unique_ptr<SlotChunk> fresh;
#ifdef UNIT_TEST
    if (!_allocation_failure.load(std::memory_order_acquire))
#endif
    {
        fresh.reset(new (std::nothrow) SlotChunk());
    }
    if (fresh == nullptr) {
        return false;
    }
#ifdef UNIT_TEST
    if (_allocation_hook != nullptr) {
        _allocation_hook(_allocation_hook_arg);
    }
#endif
    SlotChunk* expected = nullptr;
    if (slot_chunk.compare_exchange_strong(expected, fresh.get(), std::memory_order_acq_rel,
                                           std::memory_order_acquire)) {
        fresh.release();
        NativeMem::record(NM_WALL_BLOCK_TRACKER, static_cast<long long>(sizeof(SlotChunk)));
    }
    return true;
}

WallClockBlockTracker::SegmentState* WallClockBlockTracker::segmentForId(ThreadFilter::SlotID slot_id) const {
    SlotChunk* chunk = chunkForId(slot_id);
    return chunk != nullptr ? &chunk->segments[chunkOffset(slot_id)] : nullptr;
}

void WallClockBlockTracker::openSegment(ThreadFilter::SlotID slot_id, u64 generation, u64 start_ticks) {
    SegmentState* segment = segmentForId(slot_id);
    if (segment == nullptr) return;
    // Closing before the start[] store fails the CAS of a dump that read a stale run.
    u64 index = segment->control.fetch_and(kSegmentIndexBit, std::memory_order_acq_rel) & kSegmentIndexBit;
    segment->start[index].store(start_ticks, std::memory_order_release);
    segment->control.store((generation << kSegmentGenerationShift) | index, std::memory_order_release);
}

u64 WallClockBlockTracker::segmentAttempt(ThreadFilter::SlotID slot_id, u64 generation) const {
    SegmentState* segment = segmentForId(slot_id);
    return segment != nullptr && segment->attempt_generation == generation ? segment->attempt_ticks : 0;
}

void WallClockBlockTracker::stampSegmentAttempt(ThreadFilter::SlotID slot_id, u64 generation,
                                                u64 dump_ticks) {
    SegmentState* segment = segmentForId(slot_id);
    if (segment == nullptr) return;
    segment->attempt_generation = generation;
    segment->attempt_ticks = dump_ticks;
}

void WallClockBlockTracker::closeSegment(ThreadFilter::SlotID slot_id, u64 generation,
                                         BlockRunSnapshot* snapshot) {
    SegmentState* segment = segmentForId(slot_id);
    if (segment == nullptr) return;
    // Keeps the index: a dump that read this run writes only the other start[] entry.
    u64 control = segment->control.fetch_and(kSegmentIndexBit, std::memory_order_acq_rel);
    if (snapshot == nullptr || generation == 0 ||
        (control >> kSegmentGenerationShift) != generation) {
        return;
    }
    snapshot->segment_claimed = true;
    snapshot->segment_advanced = (control & kSegmentAdvancedBit) != 0;
    snapshot->segment_start = segment->start[control & kSegmentIndexBit].load(std::memory_order_acquire);
}

bool WallClockBlockTracker::readSegment(const SegmentState& state, OpenSegment& out) {
    u64 control = state.control.load(std::memory_order_acquire);
    if ((control >> kSegmentGenerationShift) == 0) return false;
    out.control = control;
    // A newer value here implies a newer control, so the caller's CAS then fails.
    out.start = state.start[control & kSegmentIndexBit].load(std::memory_order_acquire);
    return true;
}

bool WallClockBlockTracker::readOpenSegment(ThreadFilter::SlotID slot_id, OpenSegment& out) const {
    SegmentState* segment = segmentForId(slot_id);
    return segment != nullptr && readSegment(*segment, out);
}

bool WallClockBlockTracker::advanceOpenSegment(ThreadFilter::SlotID slot_id, const OpenSegment& read,
                                               u64 end_ticks, bool close_run) {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    SegmentState* segment = segmentForId(slot_id);
    if (segment == nullptr || read.generation() == 0) return false;
    u64 index = read.control & kSegmentIndexBit;
    u64 desired = index;
    if (!close_run) {
        u64 next = index ^ kSegmentIndexBit;
        segment->start[next].store(end_ticks, std::memory_order_release);
        desired = (read.control & ~kSegmentIndexBit) | kSegmentAdvancedBit | next;
    }
    u64 expected = read.control;
    return segment->control.compare_exchange_strong(expected, desired, std::memory_order_acq_rel,
                                                    std::memory_order_acquire);
}

u64 WallClockBlockTracker::enterBlockedRun(ThreadFilter* registry, ThreadFilter::SlotID slot_id,
                                           OSThreadState state, BlockRunOwner owner, u64 start_ticks
                                           TASK_BLOCK_DIAGNOSTIC_ONLY(, TaskBlockDiagnosticRecord* admitted_origin)) {
#ifdef UNIT_TEST
    if (_block_admission_hook != nullptr) {
        _block_admission_hook(_block_admission_hook_arg);
    }
#endif
#if defined(DEBUG) || defined(UNIT_TEST)
    TaskBlockDiagnosticRecord diagnostic{};
    TaskBlockDiagnosticRecord* diagnostic_ptr = &diagnostic;
    diagnostic = TaskBlockDiagnostics::identity(registry, slot_id);
    diagnostic.words[TaskBlockDiagnosticRecord::OWNER] = static_cast<u64>(owner);
    diagnostic.words[TaskBlockDiagnosticRecord::STATE] = static_cast<u64>(state);
#endif
    if (state == OSThreadState::UNKNOWN) {
        TASK_BLOCK_DIAGNOSTIC(ENTER_UNKNOWN_STATE, diagnostic_ptr, 0);
        return 0;
    }
    ThreadFilter::Slot* identity_slot = registry->slotForId(slot_id);
    BlockState* block_slot = slotForId(slot_id);
    if (identity_slot == nullptr) {
        TASK_BLOCK_DIAGNOSTIC(ENTER_NO_IDENTITY_SLOT, diagnostic_ptr, 0);
        return 0;
    }
    if (block_slot == nullptr) {
        TASK_BLOCK_DIAGNOSTIC(ENTER_NO_BLOCK_SLOT, diagnostic_ptr, 0);
        return 0;
    }
    u64 generation = 0;
    if (!block_slot->tryPrepareActiveBlockRun(identity_slot, owner, &generation,
                                              registry->unfilteredWallTrackingActive() TASK_BLOCK_DIAGNOSTIC_ONLY(, diagnostic_ptr))) {
        return 0;
    }
    openSegment(slot_id, generation, start_ticks != 0 ? start_ticks : TSC::ticks());
    block_slot->publishActiveBlockRun(state);
    u64 token = encodeBlockRunToken(slot_id, generation);
#if defined(DEBUG) || defined(UNIT_TEST)
    diagnostic.words[TaskBlockDiagnosticRecord::TOKEN] = token;
    diagnostic.words[TaskBlockDiagnosticRecord::ORIGIN_EPOCH] = diagnostic.words[TaskBlockDiagnosticRecord::CURRENT_EPOCH];
    diagnostic.words[TaskBlockDiagnosticRecord::VALID] |= TaskBlockDiagnosticRecord::HAS_ORIGIN;
    if (admitted_origin != nullptr) *admitted_origin = diagnostic;
#endif
    TASK_BLOCK_DIAGNOSTIC(ENTER_TOKEN_PUBLISHED, diagnostic_ptr, 0);
    return token;
}

static bool isActiveRun(const WallClockBlockTracker::BlockState* s, u64 generation
                         TASK_BLOCK_DIAGNOSTIC_ONLY(, TaskBlockDiagnosticRecord* diagnostic)) {
    if (s == nullptr) {
        TASK_BLOCK_DIAGNOSTIC(EXIT_NO_BLOCK_SLOT, diagnostic, 0);
        return false;
    }
    if (generation == 0) {
        TASK_BLOCK_DIAGNOSTIC(EXIT_ZERO_GENERATION, diagnostic, 0);
        return false;
    }
    OSThreadState state = s->activeBlockState();
#if defined(DEBUG) || defined(UNIT_TEST)
    diagnostic->words[TaskBlockDiagnosticRecord::OBSERVED_STATE] = static_cast<u64>(state);
    diagnostic->words[TaskBlockDiagnosticRecord::VALID] |= TaskBlockDiagnosticRecord::HAS_OBSERVED_STATE;
#endif
    if (state == OSThreadState::UNKNOWN) {
        TASK_BLOCK_DIAGNOSTIC(EXIT_STATE_UNKNOWN, diagnostic, 0);
        return false;
    }
    BlockRunOwner owner = s->activeBlockOwner();
#if defined(DEBUG) || defined(UNIT_TEST)
    diagnostic->words[TaskBlockDiagnosticRecord::OBSERVED_OWNER] = static_cast<u64>(owner);
    diagnostic->words[TaskBlockDiagnosticRecord::VALID] |= TaskBlockDiagnosticRecord::HAS_OBSERVED_OWNER;
#endif
    if (owner == BlockRunOwner::NONE) {
        TASK_BLOCK_DIAGNOSTIC(EXIT_OWNER_NONE, diagnostic, 0);
        return false;
    }
    u64 observed_generation = s->blockGeneration();
#if defined(DEBUG) || defined(UNIT_TEST)
    diagnostic->words[TaskBlockDiagnosticRecord::OBSERVED_GENERATION] = observed_generation;
    diagnostic->words[TaskBlockDiagnosticRecord::VALID] |= TaskBlockDiagnosticRecord::HAS_OBSERVED_GENERATION;
#endif
    if (observed_generation != generation) {
        TASK_BLOCK_DIAGNOSTIC(EXIT_GENERATION_MISMATCH, diagnostic, 0);
        return false;
    }
    return true;
}

bool WallClockBlockTracker::exitBlockedRun(ThreadFilter::SlotID slot_id, u64 generation) {
    BlockState* s = slotForId(slot_id);
#if defined(DEBUG) || defined(UNIT_TEST)
    TaskBlockDiagnosticRecord diagnostic{};
    TaskBlockDiagnosticRecord* diagnostic_ptr = &diagnostic;
    diagnostic.words[TaskBlockDiagnosticRecord::TOKEN] = encodeBlockRunToken(slot_id, generation);
    diagnostic.words[TaskBlockDiagnosticRecord::CURRENT_SLOT] = static_cast<u64>(slot_id);
    diagnostic.words[TaskBlockDiagnosticRecord::OPERATION] = 1;
#endif
    if (!isActiveRun(s, generation TASK_BLOCK_DIAGNOSTIC_ONLY(, diagnostic_ptr))) return false;
    // Owned-run fields only; the unowned-blocked tail survives the exit.
    closeSegment(slot_id);
    s->clearActiveBlockRun();
    TASK_BLOCK_DIAGNOSTIC(EXIT_MATCHED_AND_CLEARED, diagnostic_ptr, 0);
    return true;
}

bool WallClockBlockTracker::snapshotAndExitBlockedRun(ThreadFilter* registry,
                                                      ThreadFilter::SlotID slot_id,
                                                      u64 generation,
                                                      BlockRunSnapshot* snapshot
                                                      TASK_BLOCK_DIAGNOSTIC_ONLY(, const TaskBlockDiagnosticRecord* origin)) {
    ThreadFilter::Slot* identity_slot = registry->slotForId(slot_id);
    BlockState* s = slotForId(slot_id);
#if defined(DEBUG) || defined(UNIT_TEST)
    TaskBlockDiagnosticRecord diagnostic{};
    TaskBlockDiagnosticRecord* diagnostic_ptr = &diagnostic;
    diagnostic = origin == nullptr ? TaskBlockDiagnostics::identity(registry, slot_id,
        encodeBlockRunToken(slot_id, generation)) : *origin;
#endif
    if (identity_slot == nullptr) {
        TASK_BLOCK_DIAGNOSTIC(EXIT_NO_IDENTITY_SLOT, diagnostic_ptr, 0);
        return false;
    }
    if (!isActiveRun(s, generation TASK_BLOCK_DIAGNOSTIC_ONLY(, diagnostic_ptr))) return false;
    if (snapshot != nullptr) *snapshot = s->snapshotBlockRun(identity_slot);
    closeSegment(slot_id, generation, snapshot);
    s->clearActiveBlockRun();
    TASK_BLOCK_DIAGNOSTIC(EXIT_MATCHED_AND_CLEARED, diagnostic_ptr, 0);
    return true;
}

bool WallClockBlockTracker::flushUnownedTail(ThreadFilter::SlotID slot_id, int tid,
                                             bool blocking) {
    auto* block = slotForId(slot_id);
    if (block == nullptr ||
        block->unowned_blocked_pending_weight.load(std::memory_order_acquire) == 0) return true;
    // Standalone trackers have no recorder; their synthetic state needs no emission.
    return !_tail_flush || _tail_flush(slot_id, tid, blocking);
}

#if defined(DEBUG) || defined(UNIT_TEST)
static void observeInvalidation(WallClockBlockTracker::BlockState* block, int slot_id,
                                 TaskBlockStage stage) {
    if (block == nullptr) return;
    BlockRunOwner owner = block->activeBlockOwner();
    if (owner == BlockRunOwner::NONE) return;
    TaskBlockDiagnosticRecord record{};
    record.words[TaskBlockDiagnosticRecord::TOKEN] = WallClockBlockTracker::encodeBlockRunToken(slot_id, block->blockGeneration());
    record.words[TaskBlockDiagnosticRecord::CURRENT_SLOT] = static_cast<u64>(slot_id);
    record.words[TaskBlockDiagnosticRecord::OWNER] = static_cast<u64>(owner);
    record.words[TaskBlockDiagnosticRecord::STATE] = static_cast<u64>(block->activeBlockState());
    TaskBlockDiagnostics::observe(stage, &record);
}
#endif

bool WallClockBlockTracker::hasPendingUnownedTail(ThreadFilter::SlotID slot_id) const {
    auto* block = slotForId(slot_id);
    return block != nullptr &&
        block->unowned_blocked_pending_weight.load(std::memory_order_acquire) != 0;
}

bool WallClockBlockTracker::retireSlot(ThreadFilter::SlotID slot_id, int tid) {
    auto* block = slotForId(slot_id);
    if (block == nullptr) return true;
    TASK_BLOCK_DIAGNOSTIC_ONLY(observeInvalidation(block, slot_id, TaskBlockStage::INVALIDATE_RETIRE);)
    closeSegment(slot_id);
    block->clearActiveBlockRun();
    if (!flushUnownedTail(slot_id, tid)) return false;
    resetSlot(slot_id);
    return true;
}

void WallClockBlockTracker::resetSlot(ThreadFilter::SlotID slot_id) {
    BlockState* s = slotForId(slot_id);
    if (s != nullptr) {
        TASK_BLOCK_DIAGNOSTIC_ONLY(observeInvalidation(s, slot_id, TaskBlockStage::INVALIDATE_RESET);)
        closeSegment(slot_id);
        s->resetSlot();
    }
}

void WallClockBlockTracker::resetSlotForReuse(ThreadFilter::SlotID slot_id) {
    BlockState* s = slotForId(slot_id);
    if (s != nullptr) {
        TASK_BLOCK_DIAGNOSTIC_ONLY(observeInvalidation(s, slot_id, TaskBlockStage::INVALIDATE_REUSE);)
        // Ordinary reuse must not make a closed predecessor token valid again.
        // Saturation recovery relies on the previous native owner having exited.
        if (s->blockGeneration() == kMaxBlockRunGeneration) s->resetBlockGeneration();
        closeSegment(slot_id);
        s->resetSlot();
    }
}

void WallClockBlockTracker::resetAll() {
    for (int chunk_idx = 0; chunk_idx < ThreadFilter::kMaxChunks; ++chunk_idx) {
        SlotChunk* chunk = _chunks[chunk_idx].load(std::memory_order_acquire);
        if (chunk == nullptr) {
            continue;
        }
        for (int offset = 0; offset < ThreadFilter::kChunkSize; ++offset) {
            ThreadFilter::SlotID slot_id = (chunk_idx << ThreadFilter::kChunkShift) | offset;
            BlockState& s = chunk->slots[offset];
            TASK_BLOCK_DIAGNOSTIC_ONLY(observeInvalidation(&s, slot_id, TaskBlockStage::INVALIDATE_ALL);)
            closeSegment(slot_id);
            s.resetSlot();
        }
    }
}

void WallClockBlockTracker::clearActiveBlockRun(ThreadFilter::SlotID slot_id) {
    BlockState* s = slotForId(slot_id);
    if (s != nullptr && s->needsActiveBlockRunClear()) {
        TASK_BLOCK_DIAGNOSTIC_ONLY(observeInvalidation(s, slot_id, TaskBlockStage::INVALIDATE_CONTEXT);)
        closeSegment(slot_id);
        s->clearActiveBlockRun();
    }
}

u64 WallClockBlockTracker::resetUnownedBlockedTails() {
    u64 dropped = 0;
    for (int chunk_idx = 0; chunk_idx < ThreadFilter::kMaxChunks; ++chunk_idx) {
        SlotChunk* chunk = _chunks[chunk_idx].load(std::memory_order_acquire);
        if (chunk == nullptr) {
            continue;
        }
        for (int offset = 0; offset < ThreadFilter::kChunkSize; ++offset) {
            dropped += chunk->slots[offset].unowned_blocked_pending_weight.load(std::memory_order_acquire);
            chunk->slots[offset].resetUnownedBlockedSampling();
            // Segments outlive a reset tail; their epochs belong to the released recording.
            clearUnownedWeightSegments((chunk_idx << ThreadFilter::kChunkShift) | offset);
        }
    }
    return dropped;
}

bool WallClockBlockTracker::hasActiveBlockRun(ThreadFilter::SlotID slot_id) const {
    const BlockState* s = slotForId(slot_id);
    return s != nullptr && s->activeBlockOwner() != BlockRunOwner::NONE;
}

bool WallClockBlockTracker::isOwnedBlockSuppressionCandidate(ThreadFilter* registry,
                                                             const ThreadEntry& entry) const {
    u64 generation = 0;
    bool already_sampled = false;
    return ownedBlockGeneration(registry, entry, generation, already_sampled) &&
           already_sampled;
}

bool WallClockBlockTracker::ownedBlockGeneration(ThreadFilter* registry,
                                                 const ThreadEntry& entry,
                                                 u64& generation,
                                                 bool& already_sampled) const {
    ThreadFilter::Slot* identity_slot = entry.slot;
    if (!registry->unfilteredWallTrackingActive() || identity_slot == nullptr ||
        identity_slot->nativeTid() != entry.tid ||
        identity_slot->lifecycleGeneration() != entry.lifecycle_generation) {
        return false;
    }
    BlockState* slot = slotForId(entry.slot_id);
    if (slot == nullptr) {
        return false;
    }

    // active_block_state publishes the rest of the block-run payload. Acquire
    // it before reading the context epoch, owner, or generation so those reads
    // observe the stores that preceded publishActiveBlockRun().
    OSThreadState state = slot->activeBlockState();
    if (!isPrecheckSuppressionState(state)) return false;

    ThreadFilter::RecordingEpoch epoch = registry->recordingEpoch();
    if (epoch == 0 || entry.recording_epoch != epoch ||
        identity_slot->recordingEpoch() != epoch ||
        !slot->activeBlockRemainedOutsideContextWindow(identity_slot)) {
        return false;
    }

    u64 block_generation = slot->blockGeneration();
    BlockRunOwner owner = slot->activeBlockOwner();
    u64 sampled_generation = slot->sampledBlockGeneration();
    if (owner == BlockRunOwner::NONE) return false;

#ifdef UNIT_TEST
    if (_suppression_snapshot_hook != nullptr) {
        _suppression_snapshot_hook(_suppression_snapshot_hook_arg);
    }
#endif

    // entry supplies native identity, lifecycle and recording epoch, not block payload.
    // Revalidate that identity and the block payload sampled within this call before
    // accepting a snapshot assembled from independent atomics.
    if (slot->activeBlockOwner() != owner ||
        slot->blockGeneration() != block_generation ||
        slot->activeBlockState() != state ||
        identity_slot->nativeTid() != entry.tid ||
        identity_slot->lifecycleGeneration() != entry.lifecycle_generation ||
        slot->sampledBlockGeneration() != sampled_generation) {
        return false;
    }
    if (registry->recordingEpoch() != epoch || identity_slot->recordingEpoch() != epoch ||
        !slot->activeBlockRemainedOutsideContextWindow(identity_slot)) {
        return false;
    }
    generation = block_generation;
    // A first wall signal can interrupt native I/O before its completion hook.
    // Native owners capture synchronously at exit, unlike Java/JVMTI owners.
    already_sampled = owner == BlockRunOwner::NATIVE || sampled_generation == block_generation;
    return true;
}

#ifdef UNIT_TEST
size_t WallClockBlockTracker::storageSize() {
    return sizeof(SlotChunk);
}

size_t WallClockBlockTracker::unownedContextChunkSizeForTest() {
    return sizeof(UnownedContextChunk);
}

bool WallClockBlockTracker::exchangeUnownedContextAllocationFailureForTest(bool fail) {
    return _context_allocation_failure.exchange(fail, std::memory_order_acq_rel);
}

void WallClockBlockTracker::setUnownedContextPublicationForTest(ThreadFilter::SlotID slot_id,
                                                               u64 publication) {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    auto* cell = unownedContextCell(slot_id);
    assert(cell != nullptr);
    if (cell != nullptr) cell->publication.store(publication, std::memory_order_release);
}
#endif

void WallClockBlockTracker::setUnownedContextSnapshotsNeeded(bool needed) {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    _context_snapshots_needed.store(needed, std::memory_order_release);
}

bool WallClockBlockTracker::ensureUnownedContextAllocated(ThreadFilter::SlotID slot_id) {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    if (slot_id < 0 || slot_id >= ThreadFilter::kMaxThreads) return false;
    if (!_context_snapshots_needed.load(std::memory_order_acquire)) return true;
    auto& pointer = _context_chunks[slot_id >> ThreadFilter::kChunkShift];
    if (pointer.load(std::memory_order_acquire) != nullptr) return true;
#ifdef UNIT_TEST
    if (_context_allocation_failure.load(std::memory_order_acquire)) {
        Counters::increment(WC_UNOWNED_CONTEXT_ALLOCATION_FAILED);
        return false;
    }
#endif
    std::unique_ptr<UnownedContextChunk> fresh(new (std::nothrow) UnownedContextChunk());
    if (!fresh) {
        Counters::increment(WC_UNOWNED_CONTEXT_ALLOCATION_FAILED);
        return false;
    }
    // All callers hold the same registry mutex (or are quiescent tests).
    // No competing allocator or fallible operation follows allocation, so no
    // rejected allocation needs freeing inside the registry critical section.
    pointer.store(fresh.release(), std::memory_order_release);
    NativeMem::record(NM_WALL_BLOCK_TRACKER, static_cast<long long>(sizeof(UnownedContextChunk)));
    return true;
}

WallClockBlockTracker::UnownedContextCell* WallClockBlockTracker::unownedContextCell(
        ThreadFilter::SlotID slot_id) const {
    if (slot_id < 0 || slot_id >= ThreadFilter::kMaxThreads) return nullptr;
    auto* chunk = _context_chunks[slot_id >> ThreadFilter::kChunkShift].load(std::memory_order_acquire);
    // Unsigned: clang 14 at -O0 on aarch64 folds the signed mask into a sign-extending
    // byte load, so offsets 128..255 index cells[-128..-1]. Drop once clang 15+ is the floor.
    const u32 cell_index = static_cast<u32>(slot_id) & ThreadFilter::kChunkMask;
    return chunk != nullptr ? &chunk->cells[cell_index] : nullptr;
}

bool WallClockBlockTracker::canPublishUnownedContext(ThreadFilter::SlotID slot_id) const {
    if (!_context_snapshots_needed.load(std::memory_order_acquire)) return false;
    auto* cell = unownedContextCell(slot_id);
    if (cell == nullptr) return false;
    u64 publication = cell->publication.load(std::memory_order_acquire);
    return (publication & 1) == 0 && publication != UINT64_MAX - 1;
}

bool WallClockBlockTracker::readUnownedContext(ThreadFilter::SlotID slot_id, Context& context,
                                              u64& publication) const {
    publication = 0;
    auto* cell = unownedContextCell(slot_id);
    auto* block = slotForId(slot_id);
    if (cell == nullptr || block == nullptr) return false;
    u64 before = cell->publication.load(std::memory_order_acquire);
    if (before == 0 || (before & 1) != 0) return false;
    context.spanId = cell->words[0].load(std::memory_order_acquire);
    context.rootSpanId = cell->words[1].load(std::memory_order_acquire);
    for (int i = 0; i < kContextTagWords; ++i) {
        u64 pair = cell->words[i + kContextIdWords].load(std::memory_order_acquire);
        context.setTag(i * 2, static_cast<u32>(pair));
        context.setTag(i * 2 + 1, static_cast<u32>(pair >> 32));
    }
#ifdef UNIT_TEST
    if (_context_read_hook != nullptr) _context_read_hook(_context_read_hook_arg);
#endif
    u64 root = block->unowned_blocked_call_trace_id.load(std::memory_order_acquire);
    u64 after = cell->publication.load(std::memory_order_acquire);
    if (before != after || root == 0) return false;
    publication = before;
    return true;
}

// One bounded ownership attempt. Every operation while owned is a trusted
// atomic access; no stack walk or fault-recovery jump may cross this scope.
class UnownedContextPublication {
    std::atomic<u64>& sequence;
    u64 next = 0;
public:
    explicit UnownedContextPublication(std::atomic<u64>& value) : sequence(value) {
        u64 even = sequence.load(std::memory_order_acquire);
        if ((even & 1) == 0 && even != UINT64_MAX - 1 &&
            sequence.compare_exchange_strong(even, even + 1, std::memory_order_acq_rel,
                                               std::memory_order_acquire)) {
            next = even + 2;
        }
    }
    ~UnownedContextPublication() {
        if (owned()) sequence.store(next, std::memory_order_release);
    }
    bool owned() const { return next != 0; }
    UnownedContextPublication(const UnownedContextPublication&) = delete;
    UnownedContextPublication& operator=(const UnownedContextPublication&) = delete;
};

bool WallClockBlockTracker::deferUnownedWeight(ThreadFilter::SlotID slot_id, u64 epoch_start) {
    auto* cell = unownedContextCell(slot_id);
    auto* block = slotForId(slot_id);
    if (cell == nullptr || block == nullptr || epoch_start == 0) return false;
    // A matching live segment wins over an empty one so a partial tail flush
    // cannot split the open epoch across two segments.
    for (auto& segment : cell->segments) {
        u64 weight = segment.weight.load(std::memory_order_acquire);
        if (weight != 0 && segment.epoch_start.load(std::memory_order_acquire) == epoch_start) {
            segment.weight.store(weight + 1, std::memory_order_release);
            block->unowned_blocked_pending_weight.fetch_add(1, std::memory_order_release);
            return true;
        }
    }
    for (auto& segment : cell->segments) {
        if (segment.weight.load(std::memory_order_acquire) == 0) {
            segment.epoch_start.store(epoch_start, std::memory_order_release);
            segment.weight.store(1, std::memory_order_release);
            block->unowned_blocked_pending_weight.fetch_add(1, std::memory_order_release);
            return true;
        }
    }
    return false;
}

size_t WallClockBlockTracker::copyUnownedWeightSegments(ThreadFilter::SlotID slot_id,
                                                       WeightSegment* segments) const {
    auto* cell = unownedContextCell(slot_id);
    if (cell == nullptr) return 0;
    size_t count = 0;
    for (size_t i = 0; i < kMaxWeightSegments; ++i) {
        u64 weight = cell->segments[i].weight.load(std::memory_order_acquire);
        if (weight != 0) {
            segments[count++] = {cell->segments[i].epoch_start.load(std::memory_order_acquire), weight, i};
        }
    }
    return count;
}

WallClockBlockTracker::PendingUnownedWeight WallClockBlockTracker::pendingUnownedWeightForTest(
        const ThreadFilter& registry, int tid) const {
    PendingUnownedWeight result;
    ThreadEntry entry{};
    entry.tid = tid;
    if (!registry.lookupThreadEntry(entry, registry.recordingEpoch())) return result;
    auto* block = slotForId(entry.slot_id);
    if (block == nullptr) return result;
    result.total = block->unowned_blocked_pending_weight.load(std::memory_order_acquire);
    WeightSegment segments[kMaxWeightSegments];
    size_t count = copyUnownedWeightSegments(entry.slot_id, segments);
    for (size_t i = 0; i < count; ++i) {
        result.max_segment = std::max(result.max_segment, segments[i].weight);
    }
    return result;
}

bool WallClockBlockTracker::unownedWeightMatchesEpoch(ThreadFilter::SlotID slot_id,
                                                     u64 epoch_start) const {
    WeightSegment segments[kMaxWeightSegments];
    size_t count = copyUnownedWeightSegments(slot_id, segments);
    u64 weight = 0;
    for (size_t i = 0; i < count; ++i) {
        if (segments[i].epoch_start != epoch_start) return false;
        weight += segments[i].weight;
    }
    auto* block = slotForId(slot_id);
    return block != nullptr && weight == block->unowned_blocked_pending_weight.load(std::memory_order_acquire);
}

void WallClockBlockTracker::commitUnownedWeightSegment(ThreadFilter::SlotID slot_id,
                                                      const WeightSegment& segment) {
    auto* cell = unownedContextCell(slot_id);
    auto* block = slotForId(slot_id);
    if (cell == nullptr || block == nullptr) return;
    auto& retained = cell->segments[segment.index];
    if (retained.epoch_start.load(std::memory_order_acquire) == segment.epoch_start) {
        u64 expected = segment.weight;
        if (retained.weight.compare_exchange_strong(expected, 0, std::memory_order_acq_rel)) {
            block->unowned_blocked_pending_weight.fetch_sub(segment.weight, std::memory_order_release);
        }
    }
}

void WallClockBlockTracker::clearUnownedWeightSegments(ThreadFilter::SlotID slot_id) {
    auto* cell = unownedContextCell(slot_id);
    if (cell != nullptr) {
        for (auto& segment : cell->segments) segment.weight.store(0, std::memory_order_release);
    }
}

bool WallClockBlockTracker::publishUnownedTrace(ThreadFilter::SlotID slot_id, u64 trace_id,
                                                OSThreadState state, const Context& context) {
    // The root bit lives in the block chunk, so a root never names an unallocated chunk.
    SlotChunk* chunk = chunkForId(slot_id);
    auto* cell = unownedContextCell(slot_id);
    if (chunk == nullptr || cell == nullptr || trace_id == 0 ||
        !_context_snapshots_needed.load(std::memory_order_acquire)) return false;
    UnownedContextPublication publication(cell->publication);
    if (!publication.owned()) return false;
    const u32 offset = chunkOffset(slot_id);
    if (chunk->slots[offset].unowned_blocked_pending_weight.load(std::memory_order_acquire) == 0) {
        clearUnownedWeightSegments(slot_id);
    }
#ifdef UNIT_TEST
    if (_context_publication_hook != nullptr) _context_publication_hook(0, _context_publication_hook_arg);
#endif
    for (int word = 0; word < kContextWords; ++word) {
        u64 value = word == 0 ? context.spanId : context.rootSpanId;
        if (word >= kContextIdWords) {
            int tag = (word - kContextIdWords) * 2;
            value = static_cast<u64>(context.getTag(tag)) |
                    (static_cast<u64>(context.getTag(tag + 1)) << 32);
        }
        cell->words[word].store(value, std::memory_order_release);
#ifdef UNIT_TEST
        if (_context_publication_hook != nullptr) {
            _context_publication_hook(word + 1, _context_publication_hook_arg);
        }
#endif
    }
    chunk->slots[offset].recordUnownedBlockedSample(trace_id, state);
    chunk->roots[offset / 64].fetch_or(1ULL << (offset % 64), std::memory_order_release);
    return true;
}

#ifdef UNIT_TEST
void WallClockBlockTracker::publishUnownedTrace(ThreadFilter::SlotID slot_id, u64 trace_id,
                                                OSThreadState state) {
    SlotChunk* chunk = chunkForId(slot_id);
    if (chunk == nullptr) return;
    const u32 offset = chunkOffset(slot_id);
    chunk->slots[offset].recordUnownedBlockedSample(trace_id, state);
    chunk->roots[offset / 64].fetch_or(1ULL << (offset % 64), std::memory_order_release);
}
#endif

// Visits each root of every allocated chunk as (chunk, root word, bit, global id). Chunks are
// never unpublished, and callers exclude publication through the recording stripes,
// so a set bit cannot appear in a chunk the walk already passed.
template <typename Visit>
void WallClockBlockTracker::forEachRoot(Visit&& visit) const {
    for (int chunk_idx = 0; chunk_idx < ThreadFilter::kMaxChunks; ++chunk_idx) {
        SlotChunk* chunk = _chunks[chunk_idx].load(std::memory_order_acquire);
        if (chunk == nullptr) continue;
        for (u32 word = 0; word < chunk->roots.size(); ++word) {
            u64 bits = chunk->roots[word].load(std::memory_order_acquire);
            while (bits != 0) {
                const u32 bit = static_cast<u32>(__builtin_ctzll(bits));
                visit(*chunk, word, bit,
                      static_cast<ThreadFilter::SlotID>((chunk_idx << ThreadFilter::kChunkShift) |
                                                        (word * 64 + bit)));
                bits &= bits - 1;
            }
        }
    }
}

void WallClockBlockTracker::collectLiveTraceIds(CallTraceIdSet& live) {
    forEachRoot([&](SlotChunk& chunk, u32 word, u32 bit, ThreadFilter::SlotID) {
        const u64 id = chunk.slots[word * 64 + bit].unowned_blocked_call_trace_id.load(
            std::memory_order_acquire);
        if (id == 0) {
            // Only this collector prunes. Lifecycle resets never clear a bit,
            // and publication is excluded by the recording stripes.
            chunk.roots[word].fetch_and(~(1ULL << bit), std::memory_order_release);
        } else if (id != CallTraceStorage::DROPPED_TRACE_ID) {
            live.insert(id);
        }
    });
}

void WallClockBlockTracker::collectUnownedEpochStarts(EpochStarts& epochs) const {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    forEachRoot([&](SlotChunk& chunk, u32 word, u32 bit, ThreadFilter::SlotID slot_id) {
        const u32 offset = word * 64 + bit;
        if (chunk.slots[offset].unowned_blocked_call_trace_id.load(std::memory_order_acquire) != 0) {
            WeightSegment segments[kMaxWeightSegments];
            size_t count = copyUnownedWeightSegments(slot_id, segments);
            for (size_t i = 0; i < count; ++i) epochs.push_back(segments[i].epoch_start);
        }
    });
    std::sort(epochs.begin(), epochs.end());
    epochs.erase(std::unique(epochs.begin(), epochs.end()), epochs.end());
}

void WallClockBlockTracker::onUnpreservedTraceIds(const CallTraceIdSet& failed) {
    if (failed.empty()) return;
    forEachRoot([&](SlotChunk& chunk, u32 word, u32 bit, ThreadFilter::SlotID) {
        auto& cached = chunk.slots[word * 64 + bit].unowned_blocked_call_trace_id;
        u64 id = cached.load(std::memory_order_acquire);
        if (id != 0 && id != CallTraceStorage::DROPPED_TRACE_ID && failed.count(id) != 0 &&
            cached.compare_exchange_strong(id, CallTraceStorage::DROPPED_TRACE_ID,
                                           std::memory_order_acq_rel,
                                           std::memory_order_acquire)) {
            Counters::increment(WC_UNOWNED_BLOCKED_TRACE_PRESERVATION_FAILED);
        }
    });
}
