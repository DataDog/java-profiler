/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.jmethodid;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrFrame;
import com.datadoghq.profiler.Platform;
import com.datadoghq.profiler.SpinClasses;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Map;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;
import org.junitpioneer.jupiter.RetryingTest;

/**
 * The jmethodID mode the profiler selects when the {@code fjmethodid} option is unset: lazy mode on
 * HotSpot with {@code cstack=vm}, full preload where lazy mode cannot run. Explicit values keep
 * their own mode. The selected mode is visible in the {@code jmethodid_mode} counter.
 */
public class DefaultJmethodIdModeTest extends AbstractProfilerTest {
  /** {@code jmethodid_mode} values (JVMSupport::JMethodIDLoadStats). */
  static final long PARTIAL_PRELOAD = 1;

  static final long FULL_PRELOAD = 2;
  static final long LAZY = 3;

  private static int classCounter = 0;

  @Override
  protected String getProfilerCommand() {
    return "cpu=1ms,cstack=vm";
  }

  @Override
  protected boolean isPlatformSupported() {
    // Lazy mode is HotSpot-only (raw Method* frames come from walkVM); GraalVM JDK is HotSpot.
    return !(Platform.isZing() || Platform.isJ9());
  }

  /**
   * Unset on HotSpot with {@code cstack=vm}: lazy mode, with frames of a class that has no
   * jmethodIDs named from VM metadata in a mid-run dump and in the recording written at stop.
   */
  @RetryingTest(3)
  public void unsetSelectsLazyModeOnVmWalker() throws Exception {
    // Without JFR (8u before 8u262) there is no trace ID: the full-preload fallback applies.
    Assumptions.assumeTrue(Platform.hasJfr(), "JDK without JFR");
    Map<String, Long> counters = profiler.getDebugCounters();
    Assumptions.assumeTrue(counters.containsKey("jmethodid_mode"), "build without debug counters");
    assertEquals(LAZY, counters.get("jmethodid_mode"), "jmethodid_mode");
    assertTrue(counters.get("klass_trace_id_offset") > 0, "klass_trace_id_offset not calibrated");

    waitForProfilerReady(2000);
    String className = nextClassName("DefaultLazySpin");
    Class<?> clazz = SpinClasses.define(className);
    clazz.getMethod("spin", long.class).invoke(null, 700_000_000L);
    Path dump = Files.createTempFile("default-jmethodid-dump-", ".jfr");
    try {
      dump(dump);
      clazz.getMethod("spin", long.class).invoke(null, 700_000_000L);
      stopProfiler();

      String simpleName = simpleName(className);
      assertSpinFramesNamed(dump, simpleName);
      assertSpinFramesNamed(null, simpleName);
      assertTrue(
          profiler.getDebugCounters().get("method_resolve_lazy_resolved") > 0,
          "no raw frame was resolved from VM metadata");
    } finally {
      Files.deleteIfExists(dump);
    }
  }

  /**
   * Unset with a stack walker other than {@code cstack=vm}: full preload. No lazy-mode counter
   * moves and no raw frame is resolved, and frames are still named.
   */
  @RetryingTest(3)
  public void unsetSelectsFullPreloadOnOtherWalkers() throws Exception {
    stopProfiler();
    Path recording = Files.createTempFile("default-jmethodid-fp-", ".jfr");
    String className = nextClassName("DefaultPreloadSpin");
    try {
      profiler.execute("start,cpu=1ms,cstack=fp,jfr,file=" + recording.toAbsolutePath());
      Map<String, Long> counters;
      try {
        waitForProfilerReady(2000);
        Class<?> clazz = SpinClasses.define(className);
        clazz.getMethod("spin", long.class).invoke(null, 1_000_000_000L);
      } finally {
        profiler.stop();
        counters = profiler.getDebugCounters();
      }
      Assumptions.assumeTrue(
          counters.containsKey("jmethodid_mode"), "build without debug counters");
      assertEquals(FULL_PRELOAD, counters.get("jmethodid_mode"), "jmethodid_mode");
      for (String lazyCounter :
          new String[] {
            "klass_trace_id_offset",
            "method_resolve_lazy_resolved",
            "method_resolve_lazy_unloaded",
            "method_resolve_lazy_not_current",
            "raw_frame_resolve_cache_hits"
          }) {
        assertEquals(0L, counters.get(lazyCounter), lazyCounter);
      }
      assertSpinFramesNamed(recording, simpleName(className));
    } finally {
      Files.deleteIfExists(recording);
    }
  }

  /** Explicit values select their own mode, whatever the default. */
  @Test
  public void explicitValuesKeepTheirMode() throws Exception {
    stopProfiler();
    assertMode("true", FULL_PRELOAD, FULL_PRELOAD);
    assertMode("false", PARTIAL_PRELOAD, PARTIAL_PRELOAD);
    // Explicit lazy falls back to the partial mode where calibration cannot run.
    assertMode("lazy", LAZY, PARTIAL_PRELOAD);
  }

  /**
   * Asserts the mode for {@code fjmethodid=value}: {@code calibrated} if klass_trace_id_offset is
   * set, else {@code uncalibrated}. Oracle JDK 8 calibrates although hasJfr() is false.
   */
  private void assertMode(String value, long calibrated, long uncalibrated) throws Exception {
    Path recording = Files.createTempFile("default-jmethodid-explicit-", ".jfr");
    try {
      profiler.execute(
          "start,cpu=10ms,cstack=vm,fjmethodid="
              + value
              + ",jfr,file="
              + recording.toAbsolutePath());
      Map<String, Long> counters;
      try {
        counters = profiler.getDebugCounters();
      } finally {
        profiler.stop();
      }
      Long mode = counters.get("jmethodid_mode");
      Assumptions.assumeTrue(mode != null, "build without debug counters");
      Long offset = counters.get("klass_trace_id_offset");
      assertNotNull(offset, "klass_trace_id_offset counter missing");
      if (calibrated != uncalibrated && Platform.hasJfr()) {
        assertTrue(offset > 0, "klass_trace_id_offset not calibrated on a JVM with JFR");
      }
      assertEquals(
          offset > 0 ? calibrated : uncalibrated, mode, "jmethodid_mode for fjmethodid=" + value);
    } finally {
      Files.deleteIfExists(recording);
    }
  }

  /** Fails unless {@code recording} (the test's own recording if null) names a spin frame. */
  private void assertSpinFramesNamed(Path recording, String simpleName) {
    int spinFrames = 0;
    Iterable<JfrEvent> samples =
        recording == null
            ? verifyEvents("datadog.ExecutionSample")
            : verifyEvents(recording, "datadog.ExecutionSample", true);
    for (JfrEvent sample : samples) {
      if (!sample.has("stackTrace")) {
        continue;
      }
      for (JfrFrame frame : sample.getStackTrace().frames()) {
        String frameClass = frame.className();
        if (frameClass != null
            && frameClass.endsWith(simpleName)
            && "spin".equals(frame.methodName())) {
          assertTrue(
              SpinClasses.SPIN_LINES.contains(frame.lineNumber()),
              "spin frame has line " + frame.lineNumber());
          spinFrames++;
        }
      }
    }
    assertTrue(
        spinFrames > 0,
        "no named "
            + simpleName
            + ".spin frame in "
            + (recording == null ? "the stop recording" : recording));
  }

  private static String simpleName(String className) {
    return className.substring(className.lastIndexOf('/') + 1);
  }

  private static synchronized String nextClassName(String prefix) {
    return "com/datadoghq/profiler/generated/" + prefix + (classCounter++);
  }
}
