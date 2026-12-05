/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpa;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.ContextSetter;
import com.datadoghq.profiler.CpaTestHooks;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import com.datadoghq.profiler.Platform;
import java.lang.reflect.Method;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicReference;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

/**
 * A wait inside a trace context becomes a datadog.TaskBlock that names the waiting task and the
 * task that ended the wait, which critical-path analysis joins on. Owned TaskBlocks never cover a
 * traced thread, so this is the only producer of such events.
 */
public class CpaTracedTaskBlockTest extends AbstractProfilerTest {
  private static final String TASK_BLOCK = "datadog.TaskBlock";
  private static final long MILLIS = TimeUnit.MILLISECONDS.toNanos(1);
  private static final long SPAN = 0x5101;
  private static final long UNBLOCKING_SPAN = 0x5102;
  private static final int BLOCKED_TASK = 3;
  private static final int UNBLOCKING_TASK = 2;
  private static final int UNBLOCKED_OUTSIDE_TRACE = -1;

  @BeforeEach
  void assumeHotspotAndAgeTheRecording() throws Exception {
    // J9 and Zing read the sampler thread's own context, not the application thread's.
    Assumptions.assumeTrue(!Platform.isJ9() && !Platform.isZing());
    // A wait that started before the recording did is not recorded: the waits below, which the
    // test reports without sleeping, all fit inside the recording's first 60 ms.
    Thread.sleep(60);
  }

  @Override
  protected String getProfilerCommand() {
    return "wall=100ms,cpa=true";
  }

  @Test
  public void aTracedWaitCarriesBothTaskIdsAndItsTrace() throws Exception {
    long root = System.nanoTime() | 1L;
    long blocker = 0x77AA01L;
    enterTrace(root, SPAN);
    assertTrue(
        CpaTestHooks.recordTracedTaskBlock(
            profiler,
            CpaTestHooks.TASK_BLOCK_PARK,
            30 * MILLIS,
            blocker,
            UNBLOCKING_SPAN,
            BLOCKED_TASK,
            UNBLOCKING_TASK),
        "a 30 ms traced park must be recorded");
    profiler.clearTraceContext();

    JfrEvent event = only(blocker);
    assertEquals(Long.valueOf(BLOCKED_TASK), event.getLong("blockedTaskId"));
    assertEquals(Long.valueOf(UNBLOCKING_TASK), event.getLong("unblockingTaskId"));
    assertEquals(Long.valueOf(UNBLOCKING_SPAN), event.getLong("unblockingSpanId"));
    assertEquals(Long.valueOf(root), event.getLong("localRootSpanId"));
    assertEquals(Long.valueOf(SPAN), event.getLong("spanId"));
    assertEquals("PARKED", event.getString("observedBlockingState"));
    long duration = event.getLong("duration");
    assertTrue(
        Math.abs(duration - 30 * MILLIS) < MILLIS / 10,
        "the event covers the interval the caller measured: " + duration);
    assertNotNull(event.getStackTraceString(), "the wait carries the waiting stack");
  }

  @Test
  public void anUnblockerOutsideTheTraceKeepsItsNegativeMarker() throws Exception {
    long root = System.nanoTime() | 1L;
    long blocker = 0x77AA06L;
    enterTrace(root, SPAN);
    assertTrue(
        CpaTestHooks.recordTracedTaskBlock(
            profiler,
            CpaTestHooks.TASK_BLOCK_PARK,
            30 * MILLIS,
            blocker,
            0,
            BLOCKED_TASK,
            UNBLOCKED_OUTSIDE_TRACE));
    profiler.clearTraceContext();

    JfrEvent event = only(blocker);
    assertEquals(
        Long.valueOf(UNBLOCKED_OUTSIDE_TRACE),
        event.getLong("unblockingTaskId"),
        "the marker is a signed int, not 4294967295");
    assertEquals(Long.valueOf(BLOCKED_TASK), event.getLong("blockedTaskId"));
  }

  @Test
  public void everyWaitStateIsNamedAfterItsKind() throws Exception {
    long root = System.nanoTime() | 1L;
    int[] states = {
      CpaTestHooks.TASK_BLOCK_SLEEP,
      CpaTestHooks.TASK_BLOCK_IO,
      CpaTestHooks.TASK_BLOCK_MONITOR,
      CpaTestHooks.TASK_BLOCK_OBJECT_WAIT
    };
    String[] names = {"SLEEPING", "IO_WAIT", "CONTENDED", "WAITING"};
    enterTrace(root, SPAN);
    for (int i = 0; i < states.length; i++) {
      assertTrue(
          CpaTestHooks.recordTracedTaskBlock(
              profiler, states[i], 5 * MILLIS, 0x7700 + i, 0, BLOCKED_TASK, 0));
    }
    profiler.clearTraceContext();
    Path snapshot = snapshot();
    for (int i = 0; i < states.length; i++) {
      JfrEvent event = only(snapshot, 0x7700 + i);
      assertEquals(names[i], event.getString("observedBlockingState"));
      assertEquals(Long.valueOf(0), event.getLong("unblockingTaskId"));
    }
    Files.deleteIfExists(snapshot);
  }

