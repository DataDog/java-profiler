/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "referenceChainFrontier.h"
#include "counters.h"
#include "log.h"
#include "rcDebugLevel.h"
#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>

FrontierTable::FrontierTable(int max_cap)
    : _table_size(0), _table_cap(0), _table_max_cap(std::max(max_cap, 0)),
      _table(nullptr) {
  _table_cap = std::min(INITIAL_TABLE_CAPACITY, _table_max_cap);
  if (_table_cap > 0) {
    _table = (FrontierEntry *)calloc(_table_cap, sizeof(FrontierEntry));
    if (_table == nullptr) {
      _table_cap = 0;
    }
  }
  Counters::increment(REFERENCE_CHAIN_FRONTIER_TABLE_BYTES,
                       (jlong)_table_cap * sizeof(FrontierEntry));
  Counters::increment(REFERENCE_CHAIN_FRONTIER_TABLE_CAPACITY, _table_cap);
}

FrontierTable::~FrontierTable() {
  Counters::increment(REFERENCE_CHAIN_FRONTIER_TABLE_BYTES,
                       -(jlong)_table_cap * sizeof(FrontierEntry));
  Counters::increment(REFERENCE_CHAIN_FRONTIER_TABLE_CAPACITY, -_table_cap);
  free(_table);
}

void FrontierTable::resetCapacityForTest(int max_cap) {
  ExclusiveLockGuard guard(&_table_lock);
  Counters::increment(REFERENCE_CHAIN_FRONTIER_TABLE_BYTES,
                       -(jlong)_table_cap * sizeof(FrontierEntry));
  Counters::increment(REFERENCE_CHAIN_FRONTIER_TABLE_CAPACITY, -_table_cap);
  free(_table);
  _table = nullptr;
  _table_max_cap = std::max(max_cap, 0);
  _table_cap = std::min(INITIAL_TABLE_CAPACITY, _table_max_cap);
  if (_table_cap > 0) {
    _table = (FrontierEntry *)calloc(_table_cap, sizeof(FrontierEntry));
    if (_table == nullptr) {
      _table_cap = 0;
    }
  }
  Counters::increment(REFERENCE_CHAIN_FRONTIER_TABLE_BYTES,
                       (jlong)_table_cap * sizeof(FrontierEntry));
  Counters::increment(REFERENCE_CHAIN_FRONTIER_TABLE_CAPACITY, _table_cap);
  _table_size.store(0, std::memory_order_relaxed);
}

bool FrontierTable::growLocked(int required_cap) {
  if (required_cap <= _table_cap) {
    return true;
  }
  if (_table_cap >= _table_max_cap) {
    return false;
  }

  int newcap = _table_cap;
  while (newcap < required_cap && newcap < _table_max_cap) {
    newcap = newcap == 0 ? std::min(INITIAL_TABLE_CAPACITY, _table_max_cap)
                          : std::min(newcap * 2, _table_max_cap);
  }
  if (newcap <= _table_cap) {
    return false;
  }

  FrontierEntry *tmp =
      (FrontierEntry *)realloc(_table, sizeof(FrontierEntry) * newcap);
  if (tmp == nullptr) {
    Log::debug(
        "ReferenceChains: frontier table resize to %d entries failed", newcap);
    return false;
  }
  // Zero the grown region so lookup() never returns garbage for a not-yet-inserted slot.
  memset(tmp + _table_cap, 0, sizeof(FrontierEntry) * (newcap - _table_cap));
  Counters::increment(REFERENCE_CHAIN_FRONTIER_TABLE_BYTES,
                       (jlong)(newcap - _table_cap) * sizeof(FrontierEntry));
  Counters::increment(REFERENCE_CHAIN_FRONTIER_TABLE_CAPACITY,
                       newcap - _table_cap);
  _table = tmp;
  _table_cap = newcap;
  return _table_cap >= required_cap;
}

