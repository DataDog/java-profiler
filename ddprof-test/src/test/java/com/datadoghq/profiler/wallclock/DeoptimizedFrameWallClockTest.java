/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.wallclock;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.DeoptScenario;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrFrame;
import com.datadoghq.profiler.JfrStackTrace;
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
    String worker = null;
    // The caller compiles in the background, so an attempt may run it interpreted; each retry
    // warms up a fresh copy whose CHA dependency has not been broken yet.
    for (int attempt = 0; attempt < 5 && deoptimizedWalks <= 0; attempt++) {
      DeoptScenario scenario = DeoptScenario.warmUp();
      long before = counter(DEOPT_ORIGINAL_PC);
      worker = "deopt-wall-" + attempt;
      scenario.runInCaller(
          worker,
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
    // While the worker sleeps, call() is the deoptimized frame, parked at its task.run() call site;
    // a
    // wrong decode drops it or shows another bci. Incomplete walks count against the majority only.
    int sleeping = 0;
    int complete = 0;
    for (JfrEvent sample : verifyEvents("datadog.MethodSample")) {
      JfrStackTrace stack = sample.getStackTrace();
      if (!worker.equals(sample.getThreadName("eventThread")) || !hasMethod(stack, "sleep")) {
        continue;
      }
      sleeping++;
      if (!reachesThreadRun(stack)) {
        continue;
      }
      complete++;
      JfrFrame call = findCallerFrame(stack);
      assertNotNull(call, () -> "no DeoptCaller.call frame: " + sample.getStackTraceString());
      assertEquals(
          DeoptScenario.DeoptCaller.RUN_CALL_BCI,
          call.bytecodeIndex(),
          () -> "call() not at its task.run() call site: " + sample.getStackTraceString());
    }
    assertTrue(
        complete > 0 && complete * 2 > sleeping,
        complete
            + " of "
            + sleeping
            + " samples of "
            + worker
            + " in Thread.sleep reach Thread.run");
  }

  private static boolean hasMethod(JfrStackTrace stack, String name) {
    for (JfrFrame frame : stack.frames()) {
      if (name.equals(frame.methodName())) {
        return true;
      }
    }
    return false;
  }

  private static boolean reachesThreadRun(JfrStackTrace stack) {
    if (stack.isEmpty()) {
      return false;
    }
    JfrFrame root = stack.frames().get(stack.frames().size() - 1);
    return "run".equals(root.methodName()) && Thread.class.getName().equals(root.className());
  }

  private static JfrFrame findCallerFrame(JfrStackTrace stack) {
    for (JfrFrame frame : stack.frames()) {
      if ("call".equals(frame.methodName())
          && DeoptScenario.DeoptCaller.class.getName().equals(frame.className())) {
        return frame;
      }
    }
    return null;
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
