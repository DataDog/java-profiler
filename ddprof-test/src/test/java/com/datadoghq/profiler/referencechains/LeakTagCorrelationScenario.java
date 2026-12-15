/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.referencechains;

import com.datadoghq.profiler.JavaProfiler;
import com.datadoghq.profiler.ReferenceChainTestHooks;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.TimeUnit;
import org.openjdk.jmc.common.IMCType;
import org.openjdk.jmc.common.item.IItem;
import org.openjdk.jmc.common.item.IItemCollection;
import org.openjdk.jmc.common.item.IItemIterable;
import org.openjdk.jmc.common.item.IMemberAccessor;
import org.openjdk.jmc.common.item.IType;
import org.openjdk.jmc.flightrecorder.JfrLoaderToolkit;

/**
 * The "leak-tag correlation" use case, run inside a genuinely separate child JVM by {@code
 * ExternalLauncher}'s {@code leak-correlation} mode: a growing static-field collection leak,
 * coexisting with (a) concurrent, ephemeral, stack-local allocations of another class and (b) a
 * large live object graph, must end up reported as a {@code datadog.ReferenceChain} event whose
 * {@code targetTag} is a leak-tag-pool tag, matching a {@code datadog.HeapLiveObject} event's
 * {@code leakTag} for the same object - the chain-to-live-heap-sample correlation the whole
 * leak-tag pool exists to provide.
 *
 * <p>Each ingredient exists to reproduce, in miniature, a condition that only showed against real
 * large deployments before this scenario existed (all observed live on a production-like pod, each
 * escaping every earlier local test):
 *
 * <ul>
 *   <li><b>Scale</b> ({@link #FILLER}): ~100k live filler objects grow the JVMTI tag map enough
 *       that {@code GetObjectsWithTags} has a real per-call cost floor, the BFS frontier/backlog
 *       has real depth, and per-pass deadlines actually bind - the regime where batch-size control,
 *       fair-share queue drain, and rotation starvation bugs live. Built (like the leak itself)
 *       BEFORE the profiler starts, per {@code LeakingCacheScenario}'s own comment: the one-shot
 *       root-seeded walk fires ~1s after start and must never catch the fixture half-built.
 *   <li><b>Noise</b> ({@link NoisePayload} on the noise thread): short-lived allocations held only
 *       by a live thread's stack frame during that same one-shot walk - admitted as {@code
 *       stack_local}-rooted depth-1 frontier entries, exactly the transient-root noise shape the
 *       discovered-chain gate exists to suppress. The scenario asserts no such chain is ever
 *       emitted; a regression in the gate emits one and fails this scenario with {@link
 *       #TRANSIENT_CHAIN_MARKER}.
 *   <li><b>Correlation</b> (the actual acceptance signal): a leaked {@code byte[]} chunk's chain
 *       must carry a {@code targetTag} in the leak-tag pool's range - mirrored here from {@code
 *       LEAK_TAG_BASE}/{@code LEAK_TAG_POOL_SIZE} (referenceChains.h) - and at least one {@code
 *       datadog.HeapLiveObject} event for a {@code byte[]} must carry the same value in {@code
 *       leakTag}.
 * </ul>
 *
 * <p>Same separate-process rationale as {@code LeakingCacheScenario}'s own class comment (the
 * one-shot root-seeded walk is a per-process resource), and same seed-before-start and debug-seam
 * patterns as {@code StaticFieldGrowingCollectionScenario}.
 */
public final class LeakTagCorrelationScenario {
  private LeakTagCorrelationScenario() {}

  /**
   * The leak: a static collection appended to for the process's whole life - the canonical
   * unmaintained-singleton retention shape, deliberately a GROWING ArrayList: an ArrayList's
   * backing {@code elementData} array is REPLACED on growth, and an EXPANDED frontier node's
   * children set is frozen at expansion time, so discovering contents added after a resize is the
   * hard production case this scenario must prove works - the live holder's re-walk has to admit
   * each new backing array, and only then can its new chunks be admitted and leak-tag intercepted.
   * (An earlier fixed-array version sidestepped that requirement and still failed, which is what
   * exposed the rotation starvation this fixture now encodes.)
   */
  static final List<byte[]> LEAK_SINK = new ArrayList<>();

