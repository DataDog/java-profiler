/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpa;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;
import static org.junit.jupiter.api.Assumptions.assumeTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.CpaTestHooks;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import java.lang.reflect.Method;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.concurrent.atomic.AtomicReference;
import org.junit.jupiter.api.Test;

/** Every field of datadog.LogicalTask and datadog.LogicalEdge survives the JFR round trip. */
public class LogicalEventsRoundTripTest extends AbstractProfilerTest {
  private static final String TASK = "datadog.LogicalTask";
  private static final String EDGE = "datadog.LogicalEdge";
  private static final long SPAN = 0x77AA;
  // Ticks to nanos rounding in the parser is far below this.
  private static final long TOLERANCE_NANOS = 2_000;

  @Override
  protected String getProfilerCommand() {
    return "wall=100ms,cpa=true";
  }

  @Test
  public void budgetExhaustedAnchorRoundTrips() throws Exception {
    long root = System.nanoTime() | 1L;
    long start = profiler.getCurrentTicks();
    long end = start + CpaTestHooks.tscFrequency() / 1000;
    // the wire value dd-trace-java sends: ANCHOR (1) | BUDGET_EXHAUSTED (4)
    byte flags = 5;
    CpaTestHooks.recordLogicalTask(profiler, root, SPAN, 1, "root", "", 0, start, end, flags);

    Path snapshot = Files.createTempFile("cpa-budget", ".jfr");
    dump(snapshot);
    stopProfiler();

    JfrEvent anchor = null;
    for (JfrEvent task : JfrEvents.load(snapshot, TASK)) {
      if (task.getLong("localRootSpanId", -1) == root) {
        anchor = task;
      }
    }
    Files.deleteIfExists(snapshot);
    assertNotNull(anchor, "the anchor of root " + root);
    assertEquals(flags, anchor.getLong("flags", -1));
    assertEquals(1, anchor.getLong("taskId", -1));
  }

