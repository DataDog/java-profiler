/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "activeRootTable.h"
#include "counters.h"
#include <cassert>
#include <sched.h>

// Constant-initialized (zero) process-lifetime storage: no static-init guard for the
// sampler to trip over, and pages stay untouched until cpa=true starts counting.
ActiveRootSlot ActiveRootTable::_slots[ActiveRootTable::CAPACITY];
std::atomic<bool> ActiveRootTable::_enabled{false};

namespace {

constexpr int SPINS_BEFORE_YIELD = 64;

enum class JoinResult { JOINED, FULL, ABSENT };

// Serializes slot claims within one group. Joins and releases stay lock-free; the holder
// runs a handful of atomics and no signal handler takes it, so spinning is bounded.
class GroupClaimLock {
public:
  explicit GroupClaimLock(ActiveRootSlot *group) : _meta(group->meta) {
    for (int spins = 0;; spins++) {
      u64 m = _meta.load(std::memory_order_relaxed);
      if ((m & ActiveRootTable::LOCK_BIT) == 0 &&
          _meta.compare_exchange_weak(m, m | ActiveRootTable::LOCK_BIT,
                                      std::memory_order_acquire,
                                      std::memory_order_relaxed)) {
        return;
      }
      if (spins < SPINS_BEFORE_YIELD) {
        spinPause();
      } else {
        sched_yield();
      }
    }
  }
  ~GroupClaimLock() { _meta.fetch_and(~ActiveRootTable::LOCK_BIT, std::memory_order_release); }
  GroupClaimLock(const GroupClaimLock &) = delete;
  GroupClaimLock &operator=(const GroupClaimLock &) = delete;

private:
  std::atomic<u64> &_meta;
};

// Joins the group's slot already owned by fp. Relaxed CAS: the word is the only data the
// count describes. A word that returns to the same value (ABA) still means "fp, n owners".
JoinResult join(ActiveRootSlot *group, u64 fp, ActiveRootSlot **joined) {
  for (u32 way = 0; way < ActiveRootTable::WAYS; way++) {
    ActiveRootSlot *slot = &group[way];
    u64 w = slot->word.load(std::memory_order_relaxed);
    while (ActiveRootTable::owners(w) != 0 && (w >> 32) == fp) {
      if (ActiveRootTable::owners(w) == ActiveRootTable::COUNT_MAX) {
        return JoinResult::FULL;
      }
      if (slot->word.compare_exchange_weak(w, w + 1, std::memory_order_relaxed,
                                           std::memory_order_relaxed)) {
        *joined = slot;
        return JoinResult::JOINED;
      }
    }
  }
  return JoinResult::ABSENT;
}

// Caller holds the group lock and a locked join() found no slot for fp. Only lock holders
// turn a free (0) word non-zero, so fp cannot gain a second slot behind this scan.
ActiveRootSlot *claim(ActiveRootSlot *group, u64 fp) {
  for (u32 way = 0; way < ActiveRootTable::WAYS; way++) {
    u64 expected = 0;
    if (group[way].word.compare_exchange_strong(expected, (fp << 32) | 1,
                                                std::memory_order_relaxed,
                                                std::memory_order_relaxed)) {
      return &group[way];
    }
  }
  return nullptr;
}

// Caller holds the group lock. False when the alien count is saturated.
bool addAlien(ActiveRootSlot *group) {
  u64 m = group->meta.load(std::memory_order_relaxed);
  do {
    if (ActiveRootTable::aliens(m) == ActiveRootTable::COUNT_MAX) {
      return false;
    }
  } while (!group->meta.compare_exchange_weak(m, m + 1, std::memory_order_relaxed,
                                              std::memory_order_relaxed));
  return true;
}

} // namespace

void ActiveRootTable::transition(ActiveRootRef &ref, u64 new_root) {
  bool counted = ref.slot != nullptr || ref.alien;
  if (new_root == ref.root && (counted || new_root == 0 || !enabled())) {
    return;
  }
  // The thread now runs under new_root (or none): a wait's watched slot no longer applies.
  stopWatching(ref);
  if (counted) {
    release(ref);
  }
  ref.root = new_root;
  if (new_root != 0 && enabled()) {
    acquire(ref, new_root);
  }
}

void ActiveRootTable::reset(ActiveRootRef &ref) {
  clear(ref);
  ref.wait_depth = 0;
  ref.wait_uncounted = 0;
}

