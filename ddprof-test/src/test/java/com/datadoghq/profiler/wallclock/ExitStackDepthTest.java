/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.wallclock;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.ExitStackTestBridge;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import com.datadoghq.profiler.JfrFrame;
import com.datadoghq.profiler.NativeBuildConfig;
import com.datadoghq.profiler.Platform;
import com.datadoghq.profiler.ProfilerOwnedBlockHooks;
import java.util.List;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.locks.LockSupport;
import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

/**
 * Exit TaskBlocks must start their stack at the instrumented call site once the bridge has
 * calibrated the exit depth, and keep the profiler's own frames when it has not.
 */
public class ExitStackDepthTest extends AbstractProfilerTest {
  private static final long PARK_BLOCKER = 0x4101L;
  private static final long PAIRED_BLOCKER = 0x4102L;
  private static final long UNBLOCKING_SPAN_ID = 0x4103L;

  private ExitStackTestBridge bridge;

  @BeforeEach
  public void resetCalibration() {
    ProfilerOwnedBlockHooks.resetExitStartDepths();
    bridge = new ExitStackTestBridge(profiler);
  }

  @AfterEach
  public void forgetCalibration() {
    ProfilerOwnedBlockHooks.resetExitStartDepths();
  }

  @Test
  public void parkExitStackStartsAtCallerAfterCalibration() {
    ddprofExitStackMarker(true);
    assertTrue(ProfilerOwnedBlockHooks.exitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PARK) > 1);

    onWorkerThread(
        () -> {
          assertTrue(ProfilerOwnedBlockHooks.parkEnter(profiler));
          parkSite();
        });
    stopProfiler();