  @Test
  public void logicalTaskAndEdgeFieldsRoundTrip() throws Exception {
    long root = System.nanoTime() | 1L;
    long freq = CpaTestHooks.tscFrequency();
    long millis = freq / 1000;
    long start = profiler.getCurrentTicks() - 2 * freq; // 2 s before the edges below
    long ready = start - 7 * millis;
    long end = start + 13 * millis;
    // A second root, so that each root has one anchor (task 1) like a real trace.
    long root2 = root + 2;
    CpaTestHooks.recordLogicalTask(
        profiler,
        root,
        SPAN,
        7,
        "ProfileStore.getJfrProfile",
        "cpu-intensive",
        ready,
        start,
        end,
        CpaTestHooks.FLAG_READY_KNOWN);
    CpaTestHooks.recordLogicalTask(
        profiler, root, SPAN + 1, 8, null, null, 0, start, end, (byte) 0);
    CpaTestHooks.recordLogicalTask(
        profiler, root, SPAN + 2, 1, "root", "", 0, start, end, CpaTestHooks.FLAG_ANCHOR);
    CpaTestHooks.recordLogicalTask(
        profiler,
        root2,
        SPAN + 3,
        1,
        "root",
        "",
        ready,
        start,
        end,
        (byte) (CpaTestHooks.FLAG_ANCHOR | CpaTestHooks.FLAG_READY_KNOWN));
    // A root segment credited by fallback: the last event of these roots, task 1 without ANCHOR.
    CpaTestHooks.recordLogicalTask(
        profiler,
        root,
        SPAN + 4,
        1,
        "root",
        "",
        ready,
        start,
        end,
        (byte) (CpaTestHooks.FLAG_ROOT_FALLBACK | CpaTestHooks.FLAG_READY_KNOWN));
    // A segment opened inside an outstanding-work window: bit 16 must reach the event unchanged.
    CpaTestHooks.recordLogicalTask(
        profiler,
        root,
        SPAN + 5,
        1,
        "root",
        "",
        ready,
        start,
        end,
        (byte) (CpaTestHooks.FLAG_OUTSTANDING_WINDOW | CpaTestHooks.FLAG_READY_KNOWN));
    byte[] kinds = {
      CpaTestHooks.EDGE_FORK,
      CpaTestHooks.EDGE_COMPLETE,
      CpaTestHooks.EDGE_JOIN_AND,
      CpaTestHooks.EDGE_JOIN_OR
    };
    for (int i = 0; i < kinds.length; i++) {
      CpaTestHooks.recordLogicalEdge(profiler, root, i, 10 + i, kinds[i]);
    }
    assertThrows(
        IllegalArgumentException.class,
        () -> CpaTestHooks.recordLogicalEdge(profiler, root, 1, 2, (byte) 0));
    assertThrows(
        IllegalArgumentException.class,
        () -> CpaTestHooks.recordLogicalEdge(profiler, root, 1, 2, (byte) 5));
    // Flag bits other than ANCHOR, READY_KNOWN, BUDGET_EXHAUSTED, ROOT_FALLBACK and
    // OUTSTANDING_WINDOW are reserved; task 9 must never be recorded.
    for (byte flags : new byte[] {32, (byte) 0x80, (byte) 0xFF}) {
      assertThrows(
          IllegalArgumentException.class,
          () ->
              CpaTestHooks.recordLogicalTask(
                  profiler, root, SPAN + 9, 9, "t", "p", 0, start, end, flags),
          "flags " + flags);
    }

    Path snapshot = Files.createTempFile("cpa-roundtrip", ".jfr");
    dump(snapshot);
    stopProfiler();

    Map<String, List<String>> fields =
        CpaWorkload.fieldNames(snapshot, new HashSet<>(Arrays.asList(TASK, EDGE)));
    assertEquals(
        Arrays.asList(
            "startTime",
            "duration",
            "eventThread",
            "localRootSpanId",
            "spanId",
            "taskId",
            "taskType",
            "poolId",
            "readyTime",
            "flags"),
        fields.get(TASK));
    assertEquals(
        Arrays.asList(
            "startTime", "localRootSpanId", "fromTaskId", "toTaskId", "kind", "completerThread"),
        fields.get(EDGE));

    // Keyed by spanId: both roots have a task 1.
    Map<Long, JfrEvent> tasks = new HashMap<>();
    for (JfrEvent task : JfrEvents.load(snapshot, TASK)) {
      long taskRoot = task.getLong("localRootSpanId", -1);
      if (taskRoot == root || taskRoot == root2) {
        tasks.put(task.getLong("spanId", -1), task);
      }
    }
    // Keyed by toTaskId: events can land in different stripe buffers, so file order is not
    // call order.
    Map<Long, JfrEvent> edges = new HashMap<>();
    for (JfrEvent edge : JfrEvents.load(snapshot, EDGE)) {
      if (edge.getLong("localRootSpanId", -1) == root) {
        edges.put(edge.getLong("toTaskId", -1), edge);
      }
    }
    Files.deleteIfExists(snapshot);
    assertEquals(6, tasks.size(), "task events of these roots, by spanId: " + tasks.keySet());
    assertEquals(kinds.length, edges.size());

    JfrEvent named = tasks.get(SPAN);
    assertNotNull(named);
    assertEquals(7, named.getLong("taskId", -1));
    assertEquals(CpaTestHooks.FLAG_READY_KNOWN, named.getLong("flags", -1));
    assertEquals("ProfileStore.getJfrProfile", named.getString("taskType"));
    assertEquals("cpu-intensive", named.getString("poolId"));
    assertEquals(Thread.currentThread().getName(), named.getThreadName("eventThread"));
    assertNear(nanos(end - start, freq), named.getLong("duration", -1), "duration");
    assertNear(
        nanos(start - ready, freq),
        named.getLong("startTime", -1) - named.getLong("readyTime", -1),
        "startTime - readyTime");

    JfrEvent unnamed = tasks.get(SPAN + 1);
    assertNotNull(unnamed);
    assertEquals(8, unnamed.getLong("taskId", -1));
    assertEquals(0, unnamed.getLong("flags", -1));
    assertEquals("", unnamed.getString("taskType"));
    assertEquals("", unnamed.getString("poolId"));
    // readyTicks 0 reads back as the instant of tick 0, not as 0: hence READY_KNOWN.
    assertNear(
        nanos(start, freq),
        unnamed.getLong("startTime", -1) - unnamed.getLong("readyTime", -1),
        "startTime - readyTime for readyTicks 0");

    JfrEvent anchor = tasks.get(SPAN + 2);
    assertNotNull(anchor);
    assertEquals(root, anchor.getLong("localRootSpanId", -1));
    assertEquals(1, anchor.getLong("taskId", -1));
    assertEquals(CpaTestHooks.FLAG_ANCHOR, anchor.getLong("flags", -1));
    assertNear(nanos(end - start, freq), anchor.getLong("duration", -1), "anchor duration");

    JfrEvent readyAnchor = tasks.get(SPAN + 3);
    assertNotNull(readyAnchor);
    assertEquals(root2, readyAnchor.getLong("localRootSpanId", -1));
    assertEquals(1, readyAnchor.getLong("taskId", -1));
    assertEquals(
        CpaTestHooks.FLAG_ANCHOR | CpaTestHooks.FLAG_READY_KNOWN, readyAnchor.getLong("flags", -1));
    assertNear(
        nanos(start - ready, freq),
        readyAnchor.getLong("startTime", -1) - readyAnchor.getLong("readyTime", -1),
        "anchor startTime - readyTime");

    JfrEvent fallback = tasks.get(SPAN + 4);
    assertNotNull(fallback);
    assertEquals(1, fallback.getLong("taskId", -1));
    assertEquals(
        CpaTestHooks.FLAG_ROOT_FALLBACK | CpaTestHooks.FLAG_READY_KNOWN,
        fallback.getLong("flags", -1));

    JfrEvent outstanding = tasks.get(SPAN + 5);
    assertNotNull(outstanding);
    assertEquals(1, outstanding.getLong("taskId", -1));
    assertEquals(
        CpaTestHooks.FLAG_OUTSTANDING_WINDOW | CpaTestHooks.FLAG_READY_KNOWN,
        outstanding.getLong("flags", -1));

    long previous = Long.MIN_VALUE;
    for (int i = 0; i < kinds.length; i++) {
      JfrEvent edge = edges.get(10L + i);
      assertNotNull(edge, "edge to task " + (10 + i));
      assertEquals(i, edge.getLong("fromTaskId", -1));
      assertEquals(kinds[i], edge.getLong("kind", -1));
      long time = edge.getLong("startTime", -1);
      assertTrue(time >= previous, "edge times follow call order");
      previous = time;
    }
    // Edge time is the native call's own clock read; the task's is the caller's startTicks.
    long gap = edges.get(10L).getLong("startTime", -1) - named.getLong("startTime", -1);
    assertTrue(Math.abs(gap - 2_000_000_000L) < 200_000_000L, "edge-to-task gap " + gap);
  }

