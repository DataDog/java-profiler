/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "referenceChains.h"
#include "referenceChainInternal.h"
#include "common.h"
#include "counters.h"
#include "jniHelper.h"
#include "jvmThread.h"
#include "livenessTracker.h"
#include "log.h"
#include "objectSampler.h"
#include "os.h"
#include "profiler.h"
#include "rcDebugLevel.h"
#include "vmEntry.h"
#include <algorithm>
#include <cassert>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_set>

// Manual walk driver - IterateOverReachableObjects root/stack-ref enumeration

namespace {
// jvmtiHeapRootKind (IterateOverReachableObjects's root/stack-ref callbacks, ordinals 1-7) and
// jvmtiHeapReferenceKind (FrontierEntry::root_kind's own type, FollowReferences' callback, ordinals
// 8/21-27) are different, disjoint enums per the real jvmti.h - storing a raw jvmtiHeapRootKind
// value into root_kind unmodified would make flightRecorder.cpp's rootKindName() report "unknown"
// for every root-callback-attributed chain.
u8 translateHeapRootKind(jvmtiHeapRootKind root_kind) {
  switch (root_kind) {
  case JVMTI_HEAP_ROOT_JNI_GLOBAL:
    return (u8)JVMTI_HEAP_REFERENCE_JNI_GLOBAL;
  case JVMTI_HEAP_ROOT_SYSTEM_CLASS:
    return (u8)JVMTI_HEAP_REFERENCE_SYSTEM_CLASS;
  case JVMTI_HEAP_ROOT_MONITOR:
    return (u8)JVMTI_HEAP_REFERENCE_MONITOR;
  case JVMTI_HEAP_ROOT_STACK_LOCAL:
    return (u8)JVMTI_HEAP_REFERENCE_STACK_LOCAL;
  case JVMTI_HEAP_ROOT_JNI_LOCAL:
    return (u8)JVMTI_HEAP_REFERENCE_JNI_LOCAL;
  case JVMTI_HEAP_ROOT_THREAD:
    return (u8)JVMTI_HEAP_REFERENCE_THREAD;
  case JVMTI_HEAP_ROOT_OTHER:
  default:
    return (u8)JVMTI_HEAP_REFERENCE_OTHER;
  }
}

} // namespace

jvmtiIterationControl JNICALL ReferenceChainTracker::heapRootCallback(
    jvmtiHeapRootKind root_kind, jlong class_tag, jlong size, jlong *tag_ptr,
    void *user_data) {
  ReferenceChainPassContext *ctx = (ReferenceChainPassContext *)user_data;
  if (ctx->tracker->_abort_pass_requested.load(std::memory_order_relaxed)) {
    ctx->truncated = true;
    return JVMTI_ITERATION_ABORT;
  }
  if (ctx->truncated) {
    return JVMTI_ITERATION_ABORT;
  }

  if (ctx->tracker->_root_enum_deadline_ns != 0 &&
      ++ctx->deadline_check_counter >= ctx->tracker->_deadline_check_interval) {
    u64 now_ns = OS::nanotime();
    ctx->deadline_check_counter = 0;
    u32 calls = ctx->tracker->_deadline_check_interval;
    ctx->tracker->noteDeadlineCheck(now_ns, calls);
    if (now_ns >= ctx->tracker->_root_enum_deadline_ns) {
      ctx->truncated = true;
      ctx->root_enum_deadline_hit = true;
      return JVMTI_ITERATION_ABORT;
    }
  }

  u32 referrer_klass = ctx->tracker->classTags()->resolve(class_tag);
  u8 translated_root_kind = translateHeapRootKind(root_kind);
  // Reserve before a frontier/tag transition that may publish an anchor effect; known local
  // no-ops are filtered first. A full journal aborts with nothing changed so root enumeration retries.
  const bool durable_root = isDurableAnchorRootKind(translated_root_kind);
  const bool local_root =
      isTransientRootKind(translated_root_kind) && class_tag != 0;
  bool completed_durable_report = false;
  bool weaker_root_noop = false;
  if (durable_root && *tag_ptr > 0 && !isLeakTag(*tag_ptr)) {
    completed_durable_report = ctx->frontier->rootReportCompleted(
        *tag_ptr, translated_root_kind,
        /*anchor_indexed=*/ctx->tracker->isAnchorIndexed(*tag_ptr),
        ctx->root_report_attempt_id, ctx->root_report_previous_attempt_id,
        ctx->root_report_retrying_incomplete, &weaker_root_noop,
        /*static_sweep=*/false, ctx->root_report_retry_base_id);
  }
  // Only reserve LOCAL records replay can absorb; repeated refusals would fill the same prefix and
  // starve later roots.
  bool durable_observation_complete = false;
  bool stage_local = false;
  // A locally indexed holder sighted by a durable root edge promotes to the durable share,
  // escaping both the root-kind upgrade (which refuses reparented holders) and the report
  // dedup - otherwise the holder keeps a local slot and durable capacity forever.
  bool stage_promotion = durable_root && *tag_ptr > 0 && !isLeakTag(*tag_ptr) &&
                         !ctx->tracker->isLocalShareEmpty() &&
                         ctx->tracker->isLocalShareIndexed(*tag_ptr);
  // Same suppression escape for the 0-to-resolved class-tag refresh: the dedup only stands in
  // for restaging, not for the tag upgrade replay's dedup path exists to perform.
  bool stage_refresh =
      durable_root && !stage_promotion && *tag_ptr > 0 && !isLeakTag(*tag_ptr) &&
      completed_durable_report &&
      ctx->tracker->indexedAnchorNeedsClassTagRefresh(*tag_ptr, class_tag);
  if (local_root && (*tag_ptr >= 0 || isLeakTag(*tag_ptr)) &&
      !ctx->anchor_scope.containsAction(*tag_ptr, AnchorObservation::LOCAL)) {
    jlong observation_tag = isLeakTag(*tag_ptr) ? 0 : *tag_ptr;
    stage_local =
        ctx->anchor_scope.reserveLocalStaging(observation_tag, class_tag);
  }
  AnchorObservationReservationGuard reservation;
  if (((durable_root && !completed_durable_report) || stage_local ||
       stage_promotion || stage_refresh) &&
      !reservation.acquire(ctx->anchor_scope)) {
    ctx->abortForObservationOverflow(/*static_attachment=*/false);
    return JVMTI_ITERATION_ABORT;
  }
  u8 actions = 0;
  u8 durable_kind = 0;
  jlong record_class_tag = class_tag;
  AdmitResult result = ctx->tracker->admitObject(
      ctx->frontier, ctx->hop_cap, ctx->budget, &ctx->edges_admitted, tag_ptr,
      /*parent_tag=*/0, referrer_klass, /*depth=*/0, translated_root_kind,
      class_tag);
  switch (result) {
  case AdmitResult::BUDGET_EXHAUSTED:
    ctx->truncated = true;
    return JVMTI_ITERATION_ABORT;
  case AdmitResult::FRONTIER_CAP_HIT:
    ctx->truncated = true;
    ctx->frontier_cap_hit = true;
    return JVMTI_ITERATION_ABORT;
  case AdmitResult::ADMITTED:
    // A fresh durable root's first admission must journal its anchor effect like the
    // FollowReferences admission branch does: without it the holder waits for a later
    // enumeration to re-report it before it enters the rotation index.
    if (durable_root) {
      actions |= AnchorObservation::DURABLE_ADD;
      durable_kind = translated_root_kind;
      durable_observation_complete = true;
    }
    break;
  case AdmitResult::ALREADY_ADMITTED: {
    if (isLeakTag(*tag_ptr)) {
      // Leak-tagged object met as a DIRECT heap root (JNI global, stack local, ...): convert the
      // leak tag exactly like heapReferenceCallback()'s interception branch so a chain can be built
      // when the direct root is the only retention path.
      jlong leak_tag = *tag_ptr;
      jlong frontier_tag = ctx->tracker->nextTag();
      if (ctx->frontier->insert(frontier_tag, /*parent_tag=*/0, referrer_klass,
                                /*depth=*/0, FrontierEntryState::FRONTIER,
                                translated_root_kind, class_tag)) {
        // Capture the current ownership period, as in heapReferenceCallback()'s interception.
        ctx->frontier->setLeakTag(frontier_tag, leak_tag,
                                  LivenessTracker::instance()->leakTagIncarnation(leak_tag));
        *tag_ptr = frontier_tag;
        ctx->edges_admitted++;
        ctx->tracker->trackLeakAccumulation(ctx->frontier, class_tag, 0,
                                            frontier_tag);
        // A leak-tagged root attached by a durable root edge is the highest-priority anchor tier.
        // Recorded as a journal observation; the caller replays it after JVMTI returns.
        if (durable_root) {
          actions |= AnchorObservation::DURABLE_ADD;
          durable_kind = translated_root_kind;
          durable_observation_complete = true;
        }
        if (ctx->tracker->_candidate_count > 0) {
          u32 klass_id = ctx->tracker->classTags()->resolve(class_tag);
          ctx->tracker->recordDiscoveredInstance(
              klass_id, frontier_tag, true,
              CacheInvalidationMode::DEFERRED, ctx->resolved_chain_tags,
              ctx->resolved_chain_tag_count);
        }
        // Queue for expandFrontier() - the plain backlog lane, mirroring admitObject()'s
        // non-priority push tail.
        ctx->tracker->_pending_expand.push_back(frontier_tag);
      } else {
        // Frontier cap hit - same outcome as admitObject()'s own failure.
        ctx->truncated = true;
        ctx->frontier_cap_hit = true;
        return JVMTI_ITERATION_ABORT;
      }
      break;
    }
    // Prefer the more durable root when an object is rediscovered and invalidate a cached chain so
    // its root attribution is rebuilt.
    jlong upgraded_class_tag = 0;
    if (ctx->tracker->maybeUpgradeRootAttachedRootKind(
            ctx->frontier, *tag_ptr, translated_root_kind,
            &upgraded_class_tag)) {
      if (durable_root) {
        actions |= AnchorObservation::DURABLE_ADD;
        durable_kind = translated_root_kind;
        record_class_tag = upgraded_class_tag;
        durable_observation_complete = true;
      }
      ctx->tracker->deferResolvedChainInvalidation(
          *tag_ptr, ctx->resolved_chain_tags,
          ctx->resolved_chain_tag_count,
          ReferenceChainTracker::ChainInvalidationKind::REBUILD);
    } else if (translated_root_kind ==
               (u8)JVMTI_HEAP_REFERENCE_JNI_GLOBAL) {
      // Re-enlist evicted anchors unless this report was accepted in this or the preceding retry.
      FrontierEntry current{};
      if (completed_durable_report) {
        durable_observation_complete = true;
      } else if (ctx->frontier->lookup(*tag_ptr, &current) &&
                 ctx->tracker->isSelectableAnchor(current, class_tag)) {
        actions |= AnchorObservation::REENLIST_ELIGIBLE;
        durable_observation_complete = true;
      }
    }
    break;
  }
  default:
    break;
  }
  if (stage_promotion) {
    actions |= AnchorObservation::DURABLE_ADD;
    durable_kind = translated_root_kind;
    durable_observation_complete = true;
    if (record_class_tag == 0) {
      record_class_tag = class_tag;
    }
  } else if (stage_refresh) {
    actions |= AnchorObservation::REENLIST_ELIGIBLE;
    durable_observation_complete = true;
  }
  // Remember eligible local holders before expansion reparents them into deeper chains.
  // Stage only reports accepted by the pre-admission gate and this scope's replay budget.
  if (stage_local && *tag_ptr > 0 && !isLeakTag(*tag_ptr)) {
    actions |= AnchorObservation::LOCAL;
  }
  if (actions != 0) {
    AnchorObservation record{};
    record.tag = *tag_ptr;
    record.own_class_tag = record_class_tag;
    record.actions = actions;
    record.durable_root_kind = durable_kind;
    reservation.commit(record);
  }
  if (durable_observation_complete && !weaker_root_noop) {
    ctx->frontier->markRootReportObserved(
        *tag_ptr, translated_root_kind, ctx->root_report_attempt_id);
  }
  return JVMTI_ITERATION_CONTINUE;
}

