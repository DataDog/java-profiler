/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.jmethodid;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.Platform;
import com.datadoghq.profiler.SpinClasses;
import com.datadoghq.profiler.nativemem.NativeAllocHelper;
import java.lang.reflect.Method;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Timeout;
import org.junitpioneer.jupiter.RetryingTest;

/**
 * The engines dd-trace-java enables by default -- cpu, wall, alloc, liveheap, nativemem -- name
 * Java frames in lazy mode, the default with {@code cstack=vm}. The CPU workload spins in a fresh
 * class, which has no jmethodIDs even after another test's full-preload session in this JVM.
 */
public class DefaultJmethodIdEnginesTest extends AbstractProfilerTest {
  /** Kept reachable until the recording ends, so liveheap reports the allocations as live. */
  private static final List<byte[]> retained = new ArrayList<>();

  private static volatile long sink;

  private static int classCounter = 0;

  private Method spin;
  private String spinClass;

  @BeforeAll
  static void preloadNativeLib() {
    // The malloc hook patches only libraries loaded before the profiler starts.
    if (Platform.isLinux()) {
      NativeAllocHelper.nativeMalloc(0, 0);
    }
  }

  @Override
  protected String getProfilerCommand() {
    // Sampling intervals keep the recordings small enough to parse in the test JVM's heap.
    return "cpu=1ms,wall=1ms,filter=0,memory=64k:al,cstack=vm"
        + (nativememSupported() ? ",nativemem=16k" : "");
  }

  @Override
  protected boolean isPlatformSupported() {
    // Lazy mode is HotSpot-only (raw Method* frames come from walkVM); GraalVM JDK is HotSpot.
    return !(Platform.isZing() || Platform.isJ9());
  }

  private boolean nativememSupported() {
    // GOT patching conflicts with the ASan/TSan malloc interceptors.
    return Platform.isLinux() && !isAsan() && !isTsan();
  }

  @RetryingTest(3)
  @Timeout(120)
  public void defaultEnginesNameFramesInLazyMode() throws Exception {
    Assumptions.assumeTrue(Platform.hasJfr(), "JDK without JFR: full preload, not lazy mode");
    Map<String, Long> counters = profiler.getDebugCounters();
    Assumptions.assumeTrue(counters.containsKey("jmethodid_mode"), "build without debug counters");
    assertEquals(DefaultJmethodIdModeTest.LAZY, counters.get("jmethodid_mode"), "jmethodid_mode");
    assertTrue(counters.get("klass_trace_id_offset") > 0, "klass_trace_id_offset not calibrated");

    waitForProfilerReady(2000);
    registerCurrentThreadForWallClockProfiling();
    String className = nextClassName();
    spinClass = className.substring(className.lastIndexOf('/') + 1);
    spin = SpinClasses.define(className).getMethod("spin", long.class);
    Path dump = Files.createTempFile("default-jmethodid-engines-", ".jfr");
    try {
      // The dump starts a new chunk, so the stop recording holds only what follows it.
      runWorkloads();
      dump(dump);
      runWorkloads();
      stopProfiler();

      for (Path recording : new Path[] {dump, null}) {
        verify(recording, "datadog.ExecutionSample", spinClass);
        verify(recording, "datadog.MethodSample", spinClass);
        // Allocation sampling needs JVMTI SampledObjectAlloc, which JDK 8 lacks.
        if (Platform.isJavaVersionAtLeast(11)) {
          verify(recording, "datadog.ObjectSample", "allocationWorkload");
          verify(recording, "datadog.HeapLiveObject", "allocationWorkload");
        }
        if (nativememSupported()) {
          verify(recording, "datadog.NativeMemoryAllocation", "nativeWorkload");
        }
      }
      assertTrue(
          profiler.getDebugCounters().get("method_resolve_lazy_resolved") > 0,
          "no raw frame was resolved from VM metadata");
      assertEquals(
          DefaultJmethodIdModeTest.LAZY,
          profiler.getDebugCounters().get("jmethodid_mode"),
          "jmethodid_mode at stop");
    } finally {
      Files.deleteIfExists(dump);
      synchronized (retained) {
        retained.clear();
      }
    }
  }

  /**
   * Fails unless an {@code eventType} stack in {@code recording} (null: the stop recording)
   * contains {@code pattern}.
   */
  private void verify(Path recording, String eventType, String pattern) {
    if (recording == null) {
      verifyStackTraces(eventType, pattern);
    } else {
      verifyStackTraces(recording, eventType, pattern);
    }
  }

  private void runWorkloads() throws Exception {
    long deadline = System.nanoTime() + 1_500_000_000L;
    while (System.nanoTime() < deadline) {
      cpuWorkload();
      allocationWorkload();
      if (nativememSupported()) {
        nativeWorkload();
      }
    }
  }

  private void cpuWorkload() throws Exception {
    spin.invoke(null, 20_000_000L);
  }

  private static void allocationWorkload() {
    synchronized (retained) {
      for (int i = 0; i < 64; i++) {
        byte[] chunk = new byte[4096];
        if (retained.size() < 4096) {
          retained.add(chunk);
        }
        sink += chunk.length;
      }
    }
  }

  private static void nativeWorkload() {
    NativeAllocHelper.nativeMalloc(1024, 64);
  }

  private static synchronized String nextClassName() {
    return "com/datadoghq/profiler/generated/DefaultEnginesSpin" + (classCounter++);
  }
}