bool FrontierTable::insert(jlong tag, jlong parent_tag, u32 referrer_klass,
                            u32 depth, u8 state, u8 root_kind,
                            jlong class_tag, jint referrer_field_index,
                            u8 edge_kind, jlong referrer_class_tag) {
  if (tag <= 0 || tag - 1 >= (jlong)INT_MAX) {
    return false;
  }
  int idx = (int)(tag - 1);

  // Exclusive lock for the whole write (growLocked() already requires it) - a shared lock here
  // would not exclude lookup()'s own shared-mode read of the same slot, letting a concurrent reader
  // observe a torn entry.
  int cap_seen;
  {
    ExclusiveLockGuard guard(&_table_lock);
    if (idx < _table_cap || growLocked(idx + 1)) {
      _table[idx].parent_tag = parent_tag;
      _table[idx].referrer_klass = referrer_klass;
      _table[idx].depth = depth;
      _table[idx].state = state;
      _table[idx].root_kind = root_kind;
      _table[idx].root_report_attempt = 0;
      _table[idx].root_report_kind_mask = 0;
      _table[idx].root_report_sweep_attempt = 0;
      _table[idx].anchor_rotation_flags = 0;
      _table[idx].class_tag = class_tag;
      _table[idx].leak_tag = 0;
      _table[idx].leak_tag_incarnation = 0;
      _table[idx].referrer_field_index = referrer_field_index;
      _table[idx].edge_kind = edge_kind;
      _table[idx].referrer_class_tag = referrer_class_tag;

      // Published under the same exclusive lock as the slot write: advancing
      // _table_size only after unlock lets a concurrent insert for a higher index
      // CAS the size past this entry's idx first, and a shared-lock reader then
      // passes its `idx < _table_size` check on a value published outside the
      // lock - reading this slot before its write is guaranteed visible. Keeping
      // the write+publish pair inside the lock makes the size an exact bound on
      // fully-written slots for every lock-ordered reader.
      int sz = _table_size.load(std::memory_order_relaxed);
      while (sz < idx + 1 &&
             !_table_size.compare_exchange_weak(sz, idx + 1,
                                                 std::memory_order_relaxed)) {
      }
      return true;
    }
    cap_seen = _table_cap;
  }
  Log::debug("ReferenceChains: frontier table capacity exhausted "
             "(cap=%d, max=%d, tag=%lld)",
             cap_seen, _table_max_cap, (long long)tag);
  return false;
}

bool FrontierTable::lookup(jlong tag, FrontierEntry *out) {
  if (tag <= 0 || tag - 1 >= (jlong)INT_MAX) {
    return false;
  }
  int idx = (int)(tag - 1);

  bool found = false;
  SharedLockGuard guard(&_table_lock);
  if (idx < _table_size) {
    *out = _table[idx];
    found = true;
  }
  return found;
}

bool FrontierTable::lookupLocked(jlong tag, FrontierEntry *out) const {
  if (tag <= 0 || tag - 1 >= (jlong)INT_MAX) {
    return false;
  }
  int idx = (int)(tag - 1);
  if (idx < _table_size) {
    *out = _table[idx];
    return true;
  }
  return false;
}

void FrontierTable::clear(jlong tag) {
  if (tag <= 0 || tag - 1 >= (jlong)INT_MAX) {
    return;
  }
  int idx = (int)(tag - 1);

  // Exclusive lock: this mutates a slot lookup() may be reading concurrently under its own shared
  // lock (see insert()'s own comment above).
  ExclusiveLockGuard guard(&_table_lock);
  if (idx < _table_size) {
    _table[idx].state = FrontierEntryState::ABANDONED;
  }
}

void FrontierTable::markEdge(jlong tag) {
  if (tag <= 0 || tag - 1 >= (jlong)INT_MAX) {
    return;
  }
  int idx = (int)(tag - 1);

  ExclusiveLockGuard guard(&_table_lock);
  if (idx < _table_size) {
    _table[idx].state = FrontierEntryState::EDGE;
  }
}

void FrontierTable::markExpanded(jlong tag) {
  if (tag <= 0 || tag - 1 >= (jlong)INT_MAX) {
    return;
  }
  int idx = (int)(tag - 1);

  ExclusiveLockGuard guard(&_table_lock);
  if (idx < _table_size) {
    _table[idx].state = FrontierEntryState::EXPANDED;
  }
}

