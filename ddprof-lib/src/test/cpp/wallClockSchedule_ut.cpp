/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include "wallClock.h"

namespace {
constexpr u64 PERIOD = 1000000;  // 1ms
}  // namespace

// Late wake-ups shorten the next sleep instead of stretching every period.
TEST(WallClockScheduleTest, LateTickKeepsTheAbsoluteSchedule) {
  const u64 start = 5 * PERIOD;
  u64 deadline = start;
  for (int tick = 1; tick <= 1000; tick++) {
    // Each wake-up lands 30% of a period after its deadline, as nanosleep overshoot does.
    u64 now = deadline + PERIOD * 3 / 10;
    deadline = nextWallClockTick(deadline, PERIOD, now);
    ASSERT_GT(deadline, now) << "tick " << tick;
  }
  EXPECT_EQ(start + 1000 * PERIOD, deadline);
}

// A next deadline that has passed by less than a period stays on the schedule and fires at once.
TEST(WallClockScheduleTest, TickLessThanAPeriodLateStaysOnSchedule) {
  EXPECT_EQ(2 * PERIOD, nextWallClockTick(PERIOD, PERIOD, 2 * PERIOD + 1));
  EXPECT_EQ(2 * PERIOD, nextWallClockTick(PERIOD, PERIOD, 3 * PERIOD - 1));
}

// At a full period late the loop waits a period from now instead of catching up.
TEST(WallClockScheduleTest, TickAFullPeriodLateWaitsAPeriod) {
  EXPECT_EQ(4 * PERIOD, nextWallClockTick(PERIOD, PERIOD, 3 * PERIOD));
  const u64 now = 10 * PERIOD;
  EXPECT_EQ(now + PERIOD, nextWallClockTick(PERIOD, PERIOD, now));
}

// Work that always outlasts the period runs back to back only until it is a period behind, then
// waits a full period: at most ceil(period / overrun) ticks in a row skip the sleep.
TEST(WallClockScheduleTest, OverlongWorkPausesOncePerPeriodOfLag) {
  for (u64 work : {PERIOD * 3 / 2, 2 * PERIOD, 3 * PERIOD}) {
    const u64 overrun = work - PERIOD;
    const int max_run = static_cast<int>((PERIOD + overrun - 1) / overrun);
    u64 deadline = 0;
    u64 now = 0;
    int ticks_without_sleep = 0;
    int sleeps = 0;
    for (int tick = 0; tick < 100; tick++) {
      now += work;
      deadline = nextWallClockTick(deadline, PERIOD, now);
      if (deadline > now) {
        ASSERT_EQ(now + PERIOD, deadline) << "work " << work << ", tick " << tick;
        now = deadline;
        ticks_without_sleep = 0;
        sleeps++;
      } else {
        ASSERT_LE(++ticks_without_sleep, max_run) << "work " << work << ", tick " << tick;
      }
    }
    EXPECT_GE(sleeps, 100 / (max_run + 1)) << "work " << work;
  }
}
