/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include "arguments.h"
#include "j9/j9WallClock.h"

// Profiler::start() skips stop() for an engine that did not activate, so a
// failed thread creation must not leave _running set: the next start() would
// return OK without ever creating a sampler thread.
TEST(J9WallClockStartTest, FailedThreadCreationLeavesEngineRestartable) {
    J9WallClock clock;
    Arguments args;

    J9WallClock::_force_create_failure_for_test = true;
    Error error = clock.start(args);
    J9WallClock::_force_create_failure_for_test = false;

    EXPECT_TRUE(error);
    EXPECT_FALSE(clock.runningForTest());

    // Reaching thread creation again (instead of the "already running" early
    // return) proves the failed start left no stale state.
    J9WallClock::_force_create_failure_for_test = true;
    error = clock.start(args);
    J9WallClock::_force_create_failure_for_test = false;
    EXPECT_TRUE(error);
}