void FrontierTable::updateRootKind(jlong tag, u8 root_kind) {
  if (tag <= 0 || tag - 1 >= (jlong)INT_MAX) {
    return;
  }
  int idx = (int)(tag - 1);

  ExclusiveLockGuard guard(&_table_lock);
  if (idx < _table_size) {
    _table[idx].root_kind = root_kind;
  }
}

static u16 sweepStampSeq(u32 attempt_id) {
  u32 seq = attempt_id & ~FrontierRootReport::STATIC_SWEEP_ATTEMPT_BIT;
  if (seq == 0) {
    return 0;
  }
  return static_cast<u16>(((seq - 1U) % 65535U) + 1U);
}

void FrontierTable::markRootReportObserved(jlong tag, u8 root_kind,
                                           u32 attempt_id,
                                           bool static_sweep) {
  u8 kind_bit = root_kind == JVMTI_HEAP_REFERENCE_STATIC_FIELD
                    ? FrontierRootReport::STATIC_FIELD_MASK
                    : root_kind == JVMTI_HEAP_REFERENCE_JNI_GLOBAL
                          ? FrontierRootReport::JNI_GLOBAL_MASK
                          : 0;
  if (kind_bit == 0 || attempt_id == 0 || tag <= 0 ||
      tag - 1 >= (jlong)INT_MAX ||
      (static_sweep && root_kind != JVMTI_HEAP_REFERENCE_STATIC_FIELD)) {
    return;
  }
  int idx = (int)(tag - 1);
  if (static_sweep) {
    // Maps sequential attempt ids mod 65,535 into [1..65535], reserving 0 for never-stamped.
    const u16 sweep_seq = sweepStampSeq(attempt_id);
    if (sweep_seq == 0) {
      return;
    }
    {
      SharedLockGuard guard(&_table_lock);
      if (idx >= _table_size) {
        return;
      }
      const bool chain_attached = _table[idx].parent_tag != 0;
      if (chain_attached
              ? (u32)_table[idx].referrer_class_tag == attempt_id
              : _table[idx].root_report_sweep_attempt == sweep_seq) {
        return;
      }
    }
    ExclusiveLockGuard guard(&_table_lock);
    if (idx < _table_size) {
      // The sweep stamp never touches root_report_attempt: a root-attached write there
      // would displace the enumeration stamp and restage the weaker JNI-global report on
      // every retry (the starvation the stamp machinery prevents). Chain-attached
      // entries keep the referrer_class_tag stamp - reconstructChain never reads that
      // field on a parented entry.
      if (_table[idx].parent_tag != 0) {
        _table[idx].referrer_class_tag = (jlong)attempt_id;
      } else {
        _table[idx].root_report_sweep_attempt = sweep_seq;
      }
    }
    return;
  }
  {
    SharedLockGuard guard(&_table_lock);
    if (idx >= _table_size ||
        (_table[idx].root_report_attempt == attempt_id &&
         (_table[idx].root_report_kind_mask & kind_bit) != 0)) {
      return;
    }
  }
  ExclusiveLockGuard guard(&_table_lock);
  if (idx < _table_size) {
    if (_table[idx].root_report_attempt != attempt_id) {
      _table[idx].root_report_attempt = attempt_id;
      _table[idx].root_report_kind_mask = kind_bit;
    } else {
      _table[idx].root_report_kind_mask |= kind_bit;
    }
  }
}

