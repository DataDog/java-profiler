/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpu;

import java.lang.instrument.Instrumentation;

/** Exposes the test JVM's {@link Instrumentation} instance at startup or after self-attach. */
public final class RetransformAgent {
  /** The instrumentation instance, or null before the agent is loaded. */
  public static volatile Instrumentation instrumentation;

  private RetransformAgent() {}

  /** Agent entry point for a child JVM launched with {@code -javaagent}. */
  public static void premain(String args, Instrumentation inst) {
    agentmain(args, inst);
  }

  /**
   * Agent entry point for dynamic loading.
   *
   * @param args ignored
   * @param inst the instrumentation instance of this JVM
   */
  public static void agentmain(String args, Instrumentation inst) {
    instrumentation = inst;
  }
}
