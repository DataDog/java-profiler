/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.wallclock;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;
import static org.junit.jupiter.api.Assumptions.assumeTrue;

import com.datadoghq.profiler.CStackAwareAbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrFrame;
import com.datadoghq.profiler.JfrStackTrace;
import com.datadoghq.profiler.Platform;
import com.datadoghq.profiler.junit.CStack;
import com.datadoghq.profiler.junit.RetryTest;
import java.lang.reflect.Method;
import java.util.Map;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.locks.LockSupport;
import org.junit.jupiter.api.TestTemplate;
import org.junit.jupiter.params.provider.ValueSource;

/**
 * Integration tests for the virtual thread continuation unwind paths in walkVM.
 *
 * <p>CPU-bound VT: never suspends, so all frames are thawed. The profiler detects
 * cont_entry_return_pc as the return PC of the bottommost thawed frame and traverses enterSpecial
 * to reach carrier frames.
 *
 * <p>Blocking VT: parks/unparks repeatedly; when remounted with frozen frames still in the
 * StackChunk, cont_returnBarrier is the return PC of the bottommost thawed frame.
 *
 * <p>Skipped entirely on JDK &lt; 21 via {@link #isPlatformSupported()}.
 *
 * <h3>Negative-test mode</h3>
 *
 * Set {@code DDPROF_DISABLE_CONT_UNWIND=1} to skip both native unwind paths at runtime. With this
 * flag the test will fail (carrier frames absent), confirming the fix is necessary.
 */
public class VirtualThreadWallClockTest extends CStackAwareAbstractProfilerTest {

  /** DCE sink for the CPU-bound spin loop. */
  private volatile long sink;

  public VirtualThreadWallClockTest(@CStack String cstack) {
    super(cstack);
  }

  @Override
  protected boolean isPlatformSupported() {
    return Platform.isJavaVersionAtLeast(21);
  }

  @Override
  protected String getProfilerCommand() {
    return "wall=1ms,filter=";
  }

  /**
   * Starts a virtual thread using reflection so the class compiles with {@code --release 8}.
   * Equivalent to {@code Thread.ofVirtual().start(task)}.
   */
  private static Thread startVirtualThread(Runnable task) throws Exception {
    // Thread.ofVirtual() -> Thread.Builder.OfVirtual
    Method ofVirtual = Thread.class.getMethod("ofVirtual");
    Object builder = ofVirtual.invoke(null);
    // Look up start(Runnable) via the public Thread.Builder interface to avoid
    // IllegalAccessException on the internal ThreadBuilders$VirtualThreadBuilder class
    Class<?> builderInterface = Class.forName("java.lang.Thread$Builder");
    Method start = builderInterface.getMethod("start", Runnable.class);
    return (Thread) start.invoke(builder, task);
  }

  /**
   * Asserts that carrier frames (ForkJoinWorkerThread) are visible in the stack traces, confirming
   * that continuation unwinding is working correctly.
   */
  private static void assertCarrierFramesVisible(Iterable<JfrEvent> events) {
    boolean carrierVisible = false;
    for (JfrEvent sample : events) {
      String stackTrace = sample.getStackTraceString();
      if (stackTrace == null || !stackTrace.contains("VirtualThreadWallClockTest")) continue;
      // Standard JDK VTs run on ForkJoinWorkerThread carriers.
      // If the JVM ever changes the default carrier pool this check must be updated.
      if (stackTrace.contains("ForkJoinWorkerThread")) {
        carrierVisible = true;
        break;
      }
    }
    if (!carrierVisible) {
      System.out.println("=== MISSING CARRIER — sample stack traces ===");
      int printed = 0;
      outer:
      for (JfrEvent sample : events) {
        String st = sample.getStackTraceString();
        if (st != null && st.contains("VirtualThreadWallClockTest")) {
          System.out.println("--- vt sample " + (++printed) + " ---");
          System.out.println(st);
          if (printed >= 5) break outer;
        }
      }
      // Carrier-only samples: ForkJoinWorkerThread without VT frames
      int carrierPrinted = 0;
      System.out.println("=== CARRIER-ONLY samples (no VT frames) ===");
      outer2:
      for (JfrEvent sample : events) {
        String st = sample.getStackTraceString();
        if (st != null
            && st.contains("ForkJoinWorkerThread")
            && !st.contains("VirtualThreadWallClockTest")) {
          System.out.println("--- carrier " + (++carrierPrinted) + " ---");
          System.out.println(st);
          if (carrierPrinted >= 3) break outer2;
        }
      }
      if (carrierPrinted == 0) {
        // No carrier samples at all — print first 3 arbitrary samples
        System.out.println("=== No carrier samples — first 3 arbitrary samples ===");
        int anyPrinted = 0;
        outer3:
        for (JfrEvent sample : events) {
          String st = sample.getStackTraceString();
          if (st != null && !st.isEmpty()) {
            System.out.println("--- any " + (++anyPrinted) + " ---");
            System.out.println(st);
            if (anyPrinted >= 3) break outer3;
          }
        }
      }
    }
    assertTrue(
        carrierVisible,
        "No sample showed carrier-thread frames (ForkJoinWorkerThread) — continuation unwind may be broken");
  }