bool FrontierTable::rootReportCompleted(jlong tag, u8 root_kind,
                                        bool anchor_indexed, u32 attempt_id,
                                        u32 previous_attempt_id,
                                        bool retrying_incomplete,
                                        bool *weaker_root_noop,
                                        bool static_sweep,
                                        u32 retry_base_id) {
  if (weaker_root_noop != nullptr) {
    *weaker_root_noop = false;
  }
  if (tag <= 0 || tag - 1 >= (jlong)INT_MAX) {
    return false;
  }
  int idx = (int)(tag - 1);
  SharedLockGuard guard(&_table_lock);
  if (idx >= _table_size) {
    return false;
  }
  const FrontierEntry &entry = _table[idx];
  // A retry sequence widens the recognized-stamp window to every attempt in it, else alternating
  // oversized groups ping-pong (each retry restages the group the one-attempt window dropped).
  // The window expires with the sequence; static-sweep stamps (high attempt bit) never fall in it.
  const bool retry_sequence_seen = retrying_incomplete && retry_base_id != 0 &&
      retry_base_id <= attempt_id &&
      entry.root_report_attempt >= retry_base_id &&
      entry.root_report_attempt <= attempt_id &&
      (entry.root_report_attempt & FrontierRootReport::STATIC_SWEEP_ATTEMPT_BIT) == 0;
  // Static attribution stays authoritative, but an unseen evicted anchor may re-enlist.
  // An index hit or accepted retry stamp suppresses restaging of the weaker report. The old
  // static-sweep stamp alone must NOT suppress: after a static edge disappears and FIFO eviction
  // drops the holder from the durable index, the static sweep can never rediscover the holder
  // through that edge again - only the JNI-global report can re-enlist it, so a stale sweep stamp
  // would lock it out of indexed rotation forever (the stamp survives eviction because
  // root_report_attempt lives on the frontier entry, not in the index).
  bool weaker_jni_global = entry.parent_tag == 0 &&
      entry.root_kind == JVMTI_HEAP_REFERENCE_STATIC_FIELD &&
      root_kind == JVMTI_HEAP_REFERENCE_JNI_GLOBAL;
  if (weaker_jni_global) {
    bool root_global_seen =
        attempt_id != 0 && entry.root_report_attempt == attempt_id &&
        (entry.root_report_kind_mask &
         FrontierRootReport::JNI_GLOBAL_MASK) != 0;
    bool previous_global_seen = retrying_incomplete &&
        previous_attempt_id != 0 &&
        entry.root_report_attempt == previous_attempt_id &&
        (entry.root_report_kind_mask &
         FrontierRootReport::JNI_GLOBAL_MASK) != 0;
    bool sequence_global_seen = retry_sequence_seen &&
        (entry.root_report_kind_mask &
         FrontierRootReport::JNI_GLOBAL_MASK) != 0;
    if (anchor_indexed || root_global_seen || previous_global_seen ||
        sequence_global_seen) {
      if (weaker_root_noop != nullptr) {
        *weaker_root_noop = true;
      }
      return true;
    }
  }
  if (entry.parent_tag == 0 && entry.root_kind != root_kind &&
      !weaker_jni_global) {
    return false;
  }
  if (static_sweep && root_kind == JVMTI_HEAP_REFERENCE_STATIC_FIELD) {
    // Chain-attached entries keep the referrer_class_tag stamp; root-attached entries keep
    // the parallel u16 field (see markRootReportObserved). Both widen to [retry_base_id,
    // attempt_id] during an incomplete retry sequence.
    const bool valid_sweep_window =
        retrying_incomplete && retry_base_id != 0 && attempt_id != 0 &&
        (retry_base_id & FrontierRootReport::STATIC_SWEEP_ATTEMPT_BIT) != 0 &&
        (attempt_id & FrontierRootReport::STATIC_SWEEP_ATTEMPT_BIT) != 0 &&
        retry_base_id <= attempt_id;
    if (entry.parent_tag != 0) {
      u32 stamped = (u32)entry.referrer_class_tag;
      const bool sequence_seen =
          valid_sweep_window && stamped >= retry_base_id && stamped <= attempt_id;
      return anchor_indexed ||
             (attempt_id != 0 && stamped == attempt_id) ||
             (retrying_incomplete && previous_attempt_id != 0 &&
              stamped == previous_attempt_id) ||
             sequence_seen;
    }
    u16 stamped = entry.root_report_sweep_attempt;
    if (anchor_indexed) {
      return true;
    }
    if (stamped == 0) {
      return false;
    }
    u16 now_seq = sweepStampSeq(attempt_id);
    u16 prev_seq = sweepStampSeq(previous_attempt_id);
    bool sequence_seen = false;
    if (valid_sweep_window && (attempt_id - retry_base_id) < 65534U) {
      u16 base_seq = sweepStampSeq(retry_base_id);
      if (base_seq != 0 && now_seq != 0) {
        sequence_seen = base_seq <= now_seq
                            ? (stamped >= base_seq && stamped <= now_seq)
                            : (stamped >= base_seq || stamped <= now_seq);
      }
    }
    return (now_seq != 0 && stamped == now_seq) ||
           (retrying_incomplete && prev_seq != 0 && stamped == prev_seq) ||
           sequence_seen;
  }
  u8 kind_bit = root_kind == JVMTI_HEAP_REFERENCE_STATIC_FIELD
                    ? FrontierRootReport::STATIC_FIELD_MASK
                    : root_kind == JVMTI_HEAP_REFERENCE_JNI_GLOBAL
                          ? FrontierRootReport::JNI_GLOBAL_MASK
                          : 0;
  bool current_stamp = attempt_id != 0 &&
      entry.root_report_attempt == attempt_id &&
      (entry.root_report_kind_mask & kind_bit) != 0;
  bool previous_stamp = retrying_incomplete && previous_attempt_id != 0 &&
      entry.root_report_attempt == previous_attempt_id &&
      (entry.root_report_kind_mask & kind_bit) != 0;
  bool sequence_stamp = retry_sequence_seen &&
      (entry.root_report_kind_mask & kind_bit) != 0;
  return anchor_indexed || current_stamp || previous_stamp ||
         sequence_stamp;
}

