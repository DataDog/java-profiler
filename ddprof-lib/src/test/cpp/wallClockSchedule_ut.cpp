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

// A deadline that is already due but not a full period late stays on the schedule.
TEST(WallClockScheduleTest, NextDeadlineReachedExactlyStaysOnSchedule) {
  EXPECT_EQ(2 * PERIOD, nextWallClockTick(PERIOD, PERIOD, 2 * PERIOD));
  EXPECT_EQ(2 * PERIOD, nextWallClockTick(PERIOD, PERIOD, 2 * PERIOD - 1));
}

// A loop more than a period behind sleeps a full period, however long its work took.
TEST(WallClockScheduleTest, ScheduleAPeriodBehindWaitsAFullPeriod) {
  EXPECT_EQ(2 * PERIOD + 1 + PERIOD, nextWallClockTick(PERIOD, PERIOD, 2 * PERIOD + 1));
  const u64 now = 10 * PERIOD;
  EXPECT_EQ(now + PERIOD, nextWallClockTick(PERIOD, PERIOD, now));
}

// Every tick's work outlasting the period must still leave a full-period sleep each time.
TEST(WallClockScheduleTest, OverlongWorkNeverSkipsTheSleep) {
  u64 deadline = 0;
  u64 now = 0;
  for (int tick = 0; tick < 100; tick++) {
    now += 3 * PERIOD;  // each tick's work takes three periods
    deadline = nextWallClockTick(deadline, PERIOD, now);
    ASSERT_EQ(now + PERIOD, deadline) << "tick " << tick;
    now = deadline;
  }
}
