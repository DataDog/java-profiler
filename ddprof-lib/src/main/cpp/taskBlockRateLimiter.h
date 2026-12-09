/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _TASK_BLOCK_RATE_LIMITER_H
#define _TASK_BLOCK_RATE_LIMITER_H

#include "arch.h"

#include <atomic>

// Bounds the stack-capture cost of virtual-thread park TaskBlocks. Each eligible event is
// counted in a one-second bucket. The first `budget` events of a bucket are emitted with
// weight 1; after that, event number n is emitted with weight N = pow2ceil(ceil(n / budget))
// when n % N == 0, so the emitted count grows only logarithmically while the sum of weights
// stays within N of the eligible count. The decision depends on arrival order only, never on
// the park duration, so duration * weight is an unbiased estimate of the total blocked time.
// Safe to call from any thread without locks; a signal handler never calls it.
class TaskBlockRateLimiter {
 public:
  static constexpr u32 DEFAULT_BUDGET = 1000;
  static constexpr u32 MAX_WEIGHT = 1u << 16;

  // Sets the per-second budget (0 disables limiting) and forgets the previous recording's
  // bucket. Called before TaskBlocks are enabled, so no admit() runs concurrently.
  void configure(u32 budget) {
    _budget.store(budget, std::memory_order_relaxed);
    _state.store(0, std::memory_order_relaxed);
  }

  // Returns the weight to record the event with, or 0 when the event is sampled out.
  // now_ticks / ticks_per_second selects the bucket; a late caller whose bucket is older than
  // the current one counts in the current bucket. Relaxed ordering suffices: the state is a
  // pure counter and publishes no other memory.
  u32 admit(u64 now_ticks, u64 ticks_per_second) {
    u32 budget = _budget.load(std::memory_order_relaxed);
    if (budget == 0) return 1;
    u64 bucket = ticks_per_second == 0 ? 0 : (now_ticks / ticks_per_second) & 0xffffffffULL;
    u64 cur = _state.load(std::memory_order_relaxed);
    u64 count;
    for (;;) {
      u64 cur_bucket = cur >> 32;
      u64 next_bucket = bucket > cur_bucket ? bucket : cur_bucket;
      u64 cur_count = cur & 0xffffffffULL;
      count = next_bucket != cur_bucket ? 1 : (cur_count == 0xffffffffULL ? cur_count : cur_count + 1);
      if (_state.compare_exchange_weak(cur, (next_bucket << 32) | count, std::memory_order_relaxed)) break;
    }
    u32 weight = weightFor(count, budget);
    return count % weight == 0 ? weight : 0;
  }

  // Smallest power of two >= ceil(count / budget), at most MAX_WEIGHT.
  static u32 weightFor(u64 count, u32 budget) {
    u64 steps = (count + budget - 1) / budget;
    if (steps <= 1) return 1;
    if (steps >= MAX_WEIGHT) return MAX_WEIGHT;
    return static_cast<u32>(1ULL << (64 - __builtin_clzll(steps - 1)));
  }

 private:
  std::atomic<u32> _budget{DEFAULT_BUDGET};
  // Bucket in the high 32 bits, events counted in that bucket in the low 32 bits.
  std::atomic<u64> _state{0};
};

#endif // _TASK_BLOCK_RATE_LIMITER_H
