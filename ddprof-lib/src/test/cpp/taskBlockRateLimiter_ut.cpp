/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include "taskBlockRateLimiter.h"

#include <atomic>
#include <thread>
#include <vector>

namespace {
constexpr u64 HZ = 1000;  // 1000 ticks per second keeps bucket arithmetic readable

// Admits `events` events at the same instant and returns the sum of weights; counts emissions.
u64 drive(TaskBlockRateLimiter& limiter, u64 now, u64 events, u64* emitted = nullptr) {
  u64 total = 0, count = 0;
  for (u64 i = 0; i < events; i++) {
    u32 weight = limiter.admit(now, HZ);
    if (weight != 0) {
      total += weight;
      count++;
    }
  }
  if (emitted != nullptr) *emitted = count;
  return total;
}
}  // namespace

TEST(TaskBlockRateLimiterTest, UnderBudgetEveryEventIsEmittedWithWeightOne) {
  TaskBlockRateLimiter limiter;
  limiter.configure(10, 0);
  for (int i = 0; i < 10; i++) EXPECT_EQ(1u, limiter.admit(5 * HZ, HZ)) << i;
}

// Every block of two arrivals emits exactly one at weight 2, and the emitted offset varies. The old
// `count % N == 0` rule and a phase fixed at 0 always pick one offset, so the 35%..65% bounds fail.
TEST(TaskBlockRateLimiterTest, EachBlockEmitsExactlyOneAtAVaryingOffset) {
  TaskBlockRateLimiter limiter;
  limiter.configure(200, 0);
  int at_offset_zero = 0, blocks = 0;
  for (u64 bucket = 0; bucket < 10; bucket++) {
    drive(limiter, bucket * HZ, 200);
    for (int block = 0; block < 100; block++) {  // step 2 covers the next 200 arrivals
      u32 first = limiter.admit(bucket * HZ, HZ);
      u32 second = limiter.admit(bucket * HZ, HZ);
      ASSERT_EQ(2u, first + second) << "bucket " << bucket << " block " << block;
      ASSERT_TRUE(first == 0 || second == 0);
      at_offset_zero += first != 0;
      blocks++;
    }
  }
  EXPECT_GT(at_offset_zero, blocks * 35 / 100);
  EXPECT_LT(at_offset_zero, blocks * 65 / 100);
}

// Alternating long and short parks inside ONE bucket (budget 1000, 16000 arrivals, steps 2..16).
// With a phase fixed per step, every block of a step has the same parity, so each step reports
// either all long or all short parks: the error is +-4.5 * range per step, at least 5.1% of the
// true sum whatever the signs, so the 4% bound below kills it. Per-block hashing errs ~2.1% (1 sigma).
TEST(TaskBlockRateLimiterTest, AlternatingArrivalsInOneBucketKeepTheWeightedDurationUnbiased) {
  constexpr u64 LONG = 10, SHORT = 1, ARRIVALS = 16000;
  TaskBlockRateLimiter limiter;
  limiter.configure(1000, 0);
  double weighted = 0;
  for (u64 i = 0; i < ARRIVALS; i++) {
    weighted += static_cast<double>(limiter.admit(3 * HZ, HZ) * (i % 2 == 0 ? LONG : SHORT));
  }
  double truth = static_cast<double>(ARRIVALS / 2 * (LONG + SHORT));
  EXPECT_NEAR(truth, weighted, truth * 0.04);
}

TEST(TaskBlockRateLimiterTest, OverBudgetEmitsOneInNWithWeightN) {
  TaskBlockRateLimiter limiter;
  limiter.configure(100, 0);
  // Events 1..100 weigh 1, 101..200 weigh 2 (every second), 201..400 weigh 4 (every fourth).
  u64 emitted = 0;
  u64 total = drive(limiter, 0, 400, &emitted);
  EXPECT_EQ(100u + 50u + 50u, emitted);
  EXPECT_EQ(400u, total);
}