jvmtiIterationControl JNICALL ReferenceChainTracker::stackRefCallback(
    jvmtiHeapRootKind root_kind, jlong class_tag, jlong size, jlong *tag_ptr,
    jlong thread_tag, jint depth, jmethodID method, jint slot,
    void *user_data) {
  // Stack-local/JNI-local roots carry thread/frame/slot detail JVMTI reports via this callback's
  // richer shape, but FrontierEntry has nowhere to record it (depth/method/slot are not part of the
  // record) - admission is otherwise identical to heapRootCallback() above, so this just forwards.
  return heapRootCallback(root_kind, class_tag, size, tag_ptr, user_data);
}

u32 ReferenceChainTracker::nextRootReportAttemptId(bool static_sweep) {
  // Root and static sweeps share the frontier stamp; this bit keeps their retries distinct.
  constexpr u32 source_bit =
      FrontierRootReport::STATIC_SWEEP_ATTEMPT_BIT;
  if (_root_report_attempt_sequence == source_bit - 1) {
    _root_report_attempt_sequence = 0;
  }
  u32 sequence = ++_root_report_attempt_sequence;
  return sequence | (static_sweep ? source_bit : 0);
}

void ReferenceChainTracker::runPassManualWalk(jvmtiEnv *jvmti, JNIEnv *jni,
                                               bool run_root_enum,
                                               int root_enum_budget,
                                               int expand_budget,
                                               int *edges_admitted,
                                               bool *truncated,
                                               bool *frontier_cap_hit,
                                               u64 *safepoint_ns) {
  assert(!t_inGCCallback &&
         "IterateOverReachableObjects/FollowReferences are JVMTI "
         "Heap-category calls and must not be made from "
         "GarbageCollectionStart/Finish");

  // Safe point to delete the global refs of threads that ended since the last drain: this runs on
  // the BFS thread before any walk phase, and refs erased from _thread_objects
  // (unregisterThreadObject()) can no longer be copied out by walkCandidateThreadLocals(), so no
  // walk holds them.
  releaseEndedThreadRefs(jni);

  *safepoint_ns = 0;

  // Shared wall-clock ceiling for this whole call's static-field sweep, expandFrontier(), and
  // rotation sub-calls below (see _pass_deadline_ns's own comment) - deliberately NOT applied to
  // root/stack-ref enumeration itself, which is instead interval-gated by shouldRunRootEnum()
  // (ROOT_ENUM_MIN_INTERVAL_NS and the adaptive extension).
  _pass_deadline_ns = _effective_pause_target_ms > 0
                          ? OS::nanotime() + (u64)_effective_pause_target_ms * 1000000ULL
                          : 0;

  *edges_admitted = 0;
  *truncated = false;
  *frontier_cap_hit = false;

  // Reserve a slice for rotation up front, across all three tiers (see
  // ROOT_KIND_ROTATION_BUDGET/LEAK_ACCUMULATION_ROTATION_BUDGET/ STALE_EXPANDED_ROTATION_BUDGET's
  // own comments) so rotation still gets to run this pass even when ordinary work below spends
  // everything else and truncates.
  int rotation_reserved_budget = std::min(
      expand_budget / 2, ROOT_KIND_ROTATION_BUDGET +
                              LEAK_ACCUMULATION_ROTATION_BUDGET +
                              STALE_EXPANDED_ROTATION_BUDGET);
  int budget = expand_budget - rotation_reserved_budget;

  // Root/stack-ref enumeration never discovers a root's transitive children (its callbacks get no
  // oop, only a tag_ptr), so even when it runs this pass, expandFrontier() below is still needed
  // to make progress.
  if (run_root_enum) {
    preparePendingLocalAnchorEvictionCursor();
    jlong resolved_chain_tags[MAX_RESOLVED_CHAINS];
    // Root-enumeration scope: flushed right after the call returns, before any result handling,
    // so every exit below (error, truncation, completion) sees the accepted prefix applied.
    ReferenceChainAnchorObservationScope root_scope(this);
    ReferenceChainPassContext ctx(root_scope);
    ctx.tracker = this;
    ctx.root_report_retrying_incomplete = _root_enum_incomplete;
    ctx.root_report_previous_attempt_id = _last_root_enum_attempt_id;
    ctx.root_report_retry_base_id = _root_enum_retry_base_attempt_id;
    ctx.root_report_attempt_id = nextRootReportAttemptId(false);
    ctx.resolved_chain_tags = resolved_chain_tags;
    ctx.resolved_chain_tag_count = snapshotResolvedChainTags(resolved_chain_tags);
    ctx.frontier = _frontier;
    ctx.hop_cap = _hop_cap;
    ctx.budget = root_enum_budget;
    ctx.edges_admitted = 0;
    ctx.truncated = false;
    ctx.frontier_cap_hit = false;

    // Arm the per-callback EMA mark and the root-enumeration pause cap (see
    // ROOT_ENUM_PAUSE_CAP_INIT_NS's comment); disarmed unconditionally right after the call.
    _deadline_check_mark_ns = OS::nanotime();
    _root_enum_deadline_ns = _root_enum_pause_cap_ns != 0
                                 ? _deadline_check_mark_ns + _root_enum_pause_cap_ns
                                 : 0;
    u64 root_enum_start_ns = OS::nanotime();
    jvmtiError root_err;
#ifdef DEBUG
    // Error injection must not admit objects through the heap callbacks.
    // Bypass JVMTI so the test reaches the error path without mutating tags.
    if (_root_enum_error_injection.load(std::memory_order_acquire)) {
      root_err = JVMTI_ERROR_OUT_OF_MEMORY;
    } else
#endif
    root_err = jvmti->IterateOverReachableObjects(
        heapRootCallback, stackRefCallback, /*object_ref_callback=*/nullptr,
        &ctx);
    u64 root_enum_safepoint_ns = OS::nanotime() - root_enum_start_ns;
    _root_enum_deadline_ns = 0;
    recordVmOp(VM_OP_ROOT_ENUM, root_enum_safepoint_ns);
    *safepoint_ns += root_enum_safepoint_ns;
    if (root_scope.observeReturn()) {
      // A full (or non-owned) journal stops the walk without frontier_cap_hit: the rejected root
      // is reported again by the next enumeration.
      ctx.anchor_observation_overflow = true;
      ctx.truncated = true;
    }
    root_scope.flush();

    // expand_budget is spent independently of root_enum_budget below (see
    // ROOT_ENUM_MIN_INTERVAL_NS's own comment) - ctx.edges_admitted is written straight into
    // *edges_admitted so the static-field/expand/ rotation budget math below is never shrunk by
    // whatever root enumeration admitted.
    *edges_admitted = ctx.edges_admitted;
    _last_root_enum_ns = OS::nanotime();
    // Every attempt - completed, truncated, or errored - re-pays the JVM's unconditional
    // all-thread EA deoptimization (see ROOT_ENUM_MIN_INTERVAL_NS's comment), so the measured
    // in-safepoint cost extends the next attempt's interval floor regardless of the outcome.
    _last_root_enum_safepoint_ms = root_enum_safepoint_ns / 1000000;

    if (root_err != JVMTI_ERROR_NONE) {
      if (!_root_enum_incomplete) {
        _root_enum_retry_base_attempt_id = ctx.root_report_attempt_id;
      }
      _last_root_enum_attempt_id = ctx.root_report_attempt_id;
      // The enumeration attempt errored out - the root picture is incomplete, so record it:
      // runPass()'s termination ladder must not treat the search as settled. The consecutive-error
      // count feeds the ladder's ROOT_ENUM_ERROR abandon; any successful attempt resets it.
      _root_enum_incomplete = true;
      _consecutive_enum_errors++;
      Counters::increment(REFERENCE_CHAIN_ROOT_ENUM_ERRORS);
      *truncated = true;
      *frontier_cap_hit = false;
      return;
    }
    if (ctx.truncated) {
      if (!_root_enum_incomplete) {
        _root_enum_retry_base_attempt_id = ctx.root_report_attempt_id;
      }
      _last_root_enum_attempt_id = ctx.root_report_attempt_id;
      if (ctx.root_enum_deadline_hit) {
        // Cap truncation, not budget exhaustion: escalate the ladder so the next attempt may run
        // longer (see ROOT_ENUM_PAUSE_CAP_INIT_NS's comment for why a fixed cap would livelock).
        onRootEnumCapTruncated();
      }
      // A truncated attempt ends this pass - an incomplete enumeration leaves the frontier's root
      // picture inconsistent with the expansion phases below, so the next pass expands on the
      // roots already admitted. Retry timing is shouldRunRootEnum()'s (ROOT_ENUM_MIN_INTERVAL_NS).
      // Record the incompleteness so the ladder neither completes nor no-progress-
      // abandons while unenumerated roots may remain. The FRONTIER_CAP_HIT sub-case also lands
      // here; that is deliberately harmless - runPass()'s frontier-cap abandon precedes any read
      // of the flag and restartSearch() clears it.
      _root_enum_incomplete = true;
      _consecutive_enum_errors = 0;
      *truncated = true;
      *frontier_cap_hit = ctx.frontier_cap_hit;
      return;
    }
    onRootEnumCompleted(root_enum_safepoint_ns);
    // Completed attempt (no error, no truncation): the root picture is now consistent, so the
    // ladder may treat the frontier as the only pending work. The retry sequence's widened stamp
    // window expires with it.
    _root_enum_incomplete = false;
    _last_root_enum_attempt_id = 0;
    _root_enum_retry_base_attempt_id = 0;
    _consecutive_enum_errors = 0;
  }

  int expand_phase_edges_admitted = 0;

  // Candidate-scoped reach, prong 1: descend-walk the current candidates' qualifying threads'
  // ThreadLocalMap subgraphs BEFORE any breadth-first work this pass - reaching the tagged
  // instances under a thread-retained holder must not queue behind the ordinary backlog (see
  // walkCandidateThreadLocals()'s own comment).
  if (_candidate_count > 0) {
    int thread_walk_edges_admitted = 0;
    bool thread_walk_truncated = false;
    bool thread_walk_frontier_cap_hit = false;
    // Give the thread walk its own fresh deadline so the root-enum walk above never eats its slice
    // (per-sub-op reset rationale, see expand below).
    _pass_deadline_ns = _effective_pause_target_ms > 0
                            ? OS::nanotime() +
                                  (u64)_effective_pause_target_ms * 1000000ULL
                            : 0;
    walkCandidateThreadLocals(jvmti, jni, budget, &thread_walk_edges_admitted,
                              &thread_walk_truncated,
                              &thread_walk_frontier_cap_hit, safepoint_ns);
    expand_phase_edges_admitted += thread_walk_edges_admitted;
    *edges_admitted += thread_walk_edges_admitted;
    if (thread_walk_frontier_cap_hit) {
      // Frontier-cap mid-thread-walk is the same search-abandonment grounds as anywhere else - do
      // not spend more of this pass's budget.
      *truncated = true;
      *frontier_cap_hit = true;
      return;
    }
    if (thread_walk_truncated) {
      *truncated = true;
    }
  }

  // Static-field roots (SomeClass.staticField -> obj) are not reachable via
  // IterateOverReachableObjects' root/stack-ref callbacks above - see admitStaticFieldRoots()'s own
  // comment - so this pass would otherwise never discover an object retained only that way.
  TEST_LOG_SUMMARY("ReferenceChainTracker::runPassManualWalk static_sweep_gate "
           "resolved=%d swept=%d cursor=%d unserved=%d",
           _last_resolved_class_count, _last_static_field_class_count,
           _static_field_sweep_cursor,
           (int)(_static_field_sweep_served_gen != _durable_anchor_resweep_gen));
  if (_last_resolved_class_count != _last_static_field_class_count ||
      _static_field_sweep_served_gen != _durable_anchor_resweep_gen) {
    int static_field_edges_admitted = 0;
    bool static_field_truncated = false;
    bool static_field_frontier_cap_hit = false;
    bool static_field_cycle_complete = false;
    int static_field_budget = std::max(budget - expand_phase_edges_admitted, 0);
    admitStaticFieldRoots(jvmti, jni, _hop_cap, static_field_budget,
                          &static_field_edges_admitted, &static_field_truncated,
                          &static_field_frontier_cap_hit,
                          &static_field_cycle_complete, safepoint_ns);
    expand_phase_edges_admitted += static_field_edges_admitted;
    *edges_admitted += static_field_edges_admitted;
    if (static_field_truncated) {
      *truncated = true;
      *frontier_cap_hit = static_field_frontier_cap_hit;
      if (static_field_frontier_cap_hit) {
        // Frontier-size cap hit while admitting static-field roots is the same "grounds to ABANDON
        // the whole search" outcome BUDGET_EXHAUSTED/FRONTIER_CAP_HIT handling above gives root
        // enumeration - do not spend any more of this pass's budget on the ordinary expansion
        // below.
        return;
      }
    }
    if (static_field_cycle_complete) {
      // The chunk cursor completed a full lap over the loaded-class list with no chunk truncating
      // along the way (possibly discovering nothing, if every static field seen was already
      // ALREADY_ADMITTED) - remember the class count it covered so a later pass with no new classes
      // can skip re-running the sweep entirely, and publish that this lap served every resweep
      // request recorded before it started (see the lap-start latch in admitStaticFieldRoots()).
      // Requests recorded during the lap stay unserved: this lap does not revisit the classes it
      // already passed, so the next lap starting from class 0 serves them.
      _last_static_field_class_count = _last_resolved_class_count;
      _static_field_sweep_served_gen = _static_field_sweep_lap_request_gen;
    }
  }

  int expand_edges_admitted = 0;
  bool expand_truncated = false;
  bool expand_frontier_cap_hit = false;
  int remaining_budget = std::max(budget - expand_phase_edges_admitted, 0);
  // Give expand its own fresh deadline so the static-field sweep's FollowReferences calls don't eat
  // expand's time.
  _pass_deadline_ns = _effective_pause_target_ms > 0
                          ? OS::nanotime() + (u64)_effective_pause_target_ms * 1000000ULL
                          : 0;
  expandFrontier(jvmti, jni, _hop_cap, remaining_budget,
                 &expand_edges_admitted, &expand_truncated,
                 &expand_frontier_cap_hit, safepoint_ns);
  expand_phase_edges_admitted += expand_edges_admitted;
  *edges_admitted += expand_edges_admitted;
  *truncated = *truncated || expand_truncated;
  *frontier_cap_hit = expand_frontier_cap_hit;
  TEST_LOG_SUMMARY("ReferenceChainTracker::runPassManualWalk expand_phase "
           "edges_admitted=%d truncated=%d frontier_cap_hit=%d "
           "remaining_budget=%d",
           expand_edges_admitted, (int)expand_truncated,
           (int)expand_frontier_cap_hit, remaining_budget);

  // Note: unlike a hard truncation during root/stack-ref enumeration or the static-field sweep
  // above (which return early - the pass never even reached ordinary expansion), a truncated
  // ordinary expansion does NOT skip rotation below: rotation runs on its own reserved slice of
  // budget (see rotation_reserved_budget's own comment above) precisely because ordinary expansion
  // truncates on nearly every pass under a sustained fast-growing backlog, and that is exactly the
  // situation - a mutable field reassigned out from under an already-EXPANDED entry - rotation
  // exists to correct.

  // Revisit a bounded subset of expanded entries to observe changed references.
  std::vector<jlong> rotation_tags =
      collectStaleRootKindEntriesForRotation(ROOT_KIND_ROTATION_BUDGET);
  std::vector<jlong> leak_accumulation_tags =
      collectLeakAccumulationCandidatesForRotation(
          LEAK_ACCUMULATION_ROTATION_BUDGET);
  // Revisit a bounded, rotating subset of EXPANDED entries: their one-time expansion cannot observe
  // later mutable-field replacements (e.g. HashMap.table resize) without this rotation.
  std::vector<jlong> stale_expanded_tags =
      collectStaleExpandedEntriesForRotation(STALE_EXPANDED_ROTATION_BUDGET);
  // Candidate-scoped reach, prong 2: root-attached static holders are descend-walked directly (see
  // collectStaticFieldAnchorsForRotation()/ walkStaticFieldAnchors()'s own comments) - not pushed
  // onto the priority lane, so they are independent of the queue tiers above.
  reconcileAnchorClassShapes(jvmti, jni);
  resolvePendingLocalAnchors();
  std::vector<jlong> static_anchor_tags;
  std::vector<FreshAnchor> static_anchor_fresh_picked;
  static_anchor_tags = collectStaticFieldAnchorsForRotation(
      STATIC_ANCHOR_ROTATION_BUDGET, &static_anchor_fresh_picked);
  std::vector<AtRiskAnchor> static_anchor_fifo_drained;
  drainStaticAnchorFifo(STATIC_ANCHOR_FIFO_DRAIN, static_anchor_fifo_drained);
  for (const AtRiskAnchor &at_risk : static_anchor_fifo_drained) {
    // A reparented collection can also have been selected by the persistent
    // container tier. The combined selection is bounded by 48 + 16 entries.
    if (std::find(static_anchor_tags.begin(), static_anchor_tags.end(),
                  at_risk.tag) == static_anchor_tags.end()) {
      static_anchor_tags.push_back(at_risk.tag);
    }
  }
  if (rotation_tags.empty() && leak_accumulation_tags.empty() &&
      stale_expanded_tags.empty() && static_anchor_tags.empty()) {
    // Fresh-lane picks popped but never selected (the selection budget went to the other tiers)
    // keep their queued turns: this return bypasses the walk block's requeue below, so restore
    // them here - otherwise they are out of the queue and never walked or spent.
    requeueStaticAnchorFreshFront(static_anchor_fresh_picked);
    return;
  }
  // rotation_reserved_budget + max(budget - expand_phase_edges_admitted, 0) is exactly
  // expand_budget - expand_phase_edges_admitted: budget already IS expand_budget -
  // rotation_reserved_budget (above), and expand_phase_edges_ admitted can never exceed budget (the
  // static-field sweep and ordinary expandFrontier() calls above are both capped to budget-derived
  // slices), so the max() is never actually needed to avoid going negative.
  int rotation_budget = expand_budget - expand_phase_edges_admitted;
  int rotation_edges_admitted = 0;
  bool rotation_truncated = false;
  // Give rotation its own fresh deadline, same as expand above.
  _pass_deadline_ns = _effective_pause_target_ms > 0
                          ? OS::nanotime() + (u64)_effective_pause_target_ms * 1000000ULL
                          : 0;
  bool rotation_frontier_cap_hit = false;
  // Static-anchor descend walks run FIRST inside rotation's slice: they are the
  // highest-value rotation work (bounded, targeted, and the only rotation tier that can reach a
  // collection-shaped static holder's internals in one pass), and their edges draw down the same
  // rotation budget the queue-tier batch below uses - a pass whose anchor walks admit the holder's
  // whole internal structure needs less one-hop rotation work, not more.
  if (!static_anchor_tags.empty() && rotation_budget > 0) {
    int static_anchor_edges_admitted = 0;
    bool static_anchor_truncated = false;
    bool static_anchor_frontier_cap_hit = false;
    std::vector<jlong> static_anchor_unwalked;
    bool static_anchor_observation_overflow = false;
    bool static_anchor_cap_hit_return = false;
    {
      // Selected-anchor scope: spans the walk and the at-risk requeue, and flushes before the
      // queue-tier expansion below (replayed at-risk pushes land behind the requeued entries).
      ReferenceChainAnchorObservationScope anchor_scope(this);
      walkStaticFieldAnchors(jvmti, jni, anchor_scope, static_anchor_tags,
                             rotation_budget, &static_anchor_edges_admitted,
                             &static_anchor_truncated,
                             &static_anchor_frontier_cap_hit, safepoint_ns,
                             &static_anchor_observation_overflow,
                             &static_anchor_unwalked);
      rotation_edges_admitted += static_anchor_edges_admitted;
      rotation_budget -= static_anchor_edges_admitted;
      *truncated = *truncated || static_anchor_truncated ||
                   static_anchor_observation_overflow;
      // Requeue: resolved-but-unwalked anchors that came from this pass's FIFO drain go back to
      // the FIFO front, order-preserving, so a pass whose budget died mid-batch walks them first
      // next pass instead of waiting for the next sweep lap's re-push.
      if (!static_anchor_unwalked.empty() &&
          !static_anchor_fifo_drained.empty()) {
        std::vector<AtRiskAnchor> static_anchor_requeue;
        for (const AtRiskAnchor &at_risk : static_anchor_fifo_drained) {
          bool unwalked = false;
          for (jlong tag : static_anchor_unwalked) {
            if (tag == at_risk.tag) {
              unwalked = true;
              break;
            }
          }
          FrontierEntry entry{};
          if (unwalked && _frontier->lookup(at_risk.tag, &entry)) {
            static_anchor_requeue.push_back(at_risk);
          }
        }
        if (!static_anchor_requeue.empty()) {
          requeueStaticAnchorFifoFront(static_anchor_requeue);
        }
      }
      anchor_scope.flush();
      // First looks are consumed by the walk, not the selection: mark the anchors that were
      // actually walked (post-flush, so the walk's own replay observes them still pending and
      // cannot re-enqueue them mid-walk), and give the fresh picks whose walk never happened
      // (budget exhausted before the fresh tier, or mid-walk) their turn back at the queue
      // front. Entries spent without a walk (filter-rejected, fresh-room overflow) were marked
      // served by the selection itself.
      if (!static_anchor_fresh_picked.empty()) {
        std::vector<FreshAnchor> fresh_requeue;
        for (const FreshAnchor &fresh : static_anchor_fresh_picked) {
          bool selected_for_walk = false;
          for (jlong tag : static_anchor_tags) {
            if (tag == fresh.tag) {
              selected_for_walk = true;
              break;
            }
          }
          if (!selected_for_walk) {
            fresh_requeue.push_back(fresh);
            continue;
          }
          for (jlong tag : static_anchor_unwalked) {
            if (tag == fresh.tag) {
              fresh_requeue.push_back(fresh);
              break;
            }
          }
        }
        requeueStaticAnchorFreshFront(fresh_requeue);
      }
      std::vector<jlong> walked_served;
      walked_served.reserve(static_anchor_tags.size());
      for (jlong tag : static_anchor_tags) {
        bool unwalked = false;
        for (jlong pending : static_anchor_unwalked) {
          if (pending == tag) {
            unwalked = true;
            break;
          }
        }
        if (!unwalked) {
          walked_served.push_back(tag);
        }
      }
      _frontier->markAnchorRotationServed(walked_served.data(),
                                          walked_served.size());
      static_anchor_cap_hit_return = static_anchor_frontier_cap_hit;
    }
    if (static_anchor_cap_hit_return) {
      *frontier_cap_hit = true;
      return;
    }
  } else if (!static_anchor_fresh_picked.empty()) {
    // No rotation budget for the anchor walks this pass: no descent happened, so no first look
    // was consumed - every fresh pick keeps its queued turn, back at the queue front.
    requeueStaticAnchorFreshFront(static_anchor_fresh_picked);
  }
  // expandFrontier() SETS (does not add into) its edges output - see its entry - so the anchor
  // walks' edges are kept in a separate counter and summed here.
  int queue_tier_edges_admitted = 0;
  expandFrontier(jvmti, jni, _hop_cap, rotation_budget,
                 &queue_tier_edges_admitted, &rotation_truncated,
                 &rotation_frontier_cap_hit, safepoint_ns);
  rotation_edges_admitted += queue_tier_edges_admitted;
  *edges_admitted += rotation_edges_admitted;
  // OR, not overwrite: the ordinary expand phase above may have already set these to true (real
  // truncation/cap-hit left in _pending_expand), and a rotation batch that happens to finish
  // cleanly must not erase that - has_pending_frontier (runPass()) and the FRONTIER_CAP abandon
  // check both read these as "did any of this pass's sub-phases truncate/cap-hit", not just the
  // last one that ran.
  *truncated = *truncated || rotation_truncated;
  *frontier_cap_hit = *frontier_cap_hit || rotation_frontier_cap_hit;

  // Deferred chain invalidations are applied by the cache readers,
  // pollWatchedTargets() and drainPendingChainEvents().
}

