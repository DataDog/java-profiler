/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.referencechains;

import static com.datadoghq.profiler.referencechains.ReferenceChainAssertions.LEAK_TAG_BASE;
import static com.datadoghq.profiler.referencechains.ReferenceChainAssertions.LEAK_TAG_POOL_SIZE;
import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;
import static org.junit.jupiter.api.Assertions.fail;
import static org.junit.jupiter.api.Assumptions.assumeFalse;
import static org.junit.jupiter.api.Assumptions.assumeTrue;

import com.datadoghq.profiler.AbstractProcessProfilerTest;
import com.datadoghq.profiler.Platform;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Deque;
import java.util.List;
import java.util.Map;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicReference;
import org.junit.jupiter.api.Tag;
import org.junit.jupiter.api.Test;

/**
 * End-to-end coverage of the leak-tag correlation use case in a genuinely separate child JVM (same
 * rationale as {@code ExternalProcessReferenceChainTest}'s own class comment - the one-shot
 * root-seeded BFS walk is a per-process resource): a growing static-collection leak amid ephemeral
 * stack-local noise and a large live filler graph must be reported as a {@code
 * datadog.ReferenceChain} whose {@code targetTag} is in the leak-tag pool's range AND matches a
 * {@code datadog.HeapLiveObject}'s {@code leakTag}. See {@link LeakTagCorrelationScenario}'s own
 * header for what each ingredient reproduces.
 *
 * <p><b>Diagnostics on failure:</b> unlike the pod-debugging loop this scenario exists to replace,
 * the child's {@code TEST_LOG} stream (queue depths, batch sizes, interception counts - the same
 * evidence collected off a live pod's logs) arrives on this process's stdout consumer. A failing
 * run embeds a filtered tail of it in the assertion message, so the failure mode is diagnosable
 * without redeploying anything.
 */
@Tag("slow")
public class LeakTagCorrelationReferenceChainTest extends AbstractProcessProfilerTest {

  // Mirrored from referenceChains.h (LEAK_TAG_BASE/LEAK_TAG_POOL_SIZE) - the contract under
  // test, asserted against the runtime event values the child reports.
  private static final long LEAK_TAG_BASE = 0x40000000L;
  private static final long LEAK_TAG_POOL_SIZE = 256;

  @Test
  void shouldCorrelateLeakChainTargetTagWithLiveObjectLeakTag() throws Exception {
    assertCorrelationFound("pausetarget=60000");
  }

  /**
   * The pod-regime variant: the same scenario under a pod-like tight pass window (pausetarget in
   * single-digit ms, as on the production-like pod whose expand window was ~10ms against a 14-41ms
   * GetObjectsWithTags floor at a 242k-entry tag map, ev-leaktag-onpod-round4). Full correlation
   * cannot be the pass criterion at this window width: the trend gates were tuned for the loose
   * window's crawl/GC interleaving, and under tight windows the leak klass's real-fold trend can
   * flip within a single run - the same knife-edge the pod itself lives on (chains arrive via the
   * plain crawl path while pool tagging/interception loses the race; observed:
   * [correlation-tag-out-of-pool] with zero interceptions). What CAN be asserted deterministically
   * is the machinery this window exists to exercise: the leak-accumulation rotation must engage and
   * select FRONTIER-state (un-expanded backlog) holders - the round-4 fix whose absence made that
   * tier select zero on the pod while holding 51k known parent candidates. GetObjectsWithTags batch
   * control is covered unit-level (gotwWindowNs() widening): a real child JVM's ~100k-entry tag map
   * keeps the per-call floor under the nominal window, so the widening regime cannot be reproduced
   * end-to-end locally.
   */
  @Test
  void shouldRotateFrontierLeakHoldersUnderPodLikeTightWindows() throws Exception {
    assertCorrelationFound("pausetarget=10", /* requireFrontierRotation= */ true);
  }

