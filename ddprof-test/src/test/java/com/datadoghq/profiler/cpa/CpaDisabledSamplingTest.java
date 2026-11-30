/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpa;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.CpaTestHooks;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.Platform;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeEach;
import org.junitpioneer.jupiter.RetryingTest;

/**
 * Without {@code cpa=true} the sample fields exist but stay 0, and the logical-task hooks record
 * nothing, even though the same threads share a root and set task ids.
 */
public class CpaDisabledSamplingTest extends AbstractProfilerTest {

  @BeforeEach
  void assumeHotspot() {
    Assumptions.assumeTrue(!Platform.isJ9() && !Platform.isZing());
  }

  @Override
  protected String getProfilerCommand() {
    return "cpu=1ms,wall=1ms";
  }

  @RetryingTest(3)
  public void cpaFieldsStayZeroAndHooksRecordNothing() throws Exception {
    long root = CpaWorkload.run(profiler);
    long now = profiler.getCurrentTicks();
    CpaTestHooks.recordLogicalTask(
        profiler, root, 1, 1, "type", "pool", now, now, now + 1, CpaTestHooks.FLAG_READY_KNOWN);
    CpaTestHooks.recordLogicalEdge(profiler, root, 1, 2, CpaTestHooks.EDGE_FORK);
    stopProfiler();

    for (String type : new String[] {"datadog.ExecutionSample", "datadog.MethodSample"}) {
      for (JfrEvent sample : CpaWorkload.steadySamples(verifyEvents(type), root)) {
        assertEquals(0, sample.getLong("activeCount", -1), type);
        assertEquals(0, sample.getLong("taskId", -1), type);
      }
    }
    assertFalse(verifyEvents("datadog.LogicalTask", false).hasItems());
    assertFalse(verifyEvents("datadog.LogicalEdge", false).hasItems());
  }
}