  @Test
  public void aWaitWithoutATraceContextIsLeftToTheOwnedProducers() throws Exception {
    long blocker = 0x77AA02L;
    profiler.clearTraceContext();
    assertFalse(
        CpaTestHooks.recordTracedTaskBlock(
            profiler, CpaTestHooks.TASK_BLOCK_PARK, 30 * MILLIS, blocker, 0, BLOCKED_TASK, 0));
    Path snapshot = snapshot();
    assertNull(find(snapshot, blocker), "an untraced wait must not be reported here");
    Files.deleteIfExists(snapshot);
  }

  @Test
  public void aWaitUnderOneMillisecondIsNotRecorded() throws Exception {
    long blocker = 0x77AA03L;
    enterTrace(System.nanoTime() | 1L, SPAN);
    assertFalse(
        CpaTestHooks.recordTracedTaskBlock(
            profiler,
            CpaTestHooks.TASK_BLOCK_PARK,
            MILLIS / 2,
            blocker,
            0,
            BLOCKED_TASK,
            UNBLOCKING_TASK));
    profiler.clearTraceContext();
    Path snapshot = snapshot();
    assertNull(find(snapshot, blocker));
    Files.deleteIfExists(snapshot);
  }

  @Test
  public void aWaitThatStartedBeforeTheRecordingIsNotRecorded() throws Exception {
    long blocker = 0x77AA06L;
    enterTrace(System.nanoTime() | 1L, SPAN);
    assertFalse(
        CpaTestHooks.recordTracedTaskBlock(
            profiler,
            CpaTestHooks.TASK_BLOCK_PARK,
            TimeUnit.SECONDS.toNanos(10),
            blocker,
            0,
            BLOCKED_TASK,
            UNBLOCKING_TASK));
    profiler.clearTraceContext();
    Path snapshot = snapshot();
    assertNull(find(snapshot, blocker));
    Files.deleteIfExists(snapshot);
  }

  @Test
  public void anUnknownStateIsRejected() throws Exception {
    long blocker = 0x77AA04L;
    enterTrace(System.nanoTime() | 1L, SPAN);
    // 2 is RUNNABLE and 8 TERMINATED: neither is a wait a tracer may report
    for (int state : new int[] {0, 2, 8, 99}) {
      assertFalse(
          CpaTestHooks.recordTracedTaskBlock(
              profiler, state, 30 * MILLIS, blocker, 0, BLOCKED_TASK, 0),
          "state " + state);
    }
    profiler.clearTraceContext();
    Path snapshot = snapshot();
    assertNull(find(snapshot, blocker));
    Files.deleteIfExists(snapshot);
  }

  @Test
  public void aVirtualThreadWaitIsAttributedToTheVirtualThread() throws Exception {
    Method start;
    try {
      start = Thread.class.getMethod("startVirtualThread", Runnable.class);
    } catch (NoSuchMethodException e) {
      Assumptions.abort("virtual threads need JDK 21");
      return;
    }
    long root = System.nanoTime() | 1L;
    long blocker = 0x77AA05L;
    AtomicReference<Object> outcome = new AtomicReference<>();
    Thread virtual =
        (Thread)
            start.invoke(
                null,
                (Runnable)
                    () -> {
                      try {
                        enterTrace(root, SPAN);
                        outcome.set(
                            CpaTestHooks.recordTracedTaskBlock(
                                profiler,
                                CpaTestHooks.TASK_BLOCK_PARK,
                                20 * MILLIS,
                                blocker,
                                0,
                                BLOCKED_TASK,
                                UNBLOCKING_TASK));
                        profiler.clearTraceContext();
                      } catch (Throwable t) {
                        outcome.set(t);
                      }
                    });
    virtual.join(10_000);
    assertEquals(Boolean.TRUE, outcome.get(), String.valueOf(outcome.get()));

    JfrEvent event = only(blocker);
    assertEquals(Long.valueOf(virtual.getId()), event.getThreadJavaId("eventThread"));
    assertEquals(Long.valueOf(BLOCKED_TASK), event.getLong("blockedTaskId"));
    assertEquals(Long.valueOf(UNBLOCKING_TASK), event.getLong("unblockingTaskId"));
    assertEquals(Long.valueOf(root), event.getLong("localRootSpanId"));
  }

  private void enterTrace(long root, long span) {
    profiler.addThread();
    int slot = new ContextSetter(profiler, Arrays.asList("tag1", "tag2", "tag3")).offsetOf("tag1");
    CpaWorkload.setContext(profiler, root, span, slot);
  }

  private Path snapshot() throws Exception {
    Path snapshot = Files.createTempFile("cpa-traced-task-block", ".jfr");
    dump(snapshot);
    return snapshot;
  }

  private JfrEvent only(long blocker) throws Exception {
    Path snapshot = snapshot();
    try {
      return only(snapshot, blocker);
    } finally {
      Files.deleteIfExists(snapshot);
    }
  }

  private static JfrEvent only(Path snapshot, long blocker) throws Exception {
    JfrEvent match = null;
    for (JfrEvent event : JfrEvents.load(snapshot, TASK_BLOCK)) {
      if (event.getLong("blocker", -1) == blocker) {
        assertNull(match, "more than one TaskBlock for blocker " + blocker);
        match = event;
      }
    }
    assertNotNull(match, "no TaskBlock for blocker " + blocker);
    return match;
  }

  private static JfrEvent find(Path snapshot, long blocker) throws Exception {
    for (JfrEvent event : JfrEvents.load(snapshot, TASK_BLOCK)) {
      if (event.getLong("blocker", -1) == blocker) {
        return event;
      }
    }
    return null;
  }
}
