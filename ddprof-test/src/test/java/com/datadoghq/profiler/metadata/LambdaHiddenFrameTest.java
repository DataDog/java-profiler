/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.metadata;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProfilerTest;
import com.datadoghq.profiler.JfrEvent;
import com.datadoghq.profiler.JfrEvents;
import com.datadoghq.profiler.JfrFrame;
import com.datadoghq.profiler.Platform;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.lang.invoke.MethodHandles;
import java.lang.reflect.Array;
import java.lang.reflect.Method;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Map;
import java.util.concurrent.locks.LockSupport;
import java.util.function.LongSupplier;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;
import org.openjdk.jmc.common.IMCFrame;
import org.openjdk.jmc.common.IMCMethod;
import org.openjdk.jmc.common.IMCStackTrace;
import org.openjdk.jmc.common.IMCType;
import org.openjdk.jmc.common.item.IItem;
import org.openjdk.jmc.common.item.IItemCollection;
import org.openjdk.jmc.common.item.IItemIterable;
import org.openjdk.jmc.common.item.IMemberAccessor;
import org.openjdk.jmc.flightrecorder.JfrAttributes;
import org.openjdk.jmc.flightrecorder.JfrLoaderToolkit;

/**
 * Verifies that JVM-generated lambda proxy frames ({@code $$Lambda}) stay present in raw JFR
 * recordings with {@code jdk.types.Method.hidden = true} and {@code java.lang.Class.hidden = true},
 * while user lambda bodies ({@code lambda$...}) and ordinary callers remain non-hidden. Checked
 * through both Jafar ({@link JfrEvents}) and JMC ({@link JfrLoaderToolkit}, used by the profiling
 * backend).
 */
public class LambdaHiddenFrameTest extends AbstractProfilerTest {

  private static volatile long sink;

  @Override
  protected String getProfilerCommand() {
    String method =
        testInfo != null ? testInfo.getTestMethod().map(m -> m.getName()).orElse("") : "";
    if ("lambdaFramesMarkedHiddenLazy".equals(method)) {
      return "wall=1ms,cstack=vm,fjmethodid=lazy";
    }
    return "wall=1ms,fjmethodid=true";
  }

  /** Loaded via {@code Lookup.defineHiddenClass} on JDK 15+ to verify non-lambda hidden classes. */
  public static final class HiddenWorkload implements LongSupplier {
    @Override
    public long getAsLong() {
      return workStep(1L);
    }
  }

  @Test
  public void lambdaFramesMarkedHiddenJvmti() throws Exception {
    runAndVerify(() -> workStep(2L), false);
  }

  @Test
  public void lambdaFramesMarkedHiddenLazy() throws Exception {
    Assumptions.assumeFalse(
        Platform.isZing() || Platform.isJ9() || Platform.isGraal(), "HotSpot only");
    Assumptions.assumeTrue(Platform.isJavaVersionAtLeast(11), "lazy mode requires JDK 11+");
    // Distinct lambda callsite so its $$Lambda class is generated after start() with
    // fjmethodid=lazy.
    runAndVerify(() -> workStep(3L), true);
  }

  @Test
  public void defineHiddenClassMarkedHidden() throws Exception {
    Assumptions.assumeTrue(
        Platform.isJavaVersionAtLeast(15), "Lookup.defineHiddenClass requires JDK 15+");
    LongSupplier hiddenSupplier = instantiateHiddenWorkload();
    registerCurrentThreadForWallClockProfiling();
    runWorkload(hiddenSupplier, 200);
    stopProfiler();

    JfrEvents samples = verifyEvents("datadog.MethodSample");
    String testClass = LambdaHiddenFrameTest.class.getName();
    String hiddenPrefix = HiddenWorkload.class.getName();
    boolean sawHidden = false;
    boolean sawRegularCaller = false;
    for (JfrEvent sample : samples) {
      for (JfrFrame frame : sample.getStackTrace().frames()) {
        String cls = frame.className();
        String method = frame.methodName();
        if (cls == null || method == null) {
          continue;
        }
        // Hidden class name carries a JVM-injected suffix (e.g. ".0x..."), unlike the template.
        if (cls.startsWith(hiddenPrefix) && cls.length() > hiddenPrefix.length()) {
          sawHidden = true;
          assertEquals(
              Boolean.TRUE,
              frame.isMethodHidden(),
              "defineHiddenClass jdk.types.Method.hidden must be true: " + cls + "." + method);
          assertEquals(
              Boolean.TRUE,
              frame.isClassHidden(),
              "defineHiddenClass java.lang.Class.hidden must be true: " + cls + "." + method);
        } else if (cls.equals(testClass)
            && ("runWorkload".equals(method) || "invokeSupplier".equals(method))) {
          sawRegularCaller = true;
          assertEquals(Boolean.FALSE, frame.isMethodHidden());
          assertEquals(Boolean.FALSE, frame.isClassHidden());
        }
      }
    }
    assertTrue(sawHidden, "expected at least one defineHiddenClass frame");
    assertTrue(sawRegularCaller, "expected at least one regular caller frame");
  }