void ActiveRootTable::suspend(ActiveRootRef &ref) {
  u32 depth = ref.wait_depth++;
  if (depth >= WAIT_DEPTH_TRACKED || (ref.slot == nullptr && !ref.alien)) {
    return;
  }
  ref.wait_uncounted |= 1ULL << depth;
  if (ref.slot != nullptr) {
    // The fingerprint is stored before the pointer that makes a sample read it.
    __atomic_store_n(&ref.watched_fp, fingerprint(ref.root), __ATOMIC_RELAXED);
    __atomic_signal_fence(__ATOMIC_SEQ_CST);
    __atomic_store_n(&ref.watched, ref.slot, __ATOMIC_RELAXED);
  }
  // release() keeps ref.root, which resume() counts the thread on again.
  release(ref);
}

void ActiveRootTable::resume(ActiveRootRef &ref) {
  if (ref.wait_depth == 0) {
    return;
  }
  u32 depth = --ref.wait_depth;
  u64 bit = depth < WAIT_DEPTH_TRACKED ? 1ULL << depth : 0;
  if ((ref.wait_uncounted & bit) == 0) {
    return;
  }
  ref.wait_uncounted &= ~bit;
  // Still uncounted unless a transition inside the wait counted it; a context cleared
  // meanwhile left root 0, so nothing is counted twice.
  if (ref.slot == nullptr && !ref.alien && ref.root != 0 && enabled()) {
    acquire(ref, ref.root);
  }
  // After acquire(), so a sample in between still reads the watched count, not 0.
  stopWatching(ref);
}

void ActiveRootTable::acquire(ActiveRootRef &ref, u64 root) {
  ActiveRootSlot *group = groupFor(root);
  u64 fp = fingerprint(root);
  ActiveRootSlot *slot = nullptr;
  JoinResult joined = join(group, fp, &slot);
  if (joined == JoinResult::ABSENT) {
    GroupClaimLock lock(group);
    // Re-joined under the lock: a claim by another thread of this root is now visible.
    joined = join(group, fp, &slot);
    if (joined == JoinResult::ABSENT) {
      slot = claim(group, fp);
    }
    if (slot == nullptr) {
      // Under the lock, so a later claim for this root already sees the alien.
      ref.alien = addAlien(group);
    }
  } else if (joined == JoinResult::FULL) {
    GroupClaimLock lock(group);
    ref.alien = addAlien(group);
  }
  if (slot != nullptr) {
    // The signal fence keeps the published pointer after the count it refers to.
    __atomic_signal_fence(__ATOMIC_SEQ_CST);
    __atomic_store_n(&ref.slot, slot, __ATOMIC_RELAXED);
  } else if (ref.alien) {
    Counters::increment(CPA_ROOT_SLOT_CONTENDED);
  } else {
    Counters::increment(CPA_ROOT_UNTRACKED);
  }
}

void ActiveRootTable::release(ActiveRootRef &ref) {
  if (ref.alien) {
    // ref.slot is null for an alien; ref.root still names the group it joined.
    ActiveRootSlot *group = groupFor(ref.root);
    u64 m = group->meta.load(std::memory_order_relaxed);
    do {
      assert(aliens(m) > 0 && "alien release without a matching acquire");
      if (aliens(m) == 0) {
        break;
      }
    } while (!group->meta.compare_exchange_weak(m, m - 1, std::memory_order_relaxed,
                                                std::memory_order_relaxed));
    ref.alien = false;
    return;
  }
  ActiveRootSlot *slot = ref.slot;
  // Unpublished before the decrement, mirroring acquire().
  __atomic_store_n(&ref.slot, static_cast<ActiveRootSlot *>(nullptr), __ATOMIC_RELAXED);
  __atomic_signal_fence(__ATOMIC_SEQ_CST);
  u64 w = slot->word.load(std::memory_order_relaxed);
  u64 desired;
  do {
    assert(owners(w) > 0 && "owner release without a matching acquire");
    if (owners(w) == 0) {
      return;
    }
    // Last owner out frees the slot outright, so a free slot is always the word 0.
    desired = owners(w) == 1 ? 0 : w - 1;
  } while (!slot->word.compare_exchange_weak(w, desired, std::memory_order_relaxed,
                                             std::memory_order_relaxed));
}
