/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */
package com.datadoghq.profiler.nativemem;

/** Native allocations from {@code libddproftest}, for tests of the native memory engine. */
public final class NativeAllocHelper {
  static {
    System.loadLibrary("ddproftest");
  }

  /** Calls {@code malloc(size)} and {@code free()} {@code count} times. */
  public static native void nativeMalloc(long size, int count);

  private NativeAllocHelper() {}
}