// Incremental resumption across passes.

void ReferenceChainTracker::markAllFrontierExpanded() {
  while (!_priority_expand.empty()) {
    _frontier->markExpanded(_priority_expand.front());
    _priority_expand.pop_front();
  }
  _priority_expand_set.clear();
  while (!_pending_expand.empty()) {
    _frontier->markExpanded(_pending_expand.front());
    _pending_expand.pop_front();
  }
}

void ReferenceChainTracker::expandFrontier(jvmtiEnv *jvmti, JNIEnv *jni,
                                            int hop_cap, int budget,
                                            int *edges_admitted,
                                            bool *truncated,
                                            bool *frontier_cap_hit,
                                            u64 *safepoint_ns) {
  assert(!t_inGCCallback &&
         "GetObjectsWithTags/FollowReferences are JVMTI Heap-category calls "
         "and must not be made from GarbageCollectionStart/Finish");

  jlong resolved_chain_tags[MAX_RESOLVED_CHAINS];
  // One scope for the whole call; each FollowReferences batch is observed and flushed below
  // before its completion/pop/requeue handling and before the next batch.
  ReferenceChainAnchorObservationScope scope(this);
  ReferenceChainPassContext ctx(scope);
  ctx.tracker = this;
  ctx.frontier = _frontier;
  ctx.hop_cap = hop_cap;
  ctx.budget = budget;
  ctx.edges_admitted = 0;
  ctx.truncated = false;
  ctx.frontier_cap_hit = false;
  ctx.resolved_chain_tags = resolved_chain_tags;
  ctx.resolved_chain_tag_count = snapshotResolvedChainTags(resolved_chain_tags);

  // ARRAY-HOLDER BATCHING: expand a whole batch of boundary objects with ONE
  // FollowReferences(initial_object=holder_array) call per BFS level, instead of one
  // FollowReferences PER frontier entry. The per-batch descriptor is the tracker's _batch_set;
  // each batch resets it below, before that batch's JNI holder setup.
  ctx.batch = &_batch_set;

  jvmtiHeapCallbacks callbacks;
  memset(&callbacks, 0, sizeof(callbacks));
  callbacks.heap_reference_callback = heapReferenceCallback;

  // java/lang/Object element type for the transient frontier-holder array.
  if (jni != nullptr && _cached_object_class == nullptr) {
    jclass local = jni->FindClass("java/lang/Object");
    if (!jniExceptionCheck(jni) && local != nullptr) {
      _cached_object_class = (jclass)jni->NewGlobalRef(local);
    }
    if (local != nullptr) {
      jni->DeleteLocalRef(local);
    }
  }
  jclass object_class = _cached_object_class;

  bool progress = true;
  // FAIR-SHARE DRAIN: alternate batches between _priority_expand and _pending_expand whenever both
  // are non-empty (priority still takes the first batch of each call).
  while (!ctx.truncated && progress && object_class != nullptr) {
    // Wall-clock deadline check per iteration: GetObjectsWithTags runs OUTSIDE any FollowReferences
    // callback, so heapReferenceCallback()'s amortized deadline check never sees its cost.
    if (_pass_deadline_ns != 0 && OS::nanotime() >= _pass_deadline_ns) {
      ctx.truncated = true;
      break;
    }
    progress = false;

    // Alternate lanes (see FAIR-SHARE DRAIN above); priority still goes first so a
    // rotation-selected parent's re-discovery keeps its head-of-queue property, but no lane can
    // monopolize the drain.
    bool from_priority;
    if (_priority_expand.empty()) {
      from_priority = false;
    } else if (_pending_expand.empty()) {
      from_priority = true;
    } else {
      from_priority = _expand_lane_prefer_priority;
      _expand_lane_prefer_priority = !_expand_lane_prefer_priority;
    }
    RingFifo<jlong> &source =
        from_priority ? _priority_expand : _pending_expand;
    ctx.admit_priority = from_priority;
    if (source.empty()) {
      break; // nothing pending in either lane
    }

    // SELF-CALIBRATING ADAPTIVE BATCH SIZE for GetObjectsWithTags.
    size_t gotw_batch_size =
        _gotw_batch_size != 0 ? _gotw_batch_size : GOTW_INITIAL_BATCH_SIZE;
    size_t batch_size = std::min(
        source.size(),
        std::min((size_t)std::max(std::min(budget, _budget), 1),
                 gotw_batch_size));
    std::vector<jlong> &candidate_tags = _gotw_batch_scratch;
    candidate_tags.assign(source.begin(), source.begin() + batch_size);

    // Resolve this batch's live boundary objects. GetObjectsWithTags iterates the whole tag map,
    // but does so under a no-safepoint mutex on this (Java) thread - it is NOT a stop-the-world VM
    // operation, unlike the FollowReferences below (jvmtiTagMap.cpp: get_objects_with_tags takes
    // Mutex::_no_safepoint_check_flag and calls entry_iterate directly, whereas follow_references
    // does VMThread::execute()).
    jint resolved_count = 0;
    jobject *resolved_objects = nullptr;
    jlong *resolved_tags = nullptr;
    u64 gotw_start_ns = OS::nanotime();
    jvmtiError resolve_err = jvmti->GetObjectsWithTags(
        (jint)candidate_tags.size(), candidate_tags.data(), &resolved_count,
        &resolved_objects, &resolved_tags);
    u64 gotw_elapsed_ns = OS::nanotime() - gotw_start_ns;
    // Self-calibrate (PROPORTIONAL batch control): update the EMA of PER-CALL elapsed time, then
    // scale the batch so ONE call fills the remaining wall-clock window.
    if (batch_size > 0 && gotw_elapsed_ns > 0) {
      if (_gotw_ema_call_ns == 0) {
        _gotw_ema_call_ns = gotw_elapsed_ns;
      } else {
        _gotw_ema_call_ns = _gotw_ema_call_ns * 4 / 5 + gotw_elapsed_ns / 5;
      }
      u64 now_ns = OS::nanotime();
      u64 window_ns =
          gotwWindowNs(
              _pass_deadline_ns != 0 && _pass_deadline_ns > now_ns
                  ? _pass_deadline_ns - now_ns
                  : 0,
              source.size());
      // window_ns / ema_call_ns == how many such calls fit the window; scaling the CURRENT
      // calibration batch by that ratio sizes the next call to consume the whole window in one go.
      size_t calib_batch =
          _gotw_batch_size != 0 ? _gotw_batch_size : GOTW_INITIAL_BATCH_SIZE;
      size_t next_batch = (size_t)((u64)calib_batch * window_ns /
                                   std::max(_gotw_ema_call_ns, 1ULL));
      _gotw_batch_size = std::min(std::max(next_batch, GOTW_MIN_BATCH),
                                  GOTW_MAX_BATCH);
    }
    if (resolve_err != JVMTI_ERROR_NONE) {
      ctx.truncated = true;
      break;
    }

    // PER-BATCH RESET, before this batch's JNI holder setup: clears the preceding batch's
    // completion marks so a failure below cannot consume them, and first-initializes _batch_set
    // (it deliberately has no constructor).
    _batch_set.reset();
    for (jint i = 0; i < resolved_count; i++) {
      if (!_batch_set.addResolved(resolved_tags[i])) {
        // Unreachable in production: distinct tags <= batch size <= GOTW_MAX_BATCH, which is
        // static_assert'd equal to this set's CAPACITY; only the test-only setGotwBatchSize
        // override can exceed it. Truncate and retain the batch like any other failure.
        ctx.truncated = true;
        break;
      }
    }

    // Build the frontier-holder array from the live boundary objects and record their tags so
    // heapReferenceCallback() descends into exactly these (one hop).
    jobjectArray holder = nullptr;
    if (resolved_count > 0 && !ctx.truncated) {
      jint capacity_err = jni->EnsureLocalCapacity(resolved_count + 16);
      if (capacity_err < 0 || jniExceptionCheck(jni)) {
        // Could not guarantee local-ref headroom for this batch - treat like any other batch-level
        // failure below (JVMTI error / OOM building the holder array): retry this batch on a later
        // pass rather than proceeding into NewObjectArray with no capacity guarantee.
        ctx.truncated = true;
      } else {
        holder = jni->NewObjectArray(resolved_count, object_class, nullptr);
        if (jniExceptionCheck(jni)) {
          // OutOfMemoryError building the holder array (or any other exception NewObjectArray
          // raised) left `holder` null; make sure the pending exception does not survive into the
          // next JNI call below or the next expandFrontier() invocation on this same long-lived
          // BFS-thread JNIEnv (JNI spec: undefined behavior with a pending exception across
          // ordinary JNI calls).
          holder = nullptr;
        }
        if (holder != nullptr) {
          for (jint i = 0; i < resolved_count; i++) {
            jni->SetObjectArrayElement(holder, i, resolved_objects[i]);
            if (jniExceptionCheck(jni)) {
              // e.g. an array-store-class failure. Abort building this batch's holder rather than
              // handing a partially-populated array (with a just-cleared pending exception) to
              // FollowReferences.
              ctx.truncated = true;
              break;
            }
            _batch_set.markMember(resolved_tags[i]);
          }
        }
        if (holder == nullptr) {
          // NewObjectArray failed (OOM/local-ref exhaustion) - the FollowReferences call below
          // (which would have discovered this batch's children) never runs.
          ctx.truncated = true;
        } else if (!ctx.truncated) {
          // A single FollowReferences over the holder array expands this whole BFS level in one
          // stop-the-world HeapWalkOperation (instead of one per frontier entry).
          ctx._last_visited_batch_tag = 0; // reset rolling cursor; the reset above cleared completion
          // The mark below re-arms the EMA's elapsed window at this batch's start, so the callback
          // counter must restart with it: a counter left over from the previous batch fires the
          // first check of this batch early, and noteDeadlineCheck() then divides a partial
          // window's elapsed time by the full interval - a too-low per-callback estimate that
          // inflates _deadline_check_interval and delays deadline detection (see
          // noteDeadlineCheck()'s "the counter is exact" comment in referenceChains.h).
          ctx.deadline_check_counter = 0;
          _deadline_check_mark_ns = OS::nanotime();
          u64 follow_start_ns = _deadline_check_mark_ns;
          jvmtiError follow_err =
              jvmti->FollowReferences(0, nullptr, holder, &callbacks, &ctx);
          u64 follow_elapsed_ns = OS::nanotime() - follow_start_ns;
          *safepoint_ns += follow_elapsed_ns;
          recordVmOp(VM_OP_EXPAND, follow_elapsed_ns);
          if (scope.observeReturn()) {
            // Journal overflow: the rejected edge's referrer is not in completed_batch_tags, so
            // the truncated-batch handling below keeps it queued.
            ctx.anchor_observation_overflow = true;
            ctx.truncated = true;
          }
          scope.flush();
          if (follow_err != JVMTI_ERROR_NONE) {
            ctx.truncated = true;
          }
        }
      }
    }

    if (!ctx.truncated) {
      // The whole batch had all its direct children admitted this level: dead entries are pruned,
      // live ones are marked EXPANDED, and all are popped off the front.
      for (jlong tag : candidate_tags) {
        if (!_batch_set.isResolved(tag)) {
          _frontier->clear(tag);
        } else {
          _frontier->markExpanded(tag);
        }
        source.pop_front();
      }
      progress = true;
    } else if (_batch_set.anyCompleted()) {
      // ROLLING RESUME (order-independent): FollowReferences truncated mid-batch, but the callback
      // recorded exactly which batch entries it finished visiting (see
      // ReferenceChainPassContext::batch).
      std::vector<jlong> keep;
      keep.reserve(candidate_tags.size());
      for (jlong tag : candidate_tags) {
        if (_batch_set.isCompleted(tag)) {
          // A completed entry was a batch member, hence addResolved'd first (markMember follows
          // addResolved), so it is live-by-resolution and gets expanded, never pruned here.
          assert(_batch_set.isResolved(tag));
          _frontier->markExpanded(tag);
        } else {
          keep.push_back(tag);
        }
        source.pop_front();
      }
      // Re-queue the unvisited remainder at the front, preserving input order (push_front in
      // reverse).
      for (size_t i = keep.size(); i-- > 0;) {
        source.push_front(keep[i]);
      }
    }
    // else truncated with no batch entry visited (e.g. GetObjectsWithTags error, holder allocation
    // failure, or truncation before the first batch entry was reached): leave the entire batch at
    // the front of the source queue for a later pass to retry, same as before.

    if (from_priority) {
      // This batch popped entries off _priority_expand's front (or, on truncation, was left
      // untouched) - re-derive the membership index from the deque's current contents either way so
      // isQueuedForRotation() stays exact for the rotation collectors that run later in this same
      // pass.
      _priority_expand_set.rebuildFrom(_priority_expand);
    }

    if (holder != nullptr) {
      jni->DeleteLocalRef(holder);
    }
    if (jni != nullptr) {
      for (jint i = 0; i < resolved_count; i++) {
        jni->DeleteLocalRef(resolved_objects[i]);
      }
    }
    if (resolved_objects != nullptr) {
      jvmti->Deallocate((unsigned char *)resolved_objects);
    }
    if (resolved_tags != nullptr) {
      jvmti->Deallocate((unsigned char *)resolved_tags);
    }
  }

  // object_class is NOT deleted here - it is now cached in _cached_object_class and reused across
  // calls on this same JNIEnv (see above), not a per-call local ref.

  if (!ctx.truncated && jni != nullptr && object_class == nullptr &&
      (!_pending_expand.empty() || !_priority_expand.empty())) {
    // FindClass("java/lang/Object") failed for this (attached) JNIEnv, so the batching loop above
    // never ran even though pending frontier work remains.
    ctx.truncated = true;
  }

  *edges_admitted = ctx.edges_admitted;
  *truncated = ctx.truncated;
  *frontier_cap_hit = ctx.frontier_cap_hit;
}