  private static LongSupplier instantiateHiddenWorkload() throws Exception {
    String resource = "LambdaHiddenFrameTest$HiddenWorkload.class";
    byte[] bytes;
    try (InputStream in = LambdaHiddenFrameTest.class.getResourceAsStream(resource)) {
      assertNotNull(in, "missing class resource " + resource);
      ByteArrayOutputStream out = new ByteArrayOutputStream();
      byte[] buf = new byte[4096];
      int n;
      while ((n = in.read(buf)) >= 0) {
        out.write(buf, 0, n);
      }
      bytes = out.toByteArray();
    }
    Class<?> classOptionType = Class.forName("java.lang.invoke.MethodHandles$Lookup$ClassOption");
    Object emptyOptions = Array.newInstance(classOptionType, 0);
    Method defineHiddenClass =
        MethodHandles.Lookup.class.getMethod(
            "defineHiddenClass", byte[].class, boolean.class, emptyOptions.getClass());
    MethodHandles.Lookup hiddenLookup =
        (MethodHandles.Lookup)
            defineHiddenClass.invoke(MethodHandles.lookup(), bytes, Boolean.TRUE, emptyOptions);
    return (LongSupplier) hiddenLookup.lookupClass().getDeclaredConstructor().newInstance();
  }

  private void runAndVerify(LongSupplier supplier, boolean expectLazyResolution) throws Exception {
    registerCurrentThreadForWallClockProfiling();
    Path firstChunk = Files.createTempFile("lambda-hidden-chunk1-", ".jfr");
    try {
      runWorkload(supplier, 150);
      dump(firstChunk);
      runWorkload(supplier, 150);
      stopProfiler();

      if (expectLazyResolution) {
        Map<String, Long> counters = profiler.getDebugCounters();
        long traceIdOffset = counters.getOrDefault("klass_trace_id_offset", -1L);
        Assumptions.assumeTrue(
            traceIdOffset >= 0, "fjmethodid=lazy did not calibrate Klass::_trace_id on this JVM");
        long lazyResolved = counters.getOrDefault("method_resolve_lazy_resolved", 0L);
        assertTrue(
            lazyResolved > 0,
            "fjmethodid=lazy calibrated (offset=" + traceIdOffset + ") but resolved 0 raw frames");
      }

      verifySamplesJafar(JfrEvents.load(firstChunk, "datadog.MethodSample"), firstChunk.toString());
      verifySamplesJafar(verifyEvents("datadog.MethodSample"), "final recording");
      verifyRecordingJmc(firstChunk);
    } finally {
      Files.deleteIfExists(firstChunk);
    }
  }

  private static void runWorkload(LongSupplier supplier, long durationMs) {
    long deadline = System.nanoTime() + durationMs * 1_000_000L;
    long acc = 0;
    while (System.nanoTime() < deadline) {
      acc += invokeSupplier(supplier);
    }
    sink = acc;
  }

  private static long invokeSupplier(LongSupplier supplier) {
    return supplier.getAsLong();
  }

  private static long workStep(long seed) {
    // Park briefly so wall-clock sampling captures the full interpreted call stack
    // (runWorkload -> invokeSupplier -> $$Lambda -> lambda$ -> workStep) without
    // OSR/inlining eliding the lambda body frame on JDK 8 ASGCT.
    LockSupport.parkNanos(2_000_000L);
    return seed ^ System.nanoTime();
  }