  /**
   * Scale ingredient: a static tree of plain objects, unreachable from anywhere but this field -
   * exists only to give the frontier/backlog and the JVMTI tag map real depth.
   */
  static final Object[][] FILLER = new Object[1500][];

  // Arbitrary, scenario-chosen klass ids - see LeakingCacheScenario.CACHED_PAYLOAD_TEST_KLASS_ID's
  // own comment; distinct from the other scenarios' ids (987301/987302) since all may run in the
  // same suite, each in its own separate child JVM.
  private static final int LEAK_KLASS_ID = 987303;
  private static final int NOISE_KLASS_ID = 987304;

  // See LeakingCacheScenario.SEED_EPOCHS_FOR_HYSTERESIS's own comment for the full derivation.
  private static final int SEED_EPOCHS_FOR_HYSTERESIS = 15;

  private static final int SEED_CHUNKS = 10;

  /**
   * Growth schedule of run()'s 25-round loop (load-bearing, see the loop's own comment): the leak
   * grows by {@link #CHUNKS_PER_GROWTH_ROUND} chunks in each of rounds 1..GROWTH_ROUNDS, and only
   * by one chunk every {@link #QUIET_TOP_UP_EVERY}th round after that. Invariants:
   *
   * <ul>
   *   <li>Total leak = SEED_CHUNKS + GROWTH_ROUNDS * CHUNKS_PER_GROWTH_ROUND + (25 - GROWTH_ROUNDS)
   *       / QUIET_TOP_UP_EVERY = 10 + 20 + 3 = 33 chunks, below the 35 of the earlier
   *       one-chunk-every-round schedule - a smaller working set, never a larger one.
   *   <li>Every {@link #LEAK_SINK} backing-array replacement (capacity 10 -> 15 -> 22 -> 33 at
   *       sizes 11/16/23) happens inside the growth rounds, i.e. after the first-pass wait (so the
   *       resize case LEAK_SINK exists for is still exercised) and before the tail; the tail
   *       top-ups fill size 31..33 within the final capacity 33, so the tail never replaces
   *       elementData again.
   *   <li>The growth rounds alone span 10 GC epochs (one System.gc() per round), i.e.
   *       KLASS_POPULATION_MIN_FILL_FOR_TREND ring samples of real growth; the tail top-ups keep a
   *       fresh surviving-age cohort arriving so the real fold's trend does not go flat, and debug
   *       builds additionally push one seeded rising epoch every round.
   * </ul>
   */
  private static final int GROWTH_ROUNDS = 10;

  private static final int CHUNKS_PER_GROWTH_ROUND = 2;

  private static final int QUIET_TOP_UP_EVERY = 5;

  /**
   * Per-round trend-maintenance epoch counter (debug builds only), same pattern as
   * StaticFieldGrowingCollectionScenario: a one-shot seeded ramp ages out of LivenessTracker's
   * hysteresis once enough real fold samples interleave (observed live: the byte[] candidate
   * dropped right after the first leak-tag interceptions), so each round pushes one fresh rising
   * epoch to keep the candidates alive.
   */
  private static int hysteresisEpoch = 0;

  private static void addChunk() {
    LEAK_SINK.add(new byte[CHUNK_BYTES]);
  }

  // Mirrored from referenceChains.h (LEAK_TAG_BASE/LEAK_TAG_POOL_SIZE): the pool range a
  // correlated chain's targetTag must fall into, and the range a matching HeapLiveObject's
  // leakTag must fall into. This is the contract under test, asserted against runtime
  // event values - not constants compared to constants.
  private static final long LEAK_TAG_BASE = 0x40000000L;
  private static final long LEAK_TAG_POOL_SIZE = 256;

  /**
   * Transient handoff channel for the noise representative - deliberately a local of {@code run()}
   * (captured by the noise thread's lambda), NOT a static field: any static field holding a {@link
   * NoisePayload} would make that instance genuinely, durably static-retained, and the profiler
   * would be RIGHT to emit a static-rooted chain for it - the scenario's very first run correctly
   * reported {@code NoisePayload@depth0:static_field}. After the handoff the only JVM-heap
   * reference to the representative is the noise thread's live frame, exactly the transient-rooted
   * retention this class exercises.
   */
  private static final class NoiseHandoff {
    volatile NoisePayload representative;
    // The noise thread's own profiler tid, published alongside the payload so the seeding below
    // can qualify exactly that thread (the per-(klass, tid) gate matches the tid that actually
    // allocated the noise instances).
    volatile int tid;