// Order-independent identity of the first `len` classes of the sorted sweep order: a hash and
// count over their NONZERO tags (an untagged class has no stable identity - see the member's own
// comment for the fail-open trade).
static void staticSweepPrefixIdentity(const std::vector<jlong> &tags,
                                      const std::vector<jint> &order, jint len,
                                      u64 *hash, jint *tagged) {
  u64 h = 0;
  jint n = 0;
  for (jint i = 0; i < len; i++) {
    jlong tag = tags[order[i]];
    if (tag == 0) {
      continue;
    }
    // splitmix64 finalizer: avalanches the sequential negative tags before the order-independent sum.
    u64 x = static_cast<u64>(tag) + 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    h += x ^ (x >> 31);
    n++;
  }
  *hash = h;
  *tagged = n;
}

// The first failed attempt of a chunk pins its boundary class tag; a later attempt must not
// replace it - a shifted replacement would match the completing retry and publish a lap whose
// prefix moved behind the cursor. A moved boundary latches the lap shift; 0 means unknown.
void ReferenceChainTracker::pinStaticFieldRetryBoundaryTag(jlong chunk_first_class_tag) {
  if (!_static_field_sweep_cycle_truncated &&
      _static_field_retry_chunk_first_class_tag == 0) {
    _static_field_retry_chunk_first_class_tag = chunk_first_class_tag;
  } else if (_static_field_retry_chunk_first_class_tag != 0 &&
             chunk_first_class_tag != _static_field_retry_chunk_first_class_tag) {
    _static_field_sweep_lap_boundary_shifted = true;
  }
}

