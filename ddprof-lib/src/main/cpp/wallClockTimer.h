/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _WALLCLOCKTIMER_H
#define _WALLCLOCKTIMER_H

#include "arch.h"

// Next tick of the wall-clock timer loop, on an absolute schedule: a relative sleep after each
// tick adds the tick's work and nanosleep's overshoot (on macOS, ~0.25ms per 1ms sleep) to every
// period. A tick less than a period late fires at once and keeps the schedule; one a full period
// late waits a period from `now`, so overlong work still pauses the thread once per period of lag.
inline u64 nextWallClockTick(u64 deadline, u64 period, u64 now) {
  u64 next = deadline + period;
  return next + period > now ? next : now + period;
}

// A monotonic opportunity schedule, not elapsed-time sample weighting. Wakeup
// lateness and timer work are carried into the next wait instead of being added
// to every interval; see nextWallClockTick for the late-tick policy.
class WallClockTimer {
    u64 _deadline;

public:
    explicit WallClockTimer(u64 now) : _deadline(now) {}

    // Returns the time to wait from `now`; 0 means the next opportunity is already due.
    u64 nextSleep(u64 now, u64 interval) {
        _deadline = nextWallClockTick(_deadline, interval, now);
        return _deadline > now ? _deadline - now : 0;
    }
};

#endif // _WALLCLOCKTIMER_H
