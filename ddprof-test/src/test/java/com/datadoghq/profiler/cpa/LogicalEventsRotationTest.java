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
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.locks.LockSupport;
import org.junitpioneer.jupiter.RetryingTest;

/**
 * LogicalTask and LogicalEdge events recorded while dump() rotates the chunk are never lost
 * silently: every attempt is either in one of the dumped chunks or counted as dropped.
 */
public class LogicalEventsRotationTest extends AbstractProfilerTest {
  private static final String TASK = "datadog.LogicalTask";
  private static final String EDGE = "datadog.LogicalEdge";
  private static final int WRITERS = 4;
  private static final int DUMPS = 40;

  @Override
  protected String getProfilerCommand() {
    return "wall=100ms,cpa=true";
  }

  @RetryingTest(3)
  public void eventsRecordedDuringRotationAreWrittenOrCounted() throws Exception {
    long rootBase = (System.nanoTime() & 0xFFFFFFFFL) << 16;
    long start = profiler.getCurrentTicks();
    AtomicBoolean done = new AtomicBoolean();
    AtomicLong attempts = new AtomicLong();
    List<Thread> writers = new ArrayList<>();
    for (int w = 0; w < WRITERS; w++) {
      long root = rootBase + w;
      Thread writer =
          new Thread(
              () -> {
                // Task ids are unique per root, so each event is identifiable after the dumps.
                for (int id = 1; !done.get(); id++) {
                  CpaTestHooks.recordLogicalEdge(profiler, root, 0, id, CpaTestHooks.EDGE_FORK);
                  CpaTestHooks.recordLogicalTask(
                      profiler, root, id, id, "t", "p", 0, start, start, (byte) 0);
                  attempts.addAndGet(2);
                  if (id % 10 == 0) {
                    LockSupport.parkNanos(200_000);
                  }
                }
              },
              "cpa-rotation-writer-" + w);
      writers.add(writer);
      writer.start();
    }
    List<Path> chunks = new ArrayList<>();
    for (int d = 0; d < DUMPS; d++) {
      Thread.sleep(5);
      chunks.add(dumpChunk());
    }
    done.set(true);
    for (Thread writer : writers) {
      writer.join();
    }
    // Moves everything written after the last rotation into a chunk of its own.
    chunks.add(dumpChunk());
    Map<String, Long> counters = profiler.getDebugCounters();
    stopProfiler();

    Long delayed = counters.get("cpa_logical_events_delayed");
    Long dropped = counters.get("cpa_logical_events_dropped");
    assertNotNull(delayed, "cpa_logical_events_delayed counter");
    assertNotNull(dropped, "cpa_logical_events_dropped counter");

    Set<String> keys = new HashSet<>();
    long written = 0;
    for (Path chunk : chunks) {
      for (JfrEvent event :
          JfrEvents.load(chunk, new HashSet<>(Arrays.asList(TASK, EDGE))::contains)) {
        long root = event.getLong("localRootSpanId", -1);
        if (root < rootBase || root >= rootBase + WRITERS) {
          continue;
        }
        long id =
            TASK.equals(event.typeName())
                ? event.getLong("taskId", -1)
                : event.getLong("toTaskId", -1);
        assertTrue(keys.add(event.typeName() + "/" + root + "/" + id), "duplicate event " + id);
        written++;
      }
      Files.deleteIfExists(chunk);
    }
    String tally =
        "attempts "
            + attempts.get()
            + ", written "
            + written
            + ", dropped "
            + dropped
            + ", delayed "
            + delayed;
    System.out.println("LogicalEventsRotationTest: " + tally);
    assertEquals(attempts.get(), written + dropped, tally);
    // The scenario: some writes found the dump holding the locks.
    assertTrue(delayed > 0, "no write overlapped a rotation; " + tally);
    // Dumps of this size finish far within the wait budget, so nothing is dropped.
    assertEquals(0, dropped.longValue());
  }

  private Path dumpChunk() throws Exception {
    Path chunk = Files.createTempFile("cpa-rotation", ".jfr");
    dump(chunk);
    return chunk;
  }
}
