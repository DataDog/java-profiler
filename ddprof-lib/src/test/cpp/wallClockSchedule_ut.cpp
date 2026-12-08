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

TEST(WallClockScheduleTest, NextDeadlineEqualToNowIsKept) {
  EXPECT_EQ(2 * PERIOD, nextWallClockTick(PERIOD, PERIOD, 2 * PERIOD));
}

// A loop that fell a whole period behind fires now, then resumes one period at a time.
TEST(WallClockScheduleTest, ScheduleAPeriodBehindRestartsFromNow) {
  const u64 now = 10 * PERIOD;
  u64 deadline = nextWallClockTick(PERIOD, PERIOD, now);
  EXPECT_EQ(now, deadline);
  EXPECT_EQ(now + PERIOD, nextWallClockTick(deadline, PERIOD, now));
}
