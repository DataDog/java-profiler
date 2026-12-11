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
import java.util.concurrent.atomic.AtomicBoolean;
import org.junit.jupiter.api.Test;

/**
 * More open intervals than a dump captures: a non-final dump reports at most 64 of them, oldest
 * first, and defers the rest, which a later dump or their exit reports without loss. Stop captures
 * all.
 */
public class TaskBlockSegmentCaptureCapTest extends AbstractProfilerTest {
  private static final int THREADS = 80;
  private static final int CAP = 64;
  private static final String PREFIX = "taskblock-cap-";
  private static final long ONE_MS_NANOS = 1_000_000L;
  private static final long BLOCKER = 0x16858L;

  @Test
  public void dumpCapturesAtMostTheCapOldestFirstAndDefersTheRest() throws Exception {
    List<Thread> workers = new ArrayList<>();
    try {
      dumpCapturesAtMostTheCap(workers);
    } finally {
      release(workers);
    }
  }

  private void dumpCapturesAtMostTheCap(List<Thread> workers) throws Exception {
    CountDownLatch[] began = new CountDownLatch[THREADS];
    CountDownLatch[] registered = new CountDownLatch[THREADS];
    AtomicBoolean[] go = new AtomicBoolean[THREADS];
    Set<String> exitRecorded = ConcurrentHashMap.newKeySet();
    for (int i = 0; i < THREADS; i++) {
      began[i] = new CountDownLatch(1);
      registered[i] = new CountDownLatch(1);
      go[i] = new AtomicBoolean();
      int index = i;
      Thread worker =
          new Thread(
              () -> {
                // A first, sub-millisecond pair registers the thread's slot in start order.
                profiler.endTaskBlock(profiler.beginTaskBlock(), 0L, 0L);
                registered[index].countDown();
                try {
                  while (!go[index].get()) Thread.sleep(1L);
                } catch (InterruptedException e) {
                  return;
                }
                long token = profiler.beginTaskBlock();
                if (token != 0) began[index].countDown();
                try {
                  Thread.sleep(60_000L);
                } catch (InterruptedException released) {
                  // The test releases every worker once the dumps are taken.
                }
                // A dropped exit leaves its chain unclosed; only a recorded exit promises a
                // closing segment.
                if (token != 0 && profiler.endTaskBlock(token, BLOCKER, 0L)) {
                  exitRecorded.add(Thread.currentThread().getName());
                }
              },
              PREFIX + i);
      worker.start();
      workers.add(worker);
      assertTrue(registered[i].await(10, TimeUnit.SECONDS));
    }
    // Entry order is the reverse of slot order: without the oldest-first sort, a slot-order
    // selection would defer the last-registered threads instead of the first-entered-last ones.
    for (int i = THREADS - 1; i >= 0; i--) {
      go[i].set(true);
      assertTrue(began[i].await(10, TimeUnit.SECONDS), "interval " + i + " must be armed");
      Thread.sleep(2L);
    }

    Thread.sleep(200L);
    long deferredBefore = deferred();
    Path first = dump();
    long deferredByFirst = deferred() - deferredBefore;
    Thread.sleep(100L);
    Path second = dump();
    long exitFailuresBefore = exitFailures();
    for (Thread worker : workers) {
      worker.interrupt();
      worker.join(10_000L);
      assertFalse(worker.isAlive(), worker.getName() + " did not finish");
    }
    long exitFailures = exitFailures() - exitFailuresBefore;
    stopProfiler();

    List<JfrEvent> inFirst = workerEvents(JfrEvents.load(first, "datadog.TaskBlock"));
    JfrEvents secondAll = JfrEvents.load(second, "datadog.TaskBlock");
    int secondTotal = 0;
    for (JfrEvent event : secondAll) {
      if (event.getBoolean("continued")) secondTotal++;
    }
    List<JfrEvent> inSecond = workerEvents(secondAll);
    List<JfrEvent> atEnd = workerEvents(verifyEvents("datadog.TaskBlock", false));
    // The cap covers every JVM thread, so only worker bounds are exact.
    Set<String> capturedWorkers = threads(inFirst);
    int oldestCaptured = THREADS;
    int newestDeferred = -1;
    for (int i = 0; i < THREADS; i++) {
      if (capturedWorkers.contains(PREFIX + i)) {
        oldestCaptured = Math.min(oldestCaptured, i);
      } else {
        newestDeferred = Math.max(newestDeferred, i);
      }
    }
    assertTrue(capturedWorkers.size() <= CAP, "first dump captured " + capturedWorkers.size());
    assertEquals(capturedWorkers.size(), inFirst.size(), "one segment per captured worker");
    assertTrue(
        deferredByFirst >= THREADS - CAP, "deferrals " + deferredByFirst + " below workers - cap");
    // Workers entered in descending index order: every captured one is older than every
    // deferred one, which a slot-order selection would not guarantee.
    assertTrue(
        newestDeferred < oldestCaptured,
        "captured workers must be older than deferred: newest deferred "
            + newestDeferred
            + " vs oldest captured "
            + oldestCaptured);
    // Rotation: workers the first dump deferred were never captured, so the second dump
    // prefers them. Non-worker segments there (older, never captured) may take some slots.
    Set<String> deferredWorkers = new HashSet<>();
    for (int i = 0; i < THREADS; i++) {
      if (!capturedWorkers.contains(PREFIX + i)) deferredWorkers.add(PREFIX + i);
    }
    Set<String> deferredInSecond = new HashSet<>(deferredWorkers);
    deferredInSecond.retainAll(threads(inSecond));
    int nonWorkersInSecond = secondTotal - inSecond.size();
    assertTrue(
        deferredInSecond.size() >= Math.min(deferredWorkers.size(), CAP - nonWorkersInSecond),
        "second dump reported "
            + deferredInSecond.size()
            + " of "
            + deferredWorkers.size()
            + " deferred workers with "
            + nonWorkersInSecond
            + " other segments");
    // Wall samples can hold an exit's stripe and both fallbacks; a dropped exit must show up
    // as a recorder or stack-capture failure.
    assertTrue(
        THREADS - exitRecorded.size() <= exitFailures,
        (THREADS - exitRecorded.size()) + " exits dropped, " + exitFailures + " counted failures");

    Map<String, List<JfrEvent>> perThread = new TreeMap<>();
    for (List<JfrEvent> events : Arrays.asList(inFirst, inSecond, atEnd)) {
      for (JfrEvent event : events) {
        perThread
            .computeIfAbsent(event.getThreadName("eventThread"), k -> new ArrayList<>())
            .add(event);
      }
    }
    assertEquals(THREADS, perThread.size(), "every thread reports its interval");
    for (Map.Entry<String, List<JfrEvent>> entry : perThread.entrySet()) {
      assertContiguous(entry.getKey(), entry.getValue(), exitRecorded.contains(entry.getKey()));
    }
  }