    void publish(NoisePayload payload, int tid) {
      // tid FIRST (volatile ordering): a caller that sees `representative` set is then also
      // guaranteed to see the tid published with it.
      this.tid = tid;
      representative = payload;
    }

    NoisePayload take() {
      NoisePayload payload = representative;
      representative = null; // drop this path's only reference - retention stays transient
      return payload;
    }
  }

  /** Printed to stdout, followed by the correlated targetTag, on full success. */
  public static final String FOUND_MARKER = "[correlation-found] ";

  /** Printed to stdout if no leaked byte[] chain was ever observed. */
  public static final String NOT_FOUND_MARKER = "[correlation-not-found]";

  /**
   * Printed to stdout (with the offending tag) if a leaked byte[] chain was emitted but its
   * targetTag never landed in the leak-tag pool's range - the chain-to-live-heap correlation's
   * first half failing.
   */
  public static final String TAG_OUT_OF_POOL_MARKER = "[correlation-tag-out-of-pool] ";

  /**
   * Printed to stdout (with the targetTag) if a correlated byte[] chain was emitted but no
   * datadog.HeapLiveObject event for a byte[] ever carried the same leakTag - the correlation's
   * second half failing (tagging and live-heap recording disagreeing on which instances are the
   * tracked leak candidates).
   */
  public static final String NO_LIVE_OBJECT_MARKER = "[correlation-no-live-object] ";

  /**
   * Printed to stdout (with a summary of every violation) if any ReferenceChain event was emitted
   * whose root kind is a transient root (stack/jni local) at depth <= 1 - the discovered-chain
   * gate's exact suppression contract (depth==0 always, depth==1 when transient-rooted); anything
   * matching it reaching the output is a gate regression.
   */
  public static final String TRANSIENT_CHAIN_MARKER = "[correlation-transient-chain-emitted] ";

  /**
   * Printed to stdout (with a summary of the offending chains) if the deliberately ephemeral {@link
   * NoisePayload} - held only by the noise thread's stack frame - ever got a chain emitted, whether
   * via the transient gate or any other path: nothing about it is durably retained, so it must
   * never be reported as a leak.
   */
  public static final String NOISE_CHAIN_MARKER = "[correlation-noise-chain-emitted] ";

  /**
   * One dump's scan outcome - payload fields per one dump; the violation lists are accumulated
   * across every scan by keepBest(), regardless of which scan's payload is kept.
   */
  static final class ScanResult {
    ReferenceChainAssertions.ChainMatch payloadChain;
    boolean payloadChainInPool;
    int liveObjectMatchesForChainTag;
    final List<String> transientViolations = new ArrayList<>();
    final List<String> noiseChains = new ArrayList<>();
  }

