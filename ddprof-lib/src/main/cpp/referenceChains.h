/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _REFERENCECHAINS_H
#define _REFERENCECHAINS_H

#include "arch.h"
#include "arguments.h"
#include "classTagAllocator.h"
#include "common.h"
#include "event.h"
#include "painBudget.h"
#include "pidController.h"
#include "spinLock.h"
#include "mutex.h"
#include <algorithm>
#include <atomic>
#include <climits>
#include <cstring>
#include <deque>
#include <jni.h>
#include <jvmti.h>
#include <memory>
#include <pthread.h>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "referenceChainFrontier.h"
#include "referenceChainBatchSet.h"
#include "referenceChainObservation.h"

class ReferenceChainAnchorObservationScope;

// Incremental reference-chain search driven by a dedicated JVMTI agent thread.
class ReferenceChainTracker {
  // Test-only accessor (referenceChains_ut.cpp), mirroring vmEntry.h's VMTestAccessor pattern:
  // since instance() is a process-wide singleton, the search-lifecycle fields
  // (_search_state/_search_started/etc.) would otherwise leak across separate TEST_F cases in the
  // same gtest binary.
  friend class ReferenceChainsTestAccessor;
  friend class ReferenceChainAnchorObservationScope;

private:
  // Written by start() on the control thread, read by the GC callbacks and other threads via
  // enabled(): release/acquire through the arch.h helpers.
  volatile bool _enabled;

  // Frontier metadata table. Constructed lazily on the first start() with the flag enabled, sized
  // from args._reference_chains_frontier_cap; like LivenessTracker's table it survives stop() so it
  // persists across multiple start/stop recording cycles.
  FrontierTable *_frontier;

  // args._reference_chains_frontier_cap as of the most recent start() call - recorded
  // unconditionally (even once _frontier already exists and start() itself skips reconstructing
  // it), so resetSearchStateForTest() has something to rebuild the table at other than whatever cap
  // the first start() in this JVM happened to use (see _frontier's own comment).
  int _configured_frontier_cap;

  // The args-configured per-pass budget (Arguments::_reference_chains_budget), recorded at start().
  int _configured_budget;

  // Class-tag -> StringDictionary id table. Populated by resolveLoadedClasses(), read by
  // heapReferenceCallback().
  ClassTagTable _class_tags;

  // Profiler::classMap()'s generation as of the last resolveLoadedClasses() call.
  u64 _last_class_map_generation;

  // GetLoadedClasses() count as of the last resolveLoadedClasses() call - compared against
  // _last_static_field_class_count by runPassManualWalk() to decide whether admitStaticFieldRoots()
  // has new classes to enumerate.
  int _last_resolved_class_count;

  // Tags of loaded classes whose Profiler::lookupClass() failed with the class map at
  // MAX_CLASS_MAP_SIZE, each mapped to the last resolveLoadedClasses() scan (_class_scan_epoch)
  // that saw it loaded; entries of unloaded classes are erased after each scan, and all of them on
  // a class-map generation change. resolveLoadedClasses() does not retry these: the
  // class map only shrinks via clearAll(), which bumps the generation, so every retry before that
  // would fail again (and bump CLASS_MAP_AT_CAPACITY) on every pass. Per class, not one flag: a
  // name already in the class map still resolves at capacity (bounded_lookup() finds it before
  // the size check). A failure below capacity (RefCountGuard slot or insert allocation failure)
  // is not recorded, so that class is retried on the next pass.
  std::unordered_map<jlong, u32> _class_tags_at_capacity;
  u32 _class_scan_epoch = 0;

  // GetLoadedClasses() count as of the last runPassManualWalk() call whose admitStaticFieldRoots()
  // sweep actually ran (i.e. was not skipped by the guard below) AND completed without being
  // truncated.
  int _last_static_field_class_count;

  // Index into the (per-call, app-classes-first-partitioned) loaded-class list that
  // admitStaticFieldRoots() resumes from on its next call - see that method's own comment for why a
  // single FollowReferences over every loaded class at once (no cursor) could never finish within
  // one pass's safepoint deadline on a JVM with tens of thousands of loaded classes.
  int _static_field_sweep_cursor;
  int _static_field_retry_chunk_start = -1;
  u32 _static_field_retry_attempt_id = 0;
  u32 _static_field_retry_base_attempt_id = 0;
  // First class tag of the chunk pinned for retry, compared at retry completion to detect a
  // loaded-class set change that shifted classes across the chunk boundary (0 = unknown).
  jlong _static_field_retry_chunk_first_class_tag = 0;
  // First class tag the NEXT sweep chunk is expected to start at, recorded when the cursor
  // advances past a completing chunk; that chunk's first attempt compares it against the
  // boundary it actually sees, catching class churn that moved the boundary class across the
  // cursor between the chunks - invisible to the retry-completion guard (0 = no expectation:
  // lap start, or the boundary class was untagged).
  jlong _static_field_sweep_expected_boundary_tag = 0;
  // Identity of the swept prefix [0, _static_field_sweep_prefix_len) of the lap, recorded when the
  // cursor advances past a completing chunk and re-derived from the freshly sorted class list at
  // every later attempt of the lap: an order-independent hash and count of the prefix's tagged
  // classes. The boundary-tag proxies above only see the class AT the cursor, so a class unloading
  // from the swept prefix while a newly loaded one sorts into it - boundary and class count both
  // unchanged - is visible only here. Untagged classes are not part of the identity (fail-open,
  // like the boundary tags). -1 length = nothing recorded (lap start, or a restart dropped it).
  u64 _static_field_sweep_prefix_hash = 0;
  jint _static_field_sweep_prefix_tagged = 0;
  jint _static_field_sweep_prefix_len = -1;

  // Set when any chunk within the current lap (the cursor's walk from 0 back to 0) truncates.
  bool _static_field_sweep_cycle_truncated;

  // Set for the rest of the lap once a chunk boundary is observed to have moved (at a
  // re-truncation, a completing retry, or a chunk's first attempt against the expected boundary
  // recorded at the previous chunk's advance): class churn can restore the recorded tag, so only
  // a fresh lap from class 0 may publish this lap's completion.
  bool _static_field_sweep_lap_boundary_shifted;

  void clearStaticFieldSweepPrefix() {
    _static_field_sweep_prefix_hash = 0;
    _static_field_sweep_prefix_tagged = 0;
    _static_field_sweep_prefix_len = -1;
  }

  // Pins the retried chunk's boundary class tag on its first failed attempt; a moved boundary on
  // a later attempt latches the lap shift instead (see the definition).
  void pinStaticFieldRetryBoundaryTag(jlong chunk_first_class_tag);

  // Per-call cap on how many classes admitStaticFieldRoots() includes in one FollowReferences call
  // - see that method's own comment.
  static constexpr int STATIC_FIELD_SWEEP_CHUNK_CLASSES = 512;

  // Per-class cap on non-STATIC_FIELD edges admitted during one admitStaticFieldRoots() lap.
  static constexpr int STATIC_FIELD_SWEEP_NON_STATIC_CAP_PER_CLASS = 32;

  // GC epoch counters, bumped from the JVMTI GC callbacks and read by shouldRunPass().
  volatile u64 _gc_start_epoch;
  volatile u64 _gc_finish_epoch;

  // Monotonically increasing tag source for frontier objects.
  volatile jlong _next_tag;

  // Per-pass tunables, copied from Arguments in start().
  int _hop_cap;
  int _budget;

  // Edge budget for each root/stack-ref enumeration (first pass and every interval-gated repeat),
  // much larger than _budget: an exhausted budget truncates the enumeration. Expansion passes
  // spend _effective_budget instead.
  int _first_pass_budget;

  // Wall-clock TTL for one search; <= 0 disables the cutoff.
  long _ttl_ms;

  // Pause-time pacing controller: pause-time-SLO ceiling copied from Arguments in start()
  // (Arguments::_reference_chains_pause_target_ms) - the single pause-time-SLO target, in place of
  // guessing _budget/PASS_CADENCE_NS directly.
  long _pause_target_ms;
  // Runtime-adjusted pause target: when isUrgent(), this is bumped to URGENT_PAUSE_TARGET_MS so
  // each pass can explore more edges.
  long _effective_pause_target_ms;
  // Passes since the frontier last grew. Reset to 0 whenever _frontier->size() increases (new
  // entries admitted).
  int _passes_since_last_progress;
  // Passes since _candidate_found_bits last changed (a candidate was newly found, or a new
  // candidate was admitted into a slot).
  int _passes_since_last_candidate_progress;
  // candidate_count + popcount(found_bits) as of the last pass this was updated.
  int _last_candidate_progress_mark;

  // Canary-lane pass pacing, work-scaled: the chase's inter-pass spacing is _canary_backoff_mult x
  // _canary_pass_ema_ms - a multiple of what a pass actually COSTS, not a fixed wall-clock
  // constant.
  int _canary_backoff_mult;
  // 0.8/0.2 EMA of each pass's whole-call wall duration in ms
  // (pass_wall_ns / 1000000, runPass()), updated every pass - kept warm regardless
  // of canary state so a chase that opens on a known-cost crawl sizes correctly from its first
  // held-off decision.
  u64 _canary_pass_ema_ms;
  // End-of-pass timestamp of the last pass that ran with a canary chase still open (the reference
  // point for the spacing above).
  u64 _last_canary_pass_ns;
  // Whether threadLoop()'s OOM urgency ramp is currently active, set each loop iteration by
  // publishUrgencyState() BEFORE shouldRunPass() (same BFS thread), and otherwise only by test
  // seams (setOomRampActiveForTest(), publishUrgencyStateForTest()) while no BFS thread is live -
  // no atomics needed.
  bool _oom_ramp_active;

  // How many consecutive times in a row runPass()'s canary-stuck check
  // (CANARY_NO_PROGRESS_PASS_LIMIT below) has abandoned this same candidate-chase sequence.
  int _canary_stuck_restart_count;

  // Canary-search candidate set: LivenessTracker-flagged leak klasses this
  // tracker chases, one slot per klass. The retired marker-tag pre-tagging
  // (each candidate's representative pre-tagged MARKER_TAG_BASE - i for an
  // identity match in the walk) was replaced by leak-tag interception -
  // LivenessTracker tags specific tracked instances, and discovery records
  // _candidate_found_bits/_candidate_frontier_tags when one is resolved.
  static constexpr int MAX_LEAK_CANDIDATES_FROM_LT = 5;

  // How many klass_ids _watched_leak_klass_ids tracks at once - matches
  // LivenessTracker::MAX_LEAK_CANDIDATES (livenessTracker.h), the cap
  // LivenessTracker::topKlassesByGenerationCount() itself already enforces; duplicated here for the
  // same reason MAX_LEAK_CANDIDATES_FROM_LT above already duplicates it, rather than depending on a
  // private LivenessTracker constant.
  static constexpr int MAX_WATCHED_LEAK_KLASSES = 5;
  int _candidate_count;
  u64 _candidate_found_bits;
  // klass_id occupying each slot, so pollWatchedTargets() can tell whether a klass_id
  // selectLeakCandidates() returns this poll already has a slot (and must not be
  // re-tagged/re-admitted) or is new (and should be admitted into the next free slot).
  u32 _candidate_klass_ids[MAX_LEAK_CANDIDATES_FROM_LT];
  jlong _candidate_frontier_tags[MAX_LEAK_CANDIDATES_FROM_LT];

  // Per-SLOT snapshot of the qualifying allocating-thread tids
  // LivenessTracker::selectLeakCandidates() reported for that slot's klass this poll, refreshed by
  // pollWatchedTargets() (zeroed first, then filled from the poll's candidates so a klass that
  // stops qualifying stops walking its tids too).
  static constexpr int MAX_CANDIDATE_QUALIFYING_TIDS = 16;
  jint _candidate_qualifying_tids[MAX_LEAK_CANDIDATES_FROM_LT]
                                [MAX_CANDIDATE_QUALIFYING_TIDS];
  int _candidate_qualifying_tid_count[MAX_LEAK_CANDIDATES_FROM_LT];

  // tid -> JNI global reference to the live java.lang.Thread object, fed from
  // Profiler::onThreadStart/onThreadEnd (registerThreadObject()/unregisterThreadObject()).
  Mutex _thread_objects_lock;
  std::unordered_map<jint, jobject> _thread_objects;
  // Global refs of ended threads awaiting deletion. unregisterThreadObject() must NOT
  // DeleteGlobalRef() directly: walkCandidateThreadLocals() copies the jobject out of
  // _thread_objects under _thread_objects_lock, releases the lock, and can still be using it as a
  // FollowReferences anchor when a concurrent ThreadEnd erases the entry - deleting there would be
  // JNI use-after-free (once deleted, a global ref is invalid for every other JNI call). Drained by
  // releaseEndedThreadRefs() at the start of every pass and by finishLoopIterationSerialized().
  std::vector<jobject> _thread_refs_pending_delete;
  // Guarded by _thread_objects_lock. Opened by start(), closed by releaseAllThreadObjects(): an
  // onThreadStart() that read Profiler::_reference_chains_active before Profiler::stop() cleared it
  // can reach registerThreadObject() after releaseAllThreadObjects() emptied the registry, and must
  // not leave a global ref behind for a later recording.
  bool _thread_objects_open = false;

  // Auto-marked instances: when the BFS walk discovers ANY object whose class matches a watched
  // leak class (not just the pre-tagged representative), its frontier tag is recorded here so
  // pollWatchedTargets() can build chain events for all of them.
  static constexpr int MAX_DISCOVERED_INSTANCES_PER_CLASS = 8;
  jlong _candidate_discovered_tags[MAX_LEAK_CANDIDATES_FROM_LT]
                                   [MAX_DISCOVERED_INSTANCES_PER_CLASS];
  int _candidate_discovered_count[MAX_LEAK_CANDIDATES_FROM_LT];

  // klass_ids from LivenessTracker::topKlassesByGenerationCount() (a faster, un-hysteresis-gated
  // ranking than the canary candidate set above - see that method's own comment), refreshed once
  // per BFS-thread tick but only once hasLeakSignal() has already fired via the slower,
  // hysteresis-gated selectLeakCandidates() path (this whole mechanism only
  // cranks once the trend detector has already triggered, so it never needs to wait out that same
  // hysteresis a second time on its own).
  u32 _watched_leak_klass_ids[MAX_WATCHED_LEAK_KLASSES];
  int _watched_leak_klass_count = 0;

  // Packs a (leaf_klass_id, parent_class_id) pair into one map key for
  // _leak_signature_totals/_leak_signature_prev_totals below - both are StringDictionary ids (u32),
  // so this never loses information and avoids defining a custom hash/equality functor for a
  // 2-field struct key.
  static u64 leakSignatureKey(u32 leaf_klass_id, u32 parent_class_id) {
    return ((u64)leaf_klass_id << 32) | (u64)parent_class_id;
  }

  // Tier 1 of the leak-accumulation rotation design (see
  // collectLeakAccumulationCandidatesForRotation()'s own comment for the full design): aggregate,
  // per (leaf_klass_id, parent_class_id) signature - not per object - how many admitted children of
  // that leaf klass_id have been observed under a parent of that class.
  std::unordered_map<u64, u32> _leak_signature_totals;

  // Snapshot of _leak_signature_totals as of the END of the previous pass - runPassManualWalk()
  // computes each signature's delta (totals - this) to rank signatures by growth before rolling
  // this forward to the current totals for the next pass's comparison.
  std::unordered_map<u64, u32> _leak_signature_prev_totals;

  // Tier 2 of the leak-accumulation rotation design: per PARENT TAG (not per class), how many
  // admitted children of a watched leaf klass_id this specific parent object holds, plus which
  // signature it belongs to (so rotation-selection can filter to the pass's winning signature
  // without a second lookup).
  struct LeakParentFanoutEntry {
    u64 signature_key;
    u32 fanout;
    // True once trackLeakAccumulation()'s ancestor walk has run past this entry, so its ancestors
    // are recorded too. seedLeakAccumulationForNewlyWatchedKlass() records parents without that
    // walk and leaves it false.
    bool ancestors_recorded;
  };
  std::unordered_map<jlong, LeakParentFanoutEntry> _leak_parent_fanout;

  // Rotating skip-count over _leak_parent_fanout's iteration order for
  // collectStaleExpandedEntriesForRotation()'s leak-parent-priority tier - advances by the number
  // of parents selected each pass so, across passes, every fanout parent gets re-walked within
  // ceil(fanout_size/budget) passes instead of only whichever entries the hash iteration happens to
  // yield first.
  u64 _leak_parent_rotation_cursor = 0;

  // Pause-time pacing controller: the actual per-pass budget runPass() passes to
  // FollowReferences/expandFrontier(), replacing _budget's old role as a literal per-pass value -
  // _budget above becomes this controller's ceiling instead (never exceeded, see updatePacing()),
  // while this field is what updatePacing() actually raises/lowers pass to pass.
  int _effective_budget;

