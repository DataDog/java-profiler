/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.wallclock;

import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.Platform;
import java.util.concurrent.locks.LockSupport;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

/**
 * A CPU sample must not replace the trace id that wall-clock collapsing reuses. The thread
 * alternates a park with a short spin: CPU samples land in the spin, while consecutive wall samples
 * in the park share one PC and SP, so a cached CPU id would give a parked sample the spin's stack.
 */
public class CollapsingCpuOverwriteTest extends AbstractProfilerTest {
  private static final int ROUNDS = 100;
  private static final long PARK_NANOS = 25_000_000L;
  private static final long SPIN_NANOS = 3_000_000L;

  @Override
  protected String getProfilerCommand() {
    return "cpu=1ms,wall=~10ms";
  }

  @Test
  public void parkedWallSamplesKeepTheParkStack() {
    // Only the ASGCT wall engine collapses; J9 samples wall-clock with JVMTI.
    Assumptions.assumeTrue(!Platform.isJ9() && !Platform.isZing());
    registerCurrentThreadForWallClockProfiling();
    long sink = 0;
    for (int i = 0; i < ROUNDS; i++) {
      parkInWait();
      sink += spinInWork();
    }
    assertTrue(sink != 42);
    Long skipped = profiler.getDebugCounters().get("skipped_wallclock_unwinds");
    stopProfiler();

    assertNotNull(skipped, "skipped_wallclock_unwinds counter");
    assertTrue(skipped > 0, "no wall-clock sample was collapsed");
    int parked = 0;
    for (JfrEvent sample : verifyEvents("datadog.MethodSample")) {
      String stack = sample.getStackTraceString();
      String state = sample.getEnumName(THREAD_STATE);
      assertNotNull(stack, "MethodSample without a stack trace");
      assertNotNull(state, "MethodSample without a thread state");
      if (stack.contains("parkInWait")) {
        parked++;
      }
      assertTrue(
          !stack.contains("spinInWork") || "RUNNABLE".equals(state),
          () -> state + " wall sample with the spin's stack: " + stack);
    }
    assertTrue(parked > 0, "no wall sample in the park");
  }

  private static void parkInWait() {
    LockSupport.parkNanos(PARK_NANOS);
  }

  private static long spinInWork() {
    long deadline = System.nanoTime() + SPIN_NANOS;
    long x = 0;
    while (System.nanoTime() < deadline) {
      x += x * 31 + 7;
    }
    return x;
  }
}