  /** Runs the fixture; tight mode waits for the parent's rotation observation before early exit. */
  public static void run(
      JavaProfiler profiler, String startCommand, Path scratchDumpPath, boolean waitForRotation)
      throws Exception {
    // Build the whole fixture before the profiler starts - see the class comment and
    // LeakingCacheScenario's own seed-before-start rationale.
    for (int i = 0; i < SEED_CHUNKS; i++) {
      addChunk();
    }
    for (int row = 0; row < FILLER.length; row++) {
      Object[] column = new Object[64];
      for (int col = 0; col < column.length; col++) {
        column[col] = new FillerNode();
      }
      FILLER[row] = column;
    }
    NoiseHandoff handoff = new NoiseHandoff();
    Thread noiseThread =
        new Thread(
            () -> {
              // Held ONLY by this live frame across the process's whole life, so the one-shot
              // root-seeded walk (a few seconds away) admits them as stack_local-rooted entries.
              NoisePayload[] held = new NoisePayload[64];
              for (int i = 0; i < held.length; i++) {
                held[i] = new NoisePayload();
              }
              // The tid must be captured on THIS thread: the per-(klass, tid) seeding below
              // qualifies the allocating thread, and the noise instances are all allocated here.
              handoff.publish(held[0], ReferenceChainTestHooks.getTid());
              long slot = 0;
              while (true) {
                try {
                  Thread.sleep(50);
                } catch (InterruptedException e) {
                  return;
                }
                // Churn one slot at a time: the population stays live-but-ephemeral (constant live
                // count, nothing durably retained beyond the frame) while still allocating.
                // held[0] is reserved: it is the published noise representative, and after
                // handoff.take() this frame is its only strong reference (the tracker holds just a
                // weak ref) - churning it would let the representative be collected.
                held[1 + (int) (slot++ % (held.length - 1))] = new NoisePayload();
              }
            },
            "leak-correlation-noise");
    noiseThread.setDaemon(true);
    noiseThread.start();

    if (startCommand != null && !startCommand.isEmpty()) {
      profiler.execute(startCommand);
    }

    boolean debugBuild = ReferenceChainAssertions.isDebugInstrumentedBuild();
    // Declared at method scope: the per-round and final-attempt maintenance
    // seeding below (in their own debugBuild blocks) reuse these tids.
    int leakTid = 0;
    int noiseTid = 0;
    if (debugBuild) {
      // Representatives FIRST, seeds second: since the leak-tag pool redesign, candidate
      // matching, leak-tag assignment, and discovered-instance recording are all keyed on the
      // REAL klass id - setting the representative registers the synthetic->real alias, so the
      // seeds below land in the real entry (seeding first would leave them under the synthetic
      // id, where they authorize nothing but hasLeakSignal's candidate-count check).
      // The leak representative is durably reachable via LEAK_SINK; the noise representative
      // only via the noise thread's frame - exactly what makes one a valid leak candidate and
      // the other a gate test.
      ReferenceChainTestHooks.setKlassPopulationRepresentativeForTest0(
          LEAK_KLASS_ID, LEAK_SINK.get(0));
      // The noise thread publishes asynchronously; wait (bounded) rather than racing take()
      // into a null representative / tid 0.
      for (int i = 0; i < 200 && handoff.representative == null; i++) {
        Thread.sleep(25);
      }
      NoisePayload noiseRepresentative = handoff.take();
      noiseTid = handoff.tid;
      if (noiseRepresentative == null || noiseTid == 0) {
        throw new IllegalStateException(
            "noise thread never published its representative/tid"
                + " within 5s (representative="
                + (noiseRepresentative == null ? "null" : "present")
                + ", tid="
                + noiseTid
                + ")");
      }
      ReferenceChainTestHooks.setKlassPopulationRepresentativeForTest0(
          NOISE_KLASS_ID, noiseRepresentative);
      noiseRepresentative = null; // keep retention transient: drop this frame's reference
      // Per-(klass, tid) seeds must name the REAL allocating tids (this thread for the leak
      // chunks, the noise thread for the noise payloads) or no tracked instance would ever match
      // the tagging scope. Same epoch-aligned ramp shape as the klass seeds (scaled to fit the
      // per-tid u8 ring); the synthetic flag keeps these ramps immune to the real fold's
      // absent-tid decay between rounds.
      leakTid = ReferenceChainTestHooks.getTid();
      for (int epoch = 1; epoch <= SEED_EPOCHS_FOR_HYSTERESIS; epoch++) {
        ReferenceChainTestHooks.seedKlassPopulationSample0(LEAK_KLASS_ID, epoch * 10, epoch);
        ReferenceChainTestHooks.seedKlassPopulationSample0(NOISE_KLASS_ID, epoch * 10, epoch);
        ReferenceChainTestHooks.seedTidTrendSample0(LEAK_KLASS_ID, leakTid, epoch * 3, epoch);
        ReferenceChainTestHooks.seedTidTrendSample0(NOISE_KLASS_ID, noiseTid, epoch * 3, epoch);
      }
      // Continue the ramp past the seeded range: each maintenance round below
      // pre-increments, so the first round pushes epoch SEED_EPOCHS_FOR_HYSTERESIS + 1
      // (same as StaticFieldGrowingCollectionScenario).
      hysteresisEpoch = SEED_EPOCHS_FOR_HYSTERESIS;
      // Wait for the BFS thread to fully complete its first pass (static sweep AND frontier
      // expansion) before any growth round - same load-bearing wait and rationale as
      // StaticFieldGrowingCollectionScenario: the late chunks added afterward must be
      // discovered via rotation re-walks, not by a first pass that has not even run yet.
      int initialPasses = ReferenceChainTestHooks.referenceChainPassesRunForTest0();
      for (int i = 0; i < 300; i++) {
        if (ReferenceChainTestHooks.referenceChainPassesRunForTest0() != initialPasses) {
          break;
        }
        Thread.sleep(100);
      }
      ReferenceChainTestHooks.pollReferenceChainTargets0();
    } else {
      // No debug seams outside debug builds - give the real allocation sampler and the
      // pass loop time to notice the seeded population on their own.
      Thread.sleep(5000);
    }

    // Each dump re-emits every resolved chain (snapshot-and-keep), so a later dump's scan is
    // usually a superset state - the latest scan is preferred, except keepBest() never lets a
    // later, worse payload chain displace an earlier in-pool/correlated one; gate violations of
    // every scanned dump are accumulated into the kept result.
    ScanResult best = null;
    int totalRounds = 25;
    // Front-loaded growth, quiet tail (see GROWTH_ROUNDS): rounds 1..GROWTH_ROUNDS grow the leak,
    // every later round is a quiet poll with only the sparse QUIET_TOP_UP_EVERY top-up. Pass 1
    // can be delayed past the growth rounds by pass 0's CPU-cost debt. Finish resizing early so
    // subsequent passes can reach sampled chunks through the final backing array. The seeded
    // ramps in debug builds keep both trends qualifying through the quiet tail.
    for (int round = 1; round <= totalRounds; round++) {
      int newChunks =
          round <= GROWTH_ROUNDS
              ? CHUNKS_PER_GROWTH_ROUND
              : (round % QUIET_TOP_UP_EVERY == 0 ? 1 : 0);
      for (int c = 0; c < newChunks; c++) {
        addChunk();
      }
      if (debugBuild) {
        hysteresisEpoch++;
        ReferenceChainTestHooks.seedKlassPopulationSample0(
            LEAK_KLASS_ID, hysteresisEpoch * 10, hysteresisEpoch);
        ReferenceChainTestHooks.seedKlassPopulationSample0(
            NOISE_KLASS_ID, hysteresisEpoch * 10, hysteresisEpoch);
        ReferenceChainTestHooks.seedTidTrendSample0(
            LEAK_KLASS_ID, leakTid, hysteresisEpoch * 3, hysteresisEpoch);
        ReferenceChainTestHooks.seedTidTrendSample0(
            NOISE_KLASS_ID, noiseTid, hysteresisEpoch * 3, hysteresisEpoch);
      }
      System.gc();
      profiler.dump(scratchDumpPath);
      // Scan only every 3rd round: each scan's JMC parse allocates megabytes on this same JVM,
      // and that churn races the leak chunks for space in LivenessTracker's tracking table (the
      // age-priority tagging then selects old JVM-machinery survivors instead of the young
      // chunks - observed live as tagged=5 stable but zero interceptions). Less scan churn gives
      // the chunks time to accumulate surviving ages and win the tagging priority. Rounds are
      // still dumped every time so the final dump always holds the freshest chains.
      if (round % 3 == 0) {
        best = keepBest(best, scan(scratchDumpPath, waitForRotation));
        if (canStopEarly(best, waitForRotation)) {
          break;
        }
      }
      Thread.sleep(300);
    }

    for (int attempt = 0; attempt < 5; attempt++) {
      if (canStopEarly(best, waitForRotation)) {
        break;
      }
      if (debugBuild) {
        hysteresisEpoch++;
        ReferenceChainTestHooks.seedKlassPopulationSample0(
            LEAK_KLASS_ID, hysteresisEpoch * 10, hysteresisEpoch);
        ReferenceChainTestHooks.seedKlassPopulationSample0(
            NOISE_KLASS_ID, hysteresisEpoch * 10, hysteresisEpoch);
        ReferenceChainTestHooks.seedTidTrendSample0(
            LEAK_KLASS_ID, leakTid, hysteresisEpoch * 3, hysteresisEpoch);
        ReferenceChainTestHooks.seedTidTrendSample0(
            NOISE_KLASS_ID, noiseTid, hysteresisEpoch * 3, hysteresisEpoch);
      }
      Thread.sleep(1000);
      System.gc();
      profiler.dump(scratchDumpPath);
      best = keepBest(best, scan(scratchDumpPath, waitForRotation));
    }

    // The loose pass can leave tens of seconds of CPU-cost debt. Wait for the
    // background walker without adding leak allocations or forcing a concurrent pass.
    if (!waitForRotation && needsCorrelation(best)) {
      long deadline = System.nanoTime() + TimeUnit.SECONDS.toNanos(60);
      while (needsCorrelation(best) && System.nanoTime() - deadline < 0) {
        Thread.sleep(3000);
        profiler.dump(scratchDumpPath);
        best = keepBest(best, scan(scratchDumpPath, false));
      }
    }

    System.out.println(resultLine(best));
  }

