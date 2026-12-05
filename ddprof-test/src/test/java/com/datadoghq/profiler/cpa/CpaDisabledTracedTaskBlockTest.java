/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpa;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotEquals;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.ContextSetter;
import com.datadoghq.profiler.CpaTestHooks;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import com.datadoghq.profiler.Platform;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.concurrent.TimeUnit;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

/** Without {@code cpa=true}, a traced wait leaves no TaskBlock: the producer is opt-in. */
public class CpaDisabledTracedTaskBlockTest extends AbstractProfilerTest {
  @BeforeEach
  void assumeHotspotAndAgeTheRecording() throws Exception {
    Assumptions.assumeTrue(!Platform.isJ9() && !Platform.isZing());
    // the wait below must fit inside the recording, so that CPA being off is the only reason
    Thread.sleep(60);
  }

  @Override
  protected String getProfilerCommand() {
    return "wall=100ms";
  }

  @Test
  public void aTracedWaitIsNotRecordedWithoutCpa() throws Exception {
    long blocker = 0x77AB01L;
    profiler.addThread();
    int slot = new ContextSetter(profiler, Arrays.asList("tag1", "tag2", "tag3")).offsetOf("tag1");
    CpaWorkload.setContext(profiler, System.nanoTime() | 1L, 0x5201, slot);
    assertFalse(
        CpaTestHooks.recordTracedTaskBlock(
            profiler,
            CpaTestHooks.TASK_BLOCK_PARK,
            TimeUnit.MILLISECONDS.toNanos(30),
            blocker,
            0,
            3,
            2));
    profiler.clearTraceContext();
    Path snapshot = Files.createTempFile("cpa-disabled-task-block", ".jfr");
    dump(snapshot);
    for (JfrEvent event : JfrEvents.load(snapshot, "datadog.TaskBlock")) {
      assertNotEquals(
          blocker, event.getLong("blocker", -1), "a traced wait was recorded without cpa");
    }
    Files.deleteIfExists(snapshot);
  }
}