void ReferenceChainTracker::admitStaticFieldRoots(jvmtiEnv *jvmti, JNIEnv *jni,
                                                   int hop_cap, int budget,
                                                   int *edges_admitted,
                                                   bool *truncated,
                                                   bool *frontier_cap_hit,
                                                   bool *cycle_complete,
                                                   u64 *safepoint_ns) {
  assert(!t_inGCCallback &&
         "GetLoadedClasses/FollowReferences are JVMTI Heap-category calls "
         "and must not be made from GarbageCollectionStart/Finish");
  *edges_admitted = 0;
  *truncated = false;
  *frontier_cap_hit = false;
  *cycle_complete = false;

  if (jni == nullptr) {
    // No JNIEnv to build the holder array on (some test seams) - see expandFrontier()'s own
    // identical guard.
    return;
  }

  jint class_count = 0;
  jclass *classes = nullptr;
  jvmtiError classes_err = jvmti->GetLoadedClasses(&class_count, &classes);
  if (classes_err != JVMTI_ERROR_NONE) {
    return;
  }
  if (class_count <= 0) {
    if (classes != nullptr) {
      jvmti->Deallocate((unsigned char *)classes);
    }
    return;
  }

  // GetLoadedClasses() gives no ordering guarantee across separate calls, so the cursor below is
  // only meaningful as an index into THIS call's array - reprioritize it every call rather than
  // trying to cache an ordering.
  jint app_boundary = 0;
  for (jint i = 0; i < class_count; i++) {
    jobject loader = nullptr;
    jvmtiError loader_err = jvmti->GetClassLoader(classes[i], &loader);
    bool is_app_class = (loader_err == JVMTI_ERROR_NONE) && (loader != nullptr);
    if (loader != nullptr) {
      jni->DeleteLocalRef(loader);
    }
    if (is_app_class) {
      if (i != app_boundary) {
        std::swap(classes[i], classes[app_boundary]);
      }
      app_boundary++;
    }
  }

  // Stable chunk order: GetLoadedClasses() returns an arbitrary order per call, so an index cursor
  // over raw call order can MISS classes entirely within a lap (each chunk would cover a different
  // random subset).
  // Hoisted: the retry-completion guard below reads the boundary class's tag from the same data
  // the sort used - the classes array is deallocated before the truncation branches run.
  std::vector<jlong> tags((size_t)class_count, 0);
  std::vector<jint> order((size_t)class_count);
  {
    for (jint i = 0; i < class_count; i++) {
      jvmti->GetTag(classes[i], &tags[i]);
    }
    for (jint i = 0; i < class_count; i++) {
      order[i] = i;
    }
    std::sort(order.begin(), order.begin() + app_boundary,
              [&tags](jint a, jint b) { return tags[a] < tags[b]; });
    std::sort(order.begin() + app_boundary, order.end(),
              [&tags](jint a, jint b) { return tags[a] < tags[b]; });
    std::vector<jclass> sorted((size_t)class_count);
    for (jint i = 0; i < class_count; i++) {
      sorted[i] = classes[order[i]];
    }
    memcpy(classes, sorted.data(), (size_t)class_count * sizeof(jclass));
  }

  if (_static_field_sweep_cursor >= class_count) {
    // Loaded-class count shrank since the last chunk (classes unloaded) - restart the lap rather
    // than reading out of range.
    _static_field_sweep_cursor = 0;
    _static_field_sweep_cycle_truncated = false;
    _static_field_sweep_lap_boundary_shifted = false;
    _static_field_sweep_expected_boundary_tag = 0;
    clearStaticFieldSweepPrefix();
    _static_field_retry_chunk_start = -1;
    _static_field_retry_attempt_id = 0;
    _static_field_retry_base_attempt_id = 0;
    _static_field_retry_chunk_first_class_tag = 0;
  }
  jint chunk_start = _static_field_sweep_cursor;
  // The chunk boundary's class tag, from the same data the sort used (classes is deallocated
  // before the retry branches below run). 0 = the class is untagged (class-tag table at
  // capacity) or GetTag failed - the guard then stays conservative.
  const jlong chunk_first_class_tag = tags[order[chunk_start]];
  // A lap starting at class 0 re-traverses the whole loaded-class list, so when it completes it
  // will have served every resweep request recorded up to now - latch this lap's request
  // generation. Latched, not cleared: a lap whose first chunk truncates (or that is overtaken by
  // a mid-lap eviction) must leave the request unserved so the gate keeps running the sweep until
  // a lap from class 0 actually completes and publishes the generation (see the completion write
  // in runPassManualWalk()).
  // A retry of the first chunk keeps the ORIGINAL latch: its retry stamps suppress re-reports of
  // holders the failed attempt already accepted, so a request raised between the original latch
  // and the retry (an at-cap eviction while replaying the accepted prefix, for one) would be
  // consumed without its holder ever being re-indexed. The next fresh lap from class 0 serves it.
  if (chunk_start == 0 && _static_field_retry_attempt_id == 0) {
    _static_field_sweep_lap_request_gen = _durable_anchor_resweep_gen;
  }
  // Chunk-transition boundary check: the tag recorded at the previous chunk's advance names the
  // class this chunk must start at. Class churn between the chunks moves it across the cursor,
  // leaving its old neighbors behind the cursor unswept this lap - a shift the retry-completion
  // guard below can never see (it compares only the two attempts of THIS chunk), so it is caught
  // here. Lap start (0) has no previous chunk; a retry already had its boundary judged.
  // An expectation of 0 (untagged boundary class at the advance, or GetTag failure) fails open -
  // latching would force a fresh lap for nothing wherever the tag table is at capacity, the same
  // trade the retry-completion guard's unset recorded tag makes.
  if (chunk_start == 0) {
    _static_field_sweep_expected_boundary_tag = 0;
    clearStaticFieldSweepPrefix();
  } else {
    if (_static_field_retry_attempt_id == 0 &&
        _static_field_sweep_expected_boundary_tag != 0 &&
        chunk_first_class_tag != _static_field_sweep_expected_boundary_tag) {
      _static_field_sweep_lap_boundary_shifted = true;
      // Stale by definition now: the boundary class moved. The next advance records a fresh tag.
      _static_field_sweep_expected_boundary_tag = 0;
    }
    // Prefix coverage check, on EVERY attempt (retries included): the boundary tags above only see
    // the class at the cursor, so one class unloading from the swept prefix while another sorts
    // into it leaves them untouched - yet the new class was never visited this lap and a lap
    // published on that basis lets later passes skip the sweep. A changed prefix identity latches
    // the shift; a fresh lap from class 0 repairs the coverage. No recorded identity (restart)
    // fails open.
    if (_static_field_sweep_prefix_len == chunk_start) {
      u64 prefix_hash = 0;
      jint prefix_tagged = 0;
      staticSweepPrefixIdentity(tags, order, chunk_start, &prefix_hash, &prefix_tagged);
      if (prefix_hash != _static_field_sweep_prefix_hash ||
          prefix_tagged != _static_field_sweep_prefix_tagged) {
        _static_field_sweep_lap_boundary_shifted = true;
      }
    }
  }
  jint chunk_end =
      std::min(chunk_start + STATIC_FIELD_SWEEP_CHUNK_CLASSES, class_count);
  jint chunk_count = chunk_end - chunk_start;

  // Same java/lang/Object element-type cache expandFrontier() uses for its own frontier-holder
  // array - shared across both call sites on this same attached JNIEnv rather than a second
  // FindClass() per pass.
  if (_cached_object_class == nullptr) {
    jclass local = jni->FindClass("java/lang/Object");
    if (!jniExceptionCheck(jni) && local != nullptr) {
      _cached_object_class = (jclass)jni->NewGlobalRef(local);
    }
    if (local != nullptr) {
      jni->DeleteLocalRef(local);
    }
  }
  jclass object_class = _cached_object_class;

  if (object_class == nullptr ||
      jni->EnsureLocalCapacity(class_count + 16) < 0 ||
      jniExceptionCheck(jni)) {
    for (jint i = 0; i < class_count; i++) {
      jni->DeleteLocalRef(classes[i]);
    }
    jvmti->Deallocate((unsigned char *)classes);
    return;
  }

  jobjectArray holder = jni->NewObjectArray(chunk_count, object_class, nullptr);
  if (jniExceptionCheck(jni)) {
    // OutOfMemoryError (or any other exception) building the holder - clear it rather than let it
    // survive into the DeleteLocalRef() calls below (JNI spec: undefined behavior with a pending
    // exception across ordinary JNI calls), same as expandFrontier()'s identical case.
    holder = nullptr;
  }
  if (holder != nullptr) {
    // Fill in REVERSE chunk order: holder[0] = classes[chunk_end-1], ..., holder[chunk_count-1] =
    // classes[chunk_start].
    for (jint i = 0; i < chunk_count; i++) {
      jni->SetObjectArrayElement(holder, i, classes[chunk_end - 1 - i]);
      if (jniExceptionCheck(jni)) {
        holder = nullptr;
        break;
      }
    }
  }

  // GetLoadedClasses() returned a local ref for every class regardless of chunk selection - free
  // all of them here, not just the chunk.
  for (jint i = 0; i < class_count; i++) {
    jni->DeleteLocalRef(classes[i]);
  }
  jvmti->Deallocate((unsigned char *)classes);

  if (holder == nullptr) {
    // OOM/local-ref exhaustion/array-store failure - skip this pass's sweep rather than treating it
    // like the manual walk's own truncation (see this method's own header comment).
    return;
  }

  jlong resolved_chain_tags[MAX_RESOLVED_CHAINS];
  // Static-sweep scope: flushed right after FollowReferences, before the follow_err early return
  // and before the cursor/lap outcome is reported to the caller.
  ReferenceChainAnchorObservationScope scope(this);
  ReferenceChainPassContext ctx(scope);
  ctx.tracker = this;
  ctx.frontier = _frontier;
  ctx.hop_cap = hop_cap;
  ctx.budget = budget;
  ctx.edges_admitted = 0;
  ctx.truncated = false;
  ctx.frontier_cap_hit = false;
  ctx.resolved_chain_tags = resolved_chain_tags;
  ctx.resolved_chain_tag_count = snapshotResolvedChainTags(resolved_chain_tags);
  // Empty (not null) batch set forces heapReferenceCallback() to stop at exactly one hop past each
  // class - see this method's own header comment for why a deeper descent here would reintroduce
  // the whole-graph FollowReferences cost the array-holder batching design otherwise avoids.
  _batch_set.reset();
  ctx.batch = &_batch_set;
  // Lets heapReferenceCallback() walk past the holder->class seed edge (see
  // ReferenceChainPassContext::static_field_seed's own comment) so this sweep actually reaches each
  // class's static fields instead of stopping at the negative-tagged class object itself.
  ctx.static_field_seed = true;
  bool retrying_static_chunk =
      _static_field_retry_chunk_start == chunk_start &&
      _static_field_retry_attempt_id != 0;
  ctx.root_report_retrying_incomplete = retrying_static_chunk;
  ctx.root_report_previous_attempt_id =
      retrying_static_chunk ? _static_field_retry_attempt_id : 0;
  ctx.root_report_retry_base_id =
      retrying_static_chunk ? _static_field_retry_base_attempt_id : 0;
  ctx.root_report_attempt_id = nextRootReportAttemptId(true);
  // Per-class non-STATIC_FIELD admission cap (see ReferenceChainPassContext::_class_other_cap's own
  // comment).
  ctx._class_other_cap = STATIC_FIELD_SWEEP_NON_STATIC_CAP_PER_CLASS;

  jvmtiHeapCallbacks callbacks;
  memset(&callbacks, 0, sizeof(callbacks));
  callbacks.heap_reference_callback = heapReferenceCallback;
  _deadline_check_mark_ns = OS::nanotime();
  u64 follow_start_ns = _deadline_check_mark_ns;
  jvmtiError follow_err =
      jvmti->FollowReferences(0, nullptr, holder, &callbacks, &ctx);
  u64 follow_elapsed_ns = OS::nanotime() - follow_start_ns;
  *safepoint_ns += follow_elapsed_ns;
  recordVmOp(VM_OP_STATIC_SWEEP, follow_elapsed_ns);
  if (scope.observeReturn()) {
    // Overflow takes the truncation path below: chunk_start is kept, the lap is marked truncated
    // (no cycle completion) and frontier_cap_hit stays false.
    ctx.anchor_observation_overflow = true;
    ctx.truncated = true;
  }
  scope.flush();
  jni->DeleteLocalRef(holder);
  if (follow_err != JVMTI_ERROR_NONE) {
    if (!retrying_static_chunk) {
      _static_field_retry_base_attempt_id = ctx.root_report_attempt_id;
    }
    // Without the pin a shift between the failed attempt and the retry is invisible: the
    // transition check skips retries and the completion guard would compare against 0.
    pinStaticFieldRetryBoundaryTag(chunk_first_class_tag);
    _static_field_retry_chunk_start = chunk_start;
    _static_field_retry_attempt_id = ctx.root_report_attempt_id;
    return;
  }

  *edges_admitted = ctx.edges_admitted;
  *truncated = ctx.truncated;
  *frontier_cap_hit = ctx.frontier_cap_hit;

  if (ctx.truncated) {
    if (!retrying_static_chunk) {
      _static_field_retry_base_attempt_id = ctx.root_report_attempt_id;
    }
    pinStaticFieldRetryBoundaryTag(chunk_first_class_tag);
    _static_field_sweep_cycle_truncated = true;
    _static_field_retry_chunk_start = chunk_start;
    _static_field_retry_attempt_id = ctx.root_report_attempt_id;
    // Resumable cursor: instead of skipping to chunk_end (losing every class after the interruption
    // point for the rest of this lap), redo the chunk on the next pass.
    _static_field_sweep_cursor = chunk_start;
  } else {
    if (retrying_static_chunk) {
      // Only this chunk can have set the lap flag (a truncation pins the cursor here until a retry
      // completes). Publish only if the chunk still starts at the same class - an unload between
      // the attempts shifts classes across the boundary; a fresh lap from 0 covers the skipped ones.
      // A boundary shift observed earlier in this lap keeps the lap incomplete even when the tag
      // matches again: the restored boundary can hide a class the shift moved out of the sweep.
      if (chunk_first_class_tag != 0 &&
          chunk_first_class_tag == _static_field_retry_chunk_first_class_tag &&
          !_static_field_sweep_lap_boundary_shifted) {
        _static_field_sweep_cycle_truncated = false;
      } else if (_static_field_retry_chunk_first_class_tag != 0 &&
                 chunk_first_class_tag != _static_field_retry_chunk_first_class_tag) {
        _static_field_sweep_lap_boundary_shifted = true;
      }
    }
    _static_field_retry_chunk_start = -1;
    _static_field_retry_attempt_id = 0;
    _static_field_retry_base_attempt_id = 0;
    _static_field_retry_chunk_first_class_tag = 0;
    // Full advance: every class in the chunk was processed.
    _static_field_sweep_cursor = chunk_end;
    // Record the class the next chunk must start at: its first attempt compares this tag against
    // the boundary it actually sees to catch a class shifting across the cursor between the
    // chunks (the transition check above). Kept until the chunk is decided - an attempt that
    // returns early (holder allocation failure) must let the next attempt re-check the same
    // boundary - and overwritten at the next advance.
    _static_field_sweep_expected_boundary_tag =
        chunk_end < class_count ? tags[order[chunk_end]] : 0;
    // Snapshot the prefix this advance just covered; later attempts of the lap re-derive it from
    // their own sorted class list (the prefix check above).
    if (chunk_end < class_count) {
      staticSweepPrefixIdentity(tags, order, chunk_end, &_static_field_sweep_prefix_hash,
                                &_static_field_sweep_prefix_tagged);
      _static_field_sweep_prefix_len = chunk_end;
    } else {
      clearStaticFieldSweepPrefix();
    }
  }
  if (_static_field_sweep_cursor >= class_count) {
    // A latched boundary shift keeps the lap unpublished even when no chunk truncated: the shift
    // itself is the missed coverage a fresh lap from class 0 must repair.
    *cycle_complete = !_static_field_sweep_cycle_truncated &&
                      !_static_field_sweep_lap_boundary_shifted;
    _static_field_sweep_cursor = 0;
    _static_field_sweep_cycle_truncated = false;
    _static_field_sweep_lap_boundary_shifted = false;
    _static_field_sweep_expected_boundary_tag = 0;
    clearStaticFieldSweepPrefix();
  }
}

