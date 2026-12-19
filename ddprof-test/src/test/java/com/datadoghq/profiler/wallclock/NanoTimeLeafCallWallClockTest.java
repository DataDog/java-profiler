/*
 * Copyright 2026, Datadog, Inc.
 */

package com.datadoghq.profiler.wallclock;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrFrame;
import com.datadoghq.profiler.Platform;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicLong;
import org.junit.jupiter.api.Test;

/**
 * Wall-clock samples taken in the native {@code clock_gettime} path of {@code System.nanoTime}
 * (libjvm PLT stub, libc, vDSO), reached from compiled code through a leaf runtime call, keep their
 * Java callers. On aarch64 a walker that reads the return address from the stack instead of the
 * link register loses them; on other platforms the test is a smoke check of the same walk.
 */
public class NanoTimeLeafCallWallClockTest extends AbstractProfilerTest {
  private static final int THREADS = 4;
  private static final long WARMUP_NANOS = 2_000_000_000L;
  private static final long MEASURE_NANOS = 3_000_000_000L;
  // Clock skew allowed between System.currentTimeMillis() and the JFR event timestamps.
  private static final long CLOCK_SKEW_NANOS = 100_000_000L;
  // Large enough that a lossy walker fails the ratio check below; runs yield about 9000.
  private static final int MIN_CLOCK_SAMPLES = 2000;
  private static final String THREAD_PREFIX = "nanotime-spin-";

  private static volatile long sink;

  @Override
  protected boolean isPlatformSupported() {
    // cstack=vm, the walker under test, needs HotSpot; the PLT stub and libc path it walks is
    // ELF-specific, so macOS is excluded.
    // CI excludes cstack=vm on musl x64 (CStackInjector); samples there lose their Java frames.
    return Platform.isLinux()
        && !(Platform.isJ9() || Platform.isZing())
        && !(Platform.isMusl() && !Platform.isAarch64());
  }

  @Override
  protected String getProfilerCommand() {
    return "wall=1ms,cstack=vm";
  }

  @Test
  public void nanoTimeSamplesKeepJavaCallers() throws Exception {
    AtomicLong measureStartNanos = new AtomicLong();
    CountDownLatch done = new CountDownLatch(THREADS);
    for (int i = 0; i < THREADS; i++) {
      Thread worker =
          new Thread(
              () -> {
                try {
                  registerCurrentThreadForWallClockProfiling();
                  spinFor(WARMUP_NANOS);
                  // Samples taken while spinOnNanoTime was still interpreted are not measured.
                  measureStartNanos.accumulateAndGet(
                      System.currentTimeMillis() * 1_000_000L, Math::max);
                  spinFor(MEASURE_NANOS);
                } finally {
                  done.countDown();
                }
              },
              THREAD_PREFIX + i);
      worker.setDaemon(true);
      worker.start();
    }
    assertTrue(done.await(60, TimeUnit.SECONDS), "spin threads did not finish");
    stopProfiler();
    long measureFrom = measureStartNanos.get() + CLOCK_SKEW_NANOS;

    int inClock = 0;
    int compiledCaller = 0;
    int lost = 0;
    String lostExample = null;
    for (JfrEvent sample : verifyEvents("datadog.MethodSample")) {
      String thread = sample.getThreadName("eventThread");
      if (thread == null || !thread.startsWith(THREAD_PREFIX)) {
        continue;
      }
      Long startTime = sample.getLong("startTime");
      assertNotNull(startTime, "MethodSample without a startTime");
      if (startTime < measureFrom) {
        continue;
      }
      List<JfrFrame> frames = sample.getStackTrace().frames();
      assertFalse(frames.isEmpty(), "MethodSample without frames on " + thread);
      int firstJava = firstJavaFrame(frames);
      if (!startsInClock(frames, firstJava)) {
        continue;
      }
      inClock++;
      if (firstJava < 0) {
        lost++;
        if (lostExample == null) {
          lostExample = sample.getStackTraceString();
        }
      } else if (isCompiled(frames.get(firstJava))) {
        compiledCaller++;
      }
    }
    System.out.println(
        "nanoTime samples: inClock="
            + inClock
            + " compiledCaller="
            + compiledCaller
            + " lost="
            + lost);
    assertTrue(
        inClock >= MIN_CLOCK_SAMPLES,
        inClock + " samples landed in the clock_gettime path, expected " + MIN_CLOCK_SAMPLES);
    // The measured loop runs compiled, so its samples must start in a compiled frame.
    assertTrue(
        compiledCaller * 2 >= inClock,
        "only "
            + compiledCaller
            + " of "
            + inClock
            + " clock_gettime samples start in compiled code");
    // Tolerates 0.1% of samples; a walker losing the link register loses about 1.7%.
    assertTrue(
        lost * 1000 <= inClock,
        lost + " of " + inClock + " clock_gettime samples have no Java frame, e.g. " + lostExample);
  }

  private static void spinFor(long nanos) {
    long deadline = System.nanoTime() + nanos;
    while (System.nanoTime() < deadline) {
      sink += spinOnNanoTime();
    }
  }

  private static long spinOnNanoTime() {
    long acc = 0;
    for (int i = 0; i < 10_000; i++) {
      acc += System.nanoTime();
    }
    return acc;
  }

  // Native frames precede the first Java frame; only Java frames carry a declaring class.
  private static int firstJavaFrame(List<JfrFrame> frames) {
    for (int i = 0; i < frames.size(); i++) {
      String className = frames.get(i).className();
      if (className != null && !className.isEmpty()) {
        return i;
      }
    }
    return -1;
  }

  // Native frames leading the stack include the vDSO, libc clock_gettime, the libjvm PLT stub or
  // os::javaTimeNanos; a lost stack has nothing but them.
  private static boolean startsInClock(List<JfrFrame> frames, int firstJava) {
    int nativeFrames = firstJava < 0 ? frames.size() : firstJava;
    for (int i = 0; i < nativeFrames; i++) {
      String name = frames.get(i).methodName();
      if (name != null && (name.contains("clock_gettime") || name.contains("javaTimeNanos"))) {
        return true;
      }
    }
    return false;
  }

  private static boolean isCompiled(JfrFrame frame) {
    String type = frame.typeDescription();
    return "JIT compiled".equals(type) || "C1 compiled".equals(type) || "Inlined".equals(type);
  }
}
