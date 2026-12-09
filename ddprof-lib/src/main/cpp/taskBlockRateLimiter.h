/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _TASK_BLOCK_RATE_LIMITER_H
#define _TASK_BLOCK_RATE_LIMITER_H

#include "arch.h"

#include <atomic>

// Bounds the stack-capture cost of virtual-thread park TaskBlocks. Eligible events are counted
// in one-second buckets. The first `budget` events of a bucket are emitted with weight 1. Event
// n after that falls in step N = pow2ceil(ceil(n / budget)), which covers the budget * N / 2
// arrivals after the first budget * N / 2. The arrivals of a step are cut into blocks of N and
// the arrival at offset phase(bucket, N) of each block is emitted with weight N. The phase is
// a hash of the bucket and the step, so periodic arrivals do not alias. A block that the bucket
// ends in the middle of is emitted with probability length / N, so the expected weight sum of a
// bucket equals its eligible count and each step adds at most N of error. The decision uses the
// arrival order only, never the park duration, so duration * weight is an unbiased estimate of
// the blocked time. Lock-free; never called from a signal handler.
class alignas(64) TaskBlockRateLimiter {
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
    u64 count, current_bucket;
    for (;;) {
      u64 cur_bucket = cur >> 32;
      current_bucket = bucket > cur_bucket ? bucket : cur_bucket;
      u64 cur_count = cur & 0xffffffffULL;
      count = current_bucket != cur_bucket ? 1 : (cur_count == 0xffffffffULL ? cur_count : cur_count + 1);
      if (_state.compare_exchange_weak(cur, (current_bucket << 32) | count, std::memory_order_relaxed)) break;
    }
    u32 weight = weightFor(count, budget);
    if (weight == 1) return 1;
    // Arrivals before this step: budget * weight / 2 (the step covers the same number again).
    u64 offset = count - 1 - static_cast<u64>(budget) * weight / 2;
    return offset % weight == phase(current_bucket, weight) ? weight : 0;
  }

  // Pseudo-random offset in [0, step) for the blocks of `step` in `bucket` (splitmix64 finalizer).
  static u64 phase(u64 bucket, u32 step) {
    u64 z = (bucket << 32 | step) + 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    z ^= z >> 31;
    return z & (step - 1);
  }

  // Smallest power of two >= ceil(count / budget), at most MAX_WEIGHT. Past
  // budget * MAX_WEIGHT events a bucket under-counts, because the step stops growing.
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
