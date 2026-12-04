/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpa;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.CpaTestHooks;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.HashMap;
import java.util.Map;
import org.junit.jupiter.api.Test;

/**
 * A segment whose end tick reads before its start tick (ticks taken on different CPUs can disagree)
 * is written with a zero duration. recordLogicalTask must not throw: on a tracer's hot path the
 * exception would be swallowed and the event lost.
 */
public class LogicalTaskClockSkewTest extends AbstractProfilerTest {
  private static final String TASK = "datadog.LogicalTask";
  private static final long SPAN = 0x5C3E;

  @Override
  protected String getProfilerCommand() {
    return "wall=100ms,cpa=true";
  }

  @Test
  public void invertedSegmentIsRecordedWithZeroDuration() throws Exception {
    long root = System.nanoTime() | 1L;
    long freq = CpaTestHooks.tscFrequency();
    long start = profiler.getCurrentTicks();
    long skew = Math.max(1, freq / 1000);
    // Ticks 1 and 2 are inverted by one millisecond; 3 is the in-order control.
    CpaTestHooks.recordLogicalTask(
        profiler, root, SPAN + 1, 1, "inv", "p", 0, start, start - skew, (byte) 0);
    CpaTestHooks.recordLogicalTask(
        profiler, root, SPAN + 2, 2, "anchor", "", 0, start, start - 1, CpaTestHooks.FLAG_ANCHOR);
    CpaTestHooks.recordLogicalTask(
        profiler, root, SPAN + 3, 3, "ok", "p", 0, start, start + skew, (byte) 0);

    Path snapshot = Files.createTempFile("cpa-skew", ".jfr");
    dump(snapshot);
    stopProfiler();

    Map<Long, JfrEvent> tasks = new HashMap<>();
    for (JfrEvent task : JfrEvents.load(snapshot, TASK)) {
      if (task.getLong("localRootSpanId", -1) == root) {
        tasks.put(task.getLong("spanId", -1), task);
      }
    }
    Files.deleteIfExists(snapshot);
    assertEquals(3, tasks.size(), "events of this root, by spanId: " + tasks.keySet());
    assertEquals(0, tasks.get(SPAN + 1).getLong("duration", -1), "inverted segment duration");
    assertEquals(0, tasks.get(SPAN + 2).getLong("duration", -1), "inverted anchor duration");
    assertEquals(CpaTestHooks.FLAG_ANCHOR, tasks.get(SPAN + 2).getLong("flags", -1));
    JfrEvent ok = tasks.get(SPAN + 3);
    assertNotNull(ok);
    assertTrue(ok.getLong("duration", -1) > 0, "in-order segment keeps its duration");

    Long clamped = profiler.getDebugCounters().get("cpa_logical_task_clamped");
    if (clamped != null) {
      assertEquals(2L, clamped, "debug counter of clamped segments");
    }
  }
}