bool FrontierTable::tryMarkAnchorRotationPending(jlong tag) {
  if (tag <= 0 || tag - 1 >= (jlong)INT_MAX) {
    return false;
  }
  int idx = (int)(tag - 1);
  ExclusiveLockGuard guard(&_table_lock);
  if (idx >= _table_size ||
      (_table[idx].anchor_rotation_flags &
       (FrontierAnchorRotation::FIRST_LOOK_PENDING |
        FrontierAnchorRotation::FIRST_LOOK_SERVED)) != 0) {
    return false;
  }
  _table[idx].anchor_rotation_flags |=
      FrontierAnchorRotation::FIRST_LOOK_PENDING;
  return true;
}

void FrontierTable::markAnchorRotationServed(const jlong *tags, size_t count) {
  if (tags == nullptr || count == 0) {
    return;
  }
  ExclusiveLockGuard guard(&_table_lock);
  for (size_t i = 0; i < count; i++) {
    jlong tag = tags[i];
    if (tag > 0 && tag - 1 < (jlong)INT_MAX) {
      int idx = (int)(tag - 1);
      if (idx < _table_size) {
        u8 &flags = _table[idx].anchor_rotation_flags;
        flags = static_cast<u8>(
            (flags & ~FrontierAnchorRotation::FIRST_LOOK_PENDING) |
            FrontierAnchorRotation::FIRST_LOOK_SERVED);
      }
    }
  }
}

void FrontierTable::clearAnchorRotationPending(const jlong *tags,
                                               size_t count) {
  if (tags == nullptr || count == 0) {
    return;
  }
  ExclusiveLockGuard guard(&_table_lock);
  for (size_t i = 0; i < count; i++) {
    jlong tag = tags[i];
    if (tag > 0 && tag - 1 < (jlong)INT_MAX) {
      int idx = (int)(tag - 1);
      if (idx < _table_size) {
        _table[idx].anchor_rotation_flags &=
            static_cast<u8>(~FrontierAnchorRotation::FIRST_LOOK_PENDING);
      }
    }
  }
}