TEST(TaskBlockRateLimiterTest, WeightedTotalTracksEligibleCountWithinTwoStepsPerBucket) {
  for (u64 events : {1000ull, 12345ull, 100000ull}) {
    for (u32 budget : {1u, 3u, 5u, 100u}) {
      TaskBlockRateLimiter limiter;
      limiter.configure(budget, 0);
      u64 emitted = 0;
      u64 total = drive(limiter, 0, events, &emitted);
      u64 max_step = TaskBlockRateLimiter::weightFor(events, budget);
      u64 error = total > events ? total - events : events - total;
      EXPECT_LT(error, 2 * max_step) << events << "/" << budget;
      if (events > 10ull * budget) EXPECT_LT(emitted, events / 2) << "the limiter must cut the work";
    }
  }
}

// Over many buckets the weight sum is unbiased for every budget, odd ones included.
TEST(TaskBlockRateLimiterTest, ExpectedWeightSumEqualsEligibleCountForOddAndEvenBudgets) {
  for (u32 budget : {1u, 2u, 3u, 5u, 7u, 100u}) {
    TaskBlockRateLimiter limiter;
    limiter.configure(budget, 0);
    constexpr u64 BUCKETS = 4000, PER_BUCKET = 100;
    u64 total = 0;
    for (u64 bucket = 0; bucket < BUCKETS; bucket++) total += drive(limiter, bucket * HZ, PER_BUCKET);
    double expected = static_cast<double>(BUCKETS * PER_BUCKET);
    EXPECT_NEAR(expected, static_cast<double>(total), expected * 0.02) << "budget " << budget;
  }
}

// Alternating long and short arrivals: a fixed stride would always pick the same parity.
TEST(TaskBlockRateLimiterTest, PeriodicArrivalsDoNotAliasWithTheSelection) {
  constexpr u64 LONG = 10, SHORT = 1, BUCKETS = 4000, PER_BUCKET = 64;
  TaskBlockRateLimiter limiter;
  limiter.configure(2, 0);
  double weighted = 0;
  for (u64 bucket = 0; bucket < BUCKETS; bucket++) {
    for (u64 i = 0; i < PER_BUCKET; i++) {
      weighted += static_cast<double>(limiter.admit(bucket * HZ, HZ) * (i % 2 == 0 ? LONG : SHORT));
    }
  }
  double truth = static_cast<double>(BUCKETS * PER_BUCKET / 2 * (LONG + SHORT));
  EXPECT_NEAR(truth, weighted, truth * 0.03);
}

TEST(TaskBlockRateLimiterTest, PhaseIsInsideTheStepAndVariesAcrossBucketsAndBlocks) {
  bool across_buckets = false, across_blocks = false;
  for (u32 step : {2u, 4u, 64u}) {
    u64 first = TaskBlockRateLimiter::phase(0, 0, step, 0);
    for (u64 i = 0; i < 64; i++) {
      EXPECT_LT(TaskBlockRateLimiter::phase(0, i, step, 0), step);
      EXPECT_LT(TaskBlockRateLimiter::phase(0, 0, step, i), step);
      across_buckets |= TaskBlockRateLimiter::phase(0, i, step, 0) != first;
      across_blocks |= TaskBlockRateLimiter::phase(0, 0, step, i) != first;
    }
  }
  EXPECT_TRUE(across_buckets);
  EXPECT_TRUE(across_blocks);
}

// The same arrival sequence under different seeds must not pick the same parks: the first dropped
// arrival of a block differs, which is the pooled-recordings undercount a fixed phase causes.
TEST(TaskBlockRateLimiterTest, RecordingSeedChangesWhichArrivalsAreSampled) {
  constexpr u64 SEEDS = 16;
  auto pattern = [](u64 seed) {
    TaskBlockRateLimiter limiter;
    limiter.configure(100, seed);
    drive(limiter, 2 * HZ, 100);
    std::vector<u32> picked;
    for (int i = 0; i < 400; i++) picked.push_back(limiter.admit(2 * HZ, HZ));
    return picked;
  };
  std::vector<u32> base = pattern(1);
  EXPECT_EQ(base, pattern(1)) << "a seed must be deterministic";
  int differing = 0;
  for (u64 seed = 2; seed < 2 + SEEDS; seed++) differing += pattern(seed) != base;
  EXPECT_GE(differing, static_cast<int>(SEEDS) - 1);
  bool phase_varies = false;
  for (u64 seed = 1; seed < 64; seed++) {
    phase_varies |= TaskBlockRateLimiter::phase(seed, 2, 64, 5) != TaskBlockRateLimiter::phase(0, 2, 64, 5);
  }
  EXPECT_TRUE(phase_varies);
}