  private void verifySamplesJafar(JfrEvents samples, String label) {
    assertTrue(samples.hasItems(), "expected datadog.MethodSample events in " + label);

    String testClass = LambdaHiddenFrameTest.class.getName();
    String lambdaProxyPrefix = testClass + "$$Lambda";

    boolean sawLambdaProxy = false;
    boolean sawLambdaBody = false;
    boolean sawRegularCaller = false;

    for (JfrEvent sample : samples) {
      for (JfrFrame frame : sample.getStackTrace().frames()) {
        String cls = frame.className();
        String method = frame.methodName();
        if (cls == null || method == null) {
          continue;
        }
        if (cls.startsWith(lambdaProxyPrefix)) {
          sawLambdaProxy = true;
          assertEquals(
              0,
              frame.lineNumber(),
              "lambda proxy frame should have no line number: " + cls + "." + method);
          assertEquals(
              Boolean.TRUE,
              frame.isMethodHidden(),
              "lambda proxy jdk.types.Method.hidden must be true: " + cls + "." + method);
          assertEquals(
              Boolean.TRUE,
              frame.isClassHidden(),
              "lambda proxy java.lang.Class.hidden must be true: " + cls + "." + method);
        } else if (cls.equals(testClass) && method.startsWith("lambda$")) {
          sawLambdaBody = true;
          assertTrue(
              frame.lineNumber() > 0,
              "lambda body frame should have positive line number: " + cls + "." + method);
          assertEquals(
              Boolean.FALSE,
              frame.isMethodHidden(),
              "lambda body jdk.types.Method.hidden must be false: " + cls + "." + method);
          assertEquals(
              Boolean.FALSE,
              frame.isClassHidden(),
              "lambda body java.lang.Class.hidden must be false: " + cls + "." + method);
        } else if (cls.equals(testClass)
            && ("runWorkload".equals(method) || "invokeSupplier".equals(method))) {
          sawRegularCaller = true;
          assertEquals(
              Boolean.FALSE,
              frame.isMethodHidden(),
              "regular caller jdk.types.Method.hidden must be false: " + cls + "." + method);
          assertEquals(
              Boolean.FALSE,
              frame.isClassHidden(),
              "regular caller java.lang.Class.hidden must be false: " + cls + "." + method);
        }
      }
    }

    assertTrue(sawLambdaProxy, "expected at least one $$Lambda proxy frame in " + label);
    assertTrue(sawLambdaBody, "expected at least one lambda$ body frame in " + label);
    assertTrue(sawRegularCaller, "expected at least one regular caller frame in " + label);
  }

  private void verifyRecordingJmc(Path recording) throws Exception {
    IItemCollection items;
    try (InputStream in = Files.newInputStream(recording)) {
      items = JfrLoaderToolkit.loadEvents(in);
    }

    String testClass = LambdaHiddenFrameTest.class.getName();
    String lambdaProxyPrefix = testClass + "$$Lambda";

    boolean sawLambdaProxy = false;
    boolean sawLambdaBody = false;

    for (IItemIterable lane : items) {
      if (!"datadog.MethodSample".equals(lane.getType().getIdentifier())) {
        continue;
      }
      IMemberAccessor<IMCStackTrace, IItem> stAccessor =
          JfrAttributes.EVENT_STACKTRACE.getAccessor(lane.getType());
      assertNotNull(stAccessor, "JMC stackTrace accessor missing on datadog.MethodSample");
      for (IItem item : lane) {
        IMCStackTrace st = stAccessor.getMember(item);
        if (st == null) {
          continue;
        }
        for (IMCFrame frame : st.getFrames()) {
          IMCMethod method = frame.getMethod();
          if (method == null || method.getType() == null) {
            continue;
          }
          IMCType type = method.getType();
          String fullName = type.getFullName();
          String methodName = method.getMethodName();
          if (fullName == null || methodName == null) {
            continue;
          }
          if (fullName.startsWith(lambdaProxyPrefix)) {
            sawLambdaProxy = true;
            assertEquals(
                Boolean.TRUE,
                method.isHidden(),
                "JMC IMCMethod.isHidden() must be true for " + fullName + "." + methodName);
            assertEquals(
                Boolean.TRUE,
                type.isHidden(),
                "JMC IMCType.isHidden() must be true for " + fullName);
          } else if (fullName.equals(testClass) && methodName.startsWith("lambda$")) {
            sawLambdaBody = true;
            assertEquals(
                Boolean.FALSE,
                method.isHidden(),
                "JMC IMCMethod.isHidden() must be false for " + fullName + "." + methodName);
            assertEquals(
                Boolean.FALSE,
                type.isHidden(),
                "JMC IMCType.isHidden() must be false for " + fullName);
          }
        }
      }
    }

    assertTrue(sawLambdaProxy, "JMC parser must see at least one $$Lambda proxy frame");
    assertTrue(sawLambdaBody, "JMC parser must see at least one lambda$ body frame");
  }
}
