/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpa;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.ContextSetter;
import com.datadoghq.profiler.CpaTestHooks;
import com.datadoghq.profiler.JavaProfiler;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import io.jafar.parser.api.JafarParser;
import io.jafar.parser.api.UntypedJafarParser;
import io.jafar.parser.internal_api.metadata.MetadataField;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.CyclicBarrier;
import java.util.concurrent.atomic.AtomicReference;

/**
 * Puts {@link #THREADS} spinning threads on one local root span, each with its own logical task id.
 * Each thread uses a distinct span id per phase; a sample carrying a {@link #STEADY_SPAN} span id
 * was taken after every thread joined the root and before any left it. {@link #runWithWaiter} adds
 * a thread of the same root that is suspended while the others are steady.
 */
final class CpaWorkload {
  static final int THREADS = 4;
  static final long STEADY_SPAN = 0x5000;
  static final int TASK_BASE = 100;
  static final String TAG_VALUE = "cpa-tag";
  static final long WAITER_SPAN = 0x7000;
  static final int WAITER_PARKED_TASK = 200;
  static final int WAITER_RESUMED_TASK = 201;
  private static final long PRE_SPAN = 0x4000;
  private static final long POST_SPAN = 0x6000;
  private static final long SPIN_NANOS = 1_500_000_000L;
  private static final long RESUMED_SPIN_NANOS = 300_000_000L;

  private CpaWorkload() {}

  /** Runs the workload; returns the (run-unique) local root span id it used. */
  static long run(JavaProfiler profiler) throws Exception {
    return run(profiler, false);
  }

  /**
   * Runs the workload plus a waiter on the same root. The waiter suspends its count before the
   * workers' steady phase and parks through it with task {@link #WAITER_PARKED_TASK}, then resumes
   * and spins with task {@link #WAITER_RESUMED_TASK} while the workers still hold the root.
   */
  static long runWithWaiter(JavaProfiler profiler) throws Exception {
    return run(profiler, true);
  }

  private static long run(JavaProfiler profiler, boolean withWaiter) throws Exception {
    long root = System.nanoTime() | 1L;
    int slot = new ContextSetter(profiler, Arrays.asList("tag1", "tag2", "tag3")).offsetOf("tag1");
    int parties = THREADS + (withWaiter ? 1 : 0);
    CyclicBarrier joined = new CyclicBarrier(parties);
    CyclicBarrier leaving = new CyclicBarrier(parties);
    // workers keep the root until the resumed waiter has spun
    CountDownLatch released = new CountDownLatch(withWaiter ? 1 : 0);
    AtomicReference<Throwable> failure = new AtomicReference<>();
    List<Thread> workers = new ArrayList<>();
    for (int t = 0; t < THREADS; t++) {
      final int index = t;
      Thread worker =
          new Thread(
              () -> {
                try {
                  profiler.addThread();
                  setContext(profiler, root, PRE_SPAN + index, slot);
                  CpaTestHooks.setCurrentTaskId(profiler, TASK_BASE + index);
                  joined.await();
                  setContext(profiler, root, STEADY_SPAN + index, slot);
                  spin();
                  setContext(profiler, root, POST_SPAN + index, slot);
                  leaving.await();
                  released.await();
                  CpaTestHooks.setCurrentTaskId(profiler, 0);
                  profiler.clearTraceContext();
                  profiler.removeThread();
                } catch (Throwable e) {
                  failure.compareAndSet(null, e);
                }
              },
              "cpa-worker-" + t);
      workers.add(worker);
      worker.start();
    }
    if (withWaiter) {
      Thread waiter =
          new Thread(
              () -> {
                try {
                  profiler.addThread();
                  setContext(profiler, root, WAITER_SPAN, slot);
                  CpaTestHooks.suspendActiveRoot(profiler);
                  joined.await();
                  CpaTestHooks.setCurrentTaskId(profiler, WAITER_PARKED_TASK);
                  leaving.await();
                  // task 0 around the resume: no tagged sample straddles the recount
                  CpaTestHooks.setCurrentTaskId(profiler, 0);
                  CpaTestHooks.resumeActiveRoot(profiler);
                  CpaTestHooks.setCurrentTaskId(profiler, WAITER_RESUMED_TASK);
                  spin(RESUMED_SPIN_NANOS);
                  CpaTestHooks.setCurrentTaskId(profiler, 0);
                  released.countDown();
                  profiler.clearTraceContext();
                  profiler.removeThread();
                } catch (Throwable e) {
                  failure.compareAndSet(null, e);
                  released.countDown();
                }
              },
              "cpa-waiter");
      workers.add(waiter);
      waiter.start();
    }
    for (Thread worker : workers) {
      worker.join();
    }
    if (failure.get() != null) {
      throw new AssertionError("workload thread failed", failure.get());
    }
    return root;
  }

  /** Returns the steady-phase samples of {@code root}, asserting the CPA fields are present. */
  static List<JfrEvent> steadySamples(JfrEvents events, long root) {
    List<JfrEvent> steady = new ArrayList<>();
    for (JfrEvent sample : events) {
      assertTrue(sample.has("activeCount"), "activeCount missing on " + sample.typeName());
      assertTrue(sample.has("taskId"), "taskId missing on " + sample.typeName());
      long span = sample.getLong("spanId", -1);
      if (sample.getLong("localRootSpanId", -1) == root
          && span >= STEADY_SPAN
          && span < STEADY_SPAN + THREADS) {
        // The custom attribute after the new fields still decodes: no field misalignment.
        assertEquals(TAG_VALUE, sample.getString("tag1"));
        steady.add(sample);
      }
    }
    assertTrue(!steady.isEmpty(), "no steady-phase sample of the workload root");
    return steady;
  }

  /** The declared field names of each requested event type, in metadata order. */
  static Map<String, List<String>> fieldNames(Path recording, Set<String> types) throws Exception {
    Map<String, List<String>> names = new HashMap<>();
    try (UntypedJafarParser parser = JafarParser.newUntypedParser(recording)) {
      parser.handle(
          (type, value, ctl) -> {
            synchronized (names) {
              if (types.contains(type.getName()) && !names.containsKey(type.getName())) {
                List<String> fields = new ArrayList<>();
                for (MetadataField field : type.getFields()) {
                  fields.add(field.getName());
                }
                names.put(type.getName(), fields);
              }
            }
          });
      parser.run();
    }
    for (String type : types) {
      assertNotNull(names.get(type), "no " + type + " event in " + recording);
    }
    return names;
  }

  static void setContext(JavaProfiler profiler, long root, long span, int slot) {
    profiler.setTraceContext(root, span, 0L, span, slot, TAG_VALUE, -1, null);
  }

  static void spin() {
    spin(SPIN_NANOS);
  }

  static void spin(long nanos) {
    long deadline = System.nanoTime() + nanos;
    long x = 0;
    while (System.nanoTime() < deadline) {
      x += x * 31 + 7;
    }
    if (x == 42) {
      System.out.println("unlikely");
    }
  }
}