  @Test
  public void stopReportsEveryOpenIntervalBeyondTheCap() throws Exception {
    List<Thread> workers = new ArrayList<>();
    try {
      stopReportsEveryOpenInterval(workers);
    } finally {
      release(workers);
    }
  }

  private void stopReportsEveryOpenInterval(List<Thread> workers) throws Exception {
    CountDownLatch began = new CountDownLatch(THREADS);
    for (int i = 0; i < THREADS; i++) {
      Thread worker =
          new Thread(
              () -> {
                long token = profiler.beginTaskBlock();
                if (token != 0) began.countDown();
                try {
                  Thread.sleep(60_000L);
                } catch (InterruptedException released) {
                  // Released after stop; the exit then reports nothing.
                }
                if (token != 0) profiler.endTaskBlock(token, BLOCKER, 0L);
              },
              PREFIX + i);
      worker.start();
      workers.add(worker);
    }
    assertTrue(began.await(10, TimeUnit.SECONDS), "every interval must be armed");
    Thread.sleep(300L);
    stopProfiler();
    release(workers);

    List<JfrEvent> atStop = workerEvents(verifyEvents("datadog.TaskBlock", false));
    assertEquals(THREADS, atStop.size(), "stop reports every open interval, not just the cap");
    assertEquals(THREADS, threads(atStop).size());
    for (JfrEvent event : atStop) {
      assertTrue(event.getBoolean("continued"), "the interval was open at stop");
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
    return counter("task_block_segments_deferred");
  }

  private long exitFailures() {
    return counter("task_block_record_failed") + counter("task_block_stack_capture_failed");
  }

  private long counter(String name) {
    return profiler.getDebugCounters().getOrDefault(name, 0L);
  }

  private Path dump() throws Exception {
    Path recording = Files.createTempFile("taskblock-cap-", ".jfr");
    dump(recording);
    return recording;
  }

  /** Interrupts and joins every started worker; non-daemon workers must not outlive the test. */
  private static void release(List<Thread> workers) throws InterruptedException {
    for (Thread worker : workers) worker.interrupt();
    for (Thread worker : workers) worker.join(10_000L);
  }

  /**
   * Segments and the closing exit of the workers' intervals. The sub-millisecond registration pair
   * records an event of its own when a pause stretches it past 1 ms; it is not under test.
   */
  private static List<JfrEvent> workerEvents(JfrEvents events) {
    List<JfrEvent> result = new ArrayList<>();
    for (JfrEvent event : events) {
      String name = event.getThreadName("eventThread");
      if (name != null
          && name.startsWith(PREFIX)
          && (event.getBoolean("continued") || event.getLong("blocker") == BLOCKER)) {
        result.add(event);
      }
    }
    return result;
  }

  private static Set<String> threads(List<JfrEvent> events) {
    Set<String> names = new HashSet<>();
    for (JfrEvent event : events) names.add(event.getThreadName("eventThread"));
    return names;
  }

  /** Segments of one thread chain without gap or overlap; only a recorded exit closes it. */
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
