/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.wallclock;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.Platform;
import com.datadoghq.profiler.ProfilerOwnedBlockHooks;
import java.lang.reflect.Method;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.locks.LockSupport;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

/** {@code vparkrate=0} records every eligible virtual park at weight 1. */
public class VirtualParkRateLimitDisabledTest extends AbstractProfilerTest {
  private static final long BLOCKER = 0x5802L;
  private static final int PARKS = 300;

  @Test
  public void noParkIsSampledOut() throws Exception {
    Thread.sleep(50);
    Method start = Thread.class.getMethod("startVirtualThread", Runnable.class);
    List<Thread> threads = new ArrayList<>();
    for (int i = 0; i < PARKS; i++) {
      threads.add(
          (Thread)
              start.invoke(
                  null,
                  (Runnable)
                      () -> {
                        long begin = System.nanoTime();
                        LockSupport.parkNanos(TimeUnit.MILLISECONDS.toNanos(5));
                        ProfilerOwnedBlockHooks.virtualParkExit(
                            profiler, System.nanoTime() - begin, BLOCKER, 0);
                      }));
    }
    for (Thread thread : threads) thread.join(30_000);
    assertEquals(
        0L, profiler.getDebugCounters().getOrDefault("task_block_virtual_rate_sampled_out", 0L));
    stopProfiler();
    int seen = 0;
    for (JfrEvent event : verifyEvents("datadog.TaskBlock")) {
      if (event.getLong("blocker", Long.MIN_VALUE) != BLOCKER) continue;
      assertEquals(Long.valueOf(1L), event.getLong("weight"));
      seen++;
    }
    assertTrue(seen > 0 && seen <= PARKS);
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
    return "wall=1ms,filter=,wallprecheck=true,vparkrate=0";
  }
}
