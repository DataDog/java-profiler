/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.metadata;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProcessProfilerTest;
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
import org.junit.jupiter.api.Timeout;

/**
 * Under {@code -Xcheck:jni}, trace-ID calibration refuses to run, so the {@code fjmethodid} option
 * unset selects full preload. The JVM must start, dump and stop, and both recordings name frames.
 */
public class CheckJniDefaultJmethodIdTest extends AbstractProcessProfilerTest {
  private static final String PREFIX = "[jmethodid-mode] jmethodid_mode=";
  private static final String PROBE = "JmethodIdModeProbe";

  /** {@code jmethodid_mode} for full preload (JVMSupport::Fully_loaded). */
  private static final String FULL_PRELOAD = "2";

  @Test
  @Timeout(120)
  public void unsetSelectsFullPreloadUnderCheckJni() throws Exception {
    Assumptions.assumeFalse(Platform.isJ9() || Platform.isZing(), "HotSpot only");

    Path recording = Files.createTempFile("check-jni-default-", ".jfr");
    Path dump = Files.createTempFile("check-jni-default-dump-", ".jfr");
    AtomicReference<String> fatalLine = new AtomicReference<>();
    AtomicReference<String> modeLine = new AtomicReference<>();
    AtomicReference<String> stoppedLine = new AtomicReference<>();
    try {
      LaunchResult result =
          launch(
              "jmethodid-mode",
              Collections.singletonList("-Xcheck:jni"),
              "start,cpu=1ms,cstack=vm,jfr,file=" + recording.toAbsolutePath() + "|||" + dump,
              Collections.emptyMap(),
              childTimeoutSeconds(60),
              line -> {
                if (line.contains("FATAL ERROR")) {
                  fatalLine.compareAndSet(null, line);
                }
                if (line.startsWith(PREFIX)) {
                  modeLine.set(line);
                }
                if (line.startsWith("[jmethodid-mode] stopped")) {
                  stoppedLine.set(line);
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
      assertNull(fatalLine.get(), "checked JNI aborted the child JVM");
      assertEquals(0, result.exitCode, "child JVM failed under -Xcheck:jni");
      assertNotNull(modeLine.get(), "child JVM printed no jmethodID mode");
      assertNotNull(stoppedLine.get(), "child JVM did not stop the profiler");
      String mode = modeLine.get().substring(PREFIX.length()).split(" ")[0];
      Assumptions.assumeFalse("null".equals(mode), "build without debug counters");
      assertEquals(FULL_PRELOAD, mode, "unexpected jmethodID mode: " + modeLine.get());

      assertProbeFramesNamed(dump);
      assertProbeFramesNamed(recording);
    } finally {
      Files.deleteIfExists(recording);
      Files.deleteIfExists(dump);
    }
  }

  private static void assertProbeFramesNamed(Path jfr) throws Exception {
    JfrEvents samples = JfrEvents.load(jfr, "datadog.ExecutionSample");
    assertTrue(samples.hasItems(), "no datadog.ExecutionSample events in " + jfr);
    int probeFrames = 0;
    for (JfrEvent sample : samples) {
      for (JfrFrame frame : sample.getStackTrace().frames()) {
        String cls = frame.className();
        if (cls != null && cls.endsWith(PROBE) && "spin".equals(frame.methodName())) {
          probeFrames++;
        }
      }
    }
    assertTrue(probeFrames > 0, "no named " + PROBE + ".spin frame in " + jfr);
  }
}
