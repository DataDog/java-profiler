/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpa;

import static org.junit.jupiter.api.Assertions.assertEquals;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import com.datadoghq.profiler.Platform;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeEach;
import org.junitpioneer.jupiter.RetryingTest;

/**
 * With {@code cpa=true}, every CPU and wall-clock sample taken while N threads share a local root
 * span reports {@code activeCount == N} and the sampled thread's own logical task id.
 */
public class CpaSamplingTest extends AbstractProfilerTest {
  private static final String[] SAMPLE_TYPES = {"datadog.ExecutionSample", "datadog.MethodSample"};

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
  public void samplesCarryActiveCountAndTaskId() throws Exception {
    long root = CpaWorkload.run(profiler);
    Path snapshot = Files.createTempFile("cpa-sampling", ".jfr");
    dump(snapshot);
    stopProfiler();

    Map<String, List<String>> fields =
        CpaWorkload.fieldNames(snapshot, new HashSet<>(Arrays.asList(SAMPLE_TYPES)));
    for (String type : SAMPLE_TYPES) {
      List<String> names = fields.get(type);
      int lrs = names.indexOf("localRootSpanId");
      assertEquals(
          Arrays.asList("localRootSpanId", "activeCount", "taskId", "tag1", "tag2", "tag3"),
          names.subList(lrs, names.size()),
          type + " field order");

      // dump() starts a new chunk, so the samples live in the snapshot, not the final file.
      List<JfrEvent> steady = CpaWorkload.steadySamples(JfrEvents.load(snapshot, type), root);
      for (JfrEvent sample : steady) {
        long thread = sample.getLong("spanId", -1) - CpaWorkload.STEADY_SPAN;
        assertEquals(CpaWorkload.THREADS, sample.getLong("activeCount", -1), type);
        assertEquals(CpaWorkload.TASK_BASE + thread, sample.getLong("taskId", -1), type);
      }
    }
    Files.deleteIfExists(snapshot);
  }
}
