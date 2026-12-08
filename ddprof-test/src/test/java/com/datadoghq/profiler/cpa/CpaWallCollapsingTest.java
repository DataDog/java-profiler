/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpa;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.ContextSetter;
import com.datadoghq.profiler.CpaTestHooks;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import com.datadoghq.profiler.Platform;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.concurrent.locks.LockSupport;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeEach;
import org.junitpioneer.jupiter.RetryingTest;

/**
 * A collapsed wall-clock sample keeps the stack of its own task. {@link #parkInTaskA} and {@link
 * #parkInTaskB} block at the same PC and SP under one span, so only the task id tells their samples
 * apart, as on a virtual-thread carrier.
 */
public class CpaWallCollapsingTest extends AbstractProfilerTest {
  private static final int TASK_A = 2;
  private static final int TASK_B = 3;
  private static final long SPAN = 0x8000;
  private static final int ROUNDS = 10;
  private static final long PARK_NANOS = 30_000_000L;

  @BeforeEach
  void assumeHotspot() {
    // J9 samples wall-clock from a sampler thread, which reads its own (empty) context.
    Assumptions.assumeTrue(!Platform.isJ9() && !Platform.isZing());
  }

  @Override
  protected String getProfilerCommand() {
    return "wall=~1ms,cpa=true";
  }

  @RetryingTest(3)
  public void collapsedSamplesKeepTheirTasksStack() throws Exception {
    long root = System.nanoTime() | 1L;
    int slot = new ContextSetter(profiler, Arrays.asList("tag1", "tag2", "tag3")).offsetOf("tag1");
    registerCurrentThreadForWallClockProfiling();
    try {
      CpaWorkload.setContext(profiler, root, SPAN, slot);
      for (int i = 0; i < ROUNDS; i++) {
        CpaTestHooks.setCurrentTaskId(profiler, TASK_A);
        parkInTaskA();
        CpaTestHooks.setCurrentTaskId(profiler, TASK_B);
        parkInTaskB();
      }
      CpaTestHooks.setCurrentTaskId(profiler, 0);
      profiler.clearTraceContext();
    } finally {
      profiler.removeThread();
    }
    Long skipped = profiler.getDebugCounters().get("skipped_wallclock_unwinds");
    Path snapshot = Files.createTempFile("cpa-wall-collapsing", ".jfr");
    dump(snapshot);
    stopProfiler();

    assertNotNull(skipped, "skipped_wallclock_unwinds counter");
    assertTrue(skipped > 0, "no wall-clock sample was collapsed");
    int[] samples = new int[TASK_B + 1];
    for (JfrEvent sample : JfrEvents.load(snapshot, "datadog.MethodSample")) {
      if (sample.getLong("localRootSpanId", -1) != root) {
        continue;
      }
      int task = (int) sample.getLong("taskId", -1);
      String stack = sample.getStackTraceString();
      assertNotNull(stack, "MethodSample without a stack trace");
      if (task == TASK_A || task == TASK_B) {
        samples[task]++;
        String own = task == TASK_A ? "parkInTaskA" : "parkInTaskB";
        String other = task == TASK_A ? "parkInTaskB" : "parkInTaskA";
        if (stack.contains("parkNanos")) {
          assertTrue(stack.contains(own), "task " + task + " sample without its frame: " + stack);
        }
        assertFalse(stack.contains(other), "task " + task + " sample with the other task's stack");
      }
    }
    assertTrue(samples[TASK_A] > 0, "no wall sample of task A");
    assertTrue(samples[TASK_B] > 0, "no wall sample of task B");
    Files.deleteIfExists(snapshot);
  }

  // Same body as parkInTaskB, so both frames have the same size.
  private static void parkInTaskA() {
    LockSupport.parkNanos(PARK_NANOS);
  }

  private static void parkInTaskB() {
    LockSupport.parkNanos(PARK_NANOS);
  }
}