// The budget renews per bucket, so emissions over several buckets exceed total / 4 but stay within
// budget + ceil(budget / 2) per weighted step per bucket (the bound VirtualParkRateLimitTest uses).
TEST(TaskBlockRateLimiterTest, EmissionsAcrossBucketsStayWithinThePerBucketBound) {
  constexpr u32 BUDGET = 51;
  constexpr u64 BUCKETS = 4, PER_BUCKET = 500;
  TaskBlockRateLimiter limiter;
  limiter.configure(BUDGET, 7);
  u64 emitted = 0;
  for (u64 bucket = 0; bucket < BUCKETS; bucket++) {
    u64 n = 0;
    drive(limiter, bucket * HZ, PER_BUCKET, &n);
    emitted += n;
  }
  u32 step = TaskBlockRateLimiter::weightFor(PER_BUCKET, BUDGET);
  u64 weighted_steps = __builtin_ctz(step);
  u64 bound = BUCKETS * (BUDGET + weighted_steps * ((BUDGET + 1) / 2));
  EXPECT_GT(emitted, BUCKETS * PER_BUCKET / 4) << "one bucket's budget would have bounded this";
  EXPECT_LE(emitted, bound);
}

static_assert(alignof(TaskBlockRateLimiter) == 64, "the limiter must not share a cache line");

TEST(TaskBlockRateLimiterTest, WeightForRoundsUpToPowersOfTwoAndCaps) {
  EXPECT_EQ(1u, TaskBlockRateLimiter::weightFor(1, 10));
  EXPECT_EQ(1u, TaskBlockRateLimiter::weightFor(10, 10));
  EXPECT_EQ(2u, TaskBlockRateLimiter::weightFor(11, 10));
  EXPECT_EQ(2u, TaskBlockRateLimiter::weightFor(20, 10));
  EXPECT_EQ(4u, TaskBlockRateLimiter::weightFor(21, 10));
  EXPECT_EQ(4u, TaskBlockRateLimiter::weightFor(40, 10));
  EXPECT_EQ(8u, TaskBlockRateLimiter::weightFor(41, 10));
  EXPECT_EQ(TaskBlockRateLimiter::MAX_WEIGHT, TaskBlockRateLimiter::weightFor(~0ull, 1));
  EXPECT_EQ(TaskBlockRateLimiter::MAX_WEIGHT,
            TaskBlockRateLimiter::weightFor(10ull * TaskBlockRateLimiter::MAX_WEIGHT, 10));
}

TEST(TaskBlockRateLimiterTest, BucketRolloverRestoresTheFullBudget) {
  TaskBlockRateLimiter limiter;
  limiter.configure(10, 0);
  drive(limiter, 0, 100);
  EXPECT_EQ(1u, limiter.admit(1 * HZ, HZ)) << "a new second starts at weight 1";
  u64 emitted = 0;
  EXPECT_EQ(9u, drive(limiter, 1 * HZ, 9, &emitted));
  EXPECT_EQ(9u, emitted) << "the whole budget of the new bucket is available";
  EXPECT_EQ(2u, limiter.admit(1 * HZ, HZ) + limiter.admit(1 * HZ, HZ)) << "and the next block samples";
}

TEST(TaskBlockRateLimiterTest, LateCallerWithOlderBucketCountsInTheCurrentBucket) {
  TaskBlockRateLimiter limiter;
  limiter.configure(10, 0);
  EXPECT_EQ(1u, limiter.admit(5 * HZ, HZ));
  drive(limiter, 5 * HZ, 9);
  u32 late = limiter.admit(2 * HZ, HZ);
  u32 current = limiter.admit(5 * HZ, HZ);
  EXPECT_EQ(2u, late + current) << "an older bucket must not reset the count";
  EXPECT_TRUE(late == 0 || current == 0);
}

