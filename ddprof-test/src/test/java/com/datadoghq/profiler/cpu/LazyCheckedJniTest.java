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
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicBoolean;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.Timeout;
import org.junit.jupiter.api.io.TempDir;

/** Verifies lazy recording lifecycles in fresh HotSpot JVMs with and without checked JNI. */
@Timeout(120)
public class LazyCheckedJniTest extends AbstractProcessProfilerTest {
  private static final String COUNTERS = "[lazy-lifecycle] Counters ";

  @TempDir Path recordings;

  @BeforeEach
  public void requireEligibleHotSpot() {
    Assumptions.assumeFalse(Platform.isZing() || Platform.isJ9() || Platform.isGraal());
    Assumptions.assumeTrue(Platform.hasJfr(), "JDK without JFR");
  }

  @Test
  public void checkedLazyRecordsAndRestarts() throws Exception {
    verifyLifecycle(true, "lazy");
  }

  @Test
  public void uncheckedLazyRecordsAndRestarts() throws Exception {
    verifyLifecycle(false, "lazy");
  }

  @Test
  public void checkedPreloadRecordsAndRestarts() throws Exception {
    verifyLifecycle(true, "true");
  }

  private void verifyLifecycle(boolean checked, String mode) throws Exception {
    List<String> jvmArgs = new ArrayList<>();
    jvmArgs.add(
        Platform.isJavaVersion(8) ? "-XX:-CreateMinidumpOnCrash" : "-XX:-CreateCoredumpOnCrash");
    jvmArgs.add("-XX:ErrorFile=" + recordings.resolve("hs_err_pid%p.log"));
    if (checked) {
      jvmArgs.add("-Xcheck:jni");
    }
    Path stop = recordings.resolve("stop.jfr");
    Path dump = recordings.resolve("dump.jfr");
    List<String> counters = new ArrayList<>();
    LaunchResult result =
        launch(
            "lazy-lifecycle",
            jvmArgs,
            "start,cpu=1ms,cstack=vm,fjmethodid=" + mode + ",jfr,file=" + stop + "|||" + dump,
            line -> {
              if (line.startsWith(COUNTERS)) {
                counters.add(line.substring(COUNTERS.length()));
              }
              return LineConsumerResult.CONTINUE;
            },
            line -> LineConsumerResult.CONTINUE);
    assertTrue(result.inTime, "child JVM did not finish");
    assertEquals(
        0, result.exitCode, "child JVM failed (checked=" + checked + ", mode=" + mode + ")");
    assertEquals(2, counters.size(), "both sessions must complete a live dump");
    for (int run = 0; run < 2; run++) {
      if (NativeBuildConfig.isDebug() && "lazy".equals(mode)) {
        String[] values = counters.get(run).split(" ");
        assertEquals(3, values.length, "expected offset, pins and lazy resolutions");
        for (String value : values) {
          assertTrue(Long.parseLong(value) > 0, "missing lazy activity: " + counters.get(run));
        }
      }
      String workload = "com.datadoghq.profiler.generated.LifecycleProbe" + run;
      assertWorkloadSample(dump.resolveSibling(dump.getFileName().toString() + run), workload);
      assertWorkloadSample(stop.resolveSibling(stop.getFileName().toString() + run), workload);
    }
  }

  private static void assertWorkloadSample(Path recording, String workload) throws Exception {
    AtomicBoolean found = new AtomicBoolean();
    JfrEvents.forEach(
        recording,
        "datadog.ExecutionSample"::equals,
        event -> {
          assertTrue(event.has("stackTrace"), "execution sample lacks a stack trace");
          for (JfrFrame frame : event.getStackTrace().frames()) {
            if (workload.equals(frame.className()) && "spin".equals(frame.methodName())) {
              found.set(true);
            }
          }
        });
    assertTrue(found.get(), "no sample for " + workload + ".spin in " + recording);
  }
}
