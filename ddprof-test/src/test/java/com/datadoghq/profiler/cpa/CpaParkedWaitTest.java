/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpa;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import com.datadoghq.profiler.Platform;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeEach;
import org.junitpioneer.jupiter.RetryingTest;

/**
 * A thread of the workload root that suspends its count and parks while the {@link
 * CpaWorkload#THREADS} workers spin: their samples report {@code THREADS}, not {@code THREADS + 1};
 * the parked thread's own samples report the others; after its resume it counts again.
 */
public class CpaParkedWaitTest extends AbstractProfilerTest {
  private static final String CPU = "datadog.ExecutionSample";
  private static final String WALL = "datadog.MethodSample";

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
  public void parkedThreadIsUncountedUntilItResumes() throws Exception {
    long root = CpaWorkload.runWithWaiter(profiler);
    Path snapshot = Files.createTempFile("cpa-parked-wait", ".jfr");
    dump(snapshot);
    stopProfiler();

    List<JfrEvent> workers = new ArrayList<>();
    for (String type : new String[] {CPU, WALL}) {
      workers.addAll(CpaWorkload.steadySamples(JfrEvents.load(snapshot, type), root));
    }
    for (JfrEvent sample : workers) {
      assertEquals(CpaWorkload.THREADS, sample.getLong("activeCount", -1), sample.typeName());
    }

    List<JfrEvent> parked = waiterSamples(snapshot, WALL, root, CpaWorkload.WAITER_PARKED_TASK);
    assertFalse(parked.isEmpty(), "no wall-clock sample of the parked waiter");
    for (JfrEvent sample : parked) {
      assertEquals(CpaWorkload.THREADS, sample.getLong("activeCount", -1), "parked waiter");
    }

    List<JfrEvent> resumed = waiterSamples(snapshot, CPU, root, CpaWorkload.WAITER_RESUMED_TASK);
    assertFalse(resumed.isEmpty(), "no CPU sample of the resumed waiter");
    resumed.addAll(waiterSamples(snapshot, WALL, root, CpaWorkload.WAITER_RESUMED_TASK));
    for (JfrEvent sample : resumed) {
      assertEquals(CpaWorkload.THREADS + 1, sample.getLong("activeCount", -1), "resumed waiter");
    }
    Files.deleteIfExists(snapshot);
  }

  private static List<JfrEvent> waiterSamples(Path snapshot, String type, long root, int taskId)
      throws Exception {
    List<JfrEvent> samples = new ArrayList<>();
    for (JfrEvent sample : JfrEvents.load(snapshot, type)) {
      if (sample.getLong("localRootSpanId", -1) == root
          && sample.getLong("spanId", -1) == CpaWorkload.WAITER_SPAN
          && sample.getLong("taskId", -1) == taskId) {
        samples.add(sample);
      }
    }
    return samples;
  }
}