TEST(TaskBlockRateLimiterTest, ZeroBudgetDisablesLimiting) {
  TaskBlockRateLimiter limiter;
  limiter.configure(0, 0);
  u64 emitted = 0;
  EXPECT_EQ(5000u, drive(limiter, 0, 5000, &emitted));
  EXPECT_EQ(5000u, emitted);
}

TEST(TaskBlockRateLimiterTest, ConfigureForgetsThePreviousRecording) {
  TaskBlockRateLimiter limiter;
  limiter.configure(10, 0);
  drive(limiter, 7 * HZ, 100);
  limiter.configure(10, 0);
  u64 emitted = 0;
  drive(limiter, 7 * HZ, 10, &emitted);
  EXPECT_EQ(10u, emitted);
}

TEST(TaskBlockRateLimiterTest, DefaultBudgetApplies) {
  TaskBlockRateLimiter limiter;
  u64 emitted = 0;
  drive(limiter, 0, TaskBlockRateLimiter::DEFAULT_BUDGET, &emitted);
  EXPECT_EQ(TaskBlockRateLimiter::DEFAULT_BUDGET, emitted);
  EXPECT_EQ(2u, limiter.admit(0, HZ) + limiter.admit(0, HZ));
}

TEST(TaskBlockRateLimiterTest, ZeroFrequencyDoesNotDivideByZero) {
  TaskBlockRateLimiter limiter;
  limiter.configure(1, 0);
  EXPECT_EQ(1u, limiter.admit(123, 0));
  EXPECT_EQ(2u, limiter.admit(456, 0) + limiter.admit(789, 0)) << "without a frequency all events share bucket 0";
}

TEST(TaskBlockRateLimiterTest, ConcurrentCallersCountEveryEventExactlyOnce) {
  constexpr int THREADS = 8;
  constexpr u64 PER_THREAD = 20000;
  TaskBlockRateLimiter limiter;
  limiter.configure(1000, 0);
  std::atomic<u64> weight_sum{0}, emitted{0};
  std::vector<std::thread> threads;
  for (int t = 0; t < THREADS; t++) {
    threads.emplace_back([&] {
      for (u64 i = 0; i < PER_THREAD; i++) {
        u32 weight = limiter.admit(0, HZ);
        if (weight != 0) {
          weight_sum.fetch_add(weight);
          emitted.fetch_add(1);
        }
      }
    });
  }
  for (auto& thread : threads) thread.join();
  u64 events = THREADS * PER_THREAD;
  // Every event got a unique sequence number, so the result equals the sequential one.
  TaskBlockRateLimiter sequential;
  sequential.configure(1000, 0);
  u64 expected_emitted = 0;
  u64 expected_weight = drive(sequential, 0, events, &expected_emitted);
  EXPECT_EQ(expected_emitted, emitted.load());
  EXPECT_EQ(expected_weight, weight_sum.load());
}

// Four threads fill exactly the budget of each second, then the next eight arrivals form four
// blocks of two with one emission each. Without rollover the second bucket is already over
// budget; an admit() that always returns 1 emits eight instead of four.
TEST(TaskBlockRateLimiterTest, ConcurrentRolloverGivesEverySecondItsWholeBudget) {
  TaskBlockRateLimiter limiter;
  limiter.configure(8, 0);
  for (u64 second = 0; second < 20; second++) {
    std::atomic<int> not_one{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; t++) {
      threads.emplace_back([&] {
        for (int i = 0; i < 2; i++) {
          if (limiter.admit(second * HZ, HZ) != 1) not_one.fetch_add(1);
        }
      });
    }
    for (auto& thread : threads) thread.join();
    EXPECT_EQ(0, not_one.load()) << "second " << second;
    u64 emitted = 0;
    EXPECT_EQ(8u, drive(limiter, second * HZ, 8, &emitted)) << "second " << second;
    EXPECT_EQ(4u, emitted) << "second " << second;
  }
}
