/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler;

/** Test bridge for the package-private critical-path analysis hooks on {@link JavaProfiler}. */
public final class CpaTestHooks {
  public static final byte EDGE_FORK = JavaProfiler.EDGE_FORK;
  public static final byte EDGE_COMPLETE = JavaProfiler.EDGE_COMPLETE;
  public static final byte EDGE_JOIN_AND = JavaProfiler.EDGE_JOIN_AND;
  public static final byte EDGE_JOIN_OR = JavaProfiler.EDGE_JOIN_OR;
  public static final byte FLAG_ANCHOR = JavaProfiler.FLAG_ANCHOR;
  public static final byte FLAG_READY_KNOWN = JavaProfiler.FLAG_READY_KNOWN;
  public static final byte FLAG_ROOT_FALLBACK = JavaProfiler.FLAG_ROOT_FALLBACK;
  public static final byte FLAG_OUTSTANDING_WINDOW = JavaProfiler.FLAG_OUTSTANDING_WINDOW;

  public static final int TASK_BLOCK_MONITOR = JavaProfiler.TASK_BLOCK_MONITOR;
  public static final int TASK_BLOCK_PARK = JavaProfiler.TASK_BLOCK_PARK;
  public static final int TASK_BLOCK_OBJECT_WAIT = JavaProfiler.TASK_BLOCK_OBJECT_WAIT;
  public static final int TASK_BLOCK_SLEEP = JavaProfiler.TASK_BLOCK_SLEEP;
  public static final int TASK_BLOCK_IO = JavaProfiler.TASK_BLOCK_IO;

  private CpaTestHooks() {}

  public static boolean recordTracedTaskBlock(
      JavaProfiler profiler,
      int state,
      long elapsedNanos,
      long blocker,
      long unblockingSpanId,
      int blockedTaskId,
      int unblockingTaskId) {
    return profiler.recordTracedTaskBlock(
        state, elapsedNanos, blocker, unblockingSpanId, blockedTaskId, unblockingTaskId);
  }

  public static void addCpaUnparkStatesRefused(JavaProfiler profiler, long delta) {
    profiler.addCpaUnparkStatesRefused(delta);
  }

  public static void setCurrentTaskId(JavaProfiler profiler, int taskId) {
    profiler.setCurrentTaskId(taskId);
  }

  public static boolean setCpaWaitAdmission(
      JavaProfiler profiler, java.util.function.IntPredicate admission) {
    return profiler.setCpaWaitAdmission(admission);
  }

  public static void suspendActiveRoot(JavaProfiler profiler) {
    profiler.suspendActiveRoot();
  }

  public static void resumeActiveRoot(JavaProfiler profiler) {
    profiler.resumeActiveRoot();
  }

  public static void recordLogicalTask(
      JavaProfiler profiler,
      long localRootSpanId,
      long spanId,
      int taskId,
      String taskType,
      String poolId,
      long readyTicks,
      long startTicks,
      long endTicks,
      byte flags) {
    profiler.recordLogicalTask(
        localRootSpanId, spanId, taskId, taskType, poolId, readyTicks, startTicks, endTicks, flags);
  }

  public static void recordLogicalEdge(
      JavaProfiler profiler, long localRootSpanId, int fromTaskId, int toTaskId, byte kind) {
    profiler.recordLogicalEdge(localRootSpanId, fromTaskId, toTaskId, kind);
  }

  public static void recordLogicalEdgeByCompleter(
      JavaProfiler profiler, long localRootSpanId, int fromTaskId, int toTaskId, byte kind) {
    profiler.recordLogicalEdgeByCompleter(localRootSpanId, fromTaskId, toTaskId, kind);
  }

  public static void recordLogicalEdge(
      JavaProfiler profiler,
      long localRootSpanId,
      int fromTaskId,
      int toTaskId,
      byte kind,
      long ticks) {
    profiler.recordLogicalEdge(localRootSpanId, fromTaskId, toTaskId, kind, ticks);
  }

  /** Ticks per second of {@link JavaProfiler#getCurrentTicks()}. */
  public static long tscFrequency() {
    return JavaProfiler.TSCFrequencyHolder.FREQUENCY;
  }
}