  /**
   * Drives the leak-correlation child JVM and asserts the correlated chain, with the
   * referencechains pausetarget given by {@code pauseTargetOption} (everything else held fixed
   * across the two callers so the variant differs in exactly the pass-window regime).
   */
  private void assertCorrelationFound(String pauseTargetOption) throws Exception {
    assertCorrelationFound(pauseTargetOption, /* requireFrontierRotation= */ false);
  }

  /**
   * Drives the leak-correlation child JVM and asserts the correlated chain, with the
   * referencechains pausetarget given by {@code pauseTargetOption} (everything else held fixed
   * across the two callers so the variant differs in exactly the pass-window regime). With {@code
   * requireFrontierRotation} (the tight-window pod-regime variant), FRONTIER-state rotation
   * selection is additionally asserted, and the pod regime's legitimate partial outcomes
   * (not-found, tag-out-of-pool) are accepted instead of failed - but only if the child logged at
   * least one leak-tag interception/correlation or chain-reconstruction attempt.
   */
  private void assertCorrelationFound(String pauseTargetOption, boolean requireFrontierRotation)
      throws Exception {
    assumeFalse(Platform.isJavaVersion(8));
    assumeFalse(Platform.isJ9());
    assumeFalse(Platform.isZing());
    if (requireFrontierRotation) {
      // The FRONTIER-rotation signal is a level-2 TEST_LOG line (referenceChainWalk.cpp,
      // collectLeakAccumulationCandidatesForRotation) - compiled out without -DDEBUG
      // (debug/asan/tsan only) and silent unless DD_PROFILING_REFERENCE_CHAINS_DEBUG=2.
      assumeTrue(
          ReferenceChainAssertions.isDebugInstrumentedBuild(),
          "FRONTIER-rotation assertion needs the reference-chains TEST_LOG stream, only "
              + "compiled into DEBUG-instrumented builds (debug/asan/tsan)");
    }

    Path scratchDumpPath = Files.createTempFile("referencechains-correlation-", ".jfr");
    Files.deleteIfExists(scratchDumpPath);
    Path continuousJfrPath =
        Files.createTempFile("referencechains-correlation-continuous-", ".jfr");
    // Rolling tail of the child's TEST_LOG stream for failure diagnostics - bounded so a
    // long run cannot grow this without limit.
    Deque<String> testLogTail = new ArrayDeque<>();
    AtomicBoolean frontierRotationSeen = new AtomicBoolean(false);
    // Hard evidence for the tight variant's escape hatch: at least one leak-tag interception /
    // correlation or chain-reconstruction attempt happened in the child. Set while lines stream
    // in (not scanned from testLogTail, whose evict-oldest cap can drop early lines).
    AtomicBoolean correlationActivitySeen = new AtomicBoolean(false);
    try {
      // Same raised budget as ExternalProcessReferenceChainTest's own scenarios: a genuinely
      // fresh, cold external JVM's reachable graph is far larger than the in-process tests',
      // and this scenario adds ~100k filler objects on top. The pausetarget varies by caller.
      // memory=64:l:1.0 - the explicit liveness-sample ratio is load-bearing: without it the
      // default is 10% and LivenessTracker::track() drops 90% of tracked instances
      // probabilistically. This scenario's leak cohort is only tens of 1MB chunks, so the
      // default makes the (klass, tid) population a per-run Bernoulli lottery - observed live
      // as the intermittent "tagLeakInstances ZERO" runs where zero chunks survived the filter
      // (passing runs' stable "tagged=5" is exactly the ~10% tail of ~50 chunks). 1.0 removes that
      // liveness subsampling step. The allocation sampler and tracking table can still miss
      // individual chunks; the test needs a match for one tracked chunk.
      String startCommand =
          "start,memory=64:l:1.0,generations=true,"
              + "referencechains=true:hops=64:budget=200000:ttl=120000:framecap=2000000:"
              + pauseTargetOption
              + ",jfr,file="
              + continuousJfrPath.toAbsolutePath();
      String packedCommand = startCommand + "|||" + scratchDumpPath.toAbsolutePath();

      List<String> jvmArgs =
          Collections.singletonList(
              "-Dddprof_test.config=" + ReferenceChainAssertions.requiredTestConfig());

      AtomicReference<String> resultLine = new AtomicReference<>();
      // Level 2 is required for the FRONTIER-selection TEST_LOG line (rcDebugLevel.h); the
      // loose variant keeps the default (silent) level.
      Map<String, String> childEnv =
          requireFrontierRotation
              ? Collections.singletonMap("DD_PROFILING_REFERENCE_CHAINS_DEBUG", "2")
              : Collections.<String, String>emptyMap();
      LaunchResult result =
          launch(
              requireFrontierRotation ? "leak-correlation-tight" : "leak-correlation",
              jvmArgs,
              packedCommand,
              childEnv,
              // The scenario's own round loop (up to 25 rounds plus a 5-attempt grace period,
              // ~40-60s observed) on top of a cold external JVM's startup/classloading cost and
              // this scenario's larger graph - same margin logic as the existing scenarios. The
              // stale-owner check after a debug-build correlation adds up to ~10s.
              childTimeoutSeconds(150),
              line -> {
                if (line.startsWith(LeakTagCorrelationScenario.FOUND_MARKER)
                    || line.equals(LeakTagCorrelationScenario.NOT_FOUND_MARKER)
                    || line.startsWith(LeakTagCorrelationScenario.TAG_OUT_OF_POOL_MARKER)
                    || line.startsWith(LeakTagCorrelationScenario.NO_LIVE_OBJECT_MARKER)
                    || line.startsWith(LeakTagCorrelationScenario.TRANSIENT_CHAIN_MARKER)
                    || line.startsWith(LeakTagCorrelationScenario.NOISE_CHAIN_MARKER)) {
                  resultLine.set(line);
                }
                if (line.startsWith("[TEST::INFO]")) {
                  boolean acknowledgeRotation =
                      requireFrontierRotation
                          && line.contains("collectLeakAccumulationCandidatesForRotation selected")
                          && line.contains("state=FRONTIER")
                          && frontierRotationSeen.compareAndSet(false, true);
                  if (line.contains("leak-tag intercepted:") // heapReferenceCallback interception
                      || line.contains(
                          "correlateAdmittedLeakTag frontier_tag=") // admitted correlation
                      || line.contains("buildChainEvent target_tag=") // chain reconstructed
                      || line.contains("reconstructChain")) { // reconstruction attempted, failed
                    correlationActivitySeen.set(true);
                  }
                  // The reader thread can still be running after a join timeout, so every access
                  // to the tail is synchronized (diagnostics() reads a snapshot).
                  synchronized (testLogTail) {
                    testLogTail.addLast(line);
                    while (testLogTail.size() > 2000) {
                      testLogTail.removeFirst();
                    }
                  }
                  if (acknowledgeRotation) {
                    return LineConsumerResult.STOP;
                  }
                }
                return LineConsumerResult.CONTINUE;
              },
              null);

      assertTrue(result.inTime, "Child process did not exit within the wait timeout");
      assertEquals(0, result.exitCode, "Child process exited with a non-zero code");
      assertNotNull(
          resultLine.get(),
          "Child process never printed a recognizable result marker"
              + " on stdout"
              + diagnostics(testLogTail));
      String line = resultLine.get();
      if (requireFrontierRotation) {
        assertTrue(
            frontierRotationSeen.get(),
            "leak-accumulation rotation never selected a FRONTIER-state (un-expanded) "
                + "holder under the pod-like tight window - the round-4 regression this "
                + "variant exists to catch (tier dead: zero selections) would look exactly "
                + "like this"
                + diagnostics(testLogTail));
      }
      if (line.startsWith(LeakTagCorrelationScenario.FOUND_MARKER)) {
        long targetTag =
            Long.parseLong(line.substring(LeakTagCorrelationScenario.FOUND_MARKER.length()).trim());
        assertTrue(
            targetTag >= LEAK_TAG_BASE && targetTag < LEAK_TAG_BASE + LEAK_TAG_POOL_SIZE,
            "Reported targetTag "
                + targetTag
                + " is outside the leak-tag pool range ["
                + LEAK_TAG_BASE
                + ", "
                + (LEAK_TAG_BASE + LEAK_TAG_POOL_SIZE)
                + ")");
        return;
      }
      if (requireFrontierRotation
          && (line.equals(LeakTagCorrelationScenario.NOT_FOUND_MARKER)
              || line.startsWith(LeakTagCorrelationScenario.TAG_OUT_OF_POOL_MARKER))) {
        // The pod regime legitimately produces these without full correlation completing. The
        // escape hatch is NOT a blanket pass: the correlation machinery must have run at least
        // once, so a fully broken path (tagging never firing, interception always dropping, no
        // chain ever reconstructed) still fails here.
        assertTrue(
            correlationActivitySeen.get(),
            "Tight-window outcome "
                + line
                + " accepted by the pod-regime escape hatch, but "
                + "the child logged no leak-tag interception/correlation and no chain "
                + "reconstruction attempt - the correlation path is broken outright, not "
                + "losing the pod-regime race"
                + diagnostics(testLogTail));
        return;
      }
      fail("Leak-tag correlation did not succeed: " + line + diagnostics(testLogTail));
    } finally {
      Files.deleteIfExists(scratchDumpPath);
      Files.deleteIfExists(continuousJfrPath);
    }
  }

