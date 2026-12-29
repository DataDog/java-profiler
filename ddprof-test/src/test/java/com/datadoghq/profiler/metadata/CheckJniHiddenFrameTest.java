/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.metadata;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProcessProfilerTest;
import com.datadoghq.profiler.ExternalLauncher;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import com.datadoghq.profiler.JfrFrame;
import com.datadoghq.profiler.Platform;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Collections;
import java.util.concurrent.atomic.AtomicReference;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

/**
 * Verifies dump-time hidden-class resolution under {@code -Xcheck:jni}: checked JNI aborts on
 * fabricated injected-field {@code _klass} reads, so the profiler must fall back to name matching.
 */
public class CheckJniHiddenFrameTest extends AbstractProcessProfilerTest {

  @Test
  public void dumpSucceedsUnderCheckJni() throws Exception {
    Assumptions.assumeFalse(Platform.isJ9() || Platform.isZing(), "HotSpot only");
    // The feature under test (hidden/anonymous-class naming and the checked-JNI
    // skips around it) targets JDK 11+; JDK 8 has no lambda hidden classes, and
    // patchClassLoaderData() skips its mirror read under checked JNI.
    Assumptions.assumeTrue(Platform.isJavaVersionAtLeast(11), "JDK 11+");
    Assumptions.assumeTrue(Platform.isJavaVersionAtLeast(11), "JDK 11+");

    Path jfr = Files.createTempFile("check-jni-hidden-", ".jfr");
    AtomicReference<String> fatalLine = new AtomicReference<>(null);
    try {
      LaunchResult result =
          launch(
              "profiler-work:50",
              Collections.singletonList("-Xcheck:jni"),
              "start,cpu=1ms,fjmethodid=true,file=" + jfr.toAbsolutePath(),
              Collections.emptyMap(),
              childTimeoutSeconds(15),
              line -> {
                if (line.contains("FATAL ERROR")) {
                  fatalLine.compareAndSet(null, line);
                }
                if (line.contains("[ready]")) {
                  return LineConsumerResult.IGNORE;
                }
                if (line.contains("[working]")) {
                  return LineConsumerResult.STOP;
                }
                return LineConsumerResult.CONTINUE;
              },
              line -> {
                if (line.contains("FATAL ERROR")) {
                  fatalLine.compareAndSet(null, line);
                }
                return LineConsumerResult.CONTINUE;
              });

      assertTrue(result.inTime, "child JVM timed out under -Xcheck:jni");
      assertEquals(
          0,
          result.exitCode,
          "child JVM aborted under -Xcheck:jni"
              + (fatalLine.get() != null ? ": " + fatalLine.get() : ""));

      JfrEvents samples = JfrEvents.load(jfr, "datadog.ExecutionSample");
      assertTrue(samples.hasItems(), "expected datadog.ExecutionSample events in recording");

      String launcherClass = ExternalLauncher.class.getName();
      String lambdaPrefix = launcherClass + "$$Lambda";
      boolean seenLambda = false;
      boolean seenLauncher = false;
      for (JfrEvent sample : samples) {
        for (JfrFrame frame : sample.getStackTrace().frames()) {
          String cls = frame.className();
          if (cls == null) {
            continue;
          }
          if (cls.startsWith(lambdaPrefix)) {
            seenLambda = true;
            assertEquals(
                Boolean.TRUE,
                frame.isMethodHidden(),
                "lambda proxy Method.hidden must be true under -Xcheck:jni fallback: " + cls);
            assertEquals(
                Boolean.TRUE,
                frame.isClassHidden(),
                "lambda proxy Class.hidden must be true under -Xcheck:jni fallback: " + cls);
          } else if (cls.equals(launcherClass)) {
            seenLauncher = true;
            assertEquals(Boolean.FALSE, frame.isMethodHidden());
            assertEquals(Boolean.FALSE, frame.isClassHidden());
          }
        }
      }
      assertTrue(seenLambda, "expected ExternalLauncher lambda proxy frame under -Xcheck:jni");
      assertTrue(seenLauncher, "expected ExternalLauncher frame under -Xcheck:jni");
    } finally {
      Files.deleteIfExists(jfr);
    }
  }
}
