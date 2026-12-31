// Copyright 2026, Datadog, Inc.

package com.datadoghq.profiler.chaos;

import java.lang.management.BufferPoolMXBean;
import java.lang.management.GarbageCollectorMXBean;
import java.lang.management.ManagementFactory;
import java.lang.management.MemoryUsage;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.nio.file.Paths;
import java.time.Duration;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.concurrent.FutureTask;
import java.util.concurrent.Semaphore;
import java.util.concurrent.TimeUnit;

/** Diagnostic entry point that exercises successive load pulses in one JVM. */
public final class PulseMain {
  private static final long START = System.nanoTime();
  private static final long SECOND = 1000;
  private static final long WARMUP = 30 * SECOND;
  private static final long ACTIVE = 15 * SECOND;
  private static final long HALF_IDLE = 30 * SECOND;

  private PulseMain() {}

  /** Run the unchanged antagonists while the profiler and tracer stay attached. */
  public static void main(String[] args) throws Exception {
    if (args.length != 4 || !"--duration".equals(args[0]) || !"330s".equals(args[1])
        || !"--antagonists".equals(args[2])) {
      throw new IllegalArgumentException("Expected the single diagnostic workload configuration");
    }
    List<String> names = Arrays.asList(args[3].split(","));
    if (names.size() != 13 || new HashSet<>(names).size() != 13 || names.contains("reference-chain-leak")) {
      throw new IllegalArgumentException("Expected all 13 default antagonists");
    }
    boolean profiling = Boolean.getBoolean("dd.profiling.enabled");
    boolean tracing = Boolean.getBoolean("dd.trace.enabled");
    boolean nativemem = Boolean.getBoolean("dd.profiling.ddprof.nativemem.enabled");
    System.out.println("[pulse] profiling=" + profiling + " tracing=" + tracing + " nativemem=" + nativemem);
    boolean expectedProfiling = !"1".equals(System.getenv("CHAOS_DIAG_PROFILER_OFF"));
    boolean expectedNativemem = !"1".equals(System.getenv("CHAOS_DIAG_NATIVEMEM_OFF"));
    if (profiling != expectedProfiling || !tracing || nativemem != expectedNativemem) {
      throw new IllegalStateException("Unexpected profiler/tracer settings for pulse experiment");
    }
    System.load(Paths.get("build", "zing-pulses", "libchaos_allocator.so").toAbsolutePath().toString());
    MemoryGovernor.start();
    sample(0, "warmup");
    Thread.sleep(WARMUP);
    sample(0, "baseline");
    for (int cycle = 1; cycle <= 3; cycle++) {
      pulse(cycle, names, ACTIVE);
      sample(cycle, "idle_start");
      Thread.sleep(HALF_IDLE);
      sample(cycle, "idle_mid");
      Thread.sleep(HALF_IDLE);
      sample(cycle, "idle_end");
    }
    sample(3, "complete");
    // Keep the final idle mappings readable for the external observer.
    if (System.getenv("DD_PROFILING_DEBUG_DUMP_PATH") != null) {
      Thread.sleep(5 * SECOND);
    }
  }

  /** Run each pulse in its own platform thread group to check for lingering drivers. */
  static void pulse(int cycle, List<String> names, long activeMillis) throws Exception {
    Method create = Main.class.getDeclaredMethod("create", String.class);
    create.setAccessible(true);
    Field flights = VirtualThreadChurnAntagonist.class.getDeclaredField("inFlight");
    flights.setAccessible(true);
    ThreadGroup group = new ThreadGroup("pulse-" + cycle);
    FutureTask<Void> task = new FutureTask<>(() -> {
      List<Antagonist> running = new ArrayList<>();
      Semaphore virtualTasks = null;
      int virtualCapacity = 0;
      try {
        for (String name : names) {
          Antagonist next = (Antagonist) create.invoke(null, name);
          if (next instanceof VirtualThreadChurnAntagonist) {
            virtualTasks = (Semaphore) flights.get(next);
            virtualCapacity = virtualTasks.availablePermits();
          }
          next.start();
          running.add(next);
          System.out.println("[chaos] antagonist started: " + next.name());
        }
        sample(cycle, "active_start", running.size());
        Thread.sleep(activeMillis);
        sample(cycle, "active_end", running.size());
      } finally {
        for (Antagonist antagonist : running) {
          antagonist.stopGracefully(Duration.ofSeconds(3));
        }
      }
      // Virtual workers live outside the pulse group; each returns its permit on exit.
      if (virtualTasks != null) {
        if (!virtualTasks.tryAcquire(virtualCapacity, 3 * SECOND, TimeUnit.MILLISECONDS)) {
          throw new IllegalStateException("Virtual threads still active; idle sample is not comparable");
        }
        virtualTasks.release(virtualCapacity);
      }
      return null;
    });
    Thread controller = new Thread(group, task, "pulse-controller");
    controller.setDaemon(true);
    controller.start();
    task.get(120, TimeUnit.SECONDS);
    verifyQuiet(group, 3 * SECOND);
  }

  /** Wait for visible workers since a timed join can return before a thread exits. */
  static void verifyQuiet(ThreadGroup group, long timeoutMillis) throws InterruptedException {
    long deadline = System.nanoTime() + TimeUnit.MILLISECONDS.toNanos(timeoutMillis);
    Thread[] one = new Thread[1];
    while (group.enumerate(one, true) != 0) {
      if (System.nanoTime() >= deadline) {
        throw new IllegalStateException("Platform threads still active; idle sample is not comparable");
      }
      Thread.sleep(50);
    }
  }

  private static final String[] ALLOC_KEYS = {"malloc_live_B", "malloc_heap_B", "malloc_free_B",
                                             "malloc_unmapped_B", "malloc_thread_cache_B"};

  private static native long[] allocatorStats();

  private static void sample(int cycle, String phase) {
    sample(cycle, phase, 0);
  }

  private static void sample(int cycle, String phase, int activeReadout) {
    MemoryUsage heap = ManagementFactory.getMemoryMXBean().getHeapMemoryUsage();
    long gcCount = 0;
    for (GarbageCollectorMXBean gc : ManagementFactory.getGarbageCollectorMXBeans()) {
      gcCount += Math.max(0, gc.getCollectionCount());
    }
    long direct = -1;
    for (BufferPoolMXBean pool : ManagementFactory.getPlatformMXBeans(BufferPoolMXBean.class)) {
      if ("direct".equals(pool.getName())) {
        direct = pool.getMemoryUsed();
      }
    }
    StringBuilder line = new StringBuilder("[pulse] cycle=")
        .append(cycle).append(" phase=").append(phase).append(" started=").append(activeReadout)
        .append(" elapsed_ms=").append(TimeUnit.NANOSECONDS.toMillis(System.nanoTime() - START))
        .append(" heap_used_B=").append(heap.getUsed()).append(" heap_committed_B=").append(heap.getCommitted())
        .append(" gc_count=").append(gcCount).append(" direct_B=").append(direct)
        .append(" threads=").append(ManagementFactory.getThreadMXBean().getThreadCount());
    long[] allocator = allocatorStats();
    for (int i = 0; i < ALLOC_KEYS.length; i++) {
      line.append(' ').append(ALLOC_KEYS[i]).append('=').append(allocator[i]);
    }
    System.out.println(line);
  }
}