bool FrontierTable::improveChain(jlong tag, jlong parent_tag,
                                  u32 referrer_klass, u32 depth,
                                  u8 root_kind, jint referrer_field_index,
                                  u8 edge_kind, jlong referrer_class_tag) {
  if (tag <= 0 || tag - 1 >= (jlong)INT_MAX) {
    return false;
  }
  // a "chain" whose parent is the entry itself is never an improvement - it is the self-edge a
  // this-field produces, and it is REAL in the heap: every java.util.Collections$Synchronized*
  // holder carries mutex == this, so walking such a holder's own subtree (the rotation anchor walk
  // or a BFS descent) re-reports the holder as its own child through that field.
  if (parent_tag == tag) {
    return false;
  }
  // Ancestor-walk bound for the cycle guard below - see its comment.
  static constexpr int IMPROVE_CHAIN_GUARD_MAX_HOPS = 4096;
  {
    int guard_hops = 0;
    jlong cur = parent_tag;
    while (cur > 0 && guard_hops <= IMPROVE_CHAIN_GUARD_MAX_HOPS) {
      if (cur == tag) {
        TEST_LOG_SUMMARY("FrontierTable::improveChain refused: new parent "
                 "chain routes through the entry (cycle) tag=%lld "
                 "parent_tag=%lld depth=%u",
                 (long long)tag, (long long)parent_tag, depth);
        return false;
      }
      FrontierEntry guard_entry{};
      if (!lookup(cur, &guard_entry)) {
        break;
      }
      cur = guard_entry.parent_tag;
      guard_hops++;
    }
    if (cur != 0) {
      // The parent chain neither reached a root nor was fully verified within the guard bound -
      // applying this improve could embed an unresolvable (cyclic or dangling) chain.
      TEST_LOG_SUMMARY("FrontierTable::improveChain refused: unverifiable "
               "parent chain tag=%lld parent_tag=%lld depth=%u "
               "walk_stopped_at=%lld",
               (long long)tag, (long long)parent_tag, depth,
               (long long)cur);
      return false;
    }
  }

  int idx = (int)(tag - 1);

  ExclusiveLockGuard guard(&_table_lock);
  bool improved = false;
  if (idx < _table_size && depth > _table[idx].depth) {
    _table[idx].parent_tag = parent_tag;
    _table[idx].referrer_klass = referrer_klass;
    _table[idx].depth = depth;
    _table[idx].root_kind = root_kind;
    _table[idx].referrer_field_index = referrer_field_index;
    _table[idx].edge_kind = edge_kind;
    _table[idx].referrer_class_tag = referrer_class_tag;
    improved = true;
  }
  return improved;
}

bool FrontierTable::reparentToDurableRoot(jlong tag, jlong new_parent_tag,
                                          u32 referrer_klass,
                                          jint referrer_field_index,
                                          u8 edge_kind) {
  // See the declaration's comment (referenceChainFrontier.h) for why this exists as a sibling of
  // improveChain(): equal-depth depth-1 transient->durable re-parenting.
  if (tag <= 0 || tag - 1 >= (jlong)INT_MAX || new_parent_tag <= 0 ||
      new_parent_tag - 1 >= (jlong)INT_MAX || new_parent_tag == tag) {
    return false;
  }
  int idx = (int)(tag - 1);
  int new_par_idx = (int)(new_parent_tag - 1);

  ExclusiveLockGuard guard(&_table_lock);
  bool swapped = false;
  if (idx < _table_size && _table[idx].depth == 1 &&
      _table[idx].parent_tag > 0 && _table[idx].parent_tag != new_parent_tag) {
    int old_par_idx = (int)(_table[idx].parent_tag - 1);
    if (old_par_idx >= 0 && old_par_idx < _table_size &&
        new_par_idx < _table_size &&
        _table[new_par_idx].parent_tag == 0 &&
        _table[new_par_idx].root_kind != 0 &&
        !isTransientRootKind(_table[new_par_idx].root_kind) &&
        _table[old_par_idx].parent_tag == 0 &&
        isTransientRootKind(_table[old_par_idx].root_kind)) {
      // New parent is a root-attached DURABLE root (static field, JNI global, thread) and the
      // current parent is a root-attached TRANSIENT one - same depth, strictly better retention
      // explanation.
      _table[idx].parent_tag = new_parent_tag;
      _table[idx].referrer_klass = referrer_klass;
      _table[idx].referrer_field_index = referrer_field_index;
      _table[idx].edge_kind = edge_kind;
      swapped = true;
    }
  }
  return swapped;
}

