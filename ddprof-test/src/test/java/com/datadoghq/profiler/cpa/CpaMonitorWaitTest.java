/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpa;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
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
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.concurrent.ConcurrentLinkedQueue;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.atomic.AtomicReference;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

/**
 * Monitor contention and {@code Object.wait} of a CPA task inside a trace context, timed by the
 * JVMTI monitor callbacks, become traced TaskBlocks once the tracer admits them. The recording has
 * no wall precheck, so the owned producers are off and these waits are the only TaskBlocks. Truth:
 * the blocked time the waiting thread measured around the wait.
 */
public class CpaMonitorWaitTest extends AbstractProfilerTest {
  private static final String TASK_BLOCK = "datadog.TaskBlock";
  private static final long MILLIS = TimeUnit.MILLISECONDS.toNanos(1);
  private static final long HOLD_MILLIS = 30;
  private static final long SPAN = 0x6101;
  private static final int TASK = 7;

  private final ConcurrentLinkedQueue<Integer> asked = new ConcurrentLinkedQueue<>();
  private final AtomicBoolean admit = new AtomicBoolean(true);

  @BeforeEach
  void assumeHotspot() {
    // J9 and Zing do not route the profiler's JVMTI monitor callbacks to this producer.
    Assumptions.assumeTrue(!Platform.isJ9() && !Platform.isZing());
  }

  @Override
  protected String getProfilerCommand() {
    return "wall=100ms,cpa=true";
  }

  @Override
  protected void beforeProfilerStart() {
    assertTrue(
        CpaTestHooks.setCpaWaitAdmission(
            profiler,
            taskId -> {
              asked.add(taskId);
              return admit.get();
            }));
  }

  @Override
  protected void after() {
    CpaTestHooks.setCpaWaitAdmission(profiler, null);
  }

  @Test
  public void contendedMonitorOfATaskIsALockWaitOfItsRealLength() throws Exception {
    Object lock = new Object();
    long root = System.nanoTime() | 1L;
    long blocked = contend(lock, root, TASK);

    JfrEvent event = only(blockerOf(lock));
    assertWait(event, "CONTENDED", blocked, root);
    assertEquals(
        Long.valueOf(Thread.currentThread().getId()), event.getThreadJavaId("eventThread"));
    assertEquals(
        Arrays.asList(TASK), new ArrayList<>(asked), "one admission, for the waiting task");
  }

  @Test
  public void objectWaitOfATaskIsALockWaitOfItsRealLength() throws Exception {
    Object lock = new Object();
    long root = System.nanoTime() | 1L;
    long waited = waitForNotify(lock, root, TASK);

    JfrEvent event = only(blockerOf(lock));
    assertWait(event, "WAITING", waited, root);
    assertEquals(
        Long.valueOf(Thread.currentThread().getId()), event.getThreadJavaId("eventThread"));
  }

  @Test
  public void aRefusedWaitIsNotRecorded() throws Exception {
    admit.set(false);
    Object lock = new Object();
    contend(lock, System.nanoTime() | 1L, TASK);
    assertEquals(Arrays.asList(TASK), new ArrayList<>(asked), "the refused wait was asked");
    assertEquals(0, matching(blockerOf(lock)).size(), "the tracer refused the wait");
  }

  @Test
  public void waitsOutsideAnAdmittedTaskAreNotRecorded() throws Exception {
    Object untraced = new Object();
    contend(untraced, 0, TASK);
    Object unsampled = new Object();
    contend(unsampled, System.nanoTime() | 1L, 0);
    assertTrue(asked.isEmpty(), "no task to admit: " + asked);
    assertEquals(0, matching(blockerOf(untraced)).size(), "no trace context");
    assertEquals(0, matching(blockerOf(unsampled)).size(), "no CPA task");
  }

  /**
   * A virtual thread's wait is named after the virtual thread. JDK 21-23 pin it to its carrier, so
   * both waits are recorded; from JDK 24 it may unmount and finish the wait on another carrier,
   * which holds no pending wait, so the test checks only the waits that were recorded.
   */
  @Test
  public void aVirtualThreadWaitIsNamedAfterTheVirtualThread() throws Exception {
    Method start;
    try {
      start = Thread.class.getMethod("startVirtualThread", Runnable.class);
    } catch (NoSuchMethodException e) {
      Assumptions.abort("virtual threads need JDK 21");
      return;
    }
    Object contended = new Object();
    Object waited = new Object();
    long root = System.nanoTime() | 1L;
    AtomicLong blocked = new AtomicLong();
    AtomicLong notified = new AtomicLong();
    AtomicReference<Throwable> failure = new AtomicReference<>();
    Thread virtual =
        (Thread)
            start.invoke(
                null,
                (Runnable)
                    () -> {
                      try {
                        blocked.set(contend(contended, root, TASK));
                        notified.set(waitForNotify(waited, root, TASK));
                      } catch (Throwable t) {
                        failure.set(t);
                      }
                    });
    virtual.join(10_000);
    if (failure.get() != null) {
      throw new AssertionError(failure.get());
    }
    Path snapshot = snapshot();
    try {
      List<JfrEvent> contention = matching(snapshot, blockerOf(contended));
      List<JfrEvent> objectWait = matching(snapshot, blockerOf(waited));
      boolean pinned = !Platform.isJavaVersionAtLeast(24);
      System.out.printf(
          "virtual thread waits recorded: contention=%d objectWait=%d (pinned=%b)%n",
          contention.size(), objectWait.size(), pinned);
      if (pinned) {
        assertEquals(1, contention.size(), "a pinned virtual thread's contention is recorded");
        assertEquals(1, objectWait.size(), "a pinned virtual thread's Object.wait is recorded");
      }
      for (JfrEvent event : contention) {
        assertWait(event, "CONTENDED", blocked.get(), root);
        assertEquals(Long.valueOf(virtual.getId()), event.getThreadJavaId("eventThread"));
      }
      for (JfrEvent event : objectWait) {
        assertWait(event, "WAITING", notified.get(), root);
        assertEquals(Long.valueOf(virtual.getId()), event.getThreadJavaId("eventThread"));
      }
    } finally {
      Files.deleteIfExists(snapshot);
    }
  }

