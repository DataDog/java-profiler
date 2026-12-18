/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */
package com.datadoghq.profiler.nativesocket;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;
import static org.junit.jupiter.api.Assumptions.assumeTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.Platform;
import java.net.DatagramSocket;
import java.nio.channels.Selector;
import java.util.Arrays;
import java.util.HashSet;
import java.util.Set;
import org.junit.jupiter.api.Test;

/** Qualifies errno across all four real installed imports and actual sampled JFR recording. */
public class NativeIoErrnoTest extends AbstractProfilerTest {
  private static final int HIGH_FD_PASS_SKIPPED = -2;
  private static final long LOW_SOFT_FD_LIMIT = 1024;

  @Override
  protected boolean isPlatformSupported() {
    return Platform.isLinux();
  }

  @Override
  protected String getProfilerCommand() {
    return "natsock=1us";
  }

  @Override
  protected void beforeProfilerStart() throws Exception {
    System.loadLibrary("ddproftest");
    // Load the real JDK networking libraries before the patcher scans imports.
    try (DatagramSocket socket = new DatagramSocket();
        Selector selector = Selector.open()) {
      assertTrue(socket.isBound());
      selector.selectNow();
    }
  }

  /**
   * Requires successful original I/O with preserved errno and sampled evidence for every branch.
   */
  @Test
  public void preservesErrnoDuringPreOriginalLoggingAndSampledRecording() throws Exception {
    int result = exerciseImports(0);
    if (result != HIGH_FD_PASS_SKIPPED) {
      assertEquals(0, result, "native import/errno qualification failure code");
    }
    stopProfiler();
    Set<String> operations = new HashSet<>();
    for (JfrEvent event : verifyEvents("datadog.NativeSocketEvent")) {
      operations.add(event.getString(OPERATION));
    }
    assertTrue(
        operations.containsAll(Arrays.asList("SEND", "RECV", "WRITE", "READ")),
        "Each actual sampled hook must record, observed: " + operations);
    assumeTrue(
        result != HIGH_FD_PASS_SKIPPED,
        "high-FD pass requires a soft RLIMIT_NOFILE > 65536; runner soft limit is at most 65536"
            + " — see the CI runner image configuration");
  }

  /**
   * A soft limit of at most 65536 must skip the high-FD pass even when the hard limit is higher.
   */
  @Test
  public void lowSoftFdLimitRunsOnlyTheLowFdPass() {
    assertEquals(
        HIGH_FD_PASS_SKIPPED,
        exerciseImports(LOW_SOFT_FD_LIMIT),
        "low-FD pass alone must succeed under a low soft limit");
  }

  /**
   * Returns -2 when the soft FD limit is at most 65536 and only the passing low-FD pass ran; other
   * nonzero codes fail qualification. A positive {@code softLimit} lowers the soft limit for the
   * call and restores it afterwards.
   */
  private static native int exerciseImports(long softLimit);
}
