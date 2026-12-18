/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler;

import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.lang.invoke.MethodType;

/**
 * Stands in for the dd-trace-java instrumentation chain: helper frames, then a method-handle call
 * into the package-scoped exit hooks, like {@code TaskBlockBridge}. Callers see the same number of
 * frames between themselves and the profiler for real exits and for the calibration probe.
 */
public final class ExitStackTestBridge {
  private static final MethodHandle PARK_EXIT =
      find("parkExit", void.class, long.class, long.class);
  private static final MethodHandle END_TASK_BLOCK =
      find("endTaskBlock", boolean.class, long.class, long.class, long.class);

  private final JavaProfiler profiler;

  public ExitStackTestBridge(JavaProfiler profiler) {
    this.profiler = profiler;
  }

  public void parkExit(long blocker, long unblockingSpanId) {
    parkExitHelper(blocker, unblockingSpanId);
  }

  /**
   * The same entry method reaches the profiler through one more frame when {@code longChain}, so
   * its exits can be calibrated at one depth and taken at another.
   */
  public void parkExit(long blocker, long unblockingSpanId, boolean longChain) {
    if (longChain) {
      parkExitHelper(blocker, unblockingSpanId);
    } else {
      parkExitIntegration(blocker, unblockingSpanId);
    }
  }

  private void parkExitHelper(long blocker, long unblockingSpanId) {
    parkExitIntegration(blocker, unblockingSpanId);
  }

  private void parkExitIntegration(long blocker, long unblockingSpanId) {
    parkExitBridge(blocker, unblockingSpanId);
  }

  private void parkExitBridge(long blocker, long unblockingSpanId) {
    try {
      PARK_EXIT.invokeExact(profiler, blocker, unblockingSpanId);
    } catch (Throwable t) {
      throw new AssertionError(t);
    }
  }

  public boolean endTaskBlock(long token, long blocker, long unblockingSpanId) {
    return endTaskBlockHelper(token, blocker, unblockingSpanId);
  }

  private boolean endTaskBlockHelper(long token, long blocker, long unblockingSpanId) {
    return endTaskBlockBridge(token, blocker, unblockingSpanId);
  }

  private boolean endTaskBlockBridge(long token, long blocker, long unblockingSpanId) {
    try {
      return (boolean) END_TASK_BLOCK.invokeExact(profiler, token, blocker, unblockingSpanId);
    } catch (Throwable t) {
      throw new AssertionError(t);
    }
  }

  private static MethodHandle find(String name, Class<?> returnType, Class<?>... parameterTypes) {
    try {
      return MethodHandles.lookup()
          .findVirtual(JavaProfiler.class, name, MethodType.methodType(returnType, parameterTypes));
    } catch (ReflectiveOperationException e) {
      throw new ExceptionInInitializerError(e);
    }
  }
}