  /** Blocks on {@code lock}, held by another thread for 30 ms; returns the measured block time. */
  private long contend(Object lock, long root, int task) throws Exception {
    CountDownLatch held = new CountDownLatch(1);
    Thread holder =
        new Thread(
            () -> {
              synchronized (lock) {
                held.countDown();
                sleepMillis(HOLD_MILLIS);
              }
            });
    holder.start();
    held.await();
    enterTask(root, task);
    long blocked;
    try {
      long start = System.nanoTime();
      synchronized (lock) {
        blocked = System.nanoTime() - start;
      }
    } finally {
      leaveTask();
    }
    holder.join();
    assertTrue(blocked > HOLD_MILLIS * MILLIS / 2, "the lock was contended: " + blocked);
    return blocked;
  }

  /** Waits on {@code lock} until another thread notifies it 30 ms later; returns the wait time. */
  private long waitForNotify(Object lock, long root, int task) throws Exception {
    AtomicBoolean done = new AtomicBoolean();
    Thread notifier =
        new Thread(
            () -> {
              sleepMillis(HOLD_MILLIS);
              synchronized (lock) {
                done.set(true);
                lock.notifyAll();
              }
            });
    long waited;
    enterTask(root, task);
    try {
      synchronized (lock) {
        notifier.start();
        long start = System.nanoTime();
        while (!done.get()) {
          lock.wait();
        }
        waited = System.nanoTime() - start;
      }
    } finally {
      leaveTask();
    }
    notifier.join();
    return waited;
  }

  private void enterTask(long root, int task) {
    if (root != 0) {
      profiler.addThread();
      int slot =
          new ContextSetter(profiler, Arrays.asList("tag1", "tag2", "tag3")).offsetOf("tag1");
      CpaWorkload.setContext(profiler, root, SPAN, slot);
    }
    CpaTestHooks.setCurrentTaskId(profiler, task);
  }

  private void leaveTask() {
    CpaTestHooks.setCurrentTaskId(profiler, 0);
    profiler.clearTraceContext();
  }

  /** The event is a lock wait of the task, as long as the measured wait within 1 ms, no edge. */
  private static void assertWait(JfrEvent event, String state, long measured, long root) {
    assertEquals(state, event.getString("observedBlockingState"));
    assertEquals(Long.valueOf(TASK), event.getLong("blockedTaskId"));
    assertEquals(Long.valueOf(0), event.getLong("unblockingTaskId"), "no unblocker is invented");
    assertEquals(Long.valueOf(0), event.getLong("unblockingSpanId"));
    assertEquals(Long.valueOf(root), event.getLong("localRootSpanId"));
    assertEquals(Long.valueOf(SPAN), event.getLong("spanId"));
    long duration = event.getLong("duration");
    // the per-event cost note: callbacks, admission, stack capture and the write, outside the event
    System.out.printf(
        "cpa wait %s: measured %d ns, event %d ns, outside %d ns%n",
        state, measured, duration, measured - duration);
    assertTrue(
        duration <= measured && duration >= measured - MILLIS,
        "TaskBlock " + duration + " ns vs measured " + measured + " ns");
    assertNotNull(event.getStackTraceString(), "the wait carries the waiting stack");
  }

  private static long blockerOf(Object lock) {
    return System.identityHashCode(lock) & 0xFFFFFFFFL;
  }

  private static void sleepMillis(long millis) {
    try {
      Thread.sleep(millis);
    } catch (InterruptedException e) {
      Thread.currentThread().interrupt();
    }
  }

  private Path snapshot() throws Exception {
    Path snapshot = Files.createTempFile("cpa-monitor-wait", ".jfr");
    dump(snapshot);
    return snapshot;
  }

  private JfrEvent only(long blocker) throws Exception {
    List<JfrEvent> events = matching(blocker);
    assertEquals(1, events.size(), "TaskBlocks for blocker " + blocker);
    return events.get(0);
  }

  private List<JfrEvent> matching(long blocker) throws Exception {
    Path snapshot = snapshot();
    try {
      return matching(snapshot, blocker);
    } finally {
      Files.deleteIfExists(snapshot);
    }
  }

  private static List<JfrEvent> matching(Path snapshot, long blocker) throws Exception {
    List<JfrEvent> events = new ArrayList<>();
    for (JfrEvent event : JfrEvents.load(snapshot, TASK_BLOCK)) {
      if (event.getLong("blocker", -1) == blocker) {
        events.add(event);
      }
    }
    return events;
  }
}
