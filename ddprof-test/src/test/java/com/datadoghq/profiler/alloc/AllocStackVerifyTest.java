/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.alloc;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;
import static org.junit.jupiter.api.Assumptions.assumeTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.Platform;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Map;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.Consumer;
import org.junit.jupiter.api.Test;

/**
 * allocstack=verify: allocation samples are walked by the VM stack walker and every walk is checked
 * against JVMTI GetStackTrace on the same thread. The walker reads the stack in place instead of
 * building a vframe per frame in the allocating thread's resource area, so it must produce exactly
 * the frames GetStackTrace does: same methods and bytecode indexes, for interpreted, compiled and
 * inlined frames.
 */
public class AllocStackVerifyTest extends AbstractProfilerTest {

  @Override
  protected boolean isPlatformSupported() {
    // The VM stack walker is HotSpot-only; the allocation sampler needs JDK 11+.
    return !(Platform.isJ9() || Platform.isZing()) && Platform.isJavaVersionAtLeast(11);
  }

  @Override
  protected String getProfilerCommand() {
    return "memory=" + (256 * 1024) + ":a,allocstack=verify";
  }

  @Test
  public void vmWalkMatchesGetStackTrace() throws Exception {
    runTests(new AllocStackWorkload(), new AllocStackWorkload());
    // stopProfiler() has run; a virtual thread is sampled in a second recording.
    Map<String, Long> counters = profiler.getDebugCounters();

    AtomicLong blobs = new AtomicLong();
    AtomicLong expected = new AtomicLong();
    streamEvents(
        "datadog.ObjectSample",
        event -> {
          if (AllocStackWorkload.isBlobSample(event)
              && !AllocStackWorkload.isDroppedSample(event)) {
            blobs.incrementAndGet();
            if (AllocStackWorkload.hasExpectedStack(event)) {
              expected.incrementAndGet();
            }
          }
        });
    assertTrue(blobs.get() > 0, "no allocation samples of the workload");
    assertEquals(blobs.get(), expected.get(), "allocation samples with a lost or extra frame");

    // Counters are compiled into every Linux build; elsewhere they may be absent.
    if (counters.containsKey("alloc_stack_verified")) {
      assertTrue(counters.get("alloc_stack_vm") > 0, "the VM walker was not used: " + counters);
      assertTrue(
          counters.get("alloc_stack_verified") >= 100, "too few verified samples: " + counters);
      assertEquals(
          0L,
          counters.get("alloc_stack_mismatch"),
          "walks differing from GetStackTrace: " + counters);
      // A walk that loses a frame falls back to GetStackTrace before it is verified, so a
      // walker regression would show up here rather than as a mismatch.
      assertTrue(
          counters.get("alloc_stack_vm_fallback") <= counters.get("alloc_stack_vm") / 100,
          "too many fallbacks to GetStackTrace: " + counters);
    }
  }

  /**
   * A mounted virtual thread keeps using GetStackTrace, which stops at the continuation boundary:
   * the VM walker does not recognize that boundary on every JDK build and would walk on into the
   * carrier's frames.
   */
  @Test
  public void virtualThreadsUseGetStackTrace() throws Exception {
    boolean ran = AllocStackWorkload.runOnVirtualThread(new AllocStackWorkload());
    stopProfiler();
    if (!ran) {
      return; // no virtual threads on this JDK
    }
    Map<String, Long> counters = profiler.getDebugCounters();

    AtomicLong blobs = new AtomicLong();
    AtomicLong expected = new AtomicLong();
    streamEvents(
        "datadog.ObjectSample",
        event -> {
          if (AllocStackWorkload.isBlobSample(event)
              && !AllocStackWorkload.isDroppedSample(event)) {
            blobs.incrementAndGet();
            if (AllocStackWorkload.hasExpectedStack(event)) {
              expected.incrementAndGet();
            }
          }
        });
    assertTrue(blobs.get() > 0, "no allocation samples of the workload");
    assertEquals(blobs.get(), expected.get(), "allocation samples with a lost or extra frame");
    if (counters.containsKey("alloc_stack_virtual_thread")) {
      assertTrue(
          counters.get("alloc_stack_virtual_thread") > 0,
          "virtual thread samples were not skipped: " + counters);
      assertEquals(0L, counters.get("alloc_stack_mismatch"), counters.toString());
    }
  }