bool FrontierTable::reconstructChain(jlong target_tag,
                                      std::vector<u32> *out_chain,
                                      u8 *out_root_kind,
                                      std::vector<ChainHopEdge> *out_edges,
                                      FrontierEntry *out_terminal) {
  FrontierEntry entry{};
  if (!lookup(target_tag, &entry)) {
    return false;
  }

  std::vector<u32> chain;
  std::vector<ChainHopEdge> edges;
  jlong tag = target_tag;
  u8 root_kind = 0;
  int hops = 0;
  // Bounded by maxCapacity(): every tag maps to a distinct slot (this table's "tags/slots are never
  // reused" invariant, see _table_size's comment), so a well-formed parent_tag chain can visit at
  // most maxCapacity() slots before either reaching parent_tag == 0 or repeating a slot.
  const int hop_bound = maxCapacity();
  for (; hops <= hop_bound && tag != 0; hops++) {
    if (!lookup(tag, &entry)) {
      // parent_tag pointed at a tag that was never inserted - should not happen for a chain built
      // entirely within one BFS pass, but do not fabricate a partial chain silently.
      TEST_LOG_SUMMARY("FrontierTable::reconstructChain broken chain: "
               "target=%lld failed at hop=%d tag=%lld (parent tag never "
               "inserted)",
               (long long)target_tag, hops, (long long)tag);
      return false;
    }
    chain.push_back(entry.referrer_klass);
    if (out_edges != nullptr) {
      // edges[i] describes the edge INTO chain[i]: the entry's own recorded edge identity, plus the
      // referrer's class tag - the parent entry's own class for interior hops, the declaring class
      // for root-attached static edges (FrontierEntry::referrer_class_tag, filled only there, since
      // a class-object referrer has no parent entry to read from).
      ChainHopEdge hop{};
      hop.field_index = entry.referrer_field_index;
      if (entry.parent_tag == 0) {
        hop.edge_kind = entry.root_kind;
        hop.referrer_class_tag = entry.referrer_class_tag;
      } else {
        hop.edge_kind = entry.edge_kind;
        FrontierEntry parent_entry{};
        hop.referrer_class_tag =
            lookup(entry.parent_tag, &parent_entry) ? parent_entry.class_tag : 0;
      }
      edges.push_back(hop);
    }
    // Deliberately NOT marking the walked entries EDGE: the EDGE state was write-only "degenerate
    // EdgeStore" bookkeeping (nothing ever reads it), while the rotation collectors select EXPANDED
    // entries - demoting a resolved path's holders to EDGE made them permanently invisible to
    // rotation, so later leak instances behind a changed holder were never re-discovered.
    root_kind = entry.root_kind;
    tag = entry.parent_tag;
  }
  if (tag != 0) {
    // Ran past the defensive hop bound without reaching a root-attached entry (parent_tag == 0) - a
    // corrupted/cyclic chain.
    {
      jlong dbg = target_tag;
      FrontierEntry dbg_e{};
      char pairs[256];
      size_t off = 0;
      for (int d = 0; d < 12 && dbg != 0 && off < sizeof(pairs) - 24; d++) {
        if (!lookup(dbg, &dbg_e)) {
          break;
        }
        off += (size_t)snprintf(pairs + off, sizeof(pairs) - off, "%lld->%lld ",
                                (long long)dbg, (long long)dbg_e.parent_tag);
        dbg = dbg_e.parent_tag;
      }
      TEST_LOG_SUMMARY("FrontierTable::reconstructChain hop bound: "
               "target=%lld stuck at tag=%lld after %d hops - cyclic or "
               "corrupt parent chain; hops: %.*s",
               (long long)target_tag, (long long)tag, hops, (int)off, pairs);
    }
    return false;
  }

  *out_chain = std::move(chain);
  if (out_edges != nullptr) {
    *out_edges = std::move(edges);
  }
  if (out_root_kind != nullptr) {
    // The loop's last iteration is always the root-attached entry (the one whose parent_tag == 0
    // that just ended the loop), so root_kind here is that entry's own FrontierEntry::root_kind.
    *out_root_kind = root_kind;
  }
  if (out_terminal != nullptr) {
    // `entry` still holds the loop's last successful lookup - the root-attached entry that ended
    // the walk.
    *out_terminal = entry;
  }
  return true;
}

