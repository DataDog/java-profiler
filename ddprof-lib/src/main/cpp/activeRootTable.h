/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _ACTIVE_ROOT_TABLE_H
#define _ACTIVE_ROOT_TABLE_H

#include "arch.h"
#include <atomic>

/**
 * One cache line of the ActiveRootTable. `word` holds the owner count (bits 0-15) and the
 * root fingerprint (bits 32-63); a free slot is the word 0. `meta` is used only on the first
 * slot of each group: alien count (bits 0-15) and the group's claim lock (bit 63).
 */
struct alignas(64) ActiveRootSlot {
  std::atomic<u64> word{0};
  std::atomic<u64> meta{0};
};

static_assert(sizeof(ActiveRootSlot) == 64, "ActiveRootSlot must fill one cache line");

/**
 * Per-thread ActiveRootTable membership, embedded in ProfiledThread. Written only by the
 * owning thread outside signal context; `slot` is also read by that thread's signal
 * handlers, so it is accessed with __atomic builtins.
 */
struct ActiveRootRef {
  ActiveRootSlot *slot = nullptr; // slot this thread is counted in as an owner, or null
  u64 root = 0;                   // local root span id the thread last transitioned to
  bool alien = false;             // counted in the alien count of root's group instead
};

/**
 * Process-wide count of threads per local root span id (CPA Layer 1). 4-way set-associative:
 * a root lives in at most one slot of group hash(root), so its threads always share one count.
 * A thread that finds no slot becomes an alien, and its group reports 0 (unknown) meanwhile.
 */
class ActiveRootTable {
public:
  static constexpr u32 CAPACITY = 8192;
  static constexpr u32 WAYS = 4;
  static constexpr u32 GROUPS = CAPACITY / WAYS;
  static constexpr u64 COUNT_MAX = 0xFFFF;
  static constexpr u64 LOCK_BIT = 1ULL << 63;

  // Gates new increments only; releases of already-held slots always run.
  static void setEnabled(bool enabled) {
    _enabled.store(enabled, std::memory_order_release);
  }
  static bool enabled() { return _enabled.load(std::memory_order_acquire); }

  /**
   * Moves the calling thread's membership to new_root (0 = no root); a no-op for an unchanged
   * root once counted. An uncounted thread retries on every activation. Owning thread only,
   * never from a signal handler.
   */
  static void transition(ActiveRootRef &ref, u64 new_root);
  static void clear(ActiveRootRef &ref) { transition(ref, 0); }

  // Threads on the ref's root, or 0 when uncounted or the group has an alien. Async-signal-safe;
  // relaxed loads suffice because the counts carry no dependent data.
  static u32 activeCount(const ActiveRootRef &ref) {
    ActiveRootSlot *slot = __atomic_load_n(&ref.slot, __ATOMIC_RELAXED);
    if (slot == nullptr) {
      return 0;
    }
    u64 w = slot->word.load(std::memory_order_relaxed);
    u64 m = groupOf(slot)->meta.load(std::memory_order_relaxed);
    return aliens(m) != 0 ? 0 : static_cast<u32>(owners(w));
  }

  static ActiveRootSlot *groupFor(u64 root) { return &_slots[(mix(root) % GROUPS) * WAYS]; }
  static ActiveRootSlot *groupOf(ActiveRootSlot *slot) {
    return &_slots[static_cast<u32>(slot - _slots) & ~(WAYS - 1)];
  }
  static u64 fingerprint(u64 root) { return mix(root) >> 32; }
  static u64 owners(u64 w) { return w & COUNT_MAX; }
  static u64 aliens(u64 meta) { return meta & COUNT_MAX; }

private:
  // splitmix64 finalizer: span ids are random, but tests and some tracers use small ones.
  static u64 mix(u64 x) {
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27;
    x *= 0x94d049bb133111ebULL;
    x ^= x >> 31;
    return x;
  }

  static void acquire(ActiveRootRef &ref, u64 root);
  static void release(ActiveRootRef &ref);

  static ActiveRootSlot _slots[CAPACITY];
  static std::atomic<bool> _enabled;
};

#endif // _ACTIVE_ROOT_TABLE_H