  @Test
  public void edgeWithExplicitTicksKeepsThem() throws Exception {
    long root = System.nanoTime() | 1L;
    long freq = CpaTestHooks.tscFrequency();
    long millis = freq / 1000;
    long callStart = profiler.getCurrentTicks() - 500 * millis;
    // a deferred FORK: reported now, but it happened 500 ms ago
    CpaTestHooks.recordLogicalEdge(profiler, root, 1, 21, CpaTestHooks.EDGE_FORK, callStart);
    // an edge of any kind carries the tick it is given; one without a tick is stamped at the call
    CpaTestHooks.recordLogicalEdge(
        profiler, root, 21, 22, CpaTestHooks.EDGE_COMPLETE, callStart + 100 * millis);
    CpaTestHooks.recordLogicalEdge(profiler, root, 1, 23, CpaTestHooks.EDGE_FORK);
    for (byte kind : new byte[] {0, 5}) {
      assertThrows(
          IllegalArgumentException.class,
          () -> CpaTestHooks.recordLogicalEdge(profiler, root, 1, 24, kind, callStart));
    }
    // 0 would read back as the instant of tick 0: a caller without a tick must use the other call
    for (long ticks : new long[] {0, -1, Long.MIN_VALUE}) {
      assertThrows(
          IllegalArgumentException.class,
          () ->
              CpaTestHooks.recordLogicalEdge(profiler, root, 1, 25, CpaTestHooks.EDGE_FORK, ticks),
          "ticks " + ticks);
    }

    Path snapshot = Files.createTempFile("cpa-edge-ticks", ".jfr");
    dump(snapshot);
    stopProfiler();

    Map<Long, JfrEvent> edges = new HashMap<>();
    for (JfrEvent edge : JfrEvents.load(snapshot, EDGE)) {
      if (edge.getLong("localRootSpanId", -1) == root) {
        edges.put(edge.getLong("toTaskId", -1), edge);
      }
    }
    Files.deleteIfExists(snapshot);
    assertEquals(
        new HashSet<>(Arrays.asList(21L, 22L, 23L)),
        edges.keySet(),
        "rejected edges must not be recorded");

    long fork = edges.get(21L).getLong("startTime", -1);
    long complete = edges.get(22L).getLong("startTime", -1);
    long stamped = edges.get(23L).getLong("startTime", -1);
    assertEquals(CpaTestHooks.EDGE_FORK, edges.get(21L).getLong("kind", -1));
    assertEquals(CpaTestHooks.EDGE_COMPLETE, edges.get(22L).getLong("kind", -1));
    assertNear(
        nanos(100 * millis, freq), complete - fork, "explicit-tick edges keep their spacing");
    // the stamped edge is at the write, 500 ms after the explicit FORK's tick
    long gap = stamped - fork;
    assertTrue(
        gap > 450_000_000L && gap < 2_000_000_000L,
        "the explicit FORK keeps its tick, not the write time: gap " + gap);
  }