  /**
   * A compiled frame deoptimized while on the stack returns into its nmethod's deopt handler, which
   * has no debug info: the walker must take the frame's bci and inlined frames from the original pc
   * HotSpot saved in the frame, as GetStackTrace does.
   */
  @Test
  public void deoptimizedFramesMatchGetStackTrace() throws Exception {
    assumeTrue(
        Platform.isLinux() || !profiler.getDebugCounters().isEmpty(),
        "This build does not expose profiler counters");
    // More task classes than the JIT profiles at task.run(): with fewer, Graal inlines the
    // profiled ones behind a type check and traps on the deopt task before the CHA break.
    Runnable[] warmUp = {
      () -> DeoptCaller.sink += 1,
      () -> DeoptCaller.sink += 2,
      () -> DeoptCaller.sink += 3,
      () -> DeoptCaller.sink += 4,
      () -> DeoptCaller.sink += 5,
      () -> DeoptCaller.sink += 6,
      () -> DeoptCaller.sink += 7,
      () -> DeoptCaller.sink += 8,
      () -> DeoptCaller.sink += 9,
      () -> DeoptCaller.sink += 10,
      () -> DeoptCaller.sink += 11,
      () -> DeoptCaller.sink += 12
    };
    long deoptimizedWalks = 0;
    // call() compiles in the background, so an attempt may run it interpreted; each retry
    // loads a fresh copy of DeoptCaller, whose CHA dependency has not been broken yet.
    for (int attempt = 0; attempt < 5 && deoptimizedWalks <= 0; attempt++) {
      ClassLoader loader = new DeoptCallerLoader();
      @SuppressWarnings("unchecked")
      Consumer<Runnable> caller =
          (Consumer<Runnable>)
              Class.forName(DeoptCaller.class.getName(), true, loader)
                  .getConstructor()
                  .newInstance();
      for (int i = 0; i < 60_000; i++) {
        caller.accept(warmUp[i % warmUp.length]);
      }
      Thread.sleep(1000);
      long before = deoptOriginalPcWalks();
      // A fresh thread keeps the test runner's frames, which can be deoptimized on the test
      // worker's stack, out of this attempt's count.
      Thread worker =
          new Thread(
              () ->
                  caller.accept(
                      () -> {
                        try {
                          // Loading a second Shape subclass breaks the CHA dependency of the
                          // compiled call() frame running this task, so HotSpot deoptimizes
                          // that frame in place.
                          Class.forName(DeoptCaller.class.getName() + "$Circle", true, loader);
                        } catch (ClassNotFoundException e) {
                          throw new IllegalStateException(e);
                        }
                        new AllocStackWorkload().run();
                      }),
              "deopt-walk-" + attempt);
      AtomicReference<Throwable> failure = new AtomicReference<>();
      worker.setUncaughtExceptionHandler((t, e) -> failure.set(e));
      worker.start();
      worker.join();
      if (failure.get() != null) {
        throw new AssertionError("deopt attempt " + attempt + " failed", failure.get());
      }
      // Other threads add to the delta only if they allocate with a deoptimized frame on their
      // stack; the test worker waits in join().
      deoptimizedWalks = deoptOriginalPcWalks() - before;
    }
    stopProfiler();
    Map<String, Long> counters = profiler.getDebugCounters();
    assertTrue(deoptimizedWalks > 0, "no deoptimized frame was walked: " + counters);
    assertTrue(requireCounter(counters, "alloc_stack_verified") >= 100, counters.toString());
    assertEquals(0L, requireCounter(counters, "alloc_stack_mismatch"), counters.toString());
  }

  private long deoptOriginalPcWalks() {
    return requireCounter(profiler.getDebugCounters(), "walkvm_deopt_original_pc");
  }

  private static long requireCounter(Map<String, Long> counters, String name) {
    Long value = counters.get(name);
    assertNotNull(value, () -> "missing profiler counter: " + name);
    return value;
  }

  /** Defines its own copy of the DeoptCaller classes, so each copy has an unbroken hierarchy. */
  static final class DeoptCallerLoader extends ClassLoader {
    DeoptCallerLoader() {
      super(AllocStackVerifyTest.class.getClassLoader());
    }

    @Override
    protected Class<?> loadClass(String name, boolean resolve) throws ClassNotFoundException {
      String base = DeoptCaller.class.getName();
      if (!name.equals(base) && !name.startsWith(base + "$")) {
        return super.loadClass(name, resolve);
      }
      synchronized (getClassLoadingLock(name)) {
        Class<?> loaded = findLoadedClass(name);
        if (loaded != null) {
          return loaded;
        }
        try (InputStream in = getParent().getResourceAsStream(name.replace('.', '/') + ".class")) {
          if (in == null) {
            throw new ClassNotFoundException(name);
          }
          ByteArrayOutputStream bytes = new ByteArrayOutputStream();
          byte[] buffer = new byte[4096];
          for (int n; (n = in.read(buffer)) > 0; ) {
            bytes.write(buffer, 0, n);
          }
          return defineClass(name, bytes.toByteArray(), 0, bytes.size());
        } catch (IOException e) {
          throw new ClassNotFoundException(name, e);
        }
      }
    }
  }

  /** Calls a task from a frame that the JIT compiles with a CHA-devirtualized call. */
  public static final class DeoptCaller implements Consumer<Runnable> {
    abstract static class Shape {
      abstract int sides();
    }

    static final class Square extends Shape {
      @Override
      int sides() {
        return 4;
      }
    }

    /** Never referenced: loading it is what invalidates the compiled call(). */
    static final class Circle extends Shape {
      @Override
      int sides() {
        return 0;
      }
    }

    static Shape shape = new Square();
    static volatile int sink;

    @Override
    public void accept(Runnable task) {
      sink += call(task);
    }

    static int call(Runnable task) {
      int before = shape.sides();
      task.run();
      return before + shape.sides();
    }
  }

  @Test
  public void verifyScratchSurvivesModeChangesAtTheSameStackDepth() throws Exception {
    stopProfiler();
    Path recording = Files.createTempFile("alloc-stack-restart", ".jfr");
    try {
      for (String mode : new String[] {"jvmti", "verify", "jvmti", "verify"}) {
        profiler.execute("start,memory=262144:a,allocstack=" + mode + ",jfr,file=" + recording);
        try {
          new AllocStackWorkload().run();
          new AllocStackWorkload().run();
        } finally {
          profiler.stop();
        }
        Map<String, Long> counters = profiler.getDebugCounters();
        if (counters.containsKey("alloc_stack_verified")) {
          if (mode.equals("verify")) {
            assertTrue(counters.get("alloc_stack_verified") >= 100, counters.toString());
            assertEquals(0L, counters.get("alloc_stack_mismatch"), counters.toString());
          } else {
            assertEquals(0L, counters.get("alloc_stack_verified"), counters.toString());
          }
        }
      }
    } finally {
      Files.deleteIfExists(recording);
    }
  }
}