  // Pause-time pacing controller: the actual fallback cadence shouldRunPass()/threadLoop() compare
  // against, replacing the fixed PASS_CADENCE_NS constant below in that role once updatePacing()
  // starts adjusting it - see PASS_CADENCE_NS's own comment for why that constant survives as this
  // field's starting value rather than being deleted outright.
  // Written by the BFS thread (threadLoop()'s urgency ramp, outside _engine_lock) and by
  // runPass()/updatePacing() and test seams on other threads: every access that can overlap
  // another thread's goes through arch.h load()/store(). Plain access only where the BFS thread
  // is not running (start(), resetSearchStateForTest()).
  volatile u64 _effective_cadence_ns;

  // Budget-borrowing: extra headroom updatePacing() has temporarily granted above _budget's own
  // ceiling, earned by a sustained run of comfortably- under-target passes (see
  // BORROW_WARMUP_PASSES's own comment).
  int64_t _borrowed_budget;

  // Budget-borrowing: number of consecutive passes (since the last reset) that came in comfortably
  // under _pause_target_ms (see BORROW_UNDER_TARGET_FRACTION).
  int _consecutive_under_target_passes;

  // Pause-time pacing controller: this tracker's own PidController instance - see updatePacing()
  // below for the full mechanism, and PASS_CADENCE_NS's neighboring constants for why its gains are
  // not copied from ObjectSampler/ MallocTracer/NativeSocketSampler's shared triple.
  PidController _pause_pid;

  // Self-calibrating adaptive batch sizing for GetObjectsWithTags (see expandFrontier()'s own
  // comment).
  size_t _gotw_batch_size = 0; // 0 = unset, use GOTW_INITIAL_BATCH_SIZE
  u64 _gotw_ema_call_ns = 0;    // EMA of per-call elapsed, 0 = unset

  // Nominal per-call window for the proportional batch control above when no phase deadline is set
  // (expandFrontier()'s window is the REMAINING deadline, which the phases refresh per invocation).
  static constexpr u64 GOTW_CPU_BUDGET_NS = 25000000; // 25ms

  // Effective window for the proportional batch control (expandFrontier() calls this with the
  // remaining pass deadline and the depth of the lane the next GetObjectsWithTags call will drain).
  u64 gotwWindowNs(u64 remaining_ns, size_t lane_depth) const {
    u64 window_ns = remaining_ns != 0 ? remaining_ns : GOTW_CPU_BUDGET_NS;
    if (lane_depth >= GOTW_BACKLOG_MIN_DEPTH &&
        _gotw_ema_call_ns > window_ns) {
      window_ns = std::max(window_ns,
                            _gotw_ema_call_ns * GOTW_BACKLOG_WINDOW_MULT);
    }
    return window_ns;
  }

  // Lane depth beyond which gotwWindowNs()'s backlog widening applies.
  static constexpr size_t GOTW_BACKLOG_MIN_DEPTH = 4096;

  // How many measured per-call floors one widened window may cost - see gotwWindowNs() above.
  static constexpr u64 GOTW_BACKLOG_WINDOW_MULT = 3;

  // Conservative initial batch_size before the first GetObjectsWithTags measurement.
  static constexpr int GOTW_INITIAL_BATCH_SIZE = 64;
  // AIMD bounds for the adaptive batch: MAX bounds JNI local refs per call, MIN keeps each call
  // from resolving a single object.
  static constexpr size_t GOTW_MAX_BATCH = 512;
  static constexpr size_t GOTW_MIN_BATCH = 8;

  // The per-batch membership/resolution/completion descriptor is a tracker member, not an
  // expandFrontier() local: its ~9 KiB must not sit on the BFS thread's default stack. Used only
  // under _engine_lock (runPassSerialized()) or by single-threaded test seams.
  static_assert(ReferenceChainBatchSet::CAPACITY == GOTW_MAX_BATCH,
                "batch descriptor capacity must track the batch upper bound");
  ReferenceChainBatchSet _batch_set;

  // Root-enumeration pause-cap ladder: the first attempt is capped at INIT; every cap-truncated
  // attempt doubles the cap; past MAX the cap disables entirely (the pre-cap behavior) so a
  // root-heavy process still completes enumeration. A fixed cap alone would livelock: a truncated
  // attempt re-walks the JVM's whole root prefix on the next attempt (the report stamps skip only
  // our callback work, not the JVM's root collection), so a cap tighter than the time to reach
  // fresh roots would truncate at the same point forever. Escalation bounds the common case's
  // pause while guaranteeing eventual completion; the interval gate (which already scales with
  // the measured attempt duration) remains the other protection.
  static constexpr u64 ROOT_ENUM_PAUSE_CAP_INIT_NS = 250ULL * 1000000ULL;
  static constexpr u64 ROOT_ENUM_PAUSE_CAP_MAX_NS = 4ULL * 1000000000ULL;

  // Amortized heap-callback deadline checks (heapReferenceCallback()'s pass deadline and
  // heapRootCallback()'s root-enumeration cap): both callbacks count invocations and only pay an
  // OS::nanotime() + EMA update every _deadline_check_interval calls. The interval self-calibrates
  // so one interval's worth of callbacks costs ~DEADLINE_OVERSHOOT_TARGET_NS past a deadline
  // before the abort is seen: interval = target / EMA(per-callback cost). The EMA mixes the JVM's
  // per-edge engine cost with our callback cost by construction - both extend the STW window per
  // callback. BFS-thread-only, like every other pacing field.
  static constexpr u64 DEADLINE_OVERSHOOT_TARGET_NS = 1000000ULL; // 1ms
  static constexpr u32 DEADLINE_CHECK_INTERVAL_INIT = 4096;
  static constexpr u32 DEADLINE_CHECK_INTERVAL_MIN = 64;
  static constexpr u32 DEADLINE_CHECK_INTERVAL_MAX = 65536;
  u32 _deadline_check_interval = DEADLINE_CHECK_INTERVAL_INIT;
  u64 _callback_cost_ema_ns = 0;
  // nanotime mark for the EMA's elapsed/calls quotient; re-armed (set to the walk's start time)
  // at each JVMTI walk call site so the non-callback bookkeeping between walks never pollutes
  // the per-callback estimate.
  u64 _deadline_check_mark_ns = 0;

  // EMA + interval update for the amortized deadline checks above; called from inside the STW
  // window, so it must stay allocation-free and branch-light. `calls` is the check interval the
  // callback just used (the counter is exact: it fires when it reaches the interval).
  void noteDeadlineCheck(u64 now_ns, u32 calls) {
    if (_deadline_check_mark_ns != 0 && now_ns > _deadline_check_mark_ns && calls > 0) {
      u64 per_cb = (now_ns - _deadline_check_mark_ns) / calls;
      _callback_cost_ema_ns =
          _callback_cost_ema_ns != 0
              ? _callback_cost_ema_ns - _callback_cost_ema_ns / 4 + per_cb / 4
              : per_cb;
      u64 interval =
          DEADLINE_OVERSHOOT_TARGET_NS / std::max(_callback_cost_ema_ns, 1ULL);
      _deadline_check_interval = (u32)std::min(
          (u64)DEADLINE_CHECK_INTERVAL_MAX,
          std::max((u64)DEADLINE_CHECK_INTERVAL_MIN, interval));
    }
    _deadline_check_mark_ns = now_ns;
  }

  // Per-JVMTI-walk-op safepoint-duration accounting: for each class of heap-walk call, how many
  // calls, their total wall time, and the longest single call. The per-pass safepoint_ns sums
  // these, and _pause_pid / _safepoint_pain_budget consume that sum - the max/total split here is
  // what turns "the pass took long" into "which op class, and was it one long op or many".
  // BFS-thread-only.
  enum VmOpKind {
    VM_OP_ROOT_ENUM,    // IterateOverReachableObjects (root/stack-ref enumeration)
    VM_OP_EXPAND,       // FollowReferences batches (ordinary + rotation expansion)
    VM_OP_STATIC_SWEEP, // FollowReferences chunks (static-field sweep)
    VM_OP_DESCEND,      // FollowReferences descend walks (anchors + candidate threads)
    VM_OP_KIND_COUNT
  };
  struct VmOpStat {
    u64 count;
    u64 total_ns;
    u64 max_ns;
  };
  // Search-cumulative: zeroed only by restartSearch()/resetSearchStateForTest().
  VmOpStat _vm_op_stats[VM_OP_KIND_COUNT] = {};
  // Per-pass view: runPass() zeroes it right before its walk and logs it right after, so the
  // level-1 vm_ops line reports that walk alone (a cumulative max cannot be split per pass).
  VmOpStat _pass_vm_op_stats[VM_OP_KIND_COUNT] = {};

  static void accumulateVmOp(VmOpStat &stat, u64 elapsed_ns) {
    stat.count++;
    stat.total_ns += elapsed_ns;
    if (elapsed_ns > stat.max_ns) {
      stat.max_ns = elapsed_ns;
    }
  }
  void recordVmOp(VmOpKind kind, u64 elapsed_ns) {
    accumulateVmOp(_vm_op_stats[kind], elapsed_ns);
    accumulateVmOp(_pass_vm_op_stats[kind], elapsed_ns);
  }

  // Root-enumeration pause-cap ladder maintenance, called with the attempt's outcome right after
  // IterateOverReachableObjects() returns (see ROOT_ENUM_PAUSE_CAP_* above). A cap-truncated
  // attempt at the ladder top disables capping.
  void onRootEnumCapTruncated() {
    if (_root_enum_pause_cap_ns == 0 ||
        _root_enum_pause_cap_ns >= ROOT_ENUM_PAUSE_CAP_MAX_NS) {
      _root_enum_pause_cap_ns = 0;
    } else {
      _root_enum_pause_cap_ns *= 2;
    }
  }
  // A completed attempt keeps the rung it completed at (disabled included): resetting to INIT
  // would make a process whose enumeration outlives MAX re-pay every truncated rung each cycle.
  // It steps down one rung only when it finished within half of that lower rung, so the next
  // attempt at the lower rung would still complete with headroom; restartSearch() reseeds INIT.
  void onRootEnumCompleted(u64 elapsed_ns) {
    u64 lower = _root_enum_pause_cap_ns == 0
                    ? ROOT_ENUM_PAUSE_CAP_MAX_NS
                    : std::max(_root_enum_pause_cap_ns / 2, ROOT_ENUM_PAUSE_CAP_INIT_NS);
    bool can_step_down =
        _root_enum_pause_cap_ns == 0 || lower < _root_enum_pause_cap_ns;
    if (can_step_down && elapsed_ns < lower / 2) {
      _root_enum_pause_cap_ns = lower;
    }
  }

  // Search lifecycle state. _search_started marks a search's first pass, which always enumerates
  // roots; later passes enumerate only once the interval elapses (see runPass()).
  bool _search_started;
  volatile u8 _search_state;

  // True once releaseSearchTags() has confirmed every live tag this search owned was actually
  // cleared (or there were none) - see that method's own comment for why a GetObjectsWithTags()
  // failure must NOT be treated as "released".
  bool _tags_released;

  // Whether the urgency episode (applyOomRamp()) currently holds the multiplied _budget. The
  // episode has two closers, both restoring _budget = _configured_budget and
  // _effective_cadence_ns = PASS_CADENCE_NS together with this flag: applyOomRamp()'s first
  // non-urgent iteration (BFS thread), and stop() after stopThread() has joined the BFS thread
  // (recording boundary). start() reseeds all three. BFS-thread-only otherwise; no atomics
  // (see _configured_budget's own comment).
  bool _urgency_budget_boosted;

  // Hysteresis state behind isUrgent().
  mutable bool _urgent_latched;
  mutable int _urgent_release_ticks;

  // Set (once) at the same point runPass() moves _search_state to ABANDONED - see
  // SearchAbandonReason's own comment for why this exists and buildAbandonedEvent()/abandonReason()
  // below for how it is read.
  volatile u8 _abandon_reason;

  // CONSTRAINT (urgent-admission growth gate): the heap-floor projection is a
  // least-squares regression over a 30-sample window, so a single spike sample
  // keeps the projection inside the ramp band for ~6-7 recovery GCs AFTER the
  // heap has physically stopped growing - band residence alone does not
  // establish growth. updateUrgentAdmission() therefore admits the 100%
  // tracking boost only while a newer heap-floor sample grows past the
  // running baseline: every admitted sample raises it (a plateau loses the
  // boost, a recovered spike never passes it), and the emergency band seeds
  // the same baseline at entry so the ramp-band comparison stays continuous.
  // The ramp-band comparison is evaluated once per NEW heap-floor sample (one
  // per GC); the decision is retained until the next sample arrives (see
  // _admission_sample_seq/_admission_decision below).
  // Written and read by updateUrgentAdmission() on the BFS thread (threadLoop()
  // via publishUrgencyState()); also reset - together with
  // _admission_sample_seq/_admission_decision - by stop() and resetSearchStateForTest()
  // (both only after stopThread() has joined the BFS thread) and by test seams
  // (resetUrgencyForTest(), updateUrgentAdmissionForTest(),
  // publishUrgencyStateForTest()) that run only while no BFS thread is live -
  // so there is no concurrent access and no atomics are needed.
  // 0 = no baseline for the current episode (a used value of 0 cannot be a
  // real sample: onGC() only records used > 0).
  u64 _admission_growth_baseline;
  // Sample-freshness companions of _admission_growth_baseline, same owner and
  // same no-atomics argument (BFS thread; reset only with no BFS thread live).
  // _admission_sample_seq is the LivenessTracker heap-floor sequence number
  // (newestHeapFloorSample(&seq)) of the sample the ramp-band gate last
  // evaluated (0 = none this episode; an unstable read reports
  // HEAP_FLOOR_SEQ_UNSTABLE, which is held on, never stored here);
  // _admission_decision is that evaluation's result. threadLoop() runs far
  // more often than GCs record
  // samples, so updateUrgentAdmission() re-evaluates only when a NEW sample
  // arrives and otherwise returns the retained decision - re-comparing the
  // same sample against the baseline it just raised would turn every admitted
  // growth sample into a one-iteration pulse.
  u64 _admission_sample_seq;
  bool _admission_decision;

  // Wall-clock timestamp (OS::nanotime()) of the search's first pass - baseline for the TTL cutoff
  // above.
  volatile u64 _search_start_ns;

  // Contiguous-array FIFO replacing std::deque for the expand lanes and the fresh queue: the
  // deque's chunked nodes allocated on every growth burst of the frontier-admission and
  // fresh-lane hot paths (measured: ~130 chunk+map allocations per root-enumeration pass).
  // Both queues drain to empty between passes, so each buffer grows once to its deepest queue
  // and then reuses the allocation. Live elements are ALWAYS the contiguous range
  // [_buf.data() + _head, ... + _size); a push that would run off the array's edge relocates
  // the live range (rare after the first drain resets the head) or grows it. Not a wrapped
  // ring: contiguity is what lets batch reads copy straight out of the array.
  template <typename T> class RingFifo {
   public:
    void push_back(const T &value) {
      if (_head + _size == _buf.size()) {
        if (_head > 0 && _head >= _size) {
          // Compaction must reclaim at least the live size or a nearly-full backlog
          // pays a full live-range copy on every refill of an admission batch -
          // queue-depth work inside FollowReferences; growing keeps copies geometric.
          compactToFront();
        } else {
          _buf.resize(_buf.empty() ? INITIAL_CAP : _buf.size() * 2);
        }
      }
      _buf[_head + _size++] = value;
    }
    void push_front(const T &value) {
      if (_head == 0) {
        if (_size == _buf.size()) {
          growToEnd();
        } else {
          // Slide the live range to the array's end so this and further push_front bursts have
          // headroom before the next relocation.
          _head = _buf.size() - _size;
          memmove(_buf.data() + _head, _buf.data(), _size * sizeof(T));
        }
      }
      _buf[--_head] = value;
      _size++;
    }
    T &front() { return _buf[_head]; }
    const T &front() const { return _buf[_head]; }
    void pop_front() {
      _head++;
      if (--_size == 0) {
        _head = 0;
      }
    }
    void clear() {
      _head = 0;
      _size = 0;
    }
    // Frees the buffer, unlike clear() which keeps peak capacity for reuse across
    // passes: the singleton outlives recordings, so a tracker left idle would
    // otherwise retain a deep search's peak allocation indefinitely.
    void release() {
      std::vector<T>().swap(_buf);
      _head = 0;
      _size = 0;
    }
    size_t size() const { return _size; }
    size_t capacity() const { return _buf.capacity(); }
    bool empty() const { return _size == 0; }
    T *begin() { return _buf.data() + _head; }
    T *end() { return begin() + _size; }
    const T *begin() const { return _buf.data() + _head; }
    const T *end() const { return begin() + _size; }
    T &at(size_t idx) { return _buf[_head + idx]; }
    // Erases the element at queue position idx by shifting the tail down one slot.
    void eraseAt(size_t idx) {
      T *slot = _buf.data() + _head + idx;
      memmove(slot, slot + 1, (--_size - idx) * sizeof(T));
    }
    // Keeps elements for which pred returns false (std::remove_if semantics); pred may collect
    // the erased elements but must not push into this queue. Returns the erased count.
    template <typename Pred> size_t removeIf(Pred pred) {
      size_t erased = 0;
      size_t out = 0;
      for (size_t i = 0; i < _size; i++) {
        if (pred(_buf[_head + i])) {
          erased++;
          continue;
        }
        if (out != i) {
          _buf[_head + out] = _buf[_head + i];
        }
        out++;
      }
      _size = out;
      if (_size == 0) {
        _head = 0;
      }
      return erased;
    }
    void swap(RingFifo &other) {
      _buf.swap(other._buf);
      std::swap(_head, other._head);
      std::swap(_size, other._size);
    }

   private:
    static constexpr size_t INITIAL_CAP = 1024;
    void compactToFront() {
      memmove(_buf.data(), _buf.data() + _head, _size * sizeof(T));
      _head = 0;
    }
    // Grows to double capacity (INITIAL_CAP for a never-allocated buffer, which a first-ever
    // push_front reaches) and places the live range at the array's END: a following push_front
    // burst then has headroom before the next relocation.
    void growToEnd() {
      std::vector<T> next(_buf.empty() ? INITIAL_CAP : _buf.size() * 2);
      size_t new_head = next.size() - _size;
      if (_size > 0) {
        memcpy(next.data() + new_head, _buf.data() + _head, _size * sizeof(T));
      }
      _buf.swap(next);
      _head = new_head;
    }
    std::vector<T> _buf;
    size_t _head = 0;
    size_t _size = 0;
  };

