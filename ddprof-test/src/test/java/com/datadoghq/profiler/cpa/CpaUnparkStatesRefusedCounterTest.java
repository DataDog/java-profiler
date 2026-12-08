/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpa;

import static org.junit.jupiter.api.Assertions.assertEquals;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.CpaTestHooks;
import org.junit.jupiter.api.Test;

/** The tracer's refusals of unpark states reach the recording as a profiler counter. */
public class CpaUnparkStatesRefusedCounterTest extends AbstractProfilerTest {
  private static final String COUNTER = "cpa_unpark_states_refused";

  @Override
  protected String getProfilerCommand() {
    return "wall=100ms,cpa=true";
  }

  @Test
  public void refusalsAreAddedAndNonPositiveDeltasAreIgnored() throws Exception {
    CpaTestHooks.addCpaUnparkStatesRefused(profiler, 3);
    CpaTestHooks.addCpaUnparkStatesRefused(profiler, 4);
    CpaTestHooks.addCpaUnparkStatesRefused(profiler, 0);
    CpaTestHooks.addCpaUnparkStatesRefused(profiler, -5);
    stopProfiler();

    assertEquals(7L, getRecordedCounterValue(COUNTER), "refusals in the recording");
  }
}
