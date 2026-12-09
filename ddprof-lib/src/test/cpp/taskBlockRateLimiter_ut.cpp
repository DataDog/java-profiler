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
  limiter.configure(10);
  for (int i = 0; i < 10; i++) EXPECT_EQ(1u, limiter.admit(5 * HZ, HZ)) << i;
}

TEST(TaskBlockRateLimiterTest, FirstEventPastTheBudgetIsSampledOut) {
  TaskBlockRateLimiter limiter;
  limiter.configure(10);
  drive(limiter, 0, 10);
  EXPECT_EQ(0u, limiter.admit(0, HZ)) << "event 11 has step 2 and is odd";
  EXPECT_EQ(2u, limiter.admit(0, HZ)) << "event 12 stands for itself and the dropped one";
}

TEST(TaskBlockRateLimiterTest, OverBudgetEmitsOneInNWithWeightN) {
  TaskBlockRateLimiter limiter;
  limiter.configure(100);
  // Events 1..100 weigh 1, 101..200 weigh 2 (every second), 201..400 weigh 4 (every fourth).
  u64 emitted = 0;
  u64 total = drive(limiter, 0, 400, &emitted);
  EXPECT_EQ(100u + 50u + 50u, emitted);
  EXPECT_EQ(400u, total);
}

TEST(TaskBlockRateLimiterTest, WeightedTotalTracksEligibleCountWithinOneStep) {
  for (u64 events : {1000ull, 12345ull, 100000ull}) {
    TaskBlockRateLimiter limiter;
    limiter.configure(100);
    u64 emitted = 0;
    u64 total = drive(limiter, 0, events, &emitted);
    u32 max_step = TaskBlockRateLimiter::weightFor(events, 100);
    EXPECT_LE(total, events);
    EXPECT_GT(total + max_step, events) << events;
    EXPECT_LT(emitted, events / 3) << "the limiter must actually cut the work at " << events;
  }
}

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
  limiter.configure(10);
  drive(limiter, 0, 100);
  EXPECT_EQ(1u, limiter.admit(1 * HZ, HZ)) << "a new second starts at weight 1";
  u64 emitted = 0;
  EXPECT_EQ(9u, drive(limiter, 1 * HZ, 9, &emitted));
  EXPECT_EQ(9u, emitted) << "the whole budget of the new bucket is available";
  EXPECT_EQ(0u, limiter.admit(1 * HZ, HZ)) << "and it ends where the budget does";
}

TEST(TaskBlockRateLimiterTest, LateCallerWithOlderBucketCountsInTheCurrentBucket) {
  TaskBlockRateLimiter limiter;
  limiter.configure(10);
  EXPECT_EQ(1u, limiter.admit(5 * HZ, HZ));
  drive(limiter, 5 * HZ, 9);
  EXPECT_EQ(0u, limiter.admit(2 * HZ, HZ)) << "an older bucket must not reset the count";
}

TEST(TaskBlockRateLimiterTest, ZeroBudgetDisablesLimiting) {
  TaskBlockRateLimiter limiter;
  limiter.configure(0);
  u64 emitted = 0;
  EXPECT_EQ(5000u, drive(limiter, 0, 5000, &emitted));
  EXPECT_EQ(5000u, emitted);
}

TEST(TaskBlockRateLimiterTest, ConfigureForgetsThePreviousRecording) {
  TaskBlockRateLimiter limiter;
  limiter.configure(10);
  drive(limiter, 7 * HZ, 100);
  limiter.configure(10);
  u64 emitted = 0;
  drive(limiter, 7 * HZ, 10, &emitted);
  EXPECT_EQ(10u, emitted);
}

TEST(TaskBlockRateLimiterTest, DefaultBudgetApplies) {
  TaskBlockRateLimiter limiter;
  u64 emitted = 0;
  drive(limiter, 0, TaskBlockRateLimiter::DEFAULT_BUDGET, &emitted);
  EXPECT_EQ(TaskBlockRateLimiter::DEFAULT_BUDGET, emitted);
  EXPECT_EQ(0u, limiter.admit(0, HZ));
}

TEST(TaskBlockRateLimiterTest, ZeroFrequencyDoesNotDivideByZero) {
  TaskBlockRateLimiter limiter;
  limiter.configure(1);
  EXPECT_EQ(1u, limiter.admit(123, 0));
  EXPECT_EQ(2u, limiter.admit(456, 0)) << "without a frequency all events share bucket 0";
  EXPECT_EQ(0u, limiter.admit(789, 0));
}

TEST(TaskBlockRateLimiterTest, ConcurrentCallersCountEveryEventExactlyOnce) {
  constexpr int THREADS = 8;
  constexpr u64 PER_THREAD = 20000;
  TaskBlockRateLimiter limiter;
  limiter.configure(1000);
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
  sequential.configure(1000);
  u64 expected_emitted = 0;
  u64 expected_weight = drive(sequential, 0, events, &expected_emitted);
  EXPECT_EQ(expected_emitted, emitted.load());
  EXPECT_EQ(expected_weight, weight_sum.load());
}

TEST(TaskBlockRateLimiterTest, ConcurrentRolloverNeverLosesTheBudget) {
  TaskBlockRateLimiter limiter;
  limiter.configure(1000000);
  std::atomic<u64> emitted{0};
  std::vector<std::thread> threads;
  for (int t = 0; t < 4; t++) {
    threads.emplace_back([&] {
      for (u64 second = 0; second < 50; second++) {
        if (limiter.admit(second * HZ, HZ) != 0) emitted.fetch_add(1);
      }
    });
  }
  for (auto& thread : threads) thread.join();
  EXPECT_EQ(4u * 50u, emitted.load()) << "far under budget, no event may be dropped";
}