  // Tags currently in FrontierEntryState::FRONTIER (admitted but not yet expanded), in admission
  // order.
  RingFifo<jlong> _pending_expand;

  // Fast-lane counterpart to _pending_expand above: entries admitted while re-walking a
  // rotation-selected (already-EXPANDED) parent go here instead, and expandFrontier() drains this
  // queue ahead of the ordinary one.
  RingFifo<jlong> _priority_expand;

  // Which lane the NEXT expandFrontier() batch comes from when both lanes are non-empty (the
  // alternation toggle).
  bool _expand_lane_prefer_priority = true;

  // GetObjectsWithTags batch scratch reused across expandFrontier()'s batches (assign() keeps
  // the capacity; the former per-batch constructor allocated on every drain iteration).
  std::vector<jlong> _gotw_batch_scratch;

  // Upper bound on _priority_expand above. 1024 holds a few passes' worth of rotation selection
  // (budgets sum to ~272/pass) so a truncating rotation phase still has work waiting next pass.
  static constexpr size_t PRIORITY_EXPAND_CAP = 1024;

  // O(1) membership index over _priority_expand, backing isQueuedForRotation(): the rotation
  // collectors run that check for EVERY FrontierTable slot they visit (~199k EXPANDED entries on a
  // large heap), and the original linear scan over the deque cost up to ~200M comparisons per
  // rotation pass at the cap - observed prominently in profiles.
  class PriorityExpandSet {
   private:
    // 2^11 == 2 * PRIORITY_EXPAND_CAP == 2048 slots. The shift below derives from it; keep both in
    // sync.
    static constexpr u64 SLOT_SHIFT = 11;
    static constexpr u64 SLOT_MASK = (1ULL << SLOT_SHIFT) - 1;
    jlong _keys[1ULL << SLOT_SHIFT];
    u8 _used[1ULL << SLOT_SHIFT]; // 0 = empty, 1 = occupied

    static u64 mix(jlong tag) {
      // Fibonacci hashing: spreads near-sequential integer tags evenly across the table's
      // power-of-two slot space.
      return (u64)tag * 0x9E3779B97F4A7C15ULL;
    }

   public:
    bool contains(jlong tag) const {
      const u64 start = mix(tag) >> (64 - SLOT_SHIFT);
      u64 i = start;
      while (_used[i]) {
        if (_keys[i] == tag) {
          return true;
        }
        i = (i + 1) & SLOT_MASK;
        if (i == start) {
          return false;
        }
      }
      return false;
    }

    // Idempotent: returns false if `tag` is already indexed.
    // Returns false on a full table instead of probing forever; callers
    // already cap the deque at PRIORITY_EXPAND_CAP.
    bool insert(jlong tag) {
      const u64 start = mix(tag) >> (64 - SLOT_SHIFT);
      u64 i = start;
      while (_used[i]) {
        if (_keys[i] == tag) {
          return false;
        }
        i = (i + 1) & SLOT_MASK;
        if (i == start) {
          return false;
        }
      }
      _used[i] = 1;
      _keys[i] = tag;
      return true;
    }

    void clear() {
      memset(_used, 0, sizeof(_used));
    }

    // Re-derives the index from the deque's CURRENT contents.
    template <typename Deque> void rebuildFrom(const Deque &queue) {
      clear();
      for (jlong tag : queue) {
        insert(tag);
      }
    }
  } _priority_expand_set;

  // Chain-attached holders without a known collection shape need a first
  // descend walk when a static edge or reparenting removes their root eligibility.
  struct AtRiskAnchor {
    jlong tag;
    u32 klass_id;
    // PriorityExpandSet::rebuildFrom() iterates `jlong tag : queue` - the implicit conversion keeps
    // that template generic over both the plain-jlong _priority_expand deque and this pair deque.
    operator jlong() const { return tag; }
  };
  std::deque<AtRiskAnchor> _static_anchor_fifo;

  // Membership index over _static_anchor_fifo (push-side dedupe, so one lap's repeated static edges
  // onto the same chain-attached holder push it once) - a second instance of PriorityExpandSet,
  // whose fixed 2048 slot table keeps the cap at PRIORITY_EXPAND_CAP (1024).
  PriorityExpandSet _static_anchor_fifo_set;

  // Third instance of the fixed probe set: fresh-pick dedup for the fair tiers in
  // collectStaticFieldAnchorsForRotation(), reused across passes (cleared at each entry; the
  // fresh queue it mirrors is capped at STATIC_ANCHOR_FRESH_CAP, half the 2048-slot table).
  PriorityExpandSet _fresh_kept_rotation_set;

  // Rotation-tier pick: index position plus tag, collected per tier by
  // collectStaticFieldAnchorsForRotation()'s scan.
  struct TierPick {
    size_t pos;
    jlong tag;
  };

  // Per-call scratch reused across collectStaticFieldAnchorsForRotation() calls (the function
  // runs serialized on the BFS thread; every vector is cleared at entry and keeps its
  // capacity): the four tier-pick lists, the spent-tag accumulations, and the dead-holder
  // list. The former function-local vectors reallocated on every pass.
  std::vector<TierPick> _leak_picks_scratch;
  std::vector<TierPick> _fresh_picks_scratch;
  std::vector<TierPick> _container_picks_scratch;
  std::vector<TierPick> _other_picks_scratch;
  std::vector<jlong> _fresh_spent_scratch;
  std::vector<jlong> _leak_spent_scratch;
  std::vector<jlong> _dead_tags_scratch;
  // Eviction scratch: the evicted-tag list, sorted for eraseAnchorEntriesSorted(); and the
  // delegation scratch of the set-based eraseAnchorEntries().
  std::vector<jlong> _evict_scratch;
  std::vector<jlong> _erase_scratch;
  // Spent-queue membership for the same function: selected + leak-spent tags, sorted and
  // binary-searched. The former function-local unordered_set allocated a node per entry every
  // pass; a fixed probe table is unsafe here because the leak-suffix spill is unbounded.
  std::vector<jlong> _served_scratch;
  static constexpr size_t STATIC_ANCHOR_FIFO_CAP = PRIORITY_EXPAND_CAP;

  // Per-class admission counts backing the per-klass cap on at-risk anchor pushes.
  std::unordered_map<u32, u32> _static_anchor_fifo_klass_counts;
  static constexpr u32 STATIC_ANCHOR_ATRISK_PER_KLASS_CAP = 64;

  // Index of durable roots and CONFIRMED-container local holders. Known collections remain
  // eligible after reparenting, so replacing their storage is still observed. A stack/JNI-local
  // root is indexed only once its class is classified as a collection/map (see
  // noteLocalRootHolder()/resolvePendingLocalAnchors()); non-collection local holders are never
  // indexed. Both shares are capped: the local share at LOCAL_ANCHOR_INDEX_CAP (compacted by
  // compactLocalAnchors()), the durable share at DURABLE_ANCHOR_INDEX_CAP (FIFO-evicted by
  // evictOldestDurableAnchors(); a still-live evicted anchor is re-reported and re-admitted by
  // the next root enumeration, a dead one never is). The caps bound
  // collectStaticFieldAnchorsForRotation()'s per-pass scan, which iterates these anchors rather
  // than scanning the full frontier table, to LOCAL_ANCHOR_INDEX_CAP + DURABLE_ANCHOR_INDEX_CAP
  // entries under the shared frontier lock.
  std::vector<jlong> _static_anchor_index;

  // Parallel to _static_anchor_index: the runtime class tag of each indexed holder.
  std::vector<jlong> _static_anchor_own_class_tags;

  // O(1) tag-keyed view of the index: the holder's runtime class tag and its position in
  // _static_anchor_index. The class tag is authoritative here: a root first reported before its
  // class was tagged stores 0, and the STATIC_FIELD edge that later delivers the resolved tag
  // upgrades it in place (a stored 0 would leave the reparented holder outside the
  // container-shape fallback forever). Positions are rebuilt by eraseAnchorEntries()'s
  // stable compaction, which already walks the full index.
  // Tag-indexed paged sidecar view of the anchor index (replaces the former unordered_map
  // class-tag view): tags are minted sequentially by nextTag() and the tag space resets to 1 at
  // every restartSearch()/stop() reset, so a slot is validated by its epoch stamp - bumping the
  // epoch at the resets invalidates all stale slots without touching the pages, and no node is
  // allocated on the admission path. Slots for never-admitted tags stay invalid (epoch 0).
  // Pages are allocated lazily per admitted tag, so a sparse anchor with a tag far past the
  // anchor caps (the frontier tag space can reach millions) costs one 16 KB page plus the
  // pointer directory instead of a dense vector spanning the whole tag range. An anchor-admitted
  // tag is always a frontier tag, so the directory's span is bounded by the frontier table's
  // per-search tag span. All access is serialized on the BFS thread (the enumeration callback
  // and the replay run there); restartSearch() takes _engine_lock on the same thread. Every
  // mutation of _static_anchor_index updates this sidecar in the same step.
  struct StaticAnchorSidecarEntry {
    jlong class_tag; // 0 = admission-time unresolved, upgraded in place by later reports
    u32 pos;         // index into _static_anchor_index/_static_anchor_own_class_tags
    u32 epoch;
  };
  static constexpr int STATIC_ANCHOR_SIDECAR_PAGE_BITS = 10;
  static constexpr size_t STATIC_ANCHOR_SIDECAR_PAGE_SLOTS =
      (size_t)1 << STATIC_ANCHOR_SIDECAR_PAGE_BITS;
  struct StaticAnchorSidecarPage {
    StaticAnchorSidecarEntry slots[STATIC_ANCHOR_SIDECAR_PAGE_SLOTS];
  };
  // Directory entry p covers tags [p*SLOTS + 1, (p+1)*SLOTS]; a null entry's tags were never
  // admitted. The directory itself spans the largest admitted tag (8 bytes per 1024-tag range),
  // which stays negligible next to a dense vector over the same span.
  std::vector<std::unique_ptr<StaticAnchorSidecarPage>> _static_anchor_sidecar;
  u32 _static_anchor_sidecar_epoch = 1;
  // Live count of indexed tags, kept equal to _static_anchor_index.size() by the paired
  // mutations - except transiently inside indexAnchorForRotation(), where the count includes
  // the incoming tag before its push_back (the offset the former tag set's insert-before-evict
  // provided; evictOldestDurableAnchors() counts through this field for exactly that reason).
  size_t _static_anchor_indexed_count = 0;
  // How many indexed entries still carry the admission-time class tag 0. The callback's
  // 0-to-resolved refresh gate consults this count first, so a fully resolved index costs the
  // per-report gate nothing (the enumeration callback is safepoint-bound).
  size_t _indexed_zero_class_tag_count = 0;

  // Subset of the anchor index that were indexed as stack/JNI-local holders (not as
  // durable roots). Its size is the local share of the index, capped at LOCAL_ANCHOR_INDEX_CAP so
  // per-pass anchor selection stays O(durable anchors + cap) no matter how many locals the
  // application holds. A tag later indexed as a durable root leaves this map (uncapped share).
  // Maps each local holder tag to its own runtime class tag at admission time, so
  // compactLocalAnchors() can evaluate isSelectableAnchor() by iterating only the local share
  // (O(cap)) instead of scanning the whole, uncapped index.
  std::unordered_map<jlong, jlong> _local_anchor_tags;
  static constexpr size_t LOCAL_ANCHOR_INDEX_CAP = 4096;
  // Durable-share cap (STATIC_FIELD / JNI_GLOBAL holders). A live evicted anchor is re-enlisted
  // when a traversal re-reports its durable edge: the captured REENLIST_ELIGIBLE observation is
  // replayed to indexAnchorForRotation() - JNI_GLOBAL
  // roots every root enumeration; for static-only holders eviction also invalidates the sweep
  // memo so the next pass re-traverses their class -> field edges. A dead evicted anchor is never
  // reported again. Index mutation runs in replay after the JVMTI call returns, not in callbacks.
  static constexpr size_t DURABLE_ANCHOR_INDEX_CAP = 8192;
  // Eviction removes enough oldest entries to drop the share to cap - DURABLE_ANCHOR_EVICT_BATCH,
  // so one O(index) compaction is amortized over ~DURABLE_ANCHOR_EVICT_BATCH admissions.
  static constexpr size_t DURABLE_ANCHOR_EVICT_BATCH = 1024;
  // Sidecar pages restartSearch() may carry into the next search: the directory spans the
  // largest anchor tag (up to the frontier's tag span), so a larger span is released at the
  // restart - which empties the index - instead of pinning it for the recording. The bound
  // counts slot span, so at most RETAIN_SLOTS / PAGE_SLOTS 16 KB pages survive a restart.
  static constexpr size_t STATIC_ANCHOR_SIDECAR_RETAIN_SLOTS =
      LOCAL_ANCHOR_INDEX_CAP + DURABLE_ANCHOR_INDEX_CAP;
  // Resweep requests as a generation counter: every eviction batch bumps
  // _durable_anchor_resweep_gen, and a sweep lap serves exactly the generations requested before
  // the lap started - a fresh lap (cursor 0) latches _static_field_sweep_lap_request_gen, and its
  // completion publishes it as _static_field_sweep_served_gen. The gate runs the sweep while
  // served != requested, so a request survives: laps in flight when the eviction lands (which do
  // not revisit classes they already passed) and first chunks that truncate both leave the
  // generation unserved until a full lap from class 0 completes. Latching at lap start (not
  // clearing at start or completion) is what makes a completion serve only the requests that
  // predate the lap. Eviction never restarts the cursor: a restart under sustained above-cap
  // churn would reset a mid-lap cursor and starve later classes.
  u64 _durable_anchor_resweep_gen = 0;
  u64 _static_field_sweep_lap_request_gen = 0;
  u64 _static_field_sweep_served_gen = 0;
  // Small compactions scan both shares to reclaim few slots; skip 8 at-cap attempts after
  // reclaiming less than one eighth of the local cap. New holders are re-reported meanwhile.
  static constexpr int LOCAL_ANCHOR_COMPACT_BACKOFF = 8;
  static constexpr size_t LOCAL_ANCHOR_COMPACT_MIN_RECLAIM =
      LOCAL_ANCHOR_INDEX_CAP / LOCAL_ANCHOR_COMPACT_BACKOFF;
  // Remaining at-cap attempts to skip after a low-yield compaction.
  int _local_compact_backoff = 0;