bool ReferenceChainTracker::releaseSearchTags(jvmtiEnv *jvmti, JNIEnv *jni) {
  assert(!t_inGCCallback &&
         "GetObjectsWithTags is a JVMTI Heap-category call and must not be "
         "made from GarbageCollectionStart/Finish");
  if (jvmti == nullptr || _frontier == nullptr) {
    return true; // nothing to release
  }

  jlong scan_limit = _frontier->size();
  std::vector<jlong> live_tags;
  for (jlong tag = 1; tag <= scan_limit; tag++) {
    FrontierEntry entry{};
    if (_frontier->lookup(tag, &entry) &&
        entry.state != FrontierEntryState::ABANDONED) {
      live_tags.push_back(tag);
    }
  }
  if (live_tags.empty()) {
    return true;
  }

  jint resolved_count = 0;
  jobject *resolved_objects = nullptr;
  jlong *resolved_tags = nullptr;
  if (jvmti->GetObjectsWithTags((jint)live_tags.size(), live_tags.data(),
                                 &resolved_count, &resolved_objects,
                                 &resolved_tags) != JVMTI_ERROR_NONE) {
    // GetObjectsWithTags() itself failed (e.g. JVMTI_ERROR_OUT_OF_MEMORY): we do NOT know which, if
    // any, of live_tags are still live objects, so do not mark any of them ABANDONED here - doing
    // so while their JVMTI tag might still be set would let a restarted search's nextTag() sequence
    // eventually reissue the same numeric tag to a brand-new object, corrupting FrontierTable's
    // tag-uniqueness invariant (see this method's own header comment).
    Counters::increment(REFERENCE_CHAIN_TAG_RELEASE_FAILED);
    Log::warn("ReferenceChains: GetObjectsWithTags failed while releasing "
              "%zu search tag(s); will retry before allowing a search "
              "restart",
              live_tags.size());
    return false;
  }

  for (jint i = 0; i < resolved_count; i++) {
    // clearTag() rather than a raw SetTag() call - reuses the same helper (and its GC-callback
    // self-consistency assert) tagObject/ getTag already go through.
    clearTag(jvmti, resolved_objects[i]);
    if (jni != nullptr) {
      jni->DeleteLocalRef(resolved_objects[i]);
    }
  }
  if (resolved_objects != nullptr) {
    jvmti->Deallocate((unsigned char *)resolved_objects);
  }
  if (resolved_tags != nullptr) {
    jvmti->Deallocate((unsigned char *)resolved_tags);
  }
  // Tags that failed to resolve above are already dead (JVMTI forgot them with their object) -
  // nothing to release, just mark the record ABANDONED below like every other entry this search
  // owned.
  for (jlong tag : live_tags) {
    _frontier->clear(tag);
  }
  return true;
}

