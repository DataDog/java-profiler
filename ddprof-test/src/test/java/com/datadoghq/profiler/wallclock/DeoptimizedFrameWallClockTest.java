/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.wallclock;

import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.DeoptScenario;
import com.datadoghq.profiler.Platform;
import java.util.Map;
import org.junit.jupiter.api.Test;

/**
 * Wall-clock samples walked by the VM stack walker take a deoptimized compiled frame's scopes from
 * the original pc HotSpot saved in the frame. Unlike AllocStackVerifyTest, this runs on JDK 8,
 * whose nmethod exports the deopt handler under its own field name.
 */
public class DeoptimizedFrameWallClockTest extends AbstractProfilerTest {
  private static final String DEOPT_ORIGINAL_PC = "walkvm_deopt_original_pc";

  @Override
  protected boolean isPlatformSupported() {
    // cstack=vm, the walker that decodes nmethod scopes, needs HotSpot on Linux.
    return Platform.isLinux() && !(Platform.isJ9() || Platform.isZing());
  }

  @Override
  protected String getProfilerCommand() {
    return "wall=1ms,cstack=vm";
  }

  @Test
  public void deoptimizedFrameIsDecodedFromTheSavedPc() throws Exception {
    long deoptimizedWalks = 0;
    // The caller compiles in the background, so an attempt may run it interpreted; each retry
    // warms up a fresh copy whose CHA dependency has not been broken yet.
    for (int attempt = 0; attempt < 5 && deoptimizedWalks <= 0; attempt++) {
      DeoptScenario scenario = DeoptScenario.warmUp();
      long before = counter(DEOPT_ORIGINAL_PC);
      scenario.runInCaller(
          "deopt-wall-" + attempt,
          () -> {
            registerCurrentThreadForWallClockProfiling();
            scenario.deoptimizeCaller();
            try {
              // Parked under the deoptimized frame for about 200 wall-clock samples.
              Thread.sleep(200);
            } catch (InterruptedException e) {
              throw new IllegalStateException(e);
            }
          });
      deoptimizedWalks = counter(DEOPT_ORIGINAL_PC) - before;
    }
    stopProfiler();
    assertTrue(deoptimizedWalks > 0, "no deoptimized frame was walked: " + counters());
  }

  private Map<String, Long> counters() {
    return profiler.getDebugCounters();
  }

  private long counter(String name) {
    Long value = counters().get(name);
    assertNotNull(value, () -> "missing profiler counter: " + name);
    return value;
  }
}