    JfrEvent event = singleEvent(PARK_BLOCKER);
    assertEquals("parkSite", topFrame(event).methodName());
    assertEquals(ExitStackDepthTest.class.getName(), topFrame(event).className());
  }

  @Test
  public void pairedExitStackStartsAtCallerAfterCalibration() {
    ddprofExitStackMarker(false);
    assertTrue(
        ProfilerOwnedBlockHooks.exitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PAIRED) > 1);

    onWorkerThread(this::sleepSite);
    stopProfiler();

    JfrEvent event = singleEvent(PAIRED_BLOCKER);
    assertEquals("sleepSite", topFrame(event).methodName());
    assertEquals(ExitStackDepthTest.class.getName(), topFrame(event).className());
  }

  @Test
  public void uncalibratedExitsKeepProfilerFrames() {
    requireCalibrationReset();
    assertEquals(1, ProfilerOwnedBlockHooks.exitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PARK));
    assertEquals(
        1, ProfilerOwnedBlockHooks.exitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PAIRED));

    onWorkerThread(
        () -> {
          assertTrue(ProfilerOwnedBlockHooks.parkEnter(profiler));
          parkSite();
          sleepSite();
        });
    stopProfiler();

    JfrEvents events = verifyEvents("datadog.TaskBlock");
    assertEquals("parkExit", topFrame(onlyEvent(events, PARK_BLOCKER)).methodName());
    assertEquals("endTaskBlock", topFrame(onlyEvent(events, PAIRED_BLOCKER)).methodName());
  }

  @Test
  public void parkExitKeepsEventWhenCalibratedDepthExceedsTheStack() {
    requireDebugCounters();
    assertTrue(
        ProfilerOwnedBlockHooks.setExitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PARK, 10_000));
    long before = fallbackCount();

    onWorkerThread(
        () -> {
          assertTrue(ProfilerOwnedBlockHooks.parkEnter(profiler));
          parkSite();
        });
    assertTrue(fallbackCount() > before, "the depth fallback must have been taken");
    stopProfiler();

    assertEquals("parkExit", topFrame(singleEvent(PARK_BLOCKER)).methodName());
  }

  @Test
  public void pairedExitKeepsEventWhenCalibratedDepthExceedsTheStack() {
    requireDebugCounters();
    assertTrue(
        ProfilerOwnedBlockHooks.setExitStartDepth(
            ProfilerOwnedBlockHooks.EXIT_KIND_PAIRED, 10_000));
    long before = fallbackCount();

    onWorkerThread(this::sleepSite);
    assertTrue(fallbackCount() > before, "the depth fallback must have been taken");
    stopProfiler();

    assertEquals("endTaskBlock", topFrame(singleEvent(PAIRED_BLOCKER)).methodName());
  }

  @Test
  public void calibratedExitWithinTheStackKeepsTheCallerAndTakesNoFallback() {
    requireDebugCounters();
    ddprofExitStackMarker(true);
    long fallbacks = fallbackCount();
    long mismatches = mismatchCount();

    onWorkerThread(
        () -> {
          assertTrue(ProfilerOwnedBlockHooks.parkEnter(profiler));
          parkSite();
        });
    assertEquals(fallbacks, fallbackCount());
    assertEquals(mismatches, mismatchCount());
    stopProfiler();

    assertEquals("parkSite", topFrame(singleEvent(PARK_BLOCKER)).methodName());
  }

  @Test
  public void directExitAfterCalibrationKeepsItsInnermostFramesAndCountsAMismatch() {
    requireDebugCounters();
    ddprofExitStackMarker(false);
    long mismatches = mismatchCount();
    long notFound = anchorNotFoundCount();

    // Deeper than the calibrated depth, so the frame there is not the calibrated anchor.
    onWorkerThread(() -> directSleepSite(40));
    assertEquals(mismatches + 1, mismatchCount());
    assertEquals(notFound + 1, anchorNotFoundCount());
    stopProfiler();

    List<JfrFrame> frames = event(singleEvent(PAIRED_BLOCKER));
    assertEquals("endTaskBlock", frames.get(0).methodName());
    assertEquals("directSleepSite", frames.get(1).methodName());
  }

  @Test
  public void kindsAreCalibratedIndependently() {
    requireCalibrationReset();
    ddprofExitStackMarker(true);
    assertTrue(ProfilerOwnedBlockHooks.exitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PARK) > 1);
    assertEquals(
        1, ProfilerOwnedBlockHooks.exitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PAIRED));
  }

  @Test
  public void probeWithoutMarkerFrameLeavesDepthUncalibrated() {
    requireCalibrationReset();
    bridge.parkExit(ProfilerOwnedBlockHooks.PARK_EXIT_PROBE_BLOCKER, 0L);
    assertFalse(bridge.endTaskBlock(ProfilerOwnedBlockHooks.PAIRED_EXIT_PROBE_TOKEN, 0L, 0L));

    assertEquals(1, ProfilerOwnedBlockHooks.exitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PARK));
    assertEquals(
        1, ProfilerOwnedBlockHooks.exitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PAIRED));
  }

  @Test
  public void calibratedDepthIsStableAfterMethodHandleWarmup() {
    // OpenJ9 before 17 runs MethodHandles on its own thunks: once a handle's thunk is compiled,
    // its JIT frame sits between the bridge and the profiler, so the depth legitimately moves.
    Assumptions.assumeFalse(
        Platform.isJ9() && !Platform.isJavaVersionAtLeast(17), "J9 thunk frames shift the depth");
    ddprofExitStackMarker(true);
    ddprofExitStackMarker(false);
    int park = ProfilerOwnedBlockHooks.exitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PARK);
    int paired = ProfilerOwnedBlockHooks.exitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PAIRED);

    warmUpBridge();
    ProfilerOwnedBlockHooks.resetExitStartDepths();
    ddprofExitStackMarker(true);
    ddprofExitStackMarker(false);

    assertEquals(
        park, ProfilerOwnedBlockHooks.exitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PARK));
    assertEquals(
        paired, ProfilerOwnedBlockHooks.exitStartDepth(ProfilerOwnedBlockHooks.EXIT_KIND_PAIRED));
  }

  /**
   * The OpenJ9 8/11 regression: warm handles add a thunk frame after a cold calibration. Other JVMs
   * keep the depth; the chain tests below cover the shifted-anchor paths on every JVM.
   */
  @Test
  public void exitsCalibratedColdStartAtTheCallerAfterMethodHandleWarmup() {
    ddprofExitStackMarker(true);
    ddprofExitStackMarker(false);

    warmUpBridge();
    onWorkerThread(
        () -> {
          assertTrue(ProfilerOwnedBlockHooks.parkEnter(profiler));
          parkSite();
          sleepSite();
        });
    stopProfiler();

    JfrEvents events = verifyEvents("datadog.TaskBlock");
    assertEquals("parkSite", topFrame(onlyEvent(events, PARK_BLOCKER)).methodName());
    assertEquals("sleepSite", topFrame(onlyEvent(events, PAIRED_BLOCKER)).methodName());
  }

  @Test
  public void exitThroughALongerChainThanCalibratedStartsAtTheCaller() {
    ddprofExitStackMarker(ParkChain.SHORT);

    onWorkerThread(
        () -> {
          assertTrue(ProfilerOwnedBlockHooks.parkEnter(profiler));
          parkSite(ParkChain.LONG);
        });
    stopProfiler();

    assertEquals("parkSite", topFrame(singleEvent(PARK_BLOCKER)).methodName());
  }

  @Test
  public void exitThroughAShorterChainThanCalibratedStartsAtTheCaller() {
    ddprofExitStackMarker(ParkChain.LONG);

    onWorkerThread(
        () -> {
          assertTrue(ProfilerOwnedBlockHooks.parkEnter(profiler));
          parkSite(ParkChain.SHORT);
        });
    stopProfiler();

    assertEquals("parkSite", topFrame(singleEvent(PARK_BLOCKER)).methodName());
  }

  /** Enough calls to customize and JIT-compile the method-handle path. */
  private void warmUpBridge() {
    for (int i = 0; i < 20_000; i++) {
      bridge.parkExit(1L, 0L);
      bridge.endTaskBlock(Long.MAX_VALUE, 0L, 0L);
    }
  }

  /** Ends the interval straight on the profiler, as an application would, from a deep stack. */
  private void directSleepSite(int depth) {
    if (depth > 0) {
      directSleepSite(depth - 1);
      return;
    }
    long token = profiler.beginTaskBlock();
    assertTrue(token != 0, "interval was not armed; " + taskBlockCounters());
    try {
      Thread.sleep(200L);
    } catch (InterruptedException e) {
      throw new AssertionError(e);
    } finally {
      assertTrue(profiler.endTaskBlock(token, PAIRED_BLOCKER, UNBLOCKING_SPAN_ID));
    }
  }

  /** The probe's chain ends in the method named like the profiler's marker, as in dd-trace-java. */
  private void ddprofExitStackMarker(boolean park) {
    if (park) {
      bridge.parkExit(ProfilerOwnedBlockHooks.PARK_EXIT_PROBE_BLOCKER, 0L);
    } else {
      bridge.endTaskBlock(ProfilerOwnedBlockHooks.PAIRED_EXIT_PROBE_TOKEN, 0L, 0L);
    }
  }

  /** Park entry chains of {@link ExitStackTestBridge#parkExit(long, long, boolean)}. */
  private enum ParkChain {
    SHORT,
    LONG
  }

  /** Calibrates the park exit through the bridge entry that can add a frame. */
  private void ddprofExitStackMarker(ParkChain chain) {
    bridge.parkExit(ProfilerOwnedBlockHooks.PARK_EXIT_PROBE_BLOCKER, 0L, chain == ParkChain.LONG);
  }

  /** Stands for LockSupport.park*: the frame an exit TaskBlock stack must start at. */
  private void parkSite() {
    parkPastThreshold();
    bridge.parkExit(PARK_BLOCKER, UNBLOCKING_SPAN_ID);
  }

  /** Like {@link #parkSite()}, exiting through the given bridge chain. */
  private void parkSite(ParkChain chain) {
    parkPastThreshold();
    bridge.parkExit(PARK_BLOCKER, UNBLOCKING_SPAN_ID, chain == ParkChain.LONG);
  }

  private static void parkPastThreshold() {
    // parkNanos may return early; the interval must still exceed the 1 ms TaskBlock threshold.
    long deadline = System.nanoTime() + TimeUnit.MILLISECONDS.toNanos(200);
    long remaining;
    while ((remaining = deadline - System.nanoTime()) > 0) {
      LockSupport.parkNanos(remaining);
    }
  }

  /** Stands for the application's Thread.sleep call site. */
  private void sleepSite() {
    long token = profiler.beginTaskBlock();
    assertTrue(token != 0, "interval was not armed; " + taskBlockCounters());
    try {
      Thread.sleep(200L);
    } catch (InterruptedException e) {
      throw new AssertionError(e);
    } finally {
      assertTrue(bridge.endTaskBlock(token, PAIRED_BLOCKER, UNBLOCKING_SPAN_ID));
    }
  }

  /**
   * Runs {@code scenario} on a fresh platform thread: the reused test worker thread can carry
   * profiler thread state from earlier test classes that rejects TaskBlock admission.
   */
  private static void onWorkerThread(Runnable scenario) {
    Throwable[] failure = new Throwable[1];
    Thread worker =
        new Thread(
            () -> {
              try {
                scenario.run();
              } catch (Throwable t) {
                failure[0] = t;
              }
            },
            "exit-stack-depth");
    worker.start();
    try {
      worker.join(10_000L);
    } catch (InterruptedException e) {
      throw new AssertionError(e);
    }
    assertFalse(worker.isAlive(), "scenario did not finish");
    if (failure[0] != null) {
      throw new AssertionError(failure[0]);
    }
  }

  /** A release build keeps the calibration earlier tests stored: its reset hook is a no-op. */
  private static void requireCalibrationReset() {
    Assumptions.assumeTrue(
        NativeBuildConfig.isDebugInstrumented(), "resetting the calibration requires DEBUG");
  }

  private static void requireDebugCounters() {
    Assumptions.assumeTrue(
        NativeBuildConfig.isDebugInstrumented(), "depth hooks and counters require DEBUG");
  }

  private long fallbackCount() {
    return profiler.getDebugCounters().getOrDefault("task_block_exit_depth_fallback", 0L);
  }

  private long anchorNotFoundCount() {
    return profiler.getDebugCounters().getOrDefault("task_block_exit_anchor_not_found", 0L);
  }

  private long mismatchCount() {
    return profiler.getDebugCounters().getOrDefault("task_block_exit_depth_mismatch", 0L);
  }

  private static List<JfrFrame> event(JfrEvent event) {
    return event.getStackTrace().frames();
  }

  private String taskBlockCounters() {
    StringBuilder sb = new StringBuilder();
    profiler
        .getDebugCounters()
        .forEach(
            (k, v) -> {
              if (v != 0 && (k.contains("task_block") || k.contains("owner"))) {
                sb.append(k).append('=').append(v).append(' ');
              }
            });
    return sb.toString();
  }

  private JfrEvent singleEvent(long blocker) {
    return onlyEvent(verifyEvents("datadog.TaskBlock"), blocker);
  }

  private JfrEvent onlyEvent(JfrEvents events, long blocker) {
    JfrEvent found = null;
    for (JfrEvent event : events) {
      if (event.getLong("blocker", Long.MIN_VALUE) != blocker) continue;
      assertTrue(found == null, "Exactly one event per completed block");
      found = event;
    }
    assertNotNull(
        found, "TaskBlock for blocker " + blocker + " was not produced; " + taskBlockCounters());
    return found;
  }

  private static JfrFrame topFrame(JfrEvent event) {
    List<JfrFrame> frames = event.getStackTrace().frames();
    assertFalse(frames.isEmpty(), "TaskBlock must carry a stack");
    return frames.get(0);
  }

  @Override
  protected boolean isPlatformSupported() {
    return TaskBlockAssertions.isSupported();
  }

  @Override
  protected String getProfilerCommand() {
    return "wall=1ms,filter=,wallprecheck=true";
  }
}
