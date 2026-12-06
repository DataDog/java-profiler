/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.lang.reflect.Method;
import java.lang.reflect.Modifier;
import java.util.Arrays;
import java.util.HashSet;
import java.util.Set;
import org.junit.jupiter.api.Test;

/** Locks the supported public boundary and package-scoped producer hooks. */
public class JavaProfilerApiSurfaceTest {
  @Test
  public void nativeMemSeamsAreNotPublicApi() throws Exception {
    for (String name : new String[] {"describeNativeMemCategories0", "getNativeMemLive0"}) {
      Method m = JavaProfiler.class.getDeclaredMethod(name);
      assertFalse(
          Modifier.isPublic(m.getModifiers()),
          name + " is a test seam; tests reach it via NativeMemTestHooks");
    }
  }

  @Test
  public void taskBlockApiIsPublicButInternalHooksRemainPackageScoped() throws Exception {
    Method parkEnter = JavaProfiler.class.getDeclaredMethod("parkEnter");
    assertNotPublic(parkEnter);
    assertEquals(boolean.class, parkEnter.getReturnType());
    assertNotPublic(JavaProfiler.class.getDeclaredMethod("parkExit", long.class, long.class));
    Method virtualParkExit =
        JavaProfiler.class.getDeclaredMethod("virtualParkExit", long.class, long.class, long.class);
    assertNotPublic(virtualParkExit);
    assertEquals(boolean.class, virtualParkExit.getReturnType());
    assertNotPublic(JavaProfiler.class.getDeclaredMethod("blockEnter", int.class));
    assertNotPublic(
        JavaProfiler.class.getDeclaredMethod("blockExit", long.class, long.class, long.class));
    assertTrue(
        Modifier.isPublic(JavaProfiler.class.getDeclaredMethod("beginTaskBlock").getModifiers()));
    assertTrue(
        Modifier.isPublic(
            JavaProfiler.class
                .getDeclaredMethod("endTaskBlock", long.class, long.class, long.class)
                .getModifiers()));
  }

  @Test
  public void cpaHooksAreNotPublicApi() throws Exception {
    Method[] hooks = {
      JavaProfiler.class.getDeclaredMethod("setCurrentTaskId", int.class),
      JavaProfiler.class.getDeclaredMethod("suspendActiveRoot"),
      JavaProfiler.class.getDeclaredMethod("resumeActiveRoot"),
      JavaProfiler.class.getDeclaredMethod(
          "recordLogicalTask",
          long.class,
          long.class,
          int.class,
          String.class,
          String.class,
          long.class,
          long.class,
          long.class,
          byte.class),
      JavaProfiler.class.getDeclaredMethod(
          "recordLogicalEdge", long.class, int.class, int.class, byte.class),
      JavaProfiler.class.getDeclaredMethod(
          "recordLogicalEdge", long.class, int.class, int.class, byte.class, long.class),
      JavaProfiler.class.getDeclaredMethod(
          "recordLogicalEdgeByCompleter", long.class, int.class, int.class, byte.class)
    };
    for (Method hook : hooks) {
      assertFalse(
          Modifier.isPublic(hook.getModifiers()),
          hook.getName() + " is reached by tracers through a bridge class, not public API");
    }
  }

  // State-mutating hooks into the process-wide profiler singleton: reachable from tests only
  // through the test-source bridge ReferenceChainTestHooks, never from application code.
  private static final Set<String> REFERENCE_CHAIN_TEST_SEAMS =
      new HashSet<>(
          Arrays.asList(
              "getTid",
              "setGcGenerationsEnabled0",
              "seedKlassPopulationSample0",
              "seedTidTrendSample0",
              "setKlassPopulationRepresentativeForTest0",
              "resetKlassPopulationForTest0",
              "selectLeakCandidateKlassIds0",
              "tagAsReferenceChainRoot0",
              "runReferenceChainPass0",
              "pollReferenceChainTargets0",
              "drainReferenceChainEventCount0",
              "resetReferenceChainSearchForTest0",
              "getReferenceChainPendingPositionForTest0",
              "getReferenceChainPendingSizeForTest0",
              "getReferenceChainFrontierStateForTest0",
              "getReferenceChainResolvedTargetTagForTest0",
              "heapFloorRecordForTest0",
              "setMaxHeapBytesForTest0",
              "setHeapFloorRecordingForTest0",
              "heapFloorResetForTest0",
              "heapFloorRisingForTest0",
              "shouldRunPassForTest0",
              "referenceChainPassesRunForTest0",
              "backdateLeakSignalActivationForTest0",
              "setLeakSignalActivatedNsForTest0",
              "secondsToOOMForTest0",
              "urgentLatchedForTest0",
              "isUrgentForTest0",
              "setReferenceChainPassSpacingForTest0",
              "setReferenceChainRootEnumStateForTest0",
              "shouldRunRootEnumForTest0",
              "rootEnumIntervalFloorNsForTest0",
              "referenceChainGcFinishEpochForTest0",
              "setReferenceChainCanaryStateForTest0",
              "forceRunningReferenceChainSearchForTest0"));

  @Test
  public void referenceChainTestSeamsAreNotPublicApi() {
    Set<String> found = new HashSet<>();
    for (Method m : JavaProfiler.class.getDeclaredMethods()) {
      if (REFERENCE_CHAIN_TEST_SEAMS.contains(m.getName())) {
        found.add(m.getName());
        assertFalse(
            Modifier.isPublic(m.getModifiers()),
            m.getName()
                + " is a state-mutating test seam and must stay non-public; "
                + "tests reach it via ReferenceChainTestHooks");
      }
    }
    assertEquals(
        REFERENCE_CHAIN_TEST_SEAMS,
        found,
        "every listed reference-chain test seam must still exist on JavaProfiler");
  }

  @Test
  public void monitorWaitOwnershipIsExplicitPublicApi() throws Exception {
    assertTrue(
        Modifier.isPublic(
            JavaProfiler.class
                .getDeclaredMethod("getInstance", String.class, String.class, boolean.class)
                .getModifiers()));
    assertTrue(
        Modifier.isPublic(
            JavaProfiler.class.getDeclaredMethod("isMonitorWaitEventsDelegated").getModifiers()));
  }

  // Wall-clock test seams: reachable from tests only through the test-source bridge
  // JavaProfilerTestSupport, never from application code.
  private static final Set<String> WALL_CLOCK_TEST_SEAMS =
      new HashSet<>(
          Arrays.asList(
              "setForceWallStartFailureForTest0",
              "isForceWallStartFailureArmedForTest0",
              "isThreadRegistryActiveForTest0"));

  @Test
  public void wallClockTestSeamsAreNotPublicApi() {
    Set<String> found = new HashSet<>();
    for (Method m : JavaProfiler.class.getDeclaredMethods()) {
      if (WALL_CLOCK_TEST_SEAMS.contains(m.getName())) {
        found.add(m.getName());
        assertFalse(
            Modifier.isPublic(m.getModifiers()),
            m.getName()
                + " is a wall-clock test seam and must stay non-public; "
                + "tests reach it via JavaProfilerTestSupport");
      }
    }
    assertEquals(
        WALL_CLOCK_TEST_SEAMS,
        found,
        "every listed wall-clock test seam must still exist on JavaProfiler");
  }

  private static void assertNotPublic(Method method) {
    assertFalse(
        Modifier.isPublic(method.getModifiers()),
        method.getName() + " is an internal instrumentation hook");
  }
}
