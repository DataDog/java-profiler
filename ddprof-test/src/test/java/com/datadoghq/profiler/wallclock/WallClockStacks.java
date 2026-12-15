/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.wallclock;

import com.datadoghq.profiler.JfrFrame;
import com.datadoghq.profiler.JfrStackTrace;

/** Stack-shape checks shared by the wall-clock walker tests. */
final class WallClockStacks {
  private WallClockStacks() {}

  /** True if any frame of {@code stack} is a method named {@code name}. */
  static boolean hasMethod(JfrStackTrace stack, String name) {
    for (JfrFrame frame : stack.frames()) {
      if (name.equals(frame.methodName())) {
        return true;
      }
    }
    return false;
  }

  /** True if the root frame of {@code stack} is {@code Thread.run}, i.e. the walk was not cut. */
  static boolean reachesThreadRun(JfrStackTrace stack) {
    if (stack.isEmpty()) {
      return false;
    }
    JfrFrame root = stack.frames().get(stack.frames().size() - 1);
    return "run".equals(root.methodName()) && Thread.class.getName().equals(root.className());
  }
}