bool ReferenceChainTracker::runPass(jvmtiEnv *jvmti, JNIEnv *jni,
                                     bool *out_truncated) {
  if (!enabled() || jvmti == nullptr || _frontier == nullptr) {
    TEST_LOG_SUMMARY("ReferenceChainTracker::runPass early-exit: enabled=%d jvmti=%p frontier=%p",
             enabled(), (void *)jvmti, (void *)_frontier);
    return false;
  }

  if (_search_state != SearchState::RUNNING) {
    // The search already reached a terminal outcome - nothing left for another pass to do until
    // shouldRunPass() decides to restartSearch() (this class's header comment), which flips
    // _search_started back to false before this method is called again.
    if (!_tags_released) {
      _tags_released = releaseSearchTags(jvmti, jni);
    }
    TEST_LOG_SUMMARY("ReferenceChainTracker::runPass no-op: searchState=%d already terminal "
             "tagsReleased=%d",
             (int)_search_state, _tags_released);
    if (out_truncated != nullptr) {
      *out_truncated = false;
    }
    return true;
  }

  resolveLoadedClasses(jvmti, jni);

  TEST_LOG_SUMMARY("ReferenceChainTracker::runPass starting JVMTI walk: "
           "search_started=%d frontierSize=%zu",
           _search_started, _frontier != nullptr ? _frontier->size() : (size_t)0);

  int edges_admitted = 0;
  bool truncated = false;
  bool frontier_cap_hit = false;
  jvmtiError err;
  // Whole-call wall-clock duration of runPassManualWalk() below - includes root/stack-ref
  // enumeration dispatch, frontier-table bookkeeping, and rotation-candidate collection, in
  // addition to the actual in-safepoint JVMTI calls.
  u64 pass_wall_ns = 0;
  // Genuine in-safepoint cost of this pass, accumulated by runPassManualWalk() across every
  // IterateOverReachableObjects/ FollowReferences call it makes (root enum, static-field sweep,
  // ordinary expansion, rotation re-expansion) - explicitly excluding GetObjectsWithTags (not a
  // safepoint call) and every bookkeeping line in between.
  u64 safepoint_ns = 0;

  // Every pass is driven by the manual walk (runPassManualWalk() - IterateOverReachableObjects for
  // roots, then a batched array-holder FollowReferences per BFS level in expandFrontier()), on
  // every collector.
  bool manual_first_pass = !_search_started;
  if (manual_first_pass) {
    _search_started = true;
    store(_search_start_ns, OS::nanotime());
    // Register the candidates that triggered this search before walking. The
    // first pass can drain the frontier; without a watched klass it would then
    // complete and release its tags before the loop's post-pass poll can
    // reconstruct any chain or schedule candidate-scoped walks.
    pollWatchedTargets(jvmti, jni);
  }

  // Root/stack-ref enumeration alone never discovers a root's transitive children
  // (runPassManualWalk()'s own comment) - there is no "first pass walks the whole graph inline"
  // shortcut here, so every pass (first or resumed) takes the same expand-frontier shape.
  u64 now_ns = OS::nanotime();
  bool run_root_enum = shouldRunRootEnum(now_ns, manual_first_pass);

  int frontier_size_before_pass = _frontier != nullptr ? _frontier->size() : 0;

  memset(_pass_vm_op_stats, 0, sizeof(_pass_vm_op_stats));
  u64 call_start_ns = OS::nanotime();
  runPassManualWalk(jvmti, jni, run_root_enum, _first_pass_budget,
                     _effective_budget, &edges_admitted, &truncated,
                     &frontier_cap_hit, &safepoint_ns);
  pass_wall_ns = OS::nanotime() - call_start_ns;
  // Level-1 diagnostics: per-op-class wall totals of this pass's walk (count/total/max us, from
  // the per-pass view zeroed above) - the correlation point for an external -Xlog:safepoint
  // capture, which only sees whole pauses.
  if (rcDebugLevel() >= 1) {
    const VmOpStat &re = _pass_vm_op_stats[VM_OP_ROOT_ENUM];
    const VmOpStat &ex = _pass_vm_op_stats[VM_OP_EXPAND];
    const VmOpStat &ss = _pass_vm_op_stats[VM_OP_STATIC_SWEEP];
    const VmOpStat &de = _pass_vm_op_stats[VM_OP_DESCEND];
    RC_DIAG_LOG("ReferenceChainTracker::runPass vm_ops us "
                     "root_enum={%d,%llu,%llu} expand={%d,%llu,%llu} "
                     "static_sweep={%d,%llu,%llu} descend={%d,%llu,%llu}",
                     (int)re.count, (unsigned long long)(re.total_ns / 1000),
                     (unsigned long long)(re.max_ns / 1000), (int)ex.count,
                     (unsigned long long)(ex.total_ns / 1000),
                     (unsigned long long)(ex.max_ns / 1000), (int)ss.count,
                     (unsigned long long)(ss.total_ns / 1000),
                     (unsigned long long)(ss.max_ns / 1000), (int)de.count,
                     (unsigned long long)(de.total_ns / 1000),
                     (unsigned long long)(de.max_ns / 1000));
  }
  // Pass durations use OS::nanotime() (a monotonic clock), not TSC::ticks(): raw TSC is not
  // guaranteed to be synchronized across cores, and a backward step between two reads would wrap
  // these unsigned deltas into a bogus multi-week pain debt. Each read brackets a whole JVMTI heap
  // walk, so the clock's cost is irrelevant here. The clamp below is purely defensive: safepoint_ns
  // is a sum of sub-intervals of this call, so it cannot exceed pass_wall_ns on a monotonic clock.
  u64 non_safepoint_ns =
      pass_wall_ns > safepoint_ns ? pass_wall_ns - safepoint_ns : 0;
  err = JVMTI_ERROR_NONE;

  store(_passes_run, load(_passes_run) + 1);
  store(_last_pass_ns, OS::nanotime());
  if (!run_root_enum) {
    // Only non-root-enum passes feed the budget/cadence controller - root-enum passes are
    // excluded (see the else branch for why).
    updatePacing(safepoint_ns);
  } else {
    // A root-enum pass's duration is not a per-pass cost signal for updatePacing(): it spends
    // _first_pass_budget, not _effective_budget, and feeding the outlier in would throttle every
    // later expansion pass. The cost is still real pause time, so it can still revoke a
    // borrowed-budget grant (maybeRevokeBorrowForRootEnumPass()).
    maybeRevokeBorrowForRootEnumPass(safepoint_ns);
  }
  // accumulate this pass's own in-safepoint cost toward the running total restartSearch() will
  // spend into _safepoint_pain_budget once the search reaches a terminal state - same ns-to-ms
  // conversion updatePacing() already uses for its own pass-duration signal.
  _search_pain_ms += safepoint_ns / 1000000;
  // Independent leaky bucket for the non-safepoint remainder of this pass (root/stack-ref
  // enumeration dispatch, frontier-table admission, rotation-candidate collection) - see
  // _cpu_pain_budget's own comment (referenceChains.h) for why this needs to be tracked separately
  // from both _safepoint_pain_budget above and _pause_pid's safepoint_ns signal.
  _cpu_pain_budget.spend(non_safepoint_ns / 1000000);

  // Apply terminal conditions in priority order.
  // _root_enum_incomplete counts as pending frontier: while roots remain unenumerated (truncated
  // or errored attempt, or a floor-wait with a previous attempt incomplete) the search must
  // neither terminate nor no-progress-abandon.
  bool has_pending_frontier = truncated || _root_enum_incomplete;
  int frontier_size_after = _frontier->size();
  if (frontier_cap_hit) {
    // Frontier table is full -- no new entries can ever be admitted, so frontier_size_after can
    // never exceed frontier_size_before_pass again.
    store(_abandon_reason, (u8)SearchAbandonReason::FRONTIER_CAP);
    storeRelease(_search_state, (u8)SearchState::ABANDONED);
    enqueuePendingAbandonedEvent();
    TEST_LOG_SUMMARY("ReferenceChainTracker::runPass frontier cap hit -- "
             "abandoning search (size=%d)",
             frontier_size_after);
  } else if (!has_pending_frontier && _watched_leak_klass_count == 0) {
    storeRelease(_search_state, (u8)SearchState::COMPLETED);
  } else if (_ttl_ms > 0 && !_root_enum_incomplete &&
             (OS::nanotime() - load(_search_start_ns)) / 1000000 >=
                 (u64)_ttl_ms) {
    // Deferred while _root_enum_incomplete: abandoning mid-enumeration loses the unenumerated
    // roots - the clock keeps running, so the abandon fires on the first pass after the
    // enumeration completes. _search_start_ns is a plain OS::nanotime() timestamp, not a TSC tick
    // count: elapsed time is converted with a straight ns-to-ms division, never TSC::ticks_to_
    // millis() (which divides by TSC::frequency()).
    store(_abandon_reason, (u8)SearchAbandonReason::TTL);
    storeRelease(_search_state, (u8)SearchState::ABANDONED);
    enqueuePendingAbandonedEvent();
    TEST_LOG_SUMMARY("ReferenceChainTracker::runPass ttl expired -- abandoning search "
             "(ttl=%ldms elapsed_ms=%llu)",
             _ttl_ms,
             (unsigned long long)((OS::nanotime() -
                                   load(_search_start_ns)) / 1000000));
  } else if (_consecutive_enum_errors >= MAX_CONSECUTIVE_ENUM_ERRORS) {
    // The enumerator has errored on MAX_CONSECUTIVE_ENUM_ERRORS consecutive attempts (any
    // successful attempt resets the counter) - bound the retries even with ttl=0.
    store(_abandon_reason, (u8)SearchAbandonReason::ROOT_ENUM_ERROR);
    storeRelease(_search_state, (u8)SearchState::ABANDONED);
    enqueuePendingAbandonedEvent();
    TEST_LOG_SUMMARY("ReferenceChainTracker::runPass root-enum errors -- abandoning search "
             "(consecutive_errors=%u)",
             _consecutive_enum_errors);
  } else if (_passes_since_last_progress >= NO_PROGRESS_PASS_LIMIT &&
             !urgencyLatched() && !_root_enum_incomplete) {
    // The frontier hasn't grown for NO_PROGRESS_PASS_LIMIT consecutive passes — the search is
    // genuinely stuck (not just slow), so abandon. Reads the published latch; calling isUrgent()
    // here would advance the machine from a second, freshly-read projection.
    // Belt-and-braces: the progress block below already holds the counter during floor-wait
    // passes; this guard also covers a pass that both runs an enum chunk and stays frontier-flat.
    store(_abandon_reason, (u8)SearchAbandonReason::TTL);
    storeRelease(_search_state, (u8)SearchState::ABANDONED);
    enqueuePendingAbandonedEvent();
  } else if (_candidate_count > 0 && !_root_enum_incomplete &&
             __builtin_popcountll(_candidate_found_bits) ==
                 (u64)_candidate_count) {
    // Canary early termination: all leaked candidates have been found -- the search is complete.
    // Gated on !_root_enum_incomplete: an unenumerated root region may still admit
    // further candidates, so "all found" is only honest once an enumeration completed.
    storeRelease(_search_state, (u8)SearchState::COMPLETED);
    Counters::increment(REFERENCE_CHAIN_CANDIDATES_FOUND,
                             __builtin_popcountll(_candidate_found_bits));
  } else if (_candidate_count > 0 &&
             _passes_since_last_progress >= NO_PROGRESS_PASS_LIMIT &&
             _passes_since_last_candidate_progress >=
                 canaryStuckPassLimit()) {
    // Canary-specific stuck detector - deliberately NOT suppressed by the urgency latch
    // urgencyLatched() (contrast the ordinary TTL check above).
    store(_abandon_reason, (u8)SearchAbandonReason::CANARY_STUCK);
    storeRelease(_search_state, (u8)SearchState::ABANDONED);
    enqueuePendingAbandonedEvent();
    if (_canary_stuck_restart_count < MAX_CANARY_STUCK_BACKOFF_SHIFT) {
      _canary_stuck_restart_count++;
    }
  }

  // Track progress: frontier growth resets the no-progress counter; a pass that only waited out
  // the enumeration interval while _root_enum_incomplete holds it - no stuck signal (it also
  // feeds the canary-stuck abandon). The canary-specific progress counter is never held.
  if (frontier_size_after > frontier_size_before_pass) {
    _passes_since_last_progress = 0;
  } else if (_root_enum_incomplete && !run_root_enum) {
    // Held: enumeration still owes chunks; this pass only waited out the interval floor.
  } else {
    _passes_since_last_progress++;
  }

  // Track canary-specific progress separately - see _passes_since_last_candidate_progress's own
  // comment for why frontier growth above does not substitute for this.
  {
    u64 pass_wall_ms = pass_wall_ns / 1000000;
    _canary_pass_ema_ms = _canary_pass_ema_ms == 0
        ? pass_wall_ms
        : _canary_pass_ema_ms * 4 / 5 + pass_wall_ms / 5;
  }
  int candidate_progress_mark =
      _candidate_count + (int)__builtin_popcountll(_candidate_found_bits);
  if (candidate_progress_mark > _last_candidate_progress_mark) {
    _last_candidate_progress_mark = candidate_progress_mark;
    _passes_since_last_candidate_progress = 0;
    // Real chase progress (a candidate found or a new one admitted) - the canary lane gets its
    // back-to-back spacing back (multiplier 1, see _canary_backoff_mult's own comment).
    _canary_backoff_mult = 1;
  } else {
    _passes_since_last_candidate_progress++;
    // No chase progress: double the canary lane's work-scaled spacing multiplier, capped.
    if (_candidate_count > 0 &&
        __builtin_popcountll(_candidate_found_bits) < (u64)_candidate_count) {
      _canary_backoff_mult =
          std::min(_canary_backoff_mult * 2, CANARY_BACKOFF_MULT_MAX);
      _last_canary_pass_ns = OS::nanotime();
    }
  }

  if (load(_search_state) != SearchState::RUNNING) {
    _tags_released = releaseSearchTags(jvmti, jni);
    if (_candidate_count > 0) {
      // No marker-tag release pass: the marker->leak-tag migration retired
      // pre-tagged candidate representatives (nothing sets _candidate_tags
      // anymore), so there are no per-candidate marker JVMTI tags to clear -
      // releaseSearchTags() above owns every live tag this search minted.
      // (The old GetObjectsWithTags(1, &_candidate_tags[i]) loop here was
      // worse than dead: with every _candidate_tags[i] left at 0 it asked
      // JVMTI to enumerate ALL UNTAGGED objects - potentially the whole
      // heap - once per candidate slot on every search stop.)
      _candidate_count = 0;
      _candidate_found_bits = 0;
      memset(_candidate_discovered_count, 0, sizeof(_candidate_discovered_count));
      memset(_candidate_qualifying_tid_count, 0,
             sizeof(_candidate_qualifying_tid_count));
      _passes_since_last_candidate_progress = 0;
    }
    // Only CANARY_STUCK should keep escalating canaryStuckPassLimit() - any other terminal reason
    // (natural completion, all candidates found, frontier cap, TTL) is an unrelated outcome for
    // this chase sequence, so a fresh restart afterward should start back at the base limit.
    if (load(_abandon_reason) != SearchAbandonReason::CANARY_STUCK) {
      _canary_stuck_restart_count = 0;
    }
  }

  if (out_truncated != nullptr) {
    *out_truncated = truncated;
  }

  TEST_LOG_SUMMARY("ReferenceChainTracker::runPass done: err=%d edges_admitted=%d truncated=%d "
           "frontier_cap_hit=%d searchState=%d abandonReason=%d frontierSize=%d "
           "effectiveBudget=%d effectiveCadenceNs=%llu pendingExpand=%zu priorityExpand=%zu "
           "candidateFound=%d/%d discoveredCounts=[%d,%d,%d,%d,%d] rootEnumIncomplete=%d",
           (int)err, edges_admitted, truncated, frontier_cap_hit, (int)load(_search_state),
           (int)_abandon_reason, _frontier->size(), _effective_budget,
           (unsigned long long)load(_effective_cadence_ns),
           _pending_expand.size(), _priority_expand.size(),
           (int)__builtin_popcountll(_candidate_found_bits), _candidate_count,
           _candidate_count > 0 ? _candidate_discovered_count[0] : 0,
           _candidate_count > 1 ? _candidate_discovered_count[1] : 0,
           _candidate_count > 2 ? _candidate_discovered_count[2] : 0,
           _candidate_count > 3 ? _candidate_discovered_count[3] : 0,
           _candidate_count > 4 ? _candidate_discovered_count[4] : 0,
           (int)_root_enum_incomplete);

  return err == JVMTI_ERROR_NONE;
}

