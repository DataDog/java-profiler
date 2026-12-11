/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.wallclock;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import com.datadoghq.profiler.Platform;
import com.datadoghq.profiler.ProfilerOwnedBlockHooks;
import java.lang.reflect.Method;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.locks.LockSupport;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

/** Above the per-second budget, virtual parks are sampled 1-in-N and carry weight N. */
public class VirtualParkRateLimitTest extends AbstractProfilerTest {
  private static final long BLOCKER = 0x5801L;
  private static final int BUDGET = 51;
  private static final int PARKS = 2000;
  private static final long PARK_MILLIS = 2;

  @Test
  public void weightedEmissionsAddUpToTheEligibleParks() throws Exception {
    // Intervals measured before the recording started are rejected.
    Thread.sleep(50);
    long runStart = System.nanoTime();
    AtomicInteger eligible = new AtomicInteger();
    List<Thread> threads = new ArrayList<>();
    Method start = Thread.class.getMethod("startVirtualThread", Runnable.class);
    for (int i = 0; i < PARKS; i++) {
      threads.add(
          (Thread)
              start.invoke(
                  null,
                  (Runnable)
                      () -> {
                        long begin = System.nanoTime();
                        LockSupport.parkNanos(TimeUnit.MILLISECONDS.toNanos(PARK_MILLIS));
                        long elapsed = System.nanoTime() - begin;
                        if (elapsed >= TimeUnit.MILLISECONDS.toNanos(1)) {
                          eligible.incrementAndGet();
                          ProfilerOwnedBlockHooks.virtualParkExit(profiler, elapsed, BLOCKER, 0);
                        }
                      }));
    }
    for (Thread thread : threads) thread.join(30_000);
    long runSeconds = TimeUnit.NANOSECONDS.toSeconds(System.nanoTime() - runStart);
    long failed = profiler.getDebugCounters().getOrDefault("task_block_virtual_rate_failed", 0L);
    long weightLost =
        profiler.getDebugCounters().getOrDefault("task_block_virtual_rate_weight_lost", 0L);
    long sampledOut =
        profiler.getDebugCounters().getOrDefault("task_block_virtual_rate_sampled_out", 0L);
    long emittedCounter =
        profiler.getDebugCounters().getOrDefault("task_block_virtual_emitted", 0L);
    stopProfiler();

    JfrEvents events = verifyEvents("datadog.TaskBlock");
    long events_seen = 0;
    long weightSum = 0;
    boolean sawWeighted = false;
    for (JfrEvent event : events) {
      if (event.getLong("blocker", Long.MIN_VALUE) != BLOCKER) continue;
      Long weight = event.getLong("weight");
      assertNotNull(weight, "every TaskBlock must carry its weight");
      assertTrue(weight >= 1, "weight must be positive");
      assertTrue((weight & (weight - 1)) == 0, "weight is a power of two: " + weight);
      sawWeighted |= weight > 1;
      weightSum += weight;
      events_seen++;
    }
    int total = eligible.get();
    assertTrue(total >= PARKS * 9 / 10, "most parks must be eligible: " + total);
    assertEquals(events_seen, emittedCounter, "emitted counter matches the recording");
    // Every eligible park is recorded, sampled out, or admitted and then lost to a failed record.
    assertEquals(
        total,
        emittedCounter + sampledOut + failed,
        "eligible == emitted + sampled_out + failed (weight lost " + weightLost + ")");
    assertTrue(sawWeighted, "the budget of " + BUDGET + " must have been exceeded");
    assertTrue(events_seen >= BUDGET, "the whole budget is emitted at weight 1: " + events_seen);
    // The budget renews every second, so a run touching up to runSeconds + 2 buckets may emit the
    // budget plus ceil(BUDGET / 2) events per weighted step in each of them.
    int weightedSteps = Long.numberOfTrailingZeros(maxStep(total, BUDGET));
    long maxEventsPerBucket = BUDGET + (long) weightedSteps * ((BUDGET + 1) / 2);
    long maxEvents = (runSeconds + 2) * maxEventsPerBucket;
    assertTrue(events_seen < total, "the limiter must cut the work: " + events_seen);
    assertTrue(
        events_seen <= maxEvents,
        "the limiter must bound the work across buckets: " + events_seen + " > " + maxEvents);
    // Per one-second bucket the weight sum is unbiased and each step adds less than its weight
    // of error: one partial block at the end of the bucket and at most one more per odd-budget
    // step, so less than 2 * the largest step. A run of s seconds touches at most s + 2 buckets.
    long slack = (runSeconds + 2) * 2L * maxStep(total, BUDGET);
    assertTrue(
        Math.abs(weightSum + weightLost - total) <= slack,
        "weight sum "
            + weightSum
            + " + lost "
            + weightLost
            + " must match eligible "
            + total
            + " within "
            + slack);
  }

  @Override
  protected void withTestAssumptions() {
    Assumptions.assumeTrue(Platform.isJavaVersionAtLeast(21), "virtual threads require JDK 21");
  }

  @Override
  protected boolean isPlatformSupported() {
    return TaskBlockAssertions.parkSupported();
  }

  @Override
  protected String getProfilerCommand() {
    return "wall=1ms,filter=,wallprecheck=true,vparkrate=" + BUDGET;
  }

  /** Largest sampling step the native limiter uses for a bucket of {@code count} events. */
  private static long maxStep(long count, long budget) {
    long steps = (count + budget - 1) / budget;
    long step = 1;
    while (step < steps) step <<= 1;
    return step;
  }
}