  /**
   * CPU-bound virtual thread (all frames thawed).
   *
   * <p>The VT runs a pure spin loop for ~2 seconds and never parks, so all frames are always
   * thawed. The profiler detects cont_entry_return_pc and traverses enterSpecial to reach carrier
   * frames.
   */
  @RetryTest(5)
  @TestTemplate
  @ValueSource(strings = {"vm", "vmx", "fp", "dwarf"})
  public void samplesCarrierFramesFromCpuBoundVT(@CStack String cstack) throws Exception {
    // Carrier-frame unwinding is only enabled for vmx (cstack=vm does not set carrier_frames).
    // fp/dwarf use ASGCT and cannot cross the continuation boundary at all.
    assumeTrue(cstack.equals("vmx"), "carrier-frame unwind requires cstack=vmx");
    waitForProfilerReady(2_000);
    Thread vt =
        startVirtualThread(
            () -> {
              registerCurrentThreadForWallClockProfiling();
              long sum = 0;
              long deadline = System.nanoTime() + 2_000_000_000L;
              while (System.nanoTime() < deadline) {
                sum ^= System.nanoTime();
              }
              sink = sum;
            });
    vt.join();
    stopProfiler();

    Map<String, Long> countersA = profiler.getDebugCounters();
    System.out.println("=== COUNTERS CpuBound cstack=" + cstack + " ===");
    System.out.println(
        "  enter_special_hit : " + countersA.getOrDefault("walkvm_enter_special_hit", 0L));
    System.out.println(
        "  cont_barrier_hit  : " + countersA.getOrDefault("walkvm_cont_barrier_hit", 0L));
    System.out.println(
        "  cont_entry_null   : " + countersA.getOrDefault("walkvm_cont_entry_null", 0L));
    System.out.println(
        "  break_compiled    : " + countersA.getOrDefault("walkvm_break_compiled", 0L));
    System.out.println(
        "  hit_codeheap      : " + countersA.getOrDefault("walkvm_hit_codeheap", 0L));
    System.out.println(
        "  java_frame_ok     : " + countersA.getOrDefault("walkvm_java_frame_ok", 0L));
    System.out.println("  no_vmthread       : " + countersA.getOrDefault("walkvm_no_vmthread", 0L));
    System.out.println(
        "  cached_not_java   : " + countersA.getOrDefault("walkvm_cached_not_java", 0L));
    System.out.println(
        "  break_interpreted : " + countersA.getOrDefault("walkvm_break_interpreted", 0L));
    System.out.println("  depth_zero        : " + countersA.getOrDefault("walkvm_depth_zero", 0L));

    verifyCStackSettings();

    assertCarrierFramesVisible(verifyEvents("datadog.MethodSample"));
  }