  // Local-root holders whose class was not yet classified when root enumeration reported them
  // (classification needs JNI, which the heap-root callback cannot use). Drained - indexed if
  // confirmed containers, dropped otherwise - by resolvePendingLocalAnchors() after every
  // reconcileAnchorClassShapes(); an entry whose class is still unclassified is dropped too and
  // re-reported by the next root enumeration. Capped so a burst of locals cannot grow it. When the
  // buffer is full, a confirmed container met at the local cap evicts the oldest entry not
  // confirmed as a container (that entry is re-reported by the next root enumeration); an
  // unclassified holder met at a full buffer, or a container met at a buffer holding only
  // confirmed containers, is dropped and re-reported.
  struct PendingLocalAnchor {
    jlong tag;
    jlong class_tag;
  };
  std::vector<PendingLocalAnchor> _pending_local_anchors;
  // Membership index over _pending_local_anchors (push-side dedupe). Unlike PriorityExpandSet
  // this one erases single entries (the pending buffer's in-place eviction), so it carries
  // tombstones: a probe stops at an empty slot, and a fresh insert reuses the first tombstone
  // it passes. 2 * PENDING_LOCAL_ANCHOR_CAP slots keep live entries at half load at the
  // buffer's cap, so probes stay short. Fixed table like PriorityExpandSet - no per-insert
  // allocation (the former unordered_set allocated a node per parked holder).
  class PendingLocalAnchorTags {
   private:
    static constexpr size_t SLOT_SHIFT = 11; // 2048 == 2 * PENDING_LOCAL_ANCHOR_CAP slots
    static constexpr size_t SLOT_COUNT = 1ULL << SLOT_SHIFT;
    static constexpr size_t SLOT_MASK = SLOT_COUNT - 1;
    static constexpr u8 EMPTY = 0, USED = 1, TOMBSTONE = 2;

    jlong _keys[SLOT_COUNT];
    u8 _state[SLOT_COUNT]; // EMPTY/USED/TOMBSTONE
    size_t _used_count = 0;

    static u64 mix(jlong tag) {
      // Same Fibonacci hashing as PriorityExpandSet: spreads near-sequential integer tags
      // evenly across the table's power-of-two slot space.
      return (u64)tag * 0x9E3779B97F4A7C15ULL;
    }

   public:
    PendingLocalAnchorTags() {
      clear();
    }

    bool contains(jlong tag) const {
      u64 i = mix(tag) >> (64 - SLOT_SHIFT);
      while (true) {
        if (_state[i] == EMPTY) {
          return false;
        }
        if (_state[i] == USED && _keys[i] == tag) {
          return true;
        }
        i = (i + 1) & SLOT_MASK;
        if (i == (u64)(mix(tag) >> (64 - SLOT_SHIFT))) {
          return false; // full wrap: no EMPTY slot left (live entries + tombstones)
        }
      }
    }

    // Idempotent: returns true only when the tag was newly added. Returns false when already
    // present or when every slot holds a live entry. Erase leaves tombstones, so churn can fill
    // every non-live slot with one while live entries stay at half load: a full wrap without an
    // EMPTY slot still proves absence and reuses the first tombstone it passed.
    bool insert(jlong tag) {
      u64 start = mix(tag) >> (64 - SLOT_SHIFT);
      u64 i = start;
      long tombstone = -1;
      while (_state[i] != EMPTY) {
        if (_state[i] == USED && _keys[i] == tag) {
          return false;
        }
        if (_state[i] == TOMBSTONE && tombstone < 0) {
          tombstone = (long)i;
        }
        i = (i + 1) & SLOT_MASK;
        if (i == start) {
          if (tombstone < 0) {
            return false; // every slot holds a live entry
          }
          break;
        }
      }
      u64 slot = tombstone >= 0 ? (u64)tombstone : i;
      _state[slot] = USED;
      _keys[slot] = tag;
      _used_count++;
      return true;
    }

    void erase(jlong tag) {
      u64 start = mix(tag) >> (64 - SLOT_SHIFT);
      u64 i = start;
      while (_state[i] != EMPTY) {
        if (_state[i] == USED && _keys[i] == tag) {
          _state[i] = TOMBSTONE;
          _used_count--;
          return;
        }
        i = (i + 1) & SLOT_MASK;
        if (i == start) {
          return;
        }
      }
    }

    void clear() {
      memset(_state, EMPTY, sizeof(_state));
      _used_count = 0;
    }

    bool empty() const { return _used_count == 0; }
  } _pending_local_anchor_tags;
  static constexpr size_t PENDING_LOCAL_ANCHOR_CAP = 1024;
  // noteLocalRootHolder() eviction cursor (forward-only): every _pending_local_anchors slot below it
  // holds a confirmed container. Reset together with the buffer.
  size_t _pending_local_evict_cursor = 0;
  // Counts entries not confirmed as containers; each can be displaced by a confirmed container.
  // Keep the count in sync with pending-buffer insertions, replacements and clears.
  // Scope budgets use it to cap LOCAL records at replayable capacity.
  size_t _pending_local_evictable_count = 0;

  // Shape of a class as an anchor candidate: does the class implement java/util/Collection or
  // java/util/Map (directly or via superclasses/interfaces)? JNI IsAssignableFrom answers
  // conclusively from the JVM's precomputed transitive supertype metadata, so every classified
  // value is exact.
  enum class AnchorClassShape : u8 {
    UNKNOWN = 0,
    CONTAINER = 1,
    NON_CONTAINER = 2
  };

  // class tag -> AnchorClassShape, process-lifetime (class tags are never reused - the shared
  // class-tag allocator is deliberately not reset by restartSearch()).
  std::unordered_map<jlong, u8> _class_shape_cache;

  // java/util/Collection and java/util/Map class objects, resolved once lazily by
  // resolveContainerInterfaces() and held as JNI global refs for the tracker's lifetime (the
  // same bootstrap interfaces as _cached_object_class; they never unload).
  jclass _collection_iface_class = nullptr;
  jclass _map_iface_class = nullptr;

  // Fair-rotation cursors (index POSITIONS, not tags) for the two cursor-fair tiers of
  // collectStaticFieldAnchorsForRotation(): _anchor_container_cursor for container-shaped anchors,
  // _anchor_other_cursor for everything else.
  size_t _anchor_container_cursor = 0;
  size_t _anchor_other_cursor = 0;

  struct FreshAnchor {
    jlong tag;
    jlong own_class_tag;
  };
  // FIFO of anchors awaiting their first rotation turn; durable eviction keeps those turns alive.
  // The class tag is the callback-time snapshot used to select each queued turn. The scratch
  // twin serves the fresh-lane filter's rebuild (the former function-local deque swap).
  RingFifo<FreshAnchor> _static_anchor_fresh_queue;
  RingFifo<FreshAnchor> _static_anchor_fresh_queue_scratch;

  // Overflow drops newest turns, which remain eligible for the fair index tiers.
  // A served turn stays served after reindexing, preventing repeated fresh-lane priority.
  static constexpr size_t STATIC_ANCHOR_FRESH_CAP = 1024;

  // java/lang/Object jclass cache for expandFrontier()'s and admitStaticFieldRoots()'s holder-array
  // element type (referenceChains.cpp) - resolved once via FindClass()+NewGlobalRef() and reused
  // for the tracker's lifetime.
  jclass _cached_object_class = nullptr;

  // Rotation cursor for collectStaleRootKindEntriesForRotation(): 1-based tag to resume scanning
  // from on the next call, so consecutive calls sweep forward through the table instead of always
  // re-examining the same low-tag entries first.
  jlong _root_kind_rotation_cursor;

  // Same role as _root_kind_rotation_cursor above, but for
  // collectStaleExpandedEntriesForRotation(): without its own persistent cursor, that sweep always
  // restarted from tag 1 on every call, so a frontier table holding >=
  // STALE_EXPANDED_ROTATION_BUDGET low-tag entries that stay EXPANDED forever (long-lived
  // infrastructure objects) filled its entire per-pass cap from that population alone, every pass,
  // permanently starving any EXPANDED entry with a higher tag (e.g. a static field's collection,
  // admitted only once its class loads well after startup) of ever being re-queued.
  jlong _stale_expanded_rotation_cursor;

  // Per-pass cap on how many transient-root_kind entries collectStaleRootKindEntriesForRotation()
  // selects - round, provisional like this subsystem's other unbenchmarked constants (see e.g.
  // MIN_EFFECTIVE_BUDGET's own comment): small enough that a pass dominated by rotation work never
  // meaningfully competes with genuinely new discoveries for the same pass's budget, large enough
  // that a search with a modest number of transient roots converges to durable attribution within a
  // handful of passes rather than needing hundreds.
  static constexpr int ROOT_KIND_ROTATION_BUDGET = 16;

  // Per-pass cap on how many EXPANDED entries collectStaleExpandedEntriesForRotation() re-queues
  // for expansion, uniformly across the WHOLE frontier table regardless of lineage.
  static constexpr int STALE_EXPANDED_ROTATION_BUDGET = 256;

  // Candidate-scoped reach (see descendFromAnchor()/walkCandidateThreadLocals()/
  // walkStaticFieldAnchors()'s own comments): how many hops BELOW a descend walk's anchor the walk
  // may admit.
  static constexpr int DESCENT_HOPS = 16;

  // Per-pass cap on how many candidate threads walkCandidateThreadLocals() descend-walks.
  static constexpr int THREAD_WALK_MAX_ANCHORS = 4;

  // Per-pass cap on how many root-attached static holders walkStaticFieldAnchors() resolve +
  // descend-walk.
  static constexpr int STATIC_ANCHOR_ROTATION_BUDGET = 32;

  // Per-pass cap on how many DISTINCT anchor classes reconcileAnchorClassShapes() classifies (one
  // GetObjectsWithTags call for the batch + a depth-bounded interface walk per class).
  static constexpr int ANCHOR_SHAPE_RECONCILE_BUDGET = 128;

  // Per-pass cap on how many AT-RISK static holders (frontier entries with parent_tag != 0)
  // drainStaticAnchorFifo() pops for the same walkStaticFieldAnchors() batch.
  static constexpr int STATIC_ANCHOR_FIFO_DRAIN = 16;

  // Cursor over the flattened (slot, tid) enumeration of _candidate_qualifying_tids above, so
  // walkCandidateThreadLocals()'s THREAD_WALK_MAX_ANCHORS-per-pass cap rotates fairly instead of
  // always walking the same first candidates' tids.
  int _thread_walk_anchor_cursor;
  // Consecutive FollowReferences failures at the retained cursor. A persistent JVMTI failure
  // (wrong phase, sustained OOM) must not re-anchor the cursor on the same anchor every pass:
  // after THREAD_WALK_FAILURE_SKIP consecutive failures the cursor advances past it and the
  // wrap retries it on a later cycle.
  int _thread_walk_consecutive_failures;
  static constexpr int THREAD_WALK_FAILURE_SKIP = 3;

  // Per-pass cap on how many EXPANDED entries collectLeakAccumulationCandidatesForRotation()
  // re-queues - see that method's own comment.
  static constexpr int LEAK_ACCUMULATION_ROTATION_BUDGET = 16;

  // OS::nanotime() as of the end of the last pass. Written by runPass() on the BFS thread; also
  // read cross-thread by buildAbandonedEvent()'s elapsed-time calculation, so
  // volatile/load()-accessed like _search_state above.
  volatile u64 _last_pass_ns;

  // Total passes run this search. Written by runPass() on the BFS thread; read cross-thread by
  // passesRun()/buildAbandonedEvent(), so volatile/ load()-accessed like _search_state above.
  volatile int _passes_run;

  // Resolved reference chains, keyed by the leak-candidate klass_id pollWatchedTargets()
  // reconstructed each one for.
  struct CachedChain {
    ReferenceChainEvent event;
    jlong source_tag;
    u64 source_search_ns;
  };
  // Bounded by the number of discovered instances across all candidate slots:
  // MAX_LEAK_CANDIDATES_FROM_LT * MAX_DISCOVERED_INSTANCES_PER_CLASS = 5 * 8 = 40, plus up to 5
  // canary chains.
  static constexpr int MAX_RESOLVED_CHAINS = 128;
  // Keyed by frontier tag (individual instance identity), NOT by klass_id.
  std::unordered_map<jlong, CachedChain> _resolved_chains;
  SpinLock _resolved_chains_lock;

  // Chain invalidations deferred by heap callbacks. Both buffers are reserved up front. The
  // ChainInvalidationKind is stored in-band (see encodePendingChainInvalidation()): EVICT entries
  // hold the source tag, REBUILD entries its bitwise complement. Every read and write of both
  // buffers and the overflow flag happens under _pending_chain_invalidations_lock. Overflow is
  // asymmetric: a dropped EVICT cannot happen - an eviction the heap callback asked for must never
  // be silently lost (its live owner would keep re-emitting the rejected chain until start()/stop()),
  // so an EVICT overflow fails closed (clears the cache on the next drain); a dropped REBUILD is
  // self-healing (the next path change or correlation re-queues it) and only leaves a stale cached
  // identity, so it is dropped and logged instead.
  static constexpr int MAX_PENDING_CHAIN_INVALIDATIONS = MAX_RESOLVED_CHAINS;
  // Per-poll cap on applyPendingChainInvalidations()' buildChainEvent() heap walks (each a
  // synchronous FollowReferences-style walk on the BFS thread); eligible REBUILD entries over the
  // cap stay pending for later polls.
  static constexpr int MAX_CHAIN_REBUILDS_PER_POLL = 8;
  std::vector<jlong> _pending_chain_invalidations;
  std::vector<jlong> _draining_chain_invalidations;
  bool _pending_chain_invalidation_overflow = false;
  SpinLock _pending_chain_invalidations_lock;
#ifdef DEBUG
  // Test hook for evicting a scanned chain before write-back; absent from release builds.
  void (*_between_invalidation_scan_and_writeback_for_test)() = nullptr;
#endif

  // Abandoned-search events awaiting Profiler::dump() (profiler.cpp).
  static constexpr int MAX_PENDING_ABANDONED_EVENTS = 16;
  std::vector<ReferenceChainAbandonedEvent> _pending_abandoned_events;
  SpinLock _pending_abandoned_events_lock;

  // Callback-recorded anchor effects, replayed by the owning traversal caller after the JVMTI call
  // returns. Search-owned: reset only at quiescent lifecycle boundaries, never against live scopes.
  AnchorObservationBuffer _anchor_observations;

  // leaky bucket over the wall-clock cost of past searches, gating how soon a *restarted* search
  // may take its first pass - see PainBudget's own comment (painBudget.h) and canAffordNewSearch()
  // below.
  PainBudget _safepoint_pain_budget;
  // Cached refill rate from start(), reused by resetSearchStateForTest() so a test reset rebuilds
  // the budget with the same rate.
  double _pain_budget_refill_rate = 0.0;
  u64 _search_pain_ms;

  // Non-safepoint CPU-time pain budget: gates shouldRunPass() independently of both
  // _safepoint_pain_budget above (which only cools down *restarts*, spent once per finished search)
  // and _pause_pid's per-pass signal (updatePacing(), now fed only the genuine in-safepoint portion
  // of each pass - see runPass()'s own comment).
  PainBudget _cpu_pain_budget;

  // The engine/BFS thread inserts and refreshes the cache. A dump thread may snapshot it and drain
  // exact deferred entries while a traversal is active. _resolved_chains_lock protects every cache
  // access and serializes use of _draining_chain_invalidations; callbacks take only the pending
  // lock. Drains acquire the resolved-cache lock before the pending lock.

  // Fallback cadence between passes.
  static constexpr u64 PASS_CADENCE_NS = 1000000000ULL; // 1s

  // Heap-wide time-to-OOM urgency threshold (LivenessTracker::secondsToOOM()). It has two uses:
  // (a) isUrgent()'s latch threshold (released via OOM_URGENT_RELEASE_S below); the latch is
  //     consumed by runPass()'s no-progress abandonment branch, which it suppresses while latched;
  // (b) updateUrgentAdmission()'s emergency band - a real (non-negative) projection below it -
  //     where tracking admission goes to 100% without heap-growth evidence.
  // It never authorizes starting a search - urgency never stands in for
  // selectLeakCandidates()'s per-klass gate (see hasLeakSignal()).
  static constexpr double OOM_URGENT_THRESHOLD_S = 300.0; // 5 minutes

  // Release side of OOM_URGENT_THRESHOLD_S's hysteresis (see _urgent_latched).
  static constexpr double OOM_URGENT_RELEASE_S = 2 * OOM_URGENT_THRESHOLD_S;
  static constexpr int URGENT_RELEASE_CONSECUTIVE = 5;

  // Horizon over which threadLoop() ramps the pause target and cadence toward their urgent ceilings
  // as secondsToOOM() falls, once it reports a confirmed rising trend (see secondsToOOM()'s own
  // NOT_RISING gate — a non-negative value already means real growth, not noise).
  static constexpr double OOM_RAMP_START_S = 1800.0; // 30 minutes

  // Ceilings the pause target and cadence ramp toward as secondsToOOM() approaches zero within
  // OOM_RAMP_START_S: the ramp is exponential (slow near OOM_RAMP_START_S out, aggressive near OOM)
  // since the process is likely to die anyway and diagnostic data collected right before that is
  // worth spending STW time and CPU on.
  static constexpr long URGENT_PAUSE_TARGET_MS = 100; // ceiling STW ms per pass
  static constexpr u64 URGENT_CADENCE_NS = 10000000ULL;  // 10ms floor between passes

