/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.wallclock;

import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrFrame;
import com.datadoghq.profiler.JfrStackTrace;
import com.datadoghq.profiler.Platform;
import org.junit.jupiter.api.Test;

/**
 * A leaf sample in compiled code is decoded from the interrupted pc, which usually has no PcDesc of
 * its own. The walker must not charge it to the method inlined right after a hot loop.
 */
public class LeafInlineChainTest extends AbstractProfilerTest {
  private static final String TRIMMED = "walkvm_leaf_inline_trimmed";
  private static final String WORKER = "leaf-inline-worker";

  private static volatile long sinkValue;

  @Override
  protected boolean isPlatformSupported() {
    // cstack=vm, the walker that decodes nmethod scopes, needs HotSpot on Linux.
    return Platform.isLinux() && !(Platform.isJ9() || Platform.isZing());
  }

  @Override
  protected String getProfilerCommand() {
    return "wall=1ms,cstack=vm";
  }

  // Inlined into run() by C2: a hot loop followed by an inlined call.
  private static long spin(long n) {
    long a = 1;
    for (long i = 0; i < n; i++) {
      a = a * 6364136223846793005L + 1442695040888963407L;
      a ^= a >>> 13;
    }
    return a;
  }

  private static void sink(long value) {
    sinkValue = value;
  }

  private static void run(long n) {
    sink(spin(n));
  }

  @Test
  public void neighbouringInlinedCalleeIsNotChargedForTheLoop() throws Exception {
    Thread worker =
        new Thread(
            () -> {
              registerCurrentThreadForWallClockProfiling();
              long end = System.nanoTime() + 8_000_000_000L;
              while (System.nanoTime() < end) {
                run(2_000_000L);
              }
            },
            WORKER);
    worker.start();
    worker.join();
    stopProfiler();

    long loop = 0;
    long neighbour = 0;
    for (JfrEvent sample : verifyEvents("datadog.MethodSample")) {
      if (!WORKER.equals(sample.getThreadName("eventThread"))) {
        continue;
      }
      JfrStackTrace stack = sample.getStackTrace();
      if (stack.isEmpty()) {
        continue;
      }
      JfrFrame leaf = stack.frames().get(0);
      if (!getClass().getName().equals(leaf.className())) {
        continue;
      }
      if ("spin".equals(leaf.methodName())) {
        loop++;
      } else if ("sink".equals(leaf.methodName())) {
        neighbour++;
      }
    }
    Long trimmed = profiler.getDebugCounters().get(TRIMMED);
    assertNotNull(trimmed, "missing profiler counter: " + TRIMMED);
    // Reached: without the cut the counter stays 0, whatever the layout puts after the loop.
    assertTrue(trimmed > 0, "no leaf chain was trimmed: " + profiler.getDebugCounters());
    assertTrue(loop > 0, "no sample in the loop");
    assertTrue(
        neighbour * 200 <= loop,
        neighbour + " leaf samples in sink against " + loop + " in the loop");
  }
}