  /**
   * A filtered summary of the child's TEST_LOG stream for failure messages: the last few pass
   * summaries (queue depths are the first thing to check on any crawl stall), the gotw batch-size
   * trace (batch control regressions), and any leak-tag interception or correlation lines. Capped
   * so the message stays readable.
   */
  private static String diagnostics(Deque<String> testLogTailRef) {
    List<String> testLogTail;
    synchronized (testLogTailRef) {
      testLogTail = new ArrayList<>(testLogTailRef);
    }
    if (testLogTail.isEmpty()) {
      return "\n(no TEST_LOG output captured - non-debug build or no reference-chain passes ran)";
    }
    List<String> runPassDone = new ArrayList<>();
    List<String> gotw = new ArrayList<>();
    List<String> leakTagLines = new ArrayList<>();
    for (String s : testLogTail) {
      if (s.contains("runPass done:")) {
        runPassDone.add(s);
      } else if (s.contains("expandFrontier gotw")) {
        gotw.add(s);
      } else if (s.contains("intercepted")
          || s.contains("correlateAdmittedLeakTag")
          || s.contains("recordDiscoveredInstance")
          || s.contains("auto-mark")
          || s.contains("rotation_candidates")
          || s.contains("collectLeakAccumulationCandidatesForRotation selected")
          || s.contains("buildChainEvent target_tag=")
          || s.contains("reconstructChain")) {
        leakTagLines.add(s);
      }
    }
    StringBuilder sb = new StringBuilder("\n--- child diagnostics (filtered TEST_LOG) ---");
    appendLast(sb, "runPass done", runPassDone, 5);
    appendLast(sb, "gotw", gotw, 5);
    appendLast(sb, "leak-tag activity", leakTagLines, 20);
    return sb.toString();
  }

  private static void appendLast(StringBuilder sb, String label, List<String> lines, int max) {
    sb.append("\n")
        .append(label)
        .append(" (last ")
        .append(max)
        .append(" of ")
        .append(lines.size())
        .append("):");
    int from = Math.max(0, lines.size() - max);
    for (int i = from; i < lines.size(); i++) {
      sb.append("\n  ").append(lines.get(i));
    }
  }
}