  // Auto-scaled default for _first_pass_budget when Arguments::_reference_chains_first_pass_budget
  // is unset (0) - see _first_pass_budget's own comment for why plain _budget is the wrong
  // fallback.
  static constexpr int AUTO_FIRST_PASS_BUDGET_MULTIPLIER = 50;
  static constexpr int AUTO_FIRST_PASS_BUDGET_CAP = 200000;

  // Minimum wall-clock gap between root/stack-ref enumeration attempts (runPassManualWalk()'s
  // IterateOverReachableObjects call). Every attempt deoptimizes every compiled frame holding a
  // scalar-replaced object (one VM_DeoptimizeFrame each, re-created by the JIT between attempts),
  // so a truncated attempt must never retry on the very next pass.
  static constexpr u64 ROOT_ENUM_MIN_INTERVAL_NS = 2000000000ULL; // 2s

  // Interval extension per millisecond of measured in-safepoint cost of the last attempt: an
  // attempt that held the VM for 100ms pushes the next one out by a further 2s; the cap bounds it.
  static constexpr u64 ROOT_ENUM_INTERVAL_NS_PER_COST_MS = 20000000ULL; // 20ms per cost ms

  // Upper bound: only enumeration admits new threads and JNI globals, so an expensive attempt
  // stretches the interval but never disables it.
  static constexpr u64 ROOT_ENUM_MAX_INTERVAL_NS = 30000000000ULL; // 30s

  // Pause-time pacing controller: bounds and conversion constants for updatePacing()'s
  // budget/cadence adjustment - see that method's own comment for the full mechanism.
  static constexpr int MIN_EFFECTIVE_BUDGET = 2000;

  // Bounds for _effective_cadence_ns. The lower bound is not 0: threadLoop() sleeps for exactly
  // this many nanoseconds each loop iteration (below), so a true 0 would busy-loop the BFS thread.
  static constexpr u64 MIN_EFFECTIVE_CADENCE_NS = 10000000ULL;      // 10ms

  // Fixed minimum spacing between passes, independent of updatePacing()'s output: the controller
  // paces each pass's pause LENGTH, not the pass RATE - without this floor a cheap expansion pass
  // relaxes _effective_cadence_ns to MIN_EFFECTIVE_CADENCE_NS and admits ~100 safepointing passes/s.
  static constexpr u64 MIN_PASS_SPACING_NS = 100000000ULL; // 100ms
  static constexpr u64 MAX_EFFECTIVE_CADENCE_NS = PASS_CADENCE_NS * 4; // 4s

  // Conversion factor from "edges of budget signal updatePacing()'s clamp could not absorb" to a
  // cadence adjustment in nanoseconds.
  static constexpr u64 CADENCE_NS_PER_EDGE_OVERFLOW = 1000000ULL; // 1ms/edge

  // Budget-borrowing (see _borrowed_budget's own comment): how many consecutive
  // comfortably-under-target passes (BORROW_UNDER_TARGET_FRACTION) must be observed before
  // updatePacing() starts growing _borrowed_budget at all.
  static constexpr int BORROW_WARMUP_PASSES = 5;

  // Budget-borrowing: a pass counts toward BORROW_WARMUP_PASSES/keeps _borrowed_budget only when
  // pass_ms is at most this fraction of _pause_target_ms - deliberately stricter than merely "under
  // the ceiling" (which the ordinary _effective_budget clamp already guarantees), so growth is
  // gated on *comfortable* headroom, not on shaving the pass in just under the wire.
  static constexpr double BORROW_UNDER_TARGET_FRACTION = 0.5;

  // Budget-borrowing: hard cap on how far updatePacing() may grow (_budget + _borrowed_budget)
  // above _budget alone - _borrowed_budget itself is clamped so the resulting ceiling never exceeds
  // _budget * BORROW_CEILING_MULTIPLIER.
  static constexpr int BORROW_CEILING_MULTIPLIER = 4;

  // Budget-borrowing: fraction of _budget by which _borrowed_budget grows on each pass once
  // BORROW_WARMUP_PASSES has been reached - a fraction of the configured budget rather than of the
  // current borrowed amount, so growth stays linear (predictable, boundable within a known number
  // of passes) rather than compounding.
  static constexpr double BORROW_GROWTH_FRACTION = 0.25;

  // Agent-owned BFS thread; startThread()/stopThread() own its lifecycle.
  pthread_t _thread;
  // Atomic, not volatile: on a weakly-ordered CPU (e.g. arm64) a volatile stopThread() write could
  // become visible to threadLoop() late, missing the shutdown request on one wakeup and looping an
  // extra cycle before pthread_join() unblocks it.
  std::atomic<bool> _running;
  // False from startThread() until stopThread() has joined the BFS thread; true when no thread
  // exists or it was joined. A failed join leaves it false so callers do not tear down state the
  // thread may still reach.
  bool _thread_joined = true;
#ifdef DEBUG
  // Test hook replacing pthread_join() in stopThread() to inject a join failure; absent from release builds.
  int (*_join_thread_for_test)(pthread_t, void**) = nullptr;
#endif

  // Cooperative-cancellation flag for an in-flight JVMTI FollowReferences walk: stopThread() sets
  // this before pthread_kill()/pthread_join() (that signal alone cannot interrupt a call already
  // inside the JVM/JVMTI implementation), and heapReferenceCallback() checks it on every
  // invocation, aborting the walk within one callback rather than letting pthread_join() block
  // until the walk finishes on its own - see both methods' own comments.
  std::atomic<bool> _abort_pass_requested;

  // Wall-clock deadline for the pass currently in flight (OS::nanotime() ticks; 0 = no deadline).
  u64 _pass_deadline_ns = 0;

  // Root-enumeration pause cap, armed as an absolute deadline for the duration of one
  // IterateOverReachableObjects() call; heapRootCallback()/stackRefCallback() abort (truncated)
  // when it passes. 0 outside root enumeration and when the cap ladder has disabled itself
  // (see ROOT_ENUM_PAUSE_CAP_* above).
  u64 _root_enum_deadline_ns = 0;

  // Current root-enumeration pause cap, ns (0 = disabled). Starts at ROOT_ENUM_PAUSE_CAP_INIT_NS;
  // escalated by onRootEnumCapTruncated(), kept or stepped down by onRootEnumCompleted().
  u64 _root_enum_pause_cap_ns = ROOT_ENUM_PAUSE_CAP_INIT_NS;

  // Last time root/stack-ref enumeration actually ran (OS::nanotime() ticks; 0 before the search's
  // first pass).
  u64 _last_root_enum_ns = 0;

  // In-safepoint milliseconds spent inside the most recent root/stack-ref enumeration attempt,
  // including the unconditional all-thread EA deoptimization the JVM performs before its heap
  // walk (see ROOT_ENUM_MIN_INTERVAL_NS's comment). Extends the next attempt's interval floor
  // (rootEnumIntervalFloorNs()); 0 until the first attempt completes.
  u64 _last_root_enum_safepoint_ms = 0;

  // Set when a root/stack-ref enumeration attempt ends truncated or errored: unenumerated roots
  // may still hold reachable chains. Cleared on a completed attempt, by restartSearch(), and by
  // resetSearchStateForTest(); runPass()'s termination ladder treats it as pending frontier.
  bool _root_enum_incomplete = false;
  // The last incomplete root attempt and the shared source-qualified report-attempt sequence.
  u32 _last_root_enum_attempt_id = 0;
  u32 _root_report_attempt_sequence = 0;
  // The FIRST attempt of the current incomplete root-enumeration retry sequence (0 when no
  // sequence is open). An ongoing sequence widens the recognized-stamp window in
  // rootReportCompleted() to every attempt of the sequence, so alternating oversized groups
  // cannot ping-pong each other out of the durable index; it expires when an attempt completes.
  // BFS-thread-only, like the fields above.
  u32 _root_enum_retry_base_attempt_id = 0;

  // Consecutive root-enumeration attempts ended by a JVMTI error; reset by any successful
  // attempt, restartSearch(), and resetSearchStateForTest(). At MAX_CONSECUTIVE_ENUM_ERRORS the
  // ladder abandons the search (ROOT_ENUM_ERROR) - the only bound when ttl=0.
  u32 _consecutive_enum_errors = 0;

  // JNI tests toggle this flag while the BFS thread can read it; keep accesses atomic.
  // DEBUG-only: no release code reads it, so it is compiled out entirely.
#ifdef DEBUG
  std::atomic<bool> _root_enum_error_injection{false};
#endif

  ReferenceChainTracker()
      : _enabled(false),
        _frontier(nullptr), _configured_frontier_cap(0),
        _last_class_map_generation(0),
        _last_resolved_class_count(0),
        _last_static_field_class_count(-1),
        _static_field_sweep_cursor(0),
        _static_field_sweep_cycle_truncated(false),
        _static_field_sweep_lap_boundary_shifted(false),
        _gc_start_epoch(0),
        _gc_finish_epoch(0), _next_tag(1),
        _hop_cap(0), _budget(0), _first_pass_budget(0), _ttl_ms(0), _pause_target_ms(0),
        _effective_pause_target_ms(0), _passes_since_last_progress(0),
        _passes_since_last_candidate_progress(0), _last_candidate_progress_mark(0),
        _canary_backoff_mult(1), _canary_pass_ema_ms(0),
        _last_canary_pass_ns(0), _oom_ramp_active(false),
        _canary_stuck_restart_count(0),
        _effective_budget(0), _effective_cadence_ns(PASS_CADENCE_NS),
        _pause_pid(1, 1.0, 1.0, 1.0, 1, 1.0), _search_started(false),
        _tags_released(true), _urgent_latched(false),
        _urgent_release_ticks(0),
        _urgency_budget_boosted(false), _configured_budget(0),
        _admission_growth_baseline(0), _admission_sample_seq(0), _admission_decision(false),
        _search_state(SearchState::RUNNING),
        _abandon_reason(SearchAbandonReason::NONE), _search_start_ns(0),
        _last_pass_ns(0),
        _passes_run(0),
        _root_kind_rotation_cursor(1),
        _stale_expanded_rotation_cursor(1),
        _thread_walk_anchor_cursor(0),
        _thread_walk_consecutive_failures(0),
        _safepoint_pain_budget(0.0), _search_pain_ms(0), _cpu_pain_budget(0.0),
        _thread(), _running(false), _abort_pass_requested(false) {
    _pending_chain_invalidations.reserve(MAX_PENDING_CHAIN_INVALIDATIONS);
    _draining_chain_invalidations.reserve(MAX_PENDING_CHAIN_INVALIDATIONS);
  }

  void onGCStart();
  void onGCFinish();

  static void *threadEntry(void *self) {
    ((ReferenceChainTracker *)self)->threadLoop();
    return nullptr;
  }
  void threadLoop();

  // Runs a pass when the GC-finish epoch advanced or the cadence elapsed. The two-arg form
  // consumes the caller's per-iteration OOM projection (threadLoop()'s single secondsToOOM()
  // read, passed down to the restart gate and the urgency latch so every decision of one
  // iteration sees the same sample); the one-arg form reads secondsToOOM() once and forwards
  // (JNI shouldRunPassForTest(), gtest accessors). Both authorizations are subject to the
  // minimum pass spacing in shouldRunPass() - see its own comment.
  bool shouldRunPass(u64 now_ns);
  bool shouldRunPass(u64 now_ns, double seconds_to_oom);

  // Wall-clock interval the next root/stack-ref enumeration attempt must wait out since
  // _last_root_enum_ns: ROOT_ENUM_MIN_INTERVAL_NS extended by the measured in-safepoint cost of
  // the last attempt (ROOT_ENUM_INTERVAL_NS_PER_COST_MS), capped at ROOT_ENUM_MAX_INTERVAL_NS.
  u64 rootEnumIntervalFloorNs() const;

  // Whether runPassManualWalk() should run root/stack-ref enumeration this pass: always on the
  // search's first pass, otherwise only once rootEnumIntervalFloorNs() above has elapsed since
  // _last_root_enum_ns, the last attempt (truncated attempts included - see
  // ROOT_ENUM_MIN_INTERVAL_NS's comment for why retries get no fast lane).
  bool shouldRunRootEnum(u64 now_ns, bool manual_first_pass) const;

  // Cheap probe (max=1, not the real poll pollWatchedTargets() makes) into LivenessTracker's
  // population-trend table: true if at least one klass shows a positive population slope worth
  // chasing. Always false when no leak-signal source (generations or liveheap tracking) is
  // active - the population table and heap-floor ring never fill without one, and a search
  // would run whole-heap BFS passes with zero candidates for zero diagnostic value.
  // seconds_to_oom is the caller's projection: used only for the gate's debug/test log
  // (TEST_LOG_SUMMARY); it does not affect the decision - the urgency latch was already
  // advanced once per iteration in publishUrgencyState(), and hasLeakSignal() reads it
  // (_urgent_latched) read-only, never re-reading secondsToOOM().
  bool hasLeakSignal(double seconds_to_oom);

  // Latched, hysteretic view of LivenessTracker::secondsToOOM() crossing OOM_URGENT_THRESHOLD_S -
  // see _urgent_latched for the latch/release rules and why the raw comparison flaps. The machine
  // runs once per iteration in publishUrgencyState() on the caller's projection; runPass() and
  // hasLeakSignal() consume it read-only via urgencyLatched().
  bool isUrgent(double seconds_to_oom) const;
  // Read-only view of the latch (see isUrgent()).
  bool urgencyLatched() const { return _urgent_latched; }

  // Computes the 100% tracking-admission decision. Outside the emergency band
  // the decision is re-evaluated only when a new heap-floor sample arrives and
  // is retained between samples (threadLoop() iterates far more often than GCs
  // record samples); maintains _admission_growth_baseline,
  // _admission_sample_seq and _admission_decision. Raw `urgent` still
  // drives the budget/cadence ramp; admission alone is additionally gated on
  // heap growth evidence outside the emergency band - see
  // _admission_growth_baseline's comment for why band residence is not
  // sufficient, and OOM_URGENT_THRESHOLD_S for the emergency split.
  bool updateUrgentAdmission(double seconds_to_oom, bool urgent);

  // Shared urgency/admission reset (stop()/resetSearchStateForTest()/resetUrgencyForTest()) and
  // episode close - see the definitions in referenceChains.cpp.
  void resetUrgencyState();
  void closeUrgencyEpisode();

  // Publishes one threadLoop() iteration's urgency: _oom_ramp_active follows the raw band
  // (`urgent`) for shouldRunPass()'s canary-backoff bypass; LivenessTracker's 100% tracking boost
  // (setUrgentTracking()) follows updateUrgentAdmission()'s growth-gated decision, never raw
  // `urgent`. Extracted from threadLoop() so the wiring is testable without a BFS thread.
  void publishUrgencyState(double seconds_to_oom, bool urgent);

  // threadLoop()'s per-iteration OOM ramp: pause target, cadence and the urgency budget
  // boost/restore, keyed on the raw band comparison (never the latch). The cadence ramps only while
  // a search is running; an urgent iteration with no search running holds PASS_CADENCE_NS. Returns
  // that raw `urgent` so the caller needs no second evaluation.
  bool applyOomRamp(double seconds_to_oom);

  // Search restart gate: true once _safepoint_pain_budget has
  // drained back to zero (canStartNow()) *and* the root-enum interval floor
  // (rootEnumIntervalFloorNs(), measured from _last_root_enum_ns; waived while it is still 0) has
  // elapsed *and* hasLeakSignal() above reports at least one leak
  // candidate. The two-arg form consumes the caller's projection; the one-arg form reads
  // secondsToOOM() once and forwards.
  bool canAffordNewSearch(u64 now_ns);
  bool canAffordNewSearch(u64 now_ns, double seconds_to_oom);

  // Resets every per-search field back to its just-constructed value so the next runPass() call
  // takes the "first pass of a search" branch again, exactly like a fresh ReferenceChainTracker
  // would.
  void restartSearch();

  // Marks every entry still queued in _pending_expand EXPANDED and drains the queue.
  void markAllFrontierExpanded();

  // Resolves pending frontier entries via GetObjectsWithTags (dead objects prune for free), then
  // expands each with FollowReferences.
  void expandFrontier(jvmtiEnv *jvmti, JNIEnv *jni, int hop_cap, int budget,
                       int *edges_admitted, bool *truncated,
                       bool *frontier_cap_hit, u64 *safepoint_ns);

  // Static-field counterpart to heapRootCallback()'s GC-root enumeration:
  // IterateOverReachableObjects's root/stack-ref callbacks never report a class's static fields
  // (there is no jvmtiHeapRootKind for STATIC_FIELD - translateHeapRootKind()'s own comment), so
  // without this call an object retained only via `SomeClass.staticField` is never discovered by
  // either root enumeration or expandFrontier() (which only descends from already-admitted,
  // non-class frontier entries - class objects are never admitted, see heapReferenceCallback()'s
  // own comment).
  void admitStaticFieldRoots(jvmtiEnv *jvmti, JNIEnv *jni, int hop_cap,
                              int budget, int *edges_admitted,
                              bool *truncated, bool *frontier_cap_hit,
                              bool *cycle_complete, u64 *safepoint_ns);

