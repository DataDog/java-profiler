/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.wallclock;

import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrFrame;
import com.datadoghq.profiler.JfrStackTrace;
import com.datadoghq.profiler.Platform;
import com.datadoghq.profiler.cpu.RetransformAgent;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.lang.instrument.ClassDefinition;
import java.lang.instrument.Instrumentation;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicReference;
import java.util.concurrent.locks.LockSupport;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.Timeout;

/**
 * A class redefined while one of its methods runs keeps that frame on the old {@code Method*},
 * while HotSpot repoints the method's jmethodID to the new, equivalent version. The VM stack walker
 * must still accept the frame and walk on to its callers instead of stopping at {@code
 * break_interpreted}.
 */
public class RedefinedFrameWallClockTest extends AbstractProfilerTest {
  private static final String REDEFINED_METHOD = "walkvm_redefined_method";
  private static final String WORKER = "redefined-frame-wall";

  @Override
  protected boolean isPlatformSupported() {
    return Platform.isLinux() && !(Platform.isJ9() || Platform.isZing() || Platform.isGraal());
  }

  @Override
  protected String getProfilerCommand() {
    return "wall=1ms,cstack=vm";
  }

  @Test
  @Timeout(60)
  public void redefinedRunningFrameKeepsItsCallers() throws Exception {
    Instrumentation inst = RetransformAgent.load();
    Assumptions.assumeTrue(
        inst != null && inst.isRedefineClassesSupported(), "class redefinition not available");
    byte[] bytes = classBytes(ParkingLoop.class);
    AtomicBoolean stop = new AtomicBoolean();
    CountDownLatch entered = new CountDownLatch(1);
    AtomicReference<Throwable> failure = new AtomicReference<>();
    Thread worker =
        new Thread(
            () -> {
              try {
                registerCurrentThreadForWallClockProfiling();
                ParkingLoop.park(stop, entered);
              } catch (Throwable t) {
                failure.set(t);
              }
            },
            WORKER);
    worker.start();
    long before;
    try {
      assertTrue(entered.await(10, TimeUnit.SECONDS), "worker never entered ParkingLoop.park");
      before = counter(REDEFINED_METHOD);
      // The class's own bytes make an equivalent new version of park() that the worker never
      // enters: its running frame stays on the old Method* for the rest of the test.
      inst.redefineClasses(new ClassDefinition(ParkingLoop.class, bytes));
      Thread.sleep(300);
    } finally {
      stop.set(true);
      worker.join();
    }
    long redefinedWalks = counter(REDEFINED_METHOD) - before;
    stopProfiler();
    assertNull(failure.get(), () -> "worker failed: " + failure.get());

    // Most samples are taken after the redefinition. Without the fix they all stop at
    // break_interpreted in place of the park() frame, so fewer than half reach Thread.run.
    int parked = 0;
    int complete = 0;
    for (JfrEvent sample : verifyEvents("datadog.MethodSample")) {
      JfrStackTrace stack = sample.getStackTrace();
      if (!WORKER.equals(sample.getThreadName("eventThread")) || !hasMethod(stack, "parkNanos")) {
        continue;
      }
      parked++;
      if (hasParkFrame(stack) && reachesThreadRun(stack)) {
        complete++;
      }
    }
    assertTrue(
        complete > 0 && complete * 2 > parked,
        complete + " of " + parked + " samples of " + WORKER + " in parkNanos reach Thread.run");
    assertTrue(
        redefinedWalks > 0, "no frame on a redefined method was walked: " + REDEFINED_METHOD);
  }

  private static boolean hasMethod(JfrStackTrace stack, String name) {
    for (JfrFrame frame : stack.frames()) {
      if (name.equals(frame.methodName())) {
        return true;
      }
    }
    return false;
  }

  private static boolean hasParkFrame(JfrStackTrace stack) {
    for (JfrFrame frame : stack.frames()) {
      if ("park".equals(frame.methodName())
          && ParkingLoop.class.getName().equals(frame.className())) {
        return true;
      }
    }
    return false;
  }

  private static boolean reachesThreadRun(JfrStackTrace stack) {
    if (stack.isEmpty()) {
      return false;
    }
    JfrFrame root = stack.frames().get(stack.frames().size() - 1);
    return "run".equals(root.methodName()) && Thread.class.getName().equals(root.className());
  }

  private long counter(String name) {
    Long value = profiler.getDebugCounters().get(name);
    return value == null ? 0 : value;
  }

  private static byte[] classBytes(Class<?> clazz) throws IOException {
    String resource = clazz.getName().substring(clazz.getName().lastIndexOf('.') + 1) + ".class";
    try (InputStream in = clazz.getResourceAsStream(resource)) {
      if (in == null) {
        throw new IOException("class file not found: " + resource);
      }
      ByteArrayOutputStream out = new ByteArrayOutputStream();
      byte[] buffer = new byte[4096];
      for (int n; (n = in.read(buffer)) > 0; ) {
        out.write(buffer, 0, n);
      }
      return out.toByteArray();
    }
  }

  /** Runs one long-lived interpreted loop, so that its frame outlives the redefinition. */
  static final class ParkingLoop {
    private ParkingLoop() {}

    static void park(AtomicBoolean stop, CountDownLatch entered) {
      entered.countDown();
      while (!stop.get()) {
        LockSupport.parkNanos(1_000_000L);
      }
    }
  }
}
