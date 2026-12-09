/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.wallclock;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import com.datadoghq.profiler.Platform;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import org.junit.jupiter.api.Test;

/**
 * More open intervals than a safepoint-bound dump captures: on HotSpot before JDK 15 a dump reports
 * at most 64 of them and defers the rest, which a later dump or their exit reports without loss.
 */
public class TaskBlockSegmentCaptureCapTest extends AbstractProfilerTest {
  private static final int THREADS = 80;
  private static final int SAFEPOINT_CAP = 64;
  private static final String PREFIX = "taskblock-cap-";
  private static final long ONE_MS_NANOS = 1_000_000L;

  @Test
  public void dumpCapturesAtMostTheCapOnPreHandshakeHotspotAndDefersTheRest() throws Exception {
    boolean capped = !Platform.isJ9() && !Platform.isZing() && !Platform.isJavaVersionAtLeast(15);
    CountDownLatch began = new CountDownLatch(THREADS);
    Set<String> exitRecorded = ConcurrentHashMap.newKeySet();
    List<Thread> workers = new ArrayList<>();
    for (int i = 0; i < THREADS; i++) {
      Thread worker =
          new Thread(
              () -> {
                long token = profiler.beginTaskBlock();
                if (token != 0) began.countDown();
                try {
                  Thread.sleep(60_000L);
                } catch (InterruptedException released) {
                  // The test releases every worker once the dumps are taken.
                }
                // An exit that finds its recording stripe busy is dropped by design, leaving the
                // chain unclosed; only a recorded exit promises a closing segment.
                if (token != 0 && profiler.endTaskBlock(token, 0x16858L, 0L)) {
                  exitRecorded.add(Thread.currentThread().getName());
                }
              },
              PREFIX + i);
      worker.start();
      workers.add(worker);
    }
    assertTrue(began.await(10, TimeUnit.SECONDS), "every interval must be armed");

    Thread.sleep(200L);
    long deferredBefore = deferred();
    Path first = dump();
    long deferredByFirst = deferred() - deferredBefore;
    Thread.sleep(100L);
    Path second = dump();
    // One exit at a time keeps the exits from contending for recording stripes with each other.
    for (Thread worker : workers) {
      worker.interrupt();
      worker.join(10_000L);
      assertFalse(worker.isAlive(), worker.getName() + " did not finish");
    }
    stopProfiler();

    List<JfrEvent> inFirst = workerEvents(JfrEvents.load(first, "datadog.TaskBlock"));
    List<JfrEvent> inSecond = workerEvents(JfrEvents.load(second, "datadog.TaskBlock"));
    List<JfrEvent> atEnd = workerEvents(verifyEvents("datadog.TaskBlock", false));
    Set<String> firstThreads = threads(inFirst);
    if (capped) {
      assertEquals(SAFEPOINT_CAP, inFirst.size(), "first dump captures exactly the cap");
      assertEquals(THREADS - SAFEPOINT_CAP, deferredByFirst, "deferred candidates are counted");
      Set<String> deferredThreads = new HashSet<>();
      for (int i = 0; i < THREADS; i++) deferredThreads.add(PREFIX + i);
      deferredThreads.removeAll(firstThreads);
      assertTrue(
          threads(inSecond).containsAll(deferredThreads),
          "threads deferred by the first dump are the first ones the second reports");
    } else {
      assertEquals(THREADS, inFirst.size(), "no cap without a safepoint-bound capture");
      assertEquals(0L, deferredByFirst);
    }

    Map<String, List<JfrEvent>> perThread = new TreeMap<>();
    for (List<JfrEvent> events : Arrays.asList(inFirst, inSecond, atEnd)) {
      for (JfrEvent event : events) {
        perThread
            .computeIfAbsent(event.getThreadName("eventThread"), k -> new ArrayList<>())
            .add(event);
      }
    }
    assertEquals(THREADS, perThread.size(), "every thread reports its interval");
    assertTrue(exitRecorded.size() > THREADS / 2, "most exits must record: " + exitRecorded.size());
    for (Map.Entry<String, List<JfrEvent>> entry : perThread.entrySet()) {
      assertContiguous(entry.getKey(), entry.getValue(), exitRecorded.contains(entry.getKey()));
    }
  }

  @Override
  protected boolean isPlatformSupported() {
    return TaskBlockAssertions.isSupported();
  }

  @Override
  protected String getProfilerCommand() {
    return "wall=1ms,filter=,wallprecheck=true";
  }

  private long deferred() {
    return profiler.getDebugCounters().getOrDefault("task_block_segments_deferred", 0L);
  }

  private Path dump() throws Exception {
    Path recording = Files.createTempFile("taskblock-cap-", ".jfr");
    dump(recording);
    return recording;
  }

  private static List<JfrEvent> workerEvents(JfrEvents events) {
    List<JfrEvent> result = new ArrayList<>();
    for (JfrEvent event : events) {
      String name = event.getThreadName("eventThread");
      if (name != null && name.startsWith(PREFIX)) result.add(event);
    }
    return result;
  }

  private static Set<String> threads(List<JfrEvent> events) {
    Set<String> names = new HashSet<>();
    for (JfrEvent event : events) names.add(event.getThreadName("eventThread"));
    return names;
  }

  /** Segments of one thread chain without gap or overlap; only the last is not continued. */
  private static void assertContiguous(
      String thread, List<JfrEvent> segments, boolean exitWasRecorded) {
    segments.sort(Comparator.comparingLong(e -> e.getLong("startTime")));
    for (int i = 1; i < segments.size(); i++) {
      JfrEvent previous = segments.get(i - 1);
      long gap =
          segments.get(i).getLong("startTime")
              - (previous.getLong("startTime") + previous.getLong("duration"));
      // Each chunk converts ticks to nanos from its own anchor, so boundaries drift by
      // microseconds.
      assertTrue(Math.abs(gap) <= 100_000L, thread + ": gap or overlap of " + gap + " ns at " + i);
      assertTrue(previous.getBoolean("continued"), thread + ": segment " + (i - 1) + " continued");
    }
    if (exitWasRecorded) {
      assertFalse(segments.get(segments.size() - 1).getBoolean("continued"), thread);
    }
    assertTrue(segments.get(0).getLong("duration") >= ONE_MS_NANOS || segments.size() == 1, thread);
  }
}