  // Clears every live JVMTI tag this search still owns; frontier metadata is kept so
  // reconstructChain() keeps working.
  bool releaseSearchTags(jvmtiEnv *jvmti, JNIEnv *jni);

  // Feeds the measured pass duration into _pause_pid and rescales the effective budget and
  // cadence; _budget remains the hard ceiling.
  void updatePacing(u64 pass_wall_ns);

  // Root/stack-ref enumeration passes never reach updatePacing() (runPass()'s own comment: their
  // fixed dispatch cost would wrongly throttle _effective_budget for every unrelated later pass),
  // but a slow one still spends real pause-time-SLO budget the borrow ceiling promised was safe to
  // hand out.
  void maybeRevokeBorrowForRootEnumPass(u64 pass_wall_ns);

  // Tags every not-yet-tagged loaded class (GetLoadedClasses()) with a
  // ClassTagAllocator::getOrMint() tag and resolves its name into _class_tags, via the same
  // GetClassSignature + normalizeClassSignature + Profiler::lookupClass sequence
  // ObjectSampler::recordAllocation() already uses (objectSampler.cpp:76-90) - reusing that
  // normalization helper rather than re-deriving it.
  void resolveLoadedClasses(jvmtiEnv *jvmti, JNIEnv *jni);

  // jvmtiHeapReferenceCallback for runPass()'s FollowReferences call (see runPass() below for the
  // full walk).
  static jint JNICALL heapReferenceCallback(
      jvmtiHeapReferenceKind reference_kind,
      const jvmtiHeapReferenceInfo *reference_info, jlong class_tag,
      jlong referrer_class_tag, jlong size, jlong *tag_ptr,
      jlong *referrer_tag_ptr, jint length, void *user_data);

  // Outcome of admitObject() below - lets each of its two call sites (heapReferenceCallback() above
  // and the IterateOverReachableObjects root/ stack-ref callbacks, both in referenceChains.cpp)
  // translate the same admission decision into its own callback-shape-appropriate return
  // value/truncation flag, instead of duplicating the decision twice.
  enum class AdmitResult {
    ALREADY_ADMITTED, // *tag_ptr != 0: nothing to do, not a truncation
    HOP_CAP,          // depth >= hop_cap: not admitted, not a truncation
    BUDGET_EXHAUSTED,  // edges_admitted >= budget: this pass's cap
    FRONTIER_CAP_HIT,  // FrontierTable::insert() itself is full: stops
                       // admitting new entries but does not itself abandon the search (see
                       // runPass()'s frontier_cap_hit handling - the no-progress detector abandons
                       // only if the frontier then stops growing)
    ADMITTED,
  };

  // First-discovery admission core: factored out of heapReferenceCallback()'s inline admission
  // branch so the manual-walk driver's root/stack-ref callbacks stay in sync with FollowReferences'
  // own admission by construction, not by copy-paste.
  AdmitResult admitObject(FrontierTable *frontier, int hop_cap, int budget,
                           int *edges_admitted, jlong *tag_ptr,
                           jlong parent_tag, u32 referrer_klass, u32 depth,
                           u8 root_kind, jlong class_tag,
                           bool priority = false,
                           jint edge_field_index = -1, u8 edge_kind = 0,
                           jlong edge_referrer_class_tag = 0);

  // Called by admitObject() on every successful ADMITTED result (root or non-root, ordinary or
  // priority) - the single shared admission path, so this needs no duplicate call site at
  // heapReferenceCallback()/ heapRootCallback()/stackRefCallback().
  void trackLeakAccumulation(FrontierTable *frontier, jlong class_tag,
                              jlong parent_tag, jlong tag);

  // Record a discovered instance for a watched candidate class: store its frontier tag in the
  // class's discovery slots so pollWatchedTargets() can build its chain event.
  void buildDiscoveredInstanceChains(jvmtiEnv *jvmti, JNIEnv *jni,
                                    u32 klass_id, u64 current_search_ns);

  enum class CacheInvalidationMode : u8 {
    SYNCHRONOUS,
    DEFERRED
  };

  void recordDiscoveredInstance(u32 klass_id, jlong frontier_tag,
                                bool leak_correlated,
                                CacheInvalidationMode invalidation_mode,
                                const jlong *resolved_chain_tags,
                                int resolved_chain_tag_count);

  // One-time retroactive catch-up for a klass_id the moment it FIRST enters _watched_leak_klass_ids
  // (pollWatchedTargets() calls this only for the newly-added ids in each refresh, never for ones
  // already being watched).
  void seedLeakAccumulationForNewlyWatchedKlass(u32 klass_id);

  // Upgrades root_kind when a rediscovered heap root is more durable; testable without a JVMTI mock.
  // On success `upgraded_class_tag` (when non-null) receives the entry's class tag; it never
  // touches the anchor index.
  bool maybeUpgradeRootAttachedRootKind(FrontierTable *frontier, jlong tag,
                                        u8 new_root_kind,
                                        jlong *upgraded_class_tag = nullptr);

  // Applies the first `count` journal records in arrival order, then adds one static-resweep
  // request if `static_retry`. Runs only from ReferenceChainAnchorObservationScope::flush(), never
  // from a heap callback.
  void replayAnchorObservations(const AnchorObservation *records, u32 count,
                                bool static_retry);

  // True if `tag` is already sitting in _priority_expand - either queued earlier this same pass by
  // the other rotation collector, or left over from a prior pass's truncated batch
  // (expandFrontier() leaves those at the front of the queue for a later retry rather than popping
  // them).
  bool isQueuedForRotation(jlong tag) const {
    return _priority_expand_set.contains(tag);
  }

  // Re-queues transient-rooted expanded entries so a durable root can supersede a stale
  // attribution.
  std::vector<jlong> collectStaleRootKindEntriesForRotation(int max_count);

  // Bounded rotating re-expansion for stale mutable fields. expandFrontier() marks each entry
  // EXPANDED once, so this rotation is needed to observe replacements such as HashMap.table resize.
  std::vector<jlong> collectStaleExpandedEntriesForRotation(int max_count);

  // Bounded rotating re-expansion targeting the accumulation point of a klass LivenessTracker has
  // flagged as growing (LivenessTracker:: topKlassesByGenerationCount(), _watched_leak_klass_ids) -
  // the design's actual targeted tier.
  std::vector<jlong> collectLeakAccumulationCandidatesForRotation(
      int max_count);

  // CANDIDATE-SCOPED REACH: bounded descend walk from an anchor object.
  // Borrows `scope` (owned and flushed by the caller); `*anchor_observation_overflow` reports a
  // full journal. Returns the FollowReferences() error code: a failed descent must not be
  // reported as walked, or the caller marks a first look served without any walk.
  jvmtiError descendFromAnchor(jvmtiEnv *jvmti, JNIEnv *jni,
                               ReferenceChainAnchorObservationScope &scope,
                               jobject anchor, jlong anchor_tag, u32 anchor_depth,
                               jlong anchor_descend_class_tag, int budget,
                               int *edges_admitted, bool *truncated,
                               bool *frontier_cap_hit, u64 *safepoint_ns,
                               bool *anchor_observation_overflow);

  // Candidate-scoped reach for thread-retained leaks (ThreadLocal-held caches and thread-owned
  // collections): per pass, walk up to THREAD_WALK_MAX_ANCHORS of the current
  // candidates' qualifying tids' live Thread objects (registerThreadObject()'s map above) with
  // descendFromAnchor() (anchor-gated to ThreadLocalMap, see above).
  void walkCandidateThreadLocals(jvmtiEnv *jvmti, JNIEnv *jni, int budget,
                                 int *edges_admitted, bool *truncated,
                                 bool *frontier_cap_hit, u64 *safepoint_ns);

  // Selects durable roots and indexed collections (including reparented ones)
  // with a tiered cursor: leak-tagged, fresh, containers, then other roots fairly.
  // When non-null, `fresh_picked` receives every fresh-lane pick (tag + own_class_tag) this
  // call selected - the caller requeues the picks the walk did not consume back to the fresh
  // queue's front, since selection no longer marks a picked anchor served.
  std::vector<jlong> collectStaticFieldAnchorsForRotation(
      int max_count, std::vector<FreshAnchor> *fresh_picked = nullptr);
  bool isSelectableAnchor(const FrontierEntry &entry, jlong own_class_tag) const;
  // Callback and replay are serialized on the BFS thread, so callback-time reads see prior flushes.
  bool isAnchorIndexed(jlong tag) const { return anchorSidecarValid(tag); }
  // Sidecar membership and access. tag >= 1 always holds for minted tags; a tag outside the
  // directory's span, or inside a never-allocated page, was never anchor-admitted in this tag
  // generation.
  bool anchorSidecarValid(jlong tag) const {
    if (tag < 1) {
      return false;
    }
    size_t page_idx = ((size_t)tag - 1) >> STATIC_ANCHOR_SIDECAR_PAGE_BITS;
    const StaticAnchorSidecarPage *page =
        page_idx < _static_anchor_sidecar.size() ? _static_anchor_sidecar[page_idx].get() : nullptr;
    return page != nullptr &&
           page->slots[((size_t)tag - 1) & (STATIC_ANCHOR_SIDECAR_PAGE_SLOTS - 1)]
               .epoch == _static_anchor_sidecar_epoch;
  }
  StaticAnchorSidecarEntry *anchorSidecarGet(jlong tag) {
    return anchorSidecarValid(tag)
               ? &_static_anchor_sidecar[((size_t)tag - 1) >> STATIC_ANCHOR_SIDECAR_PAGE_BITS]
                    ->slots[((size_t)tag - 1) & (STATIC_ANCHOR_SIDECAR_PAGE_SLOTS - 1)]
               : nullptr;
  }
  const StaticAnchorSidecarEntry *anchorSidecarGet(jlong tag) const {
    return anchorSidecarValid(tag)
               ? &_static_anchor_sidecar[((size_t)tag - 1) >> STATIC_ANCHOR_SIDECAR_PAGE_BITS]
                    ->slots[((size_t)tag - 1) & (STATIC_ANCHOR_SIDECAR_PAGE_SLOTS - 1)]
               : nullptr;
  }
  // Assigns the slot for tag (allocating its page; tags in untouched pages of an existing
  // directory stay epoch-0 invalid until admitted).
  void anchorSidecarAssign(jlong tag, jlong class_tag, size_t pos) {
    size_t page_idx = ((size_t)tag - 1) >> STATIC_ANCHOR_SIDECAR_PAGE_BITS;
    if (page_idx >= _static_anchor_sidecar.size()) {
      _static_anchor_sidecar.resize(page_idx + 1);
    }
    StaticAnchorSidecarPage *page = _static_anchor_sidecar[page_idx].get();
    if (page == nullptr) {
      // () value-initializes: untouched slots of a fresh page stay epoch 0 (never admitted).
      page = new StaticAnchorSidecarPage();
      _static_anchor_sidecar[page_idx].reset(page);
    }
    page->slots[((size_t)tag - 1) & (STATIC_ANCHOR_SIDECAR_PAGE_SLOTS - 1)] =
        StaticAnchorSidecarEntry{class_tag, (u32)pos, _static_anchor_sidecar_epoch};
    _static_anchor_indexed_count++;
  }
  void anchorSidecarErase(jlong tag) {
    if (!anchorSidecarValid(tag)) {
      return;
    }
    _static_anchor_sidecar[((size_t)tag - 1) >> STATIC_ANCHOR_SIDECAR_PAGE_BITS]
        ->slots[((size_t)tag - 1) & (STATIC_ANCHOR_SIDECAR_PAGE_SLOTS - 1)]
        .epoch = 0;
    _static_anchor_indexed_count--;
  }
  // Frees every page and the directory (restartSearch()'s retain bound, stop()'s
  // recording-boundary release). The epoch stays as the caller set it.
  void releaseAnchorSidecarPages() {
    _static_anchor_sidecar.clear();
    _static_anchor_sidecar.shrink_to_fit();
  }
  // True when an indexed anchor still carries the admission-time class tag 0 and this report
  // carries its resolved tag: the stamp dedup suppresses the repeated sighting, so the caller
  // must journal the re-enlist for replay's 0-to-resolved upgrade to run. The zero-tag count
  // gate makes this a no-op for a fully resolved index.
  bool indexedAnchorNeedsClassTagRefresh(jlong tag, jlong class_tag) const {
    if (class_tag == 0 || _indexed_zero_class_tag_count == 0) {
      return false;
    }
    const StaticAnchorSidecarEntry *known = anchorSidecarGet(tag);
    return known != nullptr && known->class_tag == 0;
  }
  // True when the tag sits in the capped local share (a subset of the durable index).
  bool isLocalShareIndexed(jlong tag) const {
    return _local_anchor_tags.count(tag) > 0;
  }
  // Fast path for the callback's promotion gate: most recordings never index a local holder,
  // and the gate runs per durable root edge inside the JVMTI enumeration callback.
  bool isLocalShareEmpty() const { return _local_anchor_tags.empty(); }
  // Advances past pending entries already confirmed as containers; both callers share this scan.
  void advancePendingLocalAnchorEvictionCursor();
  // Normalize the pending eviction cursor once before root callbacks so their gate stays O(1).
  void preparePendingLocalAnchorEvictionCursor();
  // Mirrors noteLocalRootHolder()'s current admission limits without changing pending state.
  bool localHolderNeedsObservation(jlong tag, jlong own_class_tag) const;
  // Mirrors pushAtRiskStaticAnchor() so callbacks do not stage known queue no-ops.
  bool atRiskAnchorNeedsObservation(jlong tag, u32 klass_id) const;
  // Bounds LOCAL records by free index slots, pending slots, and displaceable pending entries.
  // Only replay mutates these counts, after the same-thread traversal completes.
  // The test override lets journal-overflow tests deliberately stage a larger prefix.
  u32 localStagingAbsorbable() const {
#ifdef UNIT_TEST
    if (_local_staging_budget_override_for_test != 0) {
      return _local_staging_budget_override_for_test;
    }
#endif
    size_t index_room = _local_anchor_tags.size() < LOCAL_ANCHOR_INDEX_CAP
                            ? LOCAL_ANCHOR_INDEX_CAP - _local_anchor_tags.size()
                            : 0;
    size_t buffer_room = PENDING_LOCAL_ANCHOR_CAP - _pending_local_anchors.size();
    return (u32)(index_room + buffer_room + _pending_local_evictable_count);
  }
  // At-risk anchor push: deduped, capped, and quota-limited per klass.
  void pushAtRiskStaticAnchor(jlong tag, u32 klass_id);
  // Add `tag` to _static_anchor_index if its root_kind is a durable anchor-tier kind (STATIC_FIELD
  // or JNI_GLOBAL).
  void addToStaticAnchorIndex(jlong tag, jlong own_class_tag, u8 root_kind);
  // Shared deduplicated index insertion for durable roots and local holders.
  void indexAnchorForRotation(jlong tag, jlong own_class_tag);
  // Replays a stack/JNI-local holder observation: indexes a confirmed container (under
  // LOCAL_ANCHOR_INDEX_CAP), ignores a classified non-container, and parks an unclassified holder
  // (or one met at the cap) in the capped _pending_local_anchors buffer; at a full buffer a
  // confirmed container evicts the oldest not-confirmed entry. Not called from heap callbacks.
  void noteLocalRootHolder(jlong tag, jlong own_class_tag);
  // BFS thread, after reconcileAnchorClassShapes(): indexes pending holders confirmed as
  // containers, drops the rest, and empties the pending buffer.
  void resolvePendingLocalAnchors();
  // Removes local-holder index entries that are no longer selectable (dead or demoted). Scans only
  // the local share and runs at most once per resolvePendingLocalAnchors() call at the cap.
  // Returns the number of removed entries.
  size_t compactLocalAnchors();
  // Removes tags absent from walkStaticFieldAnchors()'s GetObjectsWithTags() resolution - a
  // collected anchor can never be walked again, so its slot is reclaimed instead of waiting for
  // FIFO eviction (and a dead local container would otherwise keep its selectable EXPANDED
  // frontier record until a search restart cleared the frontier).
  void removeMissingAnchors(const std::vector<jlong> &missing);
  // Stable compaction preserves index order and parallel class-tag alignment.
  // Durable eviction keeps pending turns; removal paths clear them.
  // Sorted-tag variant: same compaction, membership via binary search. The set version
  // delegates through one reused scratch; the eviction path feeds its own sorted vector
  // directly (zero allocations per eviction).
  void eraseAnchorEntriesSorted(const std::vector<jlong> &removed,
                                bool preserve_pending_turns);
  void eraseAnchorEntries(const std::unordered_set<jlong> &removed,
                          bool preserve_pending_turns = false);
  // FIFO-evicts the oldest durable entries down to cap - DURABLE_ANCHOR_EVICT_BATCH.
  // Pending first-look turns survive eviction; the index remains bounded.
  // Local-share entries are never evicted here. Returns the number evicted.
  size_t evictOldestDurableAnchors();