void ReferenceChainTracker::updatePacing(u64 pass_wall_ns) {
  // Truncating to whole milliseconds matches every other PidController usage in this codebase
  // (ObjectSampler/MallocTracer/NativeSocketSampler all feed it integer counts, pidController.h's
  // `compute(u64 input, ...)`) - sub-ms precision is not meaningful against a millisecond-scale
  // target anyway.
  u64 pass_ms = pass_wall_ns / 1000000;
  // time_delta_coefficient is deliberately 1.0, not a real-elapsed-time ratio - unlike
  // ObjectSampler's usage (objectSampler.cpp), which rescales an event count accumulated over a
  // variable-length real-time window against a fixed-real-time target, _pause_pid was constructed
  // with sampling_window=1 (its own constructor comment above, in start()): one compute() call *is*
  // one pass, and pass_ms already IS the per-call quantity being compared against the per-call
  // ceiling _target encodes.
  double signal = _pause_pid.compute(pass_ms, 1.0);

  // Budget-borrowing (referenceChains.h's _borrowed_budget comment): only a sustained run of
  // comfortably-under-target passes earns extra headroom above _budget, and any pass that is not
  // comfortably under target revokes it immediately - _budget itself must stay the ceiling the
  // instant this search stops proving it has pause-time room to spare.
  bool comfortably_under_target =
      _effective_pause_target_ms > 0 &&
      (double)pass_ms <= (double)_effective_pause_target_ms * BORROW_UNDER_TARGET_FRACTION;
  if (comfortably_under_target) {
    if (_consecutive_under_target_passes < BORROW_WARMUP_PASSES) {
      _consecutive_under_target_passes++;
    }
    if (_consecutive_under_target_passes >= BORROW_WARMUP_PASSES) {
      int64_t max_borrow = (int64_t)_budget * (BORROW_CEILING_MULTIPLIER - 1);
      int64_t grown = _borrowed_budget +
                      (int64_t)std::llround((double)_budget * BORROW_GROWTH_FRACTION);
      _borrowed_budget = std::min(grown, max_borrow);
    }
  } else {
    _consecutive_under_target_passes = 0;
    _borrowed_budget = 0;
  }

  int64_t ceiling = (int64_t)_budget + _borrowed_budget;
  int64_t floor = ceiling > 0 ? std::min((int64_t)MIN_EFFECTIVE_BUDGET, ceiling)
                               : 0;
  int64_t desired = (int64_t)_effective_budget + (int64_t)std::lround(signal);
  int64_t clamped = std::max(floor, std::min(ceiling, desired));
  // Whatever part of `desired` the clamp above could not absorb - positive when there was more
  // headroom than the ceiling allows, negative when the pass is still over the pause-time target
  // even at the floor.
  int64_t overflow = desired - clamped;
  _effective_budget = (int)clamped;

  // One load() and one store() of _effective_cadence_ns: threadLoop()'s urgency ramp writes it
  // outside _engine_lock, so the access must be atomic. The read-modify-write as a whole is not
  // atomic - it races the urgency ramp by design (while urgent the ramp owns the field) - the
  // load()/store() only removes the mixed plain/atomic data race.
  if (overflow < 0) {
    // Still over the pause-time ceiling even at the minimum budget - widen the fallback interval
    // instead of shrinking the budget further.
    u64 step = (u64)(-overflow) * CADENCE_NS_PER_EDGE_OVERFLOW;
    u64 cur = load(_effective_cadence_ns);
    store(_effective_cadence_ns, std::min(cur + step, MAX_EFFECTIVE_CADENCE_NS));
  } else if (overflow > 0) {
    // Comfortably under the ceiling even at the maximum (config) budget - relax the fallback
    // interval.
    u64 step = (u64)overflow * CADENCE_NS_PER_EDGE_OVERFLOW;
    u64 cur = load(_effective_cadence_ns);
    store(_effective_cadence_ns,
          step >= cur ? MIN_EFFECTIVE_CADENCE_NS
                      : std::max(cur - step, MIN_EFFECTIVE_CADENCE_NS));
  }
  // overflow == 0: the budget clamp alone fully absorbed this pass's correction - leave the cadence
  // at its current value.
}

// A root/stack-ref enumeration pass never reaches updatePacing() above (see runPass()'s own comment
// on why its wall-clock cost is excluded from the per-pass PID/effective-budget signal), but it
// still spends real pause-time-SLO time.
void ReferenceChainTracker::maybeRevokeBorrowForRootEnumPass(
    u64 pass_wall_ns) {
  if (_effective_pause_target_ms <= 0) {
    return;
  }
  u64 pass_ms = pass_wall_ns / 1000000;
  bool comfortably_under_target =
      (double)pass_ms <= (double)_effective_pause_target_ms * BORROW_UNDER_TARGET_FRACTION;
  if (!comfortably_under_target) {
    _consecutive_under_target_passes = 0;
    _borrowed_budget = 0;
    // The ceiling updatePacing() would compute right now collapses to _budget alone (no
    // _borrowed_budget term above) - re-clamp _effective_budget immediately instead of leaving the
    // borrow-inflated value in place until the next ordinary pass's updatePacing() call.
    _effective_budget = std::min(_effective_budget, (int)_budget);
  }
}