  /** Gate violations are final regardless of any correlation a later dump may contain. */
  static boolean needsCorrelation(ScanResult best) {
    return best == null
        || (quality(best) < 3 && best.transientViolations.isEmpty() && best.noiseChains.isEmpty());
  }

  /**
   * Correlation can finish before rotation. The tight scenario's parent acknowledges rotation on
   * stdin, but the child must never block waiting for it: a broken rotation must fail the test.
   */
  private static boolean canStopEarly(ScanResult best, boolean waitForRotation) throws IOException {
    return quality(best) == 3 && (!waitForRotation || System.in.available() > 0);
  }

  /**
   * The one result line run() prints for the kept scan. Gate violations outrank every payload
   * outcome, including "no payload chain found": the tight-window caller accepts NOT_FOUND, so a
   * violation reported only behind a found payload would be masked there.
   */
  static String resultLine(ScanResult best) {
    if (best == null) {
      return NOT_FOUND_MARKER;
    }
    if (!best.transientViolations.isEmpty()) {
      return TRANSIENT_CHAIN_MARKER + best.transientViolations;
    }
    if (!best.noiseChains.isEmpty()) {
      return NOISE_CHAIN_MARKER + best.noiseChains;
    }
    if (best.payloadChain == null) {
      return NOT_FOUND_MARKER;
    }
    if (!best.payloadChainInPool) {
      return TAG_OUT_OF_POOL_MARKER + best.payloadChain.targetTag;
    }
    if (best.liveObjectMatchesForChainTag == 0) {
      return NO_LIVE_OBJECT_MARKER + best.payloadChain.targetTag;
    }
    return FOUND_MARKER + best.payloadChain.targetTag;
  }