  // Classifies whether `klass` implements java/util/Collection or java/util/Map with two JNI
  // IsAssignableFrom calls against the resolved interface global refs; the JVM answers
  // conclusively, so the caller must have resolved the interfaces first
  // (resolveContainerInterfaces()).
  AnchorClassShape classImplementsContainerOrMap(JNIEnv *jni, jclass klass);

  // Resolve _collection_iface_class/_map_iface_class once; returns false if the interfaces
  // cannot be resolved yet (leaves the missing one at nullptr so the next call retries).
  bool resolveContainerInterfaces(JNIEnv *jni);

  // Reconcile up to ANCHOR_SHAPE_RECONCILE_BUDGET unknown anchor classes per pass.
  // One GetObjectsWithTags call resolves their class objects before classification.
  void reconcileAnchorClassShapes(jvmtiEnv *jvmti, JNIEnv *jni);
  // Pure (no JNI) collection step of reconcileAnchorClassShapes(): up to
  // ANCHOR_SHAPE_RECONCILE_BUDGET distinct non-zero class tags absent from _class_shape_cache,
  // pending local holders first (buffer order), then indexed anchors (index order). Read-only.
  std::vector<jlong> collectUnclassifiedAnchorClassTags() const;
  // Pops up to max_count AtRiskAnchor entries off _static_anchor_fifo's front into `out`
  // (appending), decrementing each popped entry's class occupancy in
  // _static_anchor_fifo_klass_counts (erased at zero, so the map tracks the FIFO's live contents),
  // and re-derives the set from the deque's remaining contents (PriorityExpandSet's tombstone-free
  // rebuildFrom contract).
  int drainStaticAnchorFifo(int max_count, std::vector<AtRiskAnchor> &out);
  // Pushes `entries` back to _static_anchor_fifo's FRONT in reverse order (preserving FIFO order),
  // re-incrementing each entry's class occupancy, and rebuilds the set - the truncated-walk requeue
  // path.
  void requeueStaticAnchorFifoFront(const std::vector<AtRiskAnchor> &entries);
  // Pushes fresh-lane picks whose walk never happened back to _static_anchor_fresh_queue's FRONT
  // in reverse order (preserving admission order). Their FIRST_LOOK_PENDING flag is untouched -
  // the flag is spent only by the post-descent serving (or by the selection-time spending of the
  // fresh-room overflow drain).
  void requeueStaticAnchorFreshFront(
      const std::vector<FreshAnchor> &entries);
  // When non-null, receives the tags of RESOLVED-but-unwalked anchors at the truncation break point
  // - GetObjectsWithTags may return fewer anchors than requested (dead tags drop out) in its own
  // order, so the caller cannot recover the un-walked set from a consumed index; the walk hands the
  // exact tags back instead.
  // Borrows the caller's `scope`; on journal overflow `unwalked` also receives the partially
  // walked anchor and `*anchor_observation_overflow` is set.
  void walkStaticFieldAnchors(jvmtiEnv *jvmti, JNIEnv *jni,
                              ReferenceChainAnchorObservationScope &scope,
                              const std::vector<jlong> &anchor_tags,
                              int budget, int *edges_admitted, bool *truncated,
                              bool *frontier_cap_hit, u64 *safepoint_ns,
                              bool *anchor_observation_overflow,
                              std::vector<jlong> *unwalked = nullptr);

  // jvmtiHeapRootCallback/jvmtiStackReferenceCallback for runPassManualWalk()'s
  // IterateOverReachableObjects call (referenceChains.cpp).
  static jvmtiIterationControl JNICALL
  heapRootCallback(jvmtiHeapRootKind root_kind, jlong class_tag, jlong size,
                    jlong *tag_ptr, void *user_data);
  static jvmtiIterationControl JNICALL stackRefCallback(
      jvmtiHeapRootKind root_kind, jlong class_tag, jlong size,
      jlong *tag_ptr, jlong thread_tag, jint depth, jmethodID method,
      jint slot, void *user_data);

  // Manual-walk pass driver: when `run_root_enum` is true, seeds/refreshes root-attached frontier
  // entries via IterateOverReachableObjects (heapRootCallback()/stackRefCallback() above) using
  // `root_enum_budget`; then, regardless of `run_root_enum`, drains _pending_expand via
  // admitStaticFieldRoots()/expandFrontier() up to `expand_budget`.
  void runPassManualWalk(jvmtiEnv *jvmti, JNIEnv *jni, bool run_root_enum,
                          int root_enum_budget, int expand_budget,
                          int *edges_admitted, bool *truncated,
                          bool *frontier_cap_hit, u64 *safepoint_ns);
  u32 nextRootReportAttemptId(bool static_sweep);

  // Inserts (or refreshes) klass_id's resolved chain in _resolved_chains, recording the
  // source_tag/source_search_ns it was reconstructed from so a later poll can tell a stale entry
  // from a current one. Returns false when nothing was stored: the cache is full (counted in
  // REFERENCE_CHAIN_EVENTS_DROPPED), or the chain targets a leak tag whose owner already died
  // (fails chainTargetsCurrentLeakOwner(); not counted - it is a correctness reject).
  bool cacheResolvedChain(jlong source_tag, ReferenceChainEvent &&event,
                          jlong source_tag_val, u64 source_search_ns);

  // Remove a cached chain so pollWatchedTargets rebuilds it on the next poll.
  void invalidateResolvedChain(jlong source_tag);

  // Copies the current cache keys into fixed caller-owned storage before a synchronous traversal.
  int snapshotResolvedChainTags(jlong *out);

  // What a deferred invalidation does to the cached chain.
  // EVICT: the source was rejected (noise eviction) - the cached chain is erased, at dump time or
  // on the next poll, whichever drains first.
  // REBUILD: the source is still live and its frontier entry intact, only its path changed
  // (improveChain()/reparentToDurableRoot()/root-kind upgrade). Applied only by the BFS-thread
  // poll (keeping the old chain when the rebuild fails), never at dump time - and a REBUILD still
  // pending at a restart evicts its chain there, because the rebuild could never run against the
  // reset frontier. EVICT wins over REBUILD for the same pending tag.
  enum class ChainInvalidationKind : u8 { EVICT, REBUILD };

  // In-band kind encoding for the pending buffers. Cache keys are frontier tags (>= 0), so the
  // complement of a REBUILD tag is always negative and never collides with an EVICT entry.
  static jlong encodePendingChainInvalidation(jlong source_tag,
                                              ChainInvalidationKind kind) {
    return kind == ChainInvalidationKind::REBUILD ? ~source_tag : source_tag;
  }
  static bool isPendingChainRebuild(jlong encoded) { return encoded < 0; }
  static jlong pendingChainInvalidationTag(jlong encoded) {
    return encoded < 0 ? ~encoded : encoded;
  }

  // Queues an invalidation from a heap callback only when the tag was cached in the immutable
  // pre-traversal snapshot. This never takes _resolved_chains_lock or allocates.
  void deferResolvedChainInvalidation(jlong source_tag,
                                      const jlong *resolved_chain_tags,
                                      int resolved_chain_tag_count,
                                      ChainInvalidationKind kind);

  // Dedups and pushes one invalidation onto the pending queue (EVICT wins over a pending REBUILD
  // for the same tag; see the buffer's overflow-policy comment). Takes only
  // _pending_chain_invalidations_lock; never allocates. Callable from the correlation path
  // (correlateAdmittedLeakTag()), which runs under LivenessTracker's shared _table_lock and has no
  // resolved-chain snapshot to filter against.
  void queueChainInvalidation(jlong source_tag, ChainInvalidationKind kind);

  // Dump-path drain: applies only the queued EVICT invalidations and leaves REBUILD entries
  // pending for the BFS thread (see ChainInvalidationKind). May overlap a traversal; the
  // resolved-cache/pending locks provide synchronization.
  void drainPendingChainInvalidations();

  // BFS-thread drain (pollWatchedTargets()): applies EVICT entries like the dump path and rebuilds
  // at most MAX_CHAIN_REBUILDS_PER_POLL current-generation cached chains per poll from the frontier
  // via buildChainEvent(), overwriting on success and keeping the old chain on failure; eligible
  // REBUILD entries over that cap are requeued for later polls. Independent of candidate/discovered
  // slots, so it still works after runPass()'s terminal branch zeroed them.
  void applyPendingChainInvalidations(jvmtiEnv *jvmti, JNIEnv *jni,
                                      u64 current_search_ns);

  // Clears both pending buffers at cache/tag-generation boundaries without releasing capacity.
  void clearPendingChainInvalidations();

  // Snapshots the just-abandoned search into _pending_abandoned_events - called from runPass()
  // (referenceChains.cpp) immediately after it writes SearchState::ABANDONED, while
  // buildAbandonedEvent()'s source fields are still valid (see _pending_abandoned_events' own
  // comment for why this cannot be deferred to dump()-time).
  void enqueuePendingAbandonedEvent();

  // True iff `e` targets a leak tag AND was built during that tag's current ownership period:
  // e._leak_tag_incarnation == LivenessTracker::leakTagIncarnation(e._target_tag). Leak tags are
  // recycled once their object dies, so tag equality alone would attribute a dead object's chain to
  // the tag's next owner; the (tag, stamp) pair is the identity, in memory and in the serialized
  // ReferenceChain/HeapLiveObject leakTagIncarnation fields. False for a non-leak (frontier-tag)
  // target - each caller decides what that means for it. Lock-free (one acquire load); never takes
  // LivenessTracker's pool lock, so it is safe under _resolved_chains_lock.
  static bool chainTargetsCurrentLeakOwner(const ReferenceChainEvent &e);

public:
  static ReferenceChainTracker *instance() {
    static ReferenceChainTracker instance;
    return &instance;
  }

  // tid -> java.lang.Thread global-ref registry (see _thread_objects).
  void registerThreadObject(JNIEnv *jni, int tid, jthread thread);
  void unregisterThreadObject(JNIEnv *jni, int tid);

  // Delete the global refs unregisterThreadObject() queued in _thread_refs_pending_delete (see that
  // member's comment for why the deletion is deferred).
  void releaseEndedThreadRefs(JNIEnv *jni);

  // Recording-stop cleanup: delete EVERY remaining Thread global ref (the live registry and the
  // queued refs of ended threads), empty the registry and close it until the next start().
  void releaseAllThreadObjects(JNIEnv *jni);

  // One-time sweep over the JVM's CURRENTLY LIVE threads at recording start, registering each into
  // the same tid -> Thread-object registry via JVMThread::nativeThreadId().
  void registerExistingThreads(jvmtiEnv *jvmti, JNIEnv *jni);

  // Correlate a leak tag with an instance the BFS admitted BEFORE tagLeakInstances() tagged it (its
  // JVMTI tag is a frontier tag, its frontier entry has leak_tag == 0).
  bool correlateAdmittedLeakTag(jlong frontier_tag, jlong leak_tag,
                                u32 klass_id);

  // Abandon the search after this many consecutive passes with zero new frontier entries admitted
  // (genuinely stuck, not just slow).
  static constexpr int NO_PROGRESS_PASS_LIMIT = 30;

  // Consecutive errored root-enum attempts the ladder tolerates before abandoning (ROOT_ENUM_ERROR)
  // - bounds a persistently failing IterateOverReachableObjects even with ttl=0.
  static constexpr u32 MAX_CONSECUTIVE_ENUM_ERRORS = 3;

  // Base limit for the canary-specific stuck detector: candidate-discovery must show no progress
  // (no change to _candidate_found_bits, no new candidate admitted into a slot) for this many
  // consecutive passes AND the whole-graph frontier must also have stalled for
  // NO_PROGRESS_PASS_LIMIT passes (see runPass()'s CANARY_STUCK branch) before a canary search is
  // abandoned.
  static constexpr int CANARY_NO_PROGRESS_PASS_LIMIT = 30;

  // Upper bound on how many times canaryStuckPassLimit() doubles the base limit (2^8 = 256x -> 7680
  // passes at the default base of 30) - bounds the escalation so a search that is ACTUALLY stuck
  // forever (as opposed to merely deep) still gets abandoned in finite time rather than growing its
  // patience without limit.
  static constexpr int MAX_CANARY_STUCK_BACKOFF_SHIFT = 8;

  // The canary-stuck pass limit for the *current* restart attempt: CANARY_NO_PROGRESS_PASS_LIMIT
  // doubled once per consecutive CANARY_STUCK restart of this candidate-chase sequence, capped at
  // MAX_CANARY_STUCK_BACKOFF_SHIFT doublings.
  int canaryStuckPassLimit() const {
    return CANARY_NO_PROGRESS_PASS_LIMIT
           << std::min(_canary_stuck_restart_count,
                        MAX_CANARY_STUCK_BACKOFF_SHIFT);
  }

  // Multiplier cap for the canary lane's work-scaled backoff (see _canary_backoff_mult's own
  // comment).
  static constexpr int CANARY_BACKOFF_MULT_MAX = 16;

  // While a canary search has candidates still unresolved, shouldRunPass() raises
  // _cpu_pain_budget's refill rate by this factor (capped at 100%/wall-clock).
  static constexpr double CANARY_PAIN_BUDGET_REFILL_MULTIPLIER = 100.0;

  // Coverage tracking: how many leak tags have been assigned vs resolved.
  int _leak_tags_assigned = 0;
  int _leak_tags_resolved = 0;

  // Leak tags are positive JVMTI tags in a dedicated range, assigned by LivenessTracker's tag pool
  // to specific tracked leaking objects.
  static constexpr jlong LEAK_TAG_BASE = 0x40000000LL;
  static constexpr int LEAK_TAG_POOL_SIZE = 256;

  // Check whether a JVMTI tag is a leak tag (from LivenessTracker's pool).
  static bool isLeakTag(jlong tag) {
    return tag >= LEAK_TAG_BASE && tag < LEAK_TAG_BASE + LEAK_TAG_POOL_SIZE;
  }

  // Test accessor for _passes_since_last_progress.
  int passesSinceLastProgressForTest() const { return _passes_since_last_progress; }

