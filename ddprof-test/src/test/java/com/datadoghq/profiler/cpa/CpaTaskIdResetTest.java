/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpa;

import static org.junit.jupiter.api.Assertions.assertEquals;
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
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeEach;
import org.junitpioneer.jupiter.RetryingTest;

/** clearTraceContext resets the logical task id, so a task never leaks into the next trace. */
public class CpaTaskIdResetTest extends AbstractProfilerTest {
  private static final int STALE_TASK = 77;
  private static final long STALE_SPAN = 0x7000;
  private static final long FRESH_SPAN = 0x7100;

  @BeforeEach
  void assumeHotspot() {
    // J9 samples wall-clock from a sampler thread, which reads its own (empty) context.
    Assumptions.assumeTrue(!Platform.isJ9() && !Platform.isZing());
  }

  @Override
  protected String getProfilerCommand() {
    return "cpu=1ms,wall=1ms,cpa=true";
  }

  @RetryingTest(3)
  public void clearTraceContextResetsTaskId() throws Exception {
    long staleRoot = System.nanoTime() | 1L;
    long freshRoot = staleRoot + 2;
    int slot = new ContextSetter(profiler, Arrays.asList("tag1", "tag2", "tag3")).offsetOf("tag1");
    profiler.addThread();
    try {
      CpaWorkload.setContext(profiler, staleRoot, STALE_SPAN, slot);
      CpaTestHooks.setCurrentTaskId(profiler, STALE_TASK);
      // The tracer ends the trace without resetting the task id itself.
      profiler.clearTraceContext();
      CpaWorkload.setContext(profiler, freshRoot, FRESH_SPAN, slot);
      CpaWorkload.spin();
      profiler.clearTraceContext();
    } finally {
      profiler.removeThread();
    }
    Path snapshot = Files.createTempFile("cpa-taskid-reset", ".jfr");
    dump(snapshot);
    stopProfiler();

    for (String type : new String[] {"datadog.ExecutionSample", "datadog.MethodSample"}) {
      int fresh = 0;
      for (JfrEvent sample : JfrEvents.load(snapshot, type)) {
        if (sample.getLong("localRootSpanId", -1) == freshRoot
            && sample.getLong("spanId", -1) == FRESH_SPAN) {
          fresh++;
          // activeCount 1 proves the sample was traced with CPA on, so taskId 0 is the reset.
          assertEquals(1, sample.getLong("activeCount", -1), type);
          assertEquals(0, sample.getLong("taskId", -1), type);
        }
      }
      assertTrue(fresh > 0, "no " + type + " sample of the fresh trace");
    }
    Files.deleteIfExists(snapshot);
  }
}
