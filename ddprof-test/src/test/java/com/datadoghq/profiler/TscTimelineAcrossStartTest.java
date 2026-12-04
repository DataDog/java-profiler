/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Collections;
import java.util.concurrent.atomic.AtomicReference;
import org.junit.jupiter.api.Test;

/**
 * Ticks read before the profiler starts and ticks read after it must come from one clock. A tracer
 * opens task segments as soon as the library is loaded, and the segments that straddle the start
 * would otherwise end before they begin.
 */
public class TscTimelineAcrossStartTest extends AbstractProcessProfilerTest {
  private static final long MAX_GAP_SECONDS = 60;

  @Test
  void ticksReadBeforeStartShareTheClockOfTicksReadAfter() throws Exception {
    Path jfr = Files.createTempFile("tsc-timeline", ".jfr");
    try {
      AtomicReference<String> ticksLine = new AtomicReference<>();
      LaunchResult result =
          launch(
              "ticks-across-start",
              Collections.emptyList(),
              "start,jfr,file=" + jfr.toAbsolutePath(),
              line -> {
                if (line.startsWith("TICKS ")) {
                  ticksLine.set(line);
                }
                return LineConsumerResult.CONTINUE;
              },
              line -> LineConsumerResult.CONTINUE);
      assertTrue(result.inTime, "forked JVM did not exit in time");
      assertEquals(0, result.exitCode, "forked JVM exited with a non-zero code");
      assertNotNull(ticksLine.get(), "the forked JVM printed no TICKS line");

      String[] fields = ticksLine.get().split(" ");
      long before = Long.parseLong(fields[1]);
      long after = Long.parseLong(fields[2]);
      long frequency = Long.parseLong(fields[3]);
      assertTrue(after >= before, "ticks went backwards across start: " + ticksLine.get());
      assertTrue(
          after - before < MAX_GAP_SECONDS * frequency,
          "ticks read before and after start are on different clocks: " + ticksLine.get());
    } finally {
      Files.deleteIfExists(jfr);
    }
  }
}