  // Canary-lane backoff state - see _canary_backoff_mult's own comment.
  int canaryBackoffMultForTest() const { return _canary_backoff_mult; }
  u64 canaryPassEmaMsForTest() const { return _canary_pass_ema_ms; }
  u64 lastCanaryPassNsForTest() const { return _last_canary_pass_ns; }
  void setCanaryBackoffForTest(int mult, u64 ema_ms, u64 last_pass_ns) {
    _canary_backoff_mult = mult;
    _canary_pass_ema_ms = ema_ms;
    _last_canary_pass_ns = last_pass_ns;
  }
  void setOomRampActiveForTest(bool active) { _oom_ramp_active = active; }
#ifdef UNIT_TEST
  // Test-only LOCAL staging bound override; absent from profiler builds.
  u32 _local_staging_budget_override_for_test = 0;
  void setLocalStagingBudgetOverrideForTest(u32 budget) {
    _local_staging_budget_override_for_test = budget;
  }
#endif
  int candidateCountForTest() const { return _candidate_count; }
  void setCandidateCountForTest(int n) { _candidate_count = n; }
  void setCandidateKlassIdForTest(int idx, u32 klass_id) {
    _candidate_klass_ids[idx] = klass_id;
  }
  jlong candidateDiscoveredTagForTest(int slot, int idx) const {
    return _candidate_discovered_tags[slot][idx];
  }
  int candidateDiscoveredCountForTest(int slot) const {
    return _candidate_discovered_count[slot];
  }
  u64 candidateFoundBitsForTest() const { return _candidate_found_bits; }
  void setCandidateFrontierTagForTest(int idx, jlong tag) { _candidate_frontier_tags[idx] = tag; }
  int passesSinceLastCandidateProgressForTest() const { return _passes_since_last_candidate_progress; }
  int canaryStuckRestartCountForTest() const { return _canary_stuck_restart_count; }
  void setCandidateFoundBitsForTest(u64 bits) { _candidate_found_bits = bits; }
  // Engine lock serializes with shouldRunPass()/runPass(); the BFS thread also touches
  // _effective_cadence_ns outside the lock (threadLoop()'s urgency ramp and logs), so both fields
  // use store()/load() everywhere they can overlap. While urgent the ramp overwrites a seeded
  // cadence, which is why tests retry their seeds.
  void setPassSpacingForTest(u64 ms_since_last_pass, u64 cadence_ms) {
    MutexLocker engine_guard(_engine_lock);
    store(_last_pass_ns, OS::nanotime() - ms_since_last_pass * 1000000ULL);
    store(_effective_cadence_ns, cadence_ms * 1000000ULL);
  }
  // Raw-value sibling of setPassSpacingForTest() (same lock/store discipline - see its comment):
  // places the previous pass's end at an absolute OS::nanotime() value.
  void setLastPassNsForTest(u64 ns) {
    MutexLocker engine_guard(_engine_lock);
    store(_last_pass_ns, ns);
  }
  // Seeds shouldRunRootEnum()'s inputs. Engine lock held: both fields are otherwise
  // BFS-thread-owned (runPassManualWalk()). Negative ms_since_last_enum clamps to 0 (never ran).
  void setRootEnumStateForTest(long ms_since_last_enum, u64 last_enum_cost_ms) {
    MutexLocker engine_guard(_engine_lock);
    _last_root_enum_ns = ms_since_last_enum < 0
        ? 0
        : OS::nanotime() - (u64)ms_since_last_enum * 1000000ULL;
    _last_root_enum_safepoint_ms = last_enum_cost_ms;
  }
  // Takes effect when an enumeration attempt reads the flag; it does not cancel an in-flight walk.
  // Tests must disable injection before resetting the shared search.
#ifdef DEBUG
  void setRootEnumErrorInjectionForTest(bool enabled) {
    _root_enum_error_injection.store(enabled, std::memory_order_release);
  }
#endif
  bool shouldRunRootEnumForTest(u64 now_ns, bool manual_first_pass) const {
    MutexLocker engine_guard(_engine_lock);
    return shouldRunRootEnum(now_ns, manual_first_pass);
  }
  u64 rootEnumIntervalFloorNsForTest() const {
    MutexLocker engine_guard(_engine_lock);
    return rootEnumIntervalFloorNs();
  }
  // Engine lock is the happens-before edge: every reader of _candidate_count/_candidate_found_bits
  // runs under _engine_lock (shouldRunPass(), runPass()/runPassSerialized(), pollWatchedTargets()),
  // so the plain writes need no atomics.
  void setCanaryChaseStateForTest(int candidate_count, u64 found_bits) {
    MutexLocker engine_guard(_engine_lock);
    _candidate_count = candidate_count;
    _candidate_found_bits = found_bits;
  }
  void setSearchStartedForTest(bool v) {
    MutexLocker engine_guard(_engine_lock);
    _search_started = v;
  }
  // Forces a started, RUNNING search with fresh pain budgets so shouldRunPassForTest() evaluates
  // the running-search gates deterministically; a concurrently passing BFS thread can still drive
  // the real search terminal in the seed-to-call window - tests retry the seed.
  // _tags_released stays untouched: the terminal transition recomputes it from releaseSearchTags();
  // forcing it true could let restartSearch() rewind _next_tag over live tags.
  void forceRunningSearchForTest() {
    MutexLocker engine_guard(_engine_lock);
    _search_started = true;
    store(_search_state, (u8)SearchState::RUNNING);
    store(_abandon_reason, (u8)SearchAbandonReason::NONE);
    _cpu_pain_budget = PainBudget(_pain_budget_refill_rate);
    _search_pain_ms = 0;
  }
  // OOM-urgency hysteresis state (isUrgent()'s latch/release machine,
  // referenceChains.cpp): tests drive it via isUrgentForTest() and assert on
  // the raw latch/tick reads.
  bool isUrgentForTest() const;
  bool urgentLatchedForTest() const { return _urgent_latched; }
  int urgentReleaseTicksForTest() const { return _urgent_release_ticks; }
  void resetUrgencyForTest() { resetUrgencyState(); }
  // Applied vs configured CPU pain-budget refill rate: shouldRunPass() raises
  // the applied rate CANARY_PAIN_BUDGET_REFILL_MULTIPLIER-fold only while a
  // canary chase is open - the engage/disengage pair the refill test asserts.
  double cpuPainBudgetRefillRateForTest() const {
    return _cpu_pain_budget.refillRate();
  }
  double basePainBudgetRefillRateForTest() const {
    return _pain_budget_refill_rate;
  }

  ReferenceChainTracker(const ReferenceChainTracker &) = delete;
  ReferenceChainTracker &operator=(const ReferenceChainTracker &) = delete;

  Error start(Arguments &args);

  // Scales unset referencechains defaults (budget, ttl, framecap, pausetarget, painbudget,
  // firstpassbudget) from the process's max heap size and available processor count, so a large
  // heap doesn't starve the BFS (the defaults are tuned for a small heap and abandon via TTL before
  // making meaningful progress).
  void autoTuneDefaults(Arguments &args);
  void stop();

  // Spawns the BFS thread (threadEntry()/threadLoop()) if reference chain tracking is enabled and
  // no thread is already running.
  void startThread();

  // Stops and joins the BFS thread via the installed WAKEUP_SIGNAL.
  // False means termination was not confirmed; callers must skip teardown and may retry the join.
  // True also covers the no-thread case.
  bool stopThread();

  bool enabled() const { return loadAcquire(_enabled); }

  u64 gcStartEpoch() { return load(_gc_start_epoch); }
  u64 gcFinishEpoch() { return load(_gc_finish_epoch); }

  // JVMTI tag helpers used by the heap-walk callbacks.
  jlong nextTag() { return atomicIncRelaxed(_next_tag, (jlong)1); }

  // Held by runPassSerialized() and finishLoopIterationSerialized() around the engine work, by
  // threadLoop() around shouldRunPass() (whose restart branch mutates _pending_expand/
  // _priority_expand the same way a pass does), and by the pendingExpand*ForTest()/
  // frontierStateForTest()/resolvedChainTargetTagForTest() test seams below so they never observe
  // engine state mid-mutation from the BFS thread. Mutable because the test seams are const
  // (read-only from the caller's perspective) but still need to take the lock. Recursive
  // (mutex.cpp); never acquire it while holding _resolved_chains_lock.
  mutable Mutex _engine_lock;
  jlong tagObject(jvmtiEnv *jvmti, jobject obj);
  jlong getTag(jvmtiEnv *jvmti, jobject obj);
  void clearTag(jvmtiEnv *jvmti, jobject obj);

  // Returns the frontier metadata table, or nullptr if the subsystem was never started with the
  // flag enabled.
  FrontierTable *frontierTable() { return _frontier; }

  // Returns the class-tag resolution table. Exposed for testing in isolation, matching
  // frontierTable()'s existing rationale.
  ClassTagTable *classTags() { return &_class_tags; }

  // Runs exactly one bounded BFS pass and returns. Root/stack-ref enumeration is mandatory on a
  // search's first pass and repeats once rootEnumIntervalFloorNs() has elapsed; every pass then
  // expands the persisted frontier via expandFrontier() rather than re-walking the whole graph.
  bool runPass(jvmtiEnv *jvmti, JNIEnv *jni, bool *out_truncated = nullptr);

  // Serialized entry points used by threadLoop(), the BFS thread.
  bool runPassSerialized(jvmtiEnv *jvmti, JNIEnv *jni) {
    MutexLocker engine_guard(_engine_lock);
    return runPass(jvmti, jni);
  }

  // threadLoop()'s per-iteration tail, run whether or not a pass ran this iteration.
  void finishLoopIterationSerialized(jvmtiEnv *jvmti, JNIEnv *jni) {
    MutexLocker engine_guard(_engine_lock);
    // Target-selection bridging step: poll once per scheduling cycle, after runPass() - so this
    // poll always sees the most recent pass's tagging (see pollWatchedTargets()'s own comment).
    pollWatchedTargets(jvmti, jni);
    // Also drained at the start of every pass, but no pass runs while the tracker is idle - without
    // this, thread churn during an idle stretch would keep queueing refs that are never deleted.
    releaseEndedThreadRefs(jni);
  }

  // Search-level outcome (SearchState's constants) - see runPass()'s comment for exactly when this
  // leaves RUNNING.
  u8 searchState() { return loadAcquire(_search_state); }

  // Total passes run for the current/most recent search. Exposed for tests to confirm multi-pass
  // resumption actually happened.
  int passesRun() { return load(_passes_run); }

  // Which SearchAbandonReason cutoff moved the search out of RUNNING, or SearchAbandonReason::NONE
  // if it never left RUNNING or left via SearchState::COMPLETED instead.
  u8 abandonReason() { return load(_abandon_reason); }

  // Reference-chain JFR event surface: fills *out from frontierTable()->
  // reconstructChain(target_tag, ...) (see that method's own comment for the leaf-to-root ordering
  // and the parent_tag walk it performs).
  void resolveHopEdgeLabel(jvmtiEnv *jvmti, JNIEnv *jni, ChainHopEdge edge,
                           char *out, size_t out_cap);

  // Fills *out with one label per chain hop, aligned with the chain's leaf-to-root order (edges[i]
  // = the retention edge INTO chain[i]), via resolveHopEdgeLabel() above.
  static constexpr size_t MAX_HOP_EDGE_LABEL =
      MAX_REFERENCE_CHAIN_EDGE_LABEL;
  // Per-referrer-class ordinal->name list cache behind resolveHopEdgeLabel(): decoding the spec
  // ordinal requires walking the class's whole interface closure + superclass chain (GetClassFields
  // + GetFieldName per field), and chains re-emit on every dump, so the decoded ordinal space of
  // each chain-relevant class is built once here.
  static constexpr size_t HOP_LABEL_CLASS_CACHE_CAP = 1024;
  struct HopLabelClass {
    jlong class_tag;
    // One entry per ordinal in the class's flattened field space - the i-th element is the name of
    // ordinal i.
    std::vector<std::string> field_names;
    bool decode_failed;
  };
  std::unordered_map<jlong, HopLabelClass> _hop_label_cache;

  // Cache lookup/decode behind resolveHopEdgeLabel() - see HopLabelClass's own comment.
  const HopLabelClass *hopLabelClassFor(jvmtiEnv *jvmti, JNIEnv *jni,
                                        jlong class_tag);

  void fillHopEdgeLabels(jvmtiEnv *jvmti, JNIEnv *jni,
                         const std::vector<ChainHopEdge> &edges,
                         std::vector<ReferenceChainHop> *out);

  bool buildChainEvent(jvmtiEnv *jvmti, JNIEnv *jni, jlong target_tag,
                       ReferenceChainEvent *out);

  // Appends the root TYPE element (the declaring class, resolved from
  // FrontierEntry::referrer_class_tag) to a static-field-rooted chain - see the definition's
  // comment in referenceChains.cpp for the full rationale and the skip conditions.
  void appendStaticFieldRootType(const FrontierEntry &terminal,
                                 std::vector<u32> *chain,
                                 std::vector<ChainHopEdge> *edges);

  // Reports a search's termination state without needing a target tag.
  bool buildAbandonedEvent(ReferenceChainAbandonedEvent *out) {
    // Acquire-load: the detail fields below are read only after observing ABANDONED.
    if (out == nullptr || loadAcquire(_search_state) != SearchState::ABANDONED) {
      return false;
    }
    out->_reason = load(_abandon_reason);
    out->_passes_run = (u32)load(_passes_run);
    out->_frontier_size = _frontier != nullptr ? (u32)_frontier->size() : 0;
    out->_hop_cap = _hop_cap;
    out->_budget = _budget;
    out->_ttl_ms = _ttl_ms;
    out->_elapsed_ns = load(_last_pass_ns) - load(_search_start_ns);
    return true;
  }

  // Bridges LivenessTracker leak candidates into cached ReferenceChain events; reads the existing
  // tag, never seeds one.
  void pollWatchedTargets(jvmtiEnv *jvmti, JNIEnv *jni);

  // Targeted holder re-walk: enqueues `tag`'s chain-root entry (the root-attached ancestor of its
  // frontier chain) onto _priority_expand so the next rotation/expand pass re-walks the holder that
  // retains everything below `tag`.
  void requeueChainRootForRotation(jlong tag);

  // Appends a copy of every currently-cached resolved chain to *out, re-stamped with a fresh
  // _start_time so it lands in the dumping chunk's time window, WITHOUT clearing the cache - a
  // repeatable snapshot, not a drain, so the same live sample's chain is re-emitted into every JFR
  // chunk it survives into (see _resolved_chains' own comment). Exception: a chain whose target is
  // a leak tag but which fails chainTargetsCurrentLeakOwner() (its object died and the tag may have
  // a new owner) is not emitted - it no longer describes the object that
  // HeapLiveObject(leakTag, leakTagIncarnation) names. Such a chain is erased from the cache:
  // ownership stamps only advance, so it can never become valid again.
  void drainPendingChainEvents(std::vector<ReferenceChainEvent> *out);

  // Appends every abandoned-search event queued since the last call and clears the queue - a true
  // drain, unlike drainPendingChainEvents() above: an abandoned search is a discrete past
  // occurrence, not an ongoing live sample, so there is nothing left to re-report once
  // Profiler::dump() (profiler.cpp) has emitted it.
  void drainPendingAbandonedEvents(std::vector<ReferenceChainAbandonedEvent> *out);

  static void JNICALL GarbageCollectionStart(jvmtiEnv *jvmti_env);
  static void JNICALL GarbageCollectionFinish(jvmtiEnv *jvmti_env);

  // Test seam - not part of the production API. Mirrors LivenessTracker's own "Test seams" block
  // (livenessTracker.h).
  jlong tagAsRootForTest(jvmtiEnv *jvmti, JNIEnv *jni, jobject obj);

  // Shared-JVM tests must reset this singleton before a fresh search or inherit earlier search state.
  // This seam releases old tags and clears frontier, candidate, cache, and pending-event state.
  // Call only between tests; it stops and restarts the BFS thread around the reset.
  void resetSearchStateForTest(jvmtiEnv *jvmti, JNIEnv *jni);

  // Test seam - not part of the production API. Diagnostic-only: reports how far a given
  // (already-tagged) object sits from the front of _pending_expand's FIFO queue, to distinguish
  // "not yet expanded because its own FIFO position hasn't come up yet" from "already expanded" or
  // "never admitted at all" without needing a debugger.
  long pendingExpandPositionForTest(jlong tag) const;

  // Test seam - not part of the production API. Companion to pendingExpandPositionForTest() above,
  // for computing a position's fraction of the current backlog.
  size_t pendingExpandSizeForTest() const;

  // Test seam - not part of the production API. The raw FrontierEntryState (canonical values:
  // referenceChainFrontier.h) of the current search's frontier entry for the object carrying JVMTI
  // tag `object_tag` - FRONTIER(0)/EXPANDED(1)/ABANDONED(3); EDGE(2) is retired and never produced
  // by the production walk (FrontierTable::markEdge() has no production caller) - or -1 if there is
  // no such entry: untagged, leak-tagged (not yet intercepted by the walk), or no frontier table /
  // slot. Lets a test synchronize on an object's actual expansion rather than inferring it from
  // pass counters. Serialized with the BFS thread via _engine_lock.
  int frontierStateForTest(jlong object_tag);

  // Test seam - not part of the production API. Returns the targetTag a datadog.ReferenceChain
  // event for the object currently carrying JVMTI tag `object_tag` would report. Two lookups:
  // a frontier tag resolves only against the CURRENT search's cached chain (_resolved_chains entry
  // keyed by that frontier tag with source_search_ns == _search_start_ns; restartSearch() keeps
  // _resolved_chains and re-mints frontier tags from 1, so raw frontier-tag equality across
  // generations could match a stale, unrelated chain); a leak tag resolves against any search
  // generation's cached chain whose event target tag equals it AND whose captured ownership-period
  // stamp equals the tag's current one (chainTargetsCurrentLeakOwner()). A leak tag is released
  // when its object dies and then recycled for another object, so leak-tag identity is the pair
  // (leak tag, ownership-period stamp), not the tag alone; within one ownership period it does
  // identify the same object across search generations, and the object carries it exactly when
  // no live frontier entry exists (never intercepted yet, or a restart cleared the frontier tags
  // and the next GC re-tagged it). 0 otherwise: untagged, or no cached chain for that object's
  // current ownership period in any generation. Samples _search_start_ns under _engine_lock and
  // _resolved_chains_lock.
  jlong resolvedChainTargetTagForTest(jlong object_tag);

  // Test seam - not part of the production API. Evaluates the real private scheduling gate without
  // executing a BFS pass. This is not read-only: while holding _engine_lock like threadLoop(), the
  // gate may account a completed search's pain and restart/reset terminal search state. It lets a
  // test confirm the gate stays closed with no per-klass candidate, urgency latched or not;
  // runReferenceChainPass0() cannot show that because it calls runPass() directly and never
  // consults the gate.
  bool shouldRunPassForTest(u64 now_ns) {
    MutexLocker engine_guard(_engine_lock);
    return shouldRunPass(now_ns);
  }
};

#endif // _REFERENCECHAINS_H