  /**
   * Monotonic in payload quality (same rule as ThreadLocalLeakScenario.keepBest(), and the same
   * in-pool preference scan() applies within a single dump): a later scan replaces {@code best}
   * only when its payload chain is at least as good - no chain &lt; out-of-pool chain &lt; in-pool
   * chain &lt; in-pool chain with a matching live object; at equal quality the newer scan wins. The
   * losing scan's gate violations are always merged into the winner (both directions), so a
   * transient/noise chain seen in any dump is never hidden by a better-quality scan from another
   * dump.
   */
  static ScanResult keepBest(ScanResult best, ScanResult scan) {
    if (scan == null) {
      return best;
    }
    if (best == null) {
      return scan;
    }
    ScanResult winner = quality(scan) >= quality(best) ? scan : best;
    ScanResult loser = winner == scan ? best : scan;
    mergeViolations(winner.transientViolations, loser.transientViolations);
    mergeViolations(winner.noiseChains, loser.noiseChains);
    return winner;
  }

  /** 0: no chain, 1: out-of-pool chain, 2: in-pool chain, 3: in-pool and correlated. */
  private static int quality(ScanResult r) {
    if (r == null || r.payloadChain == null) {
      return 0;
    }
    if (!r.payloadChainInPool) {
      return 1;
    }
    return r.liveObjectMatchesForChainTag > 0 ? 3 : 2;
  }