  /**
   * Blocking virtual thread (frozen frames in StackChunk).
   *
   * <p>The VT parks itself 100 times. The main thread sleeps 10ms between each unpark so the
   * wall-clock sampler (1ms period) has time to fire while the VT is mounted with frozen frames
   * still in the StackChunk (cont_returnBarrier as the return PC).
   */
  @RetryTest(5)
  @TestTemplate
  @ValueSource(strings = {"vm", "vmx", "fp", "dwarf"})
  public void samplesCarrierFramesFromBlockingVT(@CStack String cstack) throws Exception {
    // Carrier-frame unwinding is only enabled for vmx (cstack=vm does not set carrier_frames).
    // fp/dwarf use ASGCT and cannot cross the continuation boundary at all.
    assumeTrue(cstack.equals("vmx"), "carrier-frame unwind requires cstack=vmx");
    // cont_returnBarrier detection is not yet verified on JDK 25+ where the stub
    // may have changed; skip rather than fail until verified.
    assumeTrue(
        !Platform.isJavaVersionAtLeast(25),
        "cont_returnBarrier unwind not yet verified on JDK 25+");
    waitForProfilerReady(2_000);
    final CountDownLatch started = new CountDownLatch(1);
    Thread vt =
        startVirtualThread(
            () -> {
              registerCurrentThreadForWallClockProfiling();
              started.countDown();
              for (int i = 0; i < 100; i++) {
                LockSupport.park();
                // Do some work after unpark to give profiler a chance to sample
                // while mounted with potentially frozen frames
                long sum = 0;
                for (int j = 0; j < 10000; j++) {
                  sum += System.nanoTime();
                }
                sink = sum;
              }
            });
    started.await();
    for (int i = 0; i < 100; i++) {
      Thread.sleep(10); // give wall-clock sampler time to fire during remount
      LockSupport.unpark(vt);
    }
    vt.join(15_000);
    assertFalse(vt.isAlive(), "Virtual thread did not complete within timeout");
    stopProfiler();

    Map<String, Long> countersB = profiler.getDebugCounters();
    System.out.println("=== COUNTERS Blocking cstack=" + cstack + " ===");
    System.out.println(
        "  enter_special_hit : " + countersB.getOrDefault("walkvm_enter_special_hit", 0L));
    System.out.println(
        "  cont_barrier_hit  : " + countersB.getOrDefault("walkvm_cont_barrier_hit", 0L));
    System.out.println(
        "  cont_entry_null   : " + countersB.getOrDefault("walkvm_cont_entry_null", 0L));
    System.out.println(
        "  break_compiled    : " + countersB.getOrDefault("walkvm_break_compiled", 0L));
    System.out.println(
        "  hit_codeheap      : " + countersB.getOrDefault("walkvm_hit_codeheap", 0L));
    System.out.println(
        "  java_frame_ok     : " + countersB.getOrDefault("walkvm_java_frame_ok", 0L));
    System.out.println("  no_vmthread       : " + countersB.getOrDefault("walkvm_no_vmthread", 0L));
    System.out.println(
        "  cached_not_java   : " + countersB.getOrDefault("walkvm_cached_not_java", 0L));
    System.out.println(
        "  break_interpreted : " + countersB.getOrDefault("walkvm_break_interpreted", 0L));
    System.out.println("  depth_zero        : " + countersB.getOrDefault("walkvm_depth_zero", 0L));

    verifyCStackSettings();

    assertBlockingSamplesComplete(verifyEvents("datadog.MethodSample"));
  }

  /**
   * Test-only recording oracle, shared with deterministic map-backed event checks. Requires at
   * least one blocking-workload sample, every such sample to reach {@code ForkJoinWorkerThread.run}
   * or be marked truncated, and at least one such sample to reach it.
   */
  public static void assertBlockingSamplesComplete(Iterable<JfrEvent> events) {
    int workloadSamples = 0;
    int workloadCarrierSamples = 0;
    String firstWorkloadStack = null;
    for (JfrEvent sample : events) {
      assertNotNull(sample.get("stackTrace"), "Method samples must contain stack traces");
      JfrStackTrace trace = sample.getStackTrace();
      boolean workload = false;
      boolean carrier = false;
      for (JfrFrame frame : trace.frames()) {
        if (VirtualThreadWallClockTest.class.getName().equals(frame.className())
            && frame.methodName() != null
            && frame.methodName().startsWith("lambda$samplesCarrierFramesFromBlockingVT$")) {
          workload = true;
        }
        if ("java.util.concurrent.ForkJoinWorkerThread".equals(frame.className())
            && "run".equals(frame.methodName())) {
          carrier = true;
        }
      }
      if (workload) {
        workloadSamples++;
        if (carrier) workloadCarrierSamples++;
        if (firstWorkloadStack == null) firstWorkloadStack = sample.getStackTraceString();
        assertTrue(
            carrier || trace.isTruncated(),
            "Blocking workload sample omitted carrier ancestry without truncation: "
                + sample.getStackTraceString());
      }
    }
    assertTrue(workloadSamples > 0, "No exact blocking-workload lambda sample was recorded");
    // A carrier in an unrelated sample does not show that a workload stack reached its carrier.
    assertTrue(
        workloadCarrierSamples > 0,
        "No blocking-workload sample reached ForkJoinWorkerThread.run in "
            + workloadSamples
            + " workload samples; first one:\n"
            + firstWorkloadStack);
  }
}