  @Test
  public void edgeNamesTheThreadThatCompletedItsInput() throws Exception {
    long root = System.nanoTime() | 1L;
    AtomicReference<Throwable> failure = new AtomicReference<>();
    Thread completer =
        new Thread(
            () -> {
              try {
                CpaTestHooks.recordLogicalEdgeByCompleter(
                    profiler, root, 0, 31, CpaTestHooks.EDGE_COMPLETE);
              } catch (Throwable t) {
                failure.set(t);
              }
            },
            "ext-completer-thread");
    completer.start();
    completer.join();
    assertNull(failure.get());
    // the same edge without the completer flag names no thread, whoever records it
    CpaTestHooks.recordLogicalEdge(profiler, root, 0, 32, CpaTestHooks.EDGE_COMPLETE);
    CpaTestHooks.recordLogicalEdgeByCompleter(profiler, root, 0, 33, CpaTestHooks.EDGE_JOIN_OR);
    for (byte kind : new byte[] {0, 5}) {
      assertThrows(
          IllegalArgumentException.class,
          () -> CpaTestHooks.recordLogicalEdgeByCompleter(profiler, root, 0, 34, kind));
    }

    Path snapshot = Files.createTempFile("cpa-edge-completer", ".jfr");
    dump(snapshot);
    stopProfiler();

    Map<Long, JfrEvent> edges = new HashMap<>();
    for (JfrEvent edge : JfrEvents.load(snapshot, EDGE)) {
      if (edge.getLong("localRootSpanId", -1) == root) {
        edges.put(edge.getLong("toTaskId", -1), edge);
      }
    }
    Files.deleteIfExists(snapshot);
    assertEquals(new HashSet<>(Arrays.asList(31L, 32L, 33L)), edges.keySet());

    assertEquals("ext-completer-thread", edges.get(31L).getThreadName("completerThread"));
    assertEquals(
        completer.getId(),
        edges.get(31L).getThreadJavaId("completerThread"),
        "the completer is the thread itself, not the recording thread");
    assertNull(edges.get(32L).getThreadName("completerThread"));
    assertEquals(Thread.currentThread().getName(), edges.get(33L).getThreadName("completerThread"));
    assertEquals(CpaTestHooks.EDGE_JOIN_OR, edges.get(33L).getLong("kind", -1));
  }

  /** A virtual thread has no OS tid of its own: the edge names the platform thread carrying it. */
  @Test
  public void edgeCompletedByAVirtualThreadNamesItsCarrier() throws Exception {
    Method start;
    try {
      start = Thread.class.getMethod("startVirtualThread", Runnable.class);
    } catch (NoSuchMethodException e) {
      assumeTrue(false, "virtual threads need JDK 21");
      return;
    }
    long root = System.nanoTime() | 1L;
    AtomicReference<String> carrier = new AtomicReference<>();
    Thread virtual =
        (Thread)
            start.invoke(
                null,
                (Runnable)
                    () -> {
                      carrier.set(carrierName());
                      CpaTestHooks.recordLogicalEdgeByCompleter(
                          profiler, root, 0, 41, CpaTestHooks.EDGE_COMPLETE);
                    });
    virtual.join();

    Path snapshot = Files.createTempFile("cpa-edge-vt", ".jfr");
    dump(snapshot);
    stopProfiler();

    JfrEvent edge = null;
    for (JfrEvent candidate : JfrEvents.load(snapshot, EDGE)) {
      if (candidate.getLong("localRootSpanId", -1) == root) {
        edge = candidate;
      }
    }
    Files.deleteIfExists(snapshot);
    assertNotNull(edge, "the edge of the virtual thread");
    assertNotNull(carrier.get());
    assertTrue(carrier.get().contains("ForkJoinPool"), "carrier " + carrier.get());
    assertEquals(carrier.get(), edge.getThreadName("completerThread"));
  }

  /** The name of the platform thread under the current virtual thread, from its toString. */
  private static String carrierName() {
    // "VirtualThread[#22]/runnable@ForkJoinPool-1-worker-1": the carrier follows the "@"
    String description = Thread.currentThread().toString();
    return description.substring(description.indexOf('@') + 1);
  }

  private static long nanos(long ticks, long freq) {
    return (long) (ticks * 1e9 / freq);
  }

  private static void assertNear(long expected, long actual, String what) {
    assertTrue(
        Math.abs(expected - actual) <= TOLERANCE_NANOS,
        what + ": expected " + expected + " ns, got " + actual + " ns");
  }
}