  private static void mergeViolations(List<String> into, List<String> from) {
    for (String v : from) {
      if (!into.contains(v)) {
        into.add(v);
      }
    }
  }

  private static ScanResult scan(Path scratchDumpPath, boolean tightWindow) throws Exception {
    if (!Files.exists(scratchDumpPath)) {
      return null;
    }
    IItemCollection events;
    try (InputStream in = Files.newInputStream(scratchDumpPath)) {
      events = JfrLoaderToolkit.loadEvents(in);
    }
    return scan(events, tightWindow);
  }

  /**
   * Ranks eligible {@code byte[]} chains by tag and incarnation match and records gate violations.
   * Tight mode checks correlation even when the walk cannot name the retaining field.
   */
  static ScanResult scan(IItemCollection events, boolean tightWindow) {
    ScanResult result = new ScanResult();
    Map<Long, List<Long>> liveIncarnations = null;

    IItemCollection chains =
        events.apply(org.openjdk.jmc.common.item.ItemFilters.type("datadog.ReferenceChain"));
    for (IItemIterable iterable : chains) {
      IType<IItem> type = iterable.getType();
      IMemberAccessor<?, IItem> chainAccessor =
          ReferenceChainAssertions.findAccessor(type, "chain");
      IMemberAccessor<?, IItem> targetTagAccessor =
          ReferenceChainAssertions.findAccessor(type, "targetTag");
      IMemberAccessor<?, IItem> depthAccessor =
          ReferenceChainAssertions.findAccessor(type, "depth");
      IMemberAccessor<?, IItem> rootKindAccessor =
          ReferenceChainAssertions.findAccessor(type, "rootKind");
      IMemberAccessor<?, IItem> incarnationAccessor = requiredAccessor(type, "leakTagIncarnation");
      IMemberAccessor<?, IItem> edgesAccessor = requiredAccessor(type, "edges");
      for (IItem item : iterable) {
        Object chainValue = chainAccessor.getMember(item);
        if (!(chainValue instanceof Object[])) {
          continue;
        }
        Object[] rawChain = (Object[]) chainValue;
        String leaf =
            rawChain.length > 0 && rawChain[0] instanceof IMCType
                ? ((IMCType) rawChain[0]).getFullName()
                : "<empty>";
        long targetTag =
            targetTagAccessor != null
                ? ReferenceChainAssertions.numberValue(targetTagAccessor.getMember(item))
                : -1;
        int depth =
            depthAccessor != null
                ? (int) ReferenceChainAssertions.numberValue(depthAccessor.getMember(item))
                : -1;
        Object rootKind = rootKindAccessor != null ? rootKindAccessor.getMember(item) : null;
        String rootKindName = rootKind != null ? rootKind.toString() : "<none>";
        if (rootKindName.startsWith("first_observed_via:") && depth <= 1) {
          result.transientViolations.add(leaf + "@depth" + depth + ":" + rootKindName);
        }
        if (NoisePayload.class.getName().equals(leaf)) {
          result.noiseChains.add(leaf + "@depth" + depth + ":" + rootKindName);
        }
        if (!"byte[]".equals(leaf)) {
          continue;
        }
        Object root = rawChain[rawChain.length - 1];
        String owner = root instanceof IMCType ? ((IMCType) root).getFullName() : null;
        boolean fixtureChain = isFixtureChain(leaf, owner, edgesAccessor.getMember(item));
        boolean inPool = isPoolTag(targetTag);
        if (!fixtureChain && !(tightWindow && inPool)) {
          continue;
        }
        long incarnation =
            ReferenceChainAssertions.numberValue(incarnationAccessor.getMember(item));
        if (incarnation == -1) {
          throw new IllegalStateException("chain leakTagIncarnation is not a numeric value");
        }
        int matches = 0;
        if (inPool) {
          if (liveIncarnations == null) {
            liveIncarnations = indexLiveByteArrays(events);
          }
          matches =
              Collections.frequency(
                  liveIncarnations.getOrDefault(targetTag, Collections.emptyList()), incarnation);
        }
        int candidateQuality = payloadQuality(fixtureChain, inPool, matches);
        if (candidateQuality > quality(result)) {
          List<IMCType> chain = new ArrayList<>(rawChain.length);
          for (Object element : rawChain) {
            chain.add((IMCType) element);
          }
          result.payloadChain = new ReferenceChainAssertions.ChainMatch(chain, targetTag, depth);
          result.payloadChainInPool = inPool;
          result.liveObjectMatchesForChainTag = matches;
        }
      }
    }
    return result;
  }

