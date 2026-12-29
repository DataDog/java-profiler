/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpu;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.datadoghq.profiler.AbstractProcessProfilerTest;
import com.datadoghq.profiler.JfrEvents;
import com.datadoghq.profiler.JfrFrame;
import com.datadoghq.profiler.NativeBuildConfig;
import com.datadoghq.profiler.Platform;
import com.datadoghq.profiler.SpinClasses;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.jar.Attributes;
import java.util.jar.JarOutputStream;
import java.util.jar.Manifest;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.Timeout;
import org.junit.jupiter.api.io.TempDir;

/** Verifies that checked JNI preserves lazy frame identity across class redefinition. */
@Timeout(120)
public class LazyCheckedRedefinitionTest extends AbstractProcessProfilerTest {
  private static final String COUNTERS = "[lazy-redefine] Counters ";
  private static final String PROBE = "com.datadoghq.profiler.generated.CheckedRedefinitionProbe";

  @TempDir Path recordings;

  @Test
  public void checkedRedefinitionPreservesFrameIdentity() throws Exception {
    Assumptions.assumeFalse(Platform.isZing() || Platform.isJ9() || Platform.isGraal());
    Assumptions.assumeTrue(Platform.hasJfr(), "JDK without JFR");
    Path before = recordings.resolve("before.jfr");
    Path after = recordings.resolve("after.jfr");
    List<String> observations = new ArrayList<>();
    LaunchResult result =
        launch(
            "lazy-redefine",
            Arrays.asList(
                "-Xcheck:jni",
                Platform.isJavaVersion(8)
                    ? "-XX:-CreateMinidumpOnCrash"
                    : "-XX:-CreateCoredumpOnCrash",
                "-XX:ErrorFile=" + recordings.resolve("hs_err_pid%p.log"),
                "-javaagent:" + createAgentJar()),
            "start,cpu=1ms,cstack=vm,fjmethodid=lazy,jfr,file=" + after + "|||" + before,
            Collections.emptyMap(),
            childTimeoutSeconds(30),
            line -> {
              if (line.startsWith("[lazy-redefine]")) {
                observations.add(line);
              }
              return LineConsumerResult.CONTINUE;
            },
            null);
    assertTrue(result.inTime, "checked redefinition child did not finish");
    assertEquals(0, result.exitCode, "checked redefinition child failed");
    assertEquals(4, observations.size(), "expected rejection and three recording phases");
    assertEquals("[lazy-redefine] Rejected malformed class file", observations.get(0));
    if (NativeBuildConfig.isDebug()) {
      long[] rejected = readCounters(observations.get(1));
      long[] stale = readCounters(observations.get(2));
      long[] done = readCounters(observations.get(3));
      assertEquals(1, rejected[1], "rejected operation did not reach the redefinition hook");
      assertEquals(rejected[1] + 1, stale[1], "successful redefinition was not marked");
      assertEquals(0, rejected[2], "a rejected operation must not invalidate raw frames");
      assertTrue(stale[2] > 0, "no queued pre-redefinition raw frame was refused");
      assertEquals(stale[2], done[2], "post-change frames must not be refused as stale raw frames");
    }
    assertSpinLines(before, SpinClasses.FIRST_SPIN_LINE);
    assertSpinLines(after, SpinClasses.REDEFINED_SPIN_LINE);
  }

  /** The startup agent avoids self-attach and uses the test classpath for its implementation. */
  private Path createAgentJar() throws Exception {
    Path jar = recordings.resolve("redefine-agent.jar");
    Manifest manifest = new Manifest();
    Attributes attributes = manifest.getMainAttributes();
    attributes.put(Attributes.Name.MANIFEST_VERSION, "1.0");
    attributes.putValue("Premain-Class", RetransformAgent.class.getName());
    attributes.putValue("Can-Redefine-Classes", "true");
    try (JarOutputStream ignored = new JarOutputStream(Files.newOutputStream(jar), manifest)) {
      // Only the manifest is needed: the agent class is on the child classpath.
    }
    return jar;
  }

  private static long[] readCounters(String observation) {
    assertTrue(observation.startsWith(COUNTERS), "missing counters: " + observation);
    String[] fields = observation.substring(COUNTERS.length()).split(" ");
    assertEquals(3, fields.length, "expected trace-ID offset, marks and refused raw frames");
    long[] values = Arrays.stream(fields).mapToLong(Long::parseLong).toArray();
    assertTrue(values[0] > 0, "lazy mode was not active: " + observation);
    return values;
  }

  /** Requires a named spin frame and rejects any such frame with lines from the wrong version. */
  private static void assertSpinLines(Path recording, int firstLine) throws Exception {
    AtomicInteger found = new AtomicInteger();
    JfrEvents.forEach(
        recording,
        "datadog.ExecutionSample"::equals,
        event -> {
          assertTrue(event.has("stackTrace"), "execution sample lacks a stack trace");
          for (JfrFrame frame : event.getStackTrace().frames()) {
            if (PROBE.equals(frame.className()) && "spin".equals(frame.methodName())) {
              int line = frame.lineNumber();
              assertTrue(
                  line >= firstLine && line <= firstLine + 2, "unexpected spin line: " + line);
              found.incrementAndGet();
            }
          }
        });
    assertTrue(found.get() > 0, "no named spin samples in " + recording);
  }
}
