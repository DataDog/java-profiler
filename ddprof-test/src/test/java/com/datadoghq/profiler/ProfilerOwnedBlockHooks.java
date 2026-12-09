/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler;

/** Test bridge for package-scoped owned blocking hooks. */
public final class ProfilerOwnedBlockHooks {
  private ProfilerOwnedBlockHooks() {}

  public static boolean parkEnter(JavaProfiler profiler) {
    return profiler.parkEnter();
  }

  public static void parkExit(JavaProfiler profiler, long blocker, long unblockingSpanId) {
    profiler.parkExit(blocker, unblockingSpanId);
  }

  public static long blockEnter(JavaProfiler profiler, int state) {
    return profiler.blockEnter(state);
  }

  public static void blockExit(JavaProfiler profiler, long token) {
    profiler.blockExit(token, 0, 0);
  }

  public static void blockExit(
      JavaProfiler profiler, long token, long blocker, long unblockingSpanId) {
    profiler.blockExit(token, blocker, unblockingSpanId);
  }

  /** Returns the runtime capability used by the synchronous success-test classes. */
  public static boolean taskBlockSupported(JavaProfiler profiler) {
    return profiler.taskBlockSupportedForTest();
  }

  /** Returns whether the default wall engine tracks unfiltered owners, as park producers need. */
  public static boolean wallRegistryTrackingSupported(JavaProfiler profiler) {
    return profiler.wallRegistryTrackingSupportedForTest();
  }

  /** Returns the native platform-thread classification of the calling thread. */
  public static boolean platformThread(JavaProfiler profiler) {
    return profiler.platformThreadForTest();
  }

  /** Completes the calling thread's block with controlled timestamps in debug native builds. */
  public static boolean endTaskBlockAtTicks(
      long token, long startTicks, long endTicks, long blocker, long unblockingSpanId) {
    return JavaProfiler.endTaskBlockAtTicksForTest0(
        Thread.currentThread(), token, startTicks, endTicks, blocker, unblockingSpanId);
  }

  public static long beginTaskBlockForThread(JavaProfiler profiler, Thread thread) {
    return profiler.beginTaskBlockForThread(thread);
  }

  public static boolean endTaskBlockForThread(
      JavaProfiler profiler, Thread thread, long token, long blocker, long unblockingSpanId) {
    return profiler.endTaskBlockForThread(thread, token, blocker, unblockingSpanId);
  }

  /** Blocker that makes {@code parkExit} calibrate the park exit depth instead of exiting. */
  public static final long PARK_EXIT_PROBE_BLOCKER = JavaProfiler.PARK_EXIT_PROBE_BLOCKER;

  /** Token that makes {@code endTaskBlock} calibrate the paired exit depth instead of ending. */
  public static final long PAIRED_EXIT_PROBE_TOKEN = JavaProfiler.PAIRED_EXIT_PROBE_TOKEN;

  /** Exit kinds accepted by {@link #exitStartDepth(int)}. */
  public static final int EXIT_KIND_PARK = 0;

  public static final int EXIT_KIND_PAIRED = 1;

  /** Returns the native start depth of exits of {@code kind}; 1 when uncalibrated. */
  public static int exitStartDepth(int kind) {
    return JavaProfiler.exitStartDepthForTest(kind);
  }

  /** Forces the start depth of exits of {@code kind}, as a calibration would. */
  public static boolean setExitStartDepth(int kind, int depth) {
    return JavaProfiler.setExitStartDepthForTest(kind, depth);
  }

  /** Forgets calibrated exit depths so later exits behave as with an uncalibrated bridge. */
  public static void resetExitStartDepths() {
    JavaProfiler.resetExitStartDepthsForTest();
  }
}