  /** An unproven tight-window path can report an unpaired tag, but cannot prove correlation. */
  static int payloadQuality(boolean fixtureChain, boolean inPool, int matches) {
    if (!fixtureChain) {
      return inPool && matches == 0 ? 2 : 0;
    }
    return inPool ? (matches > 0 ? 3 : 2) : 1;
  }

  /** The last real edge must be the fixture's static field, not an incidental byte[] root. */
  static boolean isFixtureChain(String leaf, String owner, Object edges) {
    if (!"byte[]".equals(leaf)
        || !LeakTagCorrelationScenario.class.getName().equals(owner)
        || !(edges instanceof Object[])) {
      return false;
    }
    Object[] labels = (Object[]) edges;
    return labels.length >= 2
        && "LEAK_SINK".equals(labels[labels.length - 2])
        && "static_field".equals(labels[labels.length - 1]);
  }

  /** Index both halves of the identity so an earlier unpaired chain cannot hide a match. */
  private static Map<Long, List<Long>> indexLiveByteArrays(IItemCollection events) {
    Map<Long, List<Long>> byTag = new HashMap<>();
    IItemCollection liveObjects =
        events.apply(org.openjdk.jmc.common.item.ItemFilters.type("datadog.HeapLiveObject"));
    for (IItemIterable iterable : liveObjects) {
      IType<IItem> type = iterable.getType();
      IMemberAccessor<?, IItem> leakTagAccessor = requiredAccessor(type, "leakTag");
      IMemberAccessor<?, IItem> objectClassAccessor = requiredAccessor(type, "objectClass");
      IMemberAccessor<?, IItem> incarnationAccessor = requiredAccessor(type, "leakTagIncarnation");
      for (IItem item : iterable) {
        long tag = ReferenceChainAssertions.numberValue(leakTagAccessor.getMember(item));
        Object objectClass = objectClassAccessor.getMember(item);
        if (!isPoolTag(tag)
            || !(objectClass instanceof IMCType)
            || !"byte[]".equals(((IMCType) objectClass).getFullName())) {
          continue;
        }
        long incarnation =
            ReferenceChainAssertions.numberValue(incarnationAccessor.getMember(item));
        if (incarnation == -1) {
          throw new IllegalStateException("live object leakTagIncarnation is not a numeric value");
        }
        byTag.computeIfAbsent(tag, ignored -> new ArrayList<>()).add(incarnation);
      }
    }
    return byTag;
  }

  private static boolean isPoolTag(long tag) {
    return tag >= LEAK_TAG_BASE && tag < LEAK_TAG_BASE + LEAK_TAG_POOL_SIZE;
  }

  private static IMemberAccessor<?, IItem> requiredAccessor(IType<IItem> type, String field) {
    IMemberAccessor<?, IItem> accessor = ReferenceChainAssertions.findAccessor(type, field);
    if (accessor == null) {
      throw new IllegalStateException(
          type.getIdentifier() + " events have no " + field + " accessor");
    }
    return accessor;
  }

  /**
   * Use chunks larger than ObjectSampler's 256 KiB minimum interval to give the small leak cohort
   * enough allocation samples. Only tracked allocations get HeapLiveObject events to correlate.
   */
  private static final int CHUNK_BYTES = 1_000_000;

  /**
   * The noise object: deliberately ephemeral - held only by the noise thread's live frame, never by
   * any field, so nothing about it is durably retained.
   */
  static final class NoisePayload {
    long p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14, p15;
    long p16, p17, p18, p19, p20, p21, p22, p23, p24, p25, p26, p27, p28, p29, p30, p31;
  }

  /** Scale-only object: no references, just weight - one frontier entry each. */
  static final class FillerNode {
    long p0, p1, p2, p3, p4, p5, p6, p7;
  }
}
