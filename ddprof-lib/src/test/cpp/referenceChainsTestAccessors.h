/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

// Test accessors for the reference-chain tracker, gtest-free so the libFuzzer
// heap-graph target (src/test/fuzz/fuzz_referenceChainHeap.cpp) shares the
// gtest suite's friend-class surface instead of a diverging copy.
// friend declarations: vmEntry.h (VMTestAccessor), referenceChains.h
// (ReferenceChainsTestAccessor).

#ifndef REFERENCE_CHAINS_TEST_ACCESSORS_H
#define REFERENCE_CHAINS_TEST_ACCESSORS_H

#include <algorithm>
#include <deque>
#include <cstring>
#include <utility>
#include <vector>

#include "classTagAllocator.h"
#include "referenceChainInternal.h"
#include "referenceChains.h"
#include "vmEntry.h"

class VMTestAccessor {
public:
    static jvmtiEnv* getJvmti() { return VM::_jvmti; }
    static void setJvmti(jvmtiEnv* env) { VM::_jvmti = env; }
    // VM::jni() goes through VM::_vm, and VM::hotspot_version() reports -1 unless VM::_hotspot is
    // set - both are needed to drive LivenessTracker::start() against a mock JVM.
    static JavaVM* getVm() { return VM::_vm; }
    static void setVm(JavaVM* vm) { VM::_vm = vm; }
    static bool getHotspot() { return VM::_hotspot; }
    static void setHotspot(bool v) { VM::_hotspot = v; }
    static int getHotspotVersion() { return VM::_hotspot_version; }
    static void setHotspotVersion(int v) { VM::_hotspot_version = v; }
};

class ReferenceChainsTestAccessor {
public:
    // Failure-safe teardown for tests that start the tracker: a gtest ASSERT_* failure returns from
    // the test body immediately and skips a trailing stop(), leaving the singleton started with a
    // populated frontier/index. Owns the teardown instead; stop() is a no-op once already stopped.
    class TrackerStopGuard {
    public:
        TrackerStopGuard() = default;
        ~TrackerStopGuard() { ReferenceChainTracker::instance()->stop(); }
        TrackerStopGuard(const TrackerStopGuard &) = delete;
        TrackerStopGuard &operator=(const TrackerStopGuard &) = delete;
    };

    static void reset() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        delete t->_frontier;
        t->_frontier = nullptr;
        t->_class_tags = ClassTagTable();
        t->_last_resolved_class_count = 0;
        // Otherwise a prior test's admitStaticFieldRoots() sweep state survives in the singleton
        // and can skip this test's first sweep if the resolved class count happens to match
        // (resetForRestart() resets the same fields in production).
        t->_last_static_field_class_count = -1;
        t->_static_field_sweep_cursor = 0;
        t->_static_field_sweep_cycle_truncated = false;
        t->_next_tag = 1;
        // Process-wide and shared with LivenessTracker (classTagAllocator.h), not a member.
        ClassTagAllocator::resetForTest();
        t->_search_started = false;
        t->_tags_released = true;
        t->_root_enum_incomplete = false;
        t->_last_root_enum_attempt_id = 0;
        t->_root_enum_retry_base_attempt_id = 0;
        t->_root_report_attempt_sequence = 0;
        t->_static_field_retry_chunk_start = -1;
        t->_static_field_retry_attempt_id = 0;
        t->_static_field_retry_base_attempt_id = 0;
        t->_static_field_retry_chunk_first_class_tag = 0;
        t->clearStaticFieldSweepPrefix();
        t->_static_field_sweep_cycle_truncated = false;
        t->_static_field_sweep_lap_boundary_shifted = false;
        t->_consecutive_enum_errors = 0;
        t->_search_state = SearchState::RUNNING;
        t->_abandon_reason = SearchAbandonReason::NONE;
        t->_search_start_ns = 0;
        // A latched urgency episode suppresses the no-progress abandon until it releases.
        t->resetUrgencyForTest();
        t->_class_tags_at_capacity.clear();
        t->_pending_expand.clear();
        t->_priority_expand.clear();
        t->_priority_expand_set.clear();
        // At-risk FIFO + its indexes/counters and the fresh lane: production clears these on
        // every restartSearch()/resetSearchStateForTest(); left behind, at-risk entries leak
        // into later tests.
        t->_static_anchor_fifo.clear();
        t->_static_anchor_fifo_set.clear();
        t->_static_anchor_fifo_klass_counts.clear();
        t->_static_anchor_fresh_queue.clear();
        t->_last_pass_ns = 0;
        t->_passes_run = 0;
        t->_passes_since_last_progress = 0;
        t->_candidate_count = 0;
        t->_candidate_found_bits = 0;
        memset(t->_candidate_discovered_count, 0, sizeof(t->_candidate_discovered_count));
        // Production only reads these behind _candidate_count/_candidate_found_bits, but tests
        // assert on the raw slots.
        memset(t->_candidate_klass_ids, 0, sizeof(t->_candidate_klass_ids));
        memset(t->_candidate_frontier_tags, 0, sizeof(t->_candidate_frontier_tags));
        memset(t->_candidate_discovered_tags, 0, sizeof(t->_candidate_discovered_tags));
        t->_passes_since_last_candidate_progress = 0;
        t->_last_candidate_progress_mark = 0;
        t->_canary_stuck_restart_count = 0;
        t->clearPendingChainInvalidations();
        t->_resolved_chains.clear();
        t->_safepoint_pain_budget = PainBudget();
        t->_cpu_pain_budget = PainBudget();
        t->_search_pain_ms = 0;
        t->_root_kind_rotation_cursor = 1;
        t->_stale_expanded_rotation_cursor = 1;
        t->_static_anchor_index.clear();
        t->_static_anchor_own_class_tags.clear();
        t->releaseAnchorSidecarPages();
        t->_static_anchor_sidecar_epoch = 1;
        t->_static_anchor_indexed_count = 0;
        t->_local_anchor_tags.clear();
        t->_pending_local_anchors.clear();
        t->_pending_local_anchor_tags.clear();
        t->_local_compact_backoff = 0;
        t->_durable_anchor_resweep_gen = 0;
        t->_static_field_sweep_lap_request_gen = 0;
        t->_static_field_sweep_served_gen = 0;
        t->_pending_local_evict_cursor = 0;
        t->_pending_local_evictable_count = 0;
#ifdef UNIT_TEST
        t->_local_staging_budget_override_for_test = 0;
#endif
        t->_anchor_container_cursor = 0;
        t->_anchor_other_cursor = 0;
        t->_class_shape_cache.clear();
        // Fake jclass values a test scripted (setContainerInterfacesForTest()) or the mock
        // FindClass resolved; no real global refs exist here, so nulling them leaks nothing.
        t->_collection_iface_class = nullptr;
        t->_map_iface_class = nullptr;
        t->_thread_walk_anchor_cursor = 0;
        memset(t->_candidate_qualifying_tid_count, 0,
               sizeof(t->_candidate_qualifying_tid_count));
        t->_hop_label_cache.clear();
        t->_watched_leak_klass_count = 0;
        t->_leak_signature_totals.clear();
        t->_leak_signature_prev_totals.clear();
        t->_leak_parent_fanout.clear();
        t->_borrowed_budget = 0;
        t->_consecutive_under_target_passes = 0;
        // Adaptive batch + lane state: a prior test that drove expansion leaves a non-zero EMA,
        // batch size, pass deadline, or lane toggle behind, silently changing the next test's
        // expandFrontier() arithmetic.
        t->_gotw_ema_call_ns = 0;
        t->_gotw_batch_size = 0;
        t->_pass_deadline_ns = 0;
        t->_expand_lane_prefer_priority = true;
#ifdef DEBUG
        t->_between_invalidation_scan_and_writeback_for_test = nullptr;
        t->_join_thread_for_test = nullptr;
#endif
        // A failed-join test leaves the worker marked unjoined; no thread exists at fixture setup.
        t->_thread_joined = true;
        t->_anchor_observations.reset();
    }

    // Anchor-observation journal: accepted-record count and the lifecycle epoch reset() advances.
    static u32 journalCountForTest() {
        return ReferenceChainTracker::instance()->_anchor_observations.count();
    }
    // Pre-fills the active scope to a total record count without replay effects.
    static size_t fillAnchorJournalForTest(ReferenceChainPassContext &ctx,
                                           size_t target_count) {
        size_t filled = journalCountForTest();
        for (; filled < target_count; filled++) {
            AnchorObservationReservation reservation = ctx.anchor_scope.reserve();
            if (!reservation.held()) {
                break;
            }
            AnchorObservation record{};
            record.actions = AnchorObservation::DURABLE_ADD;
            reservation.commit(record);
        }
        return filled;
    }
    static u64 journalEpochForTest() {
        return ReferenceChainTracker::instance()->_anchor_observations.epoch();
    }
    static bool threadJoinedForTest() {
        return ReferenceChainTracker::instance()->_thread_joined;
    }

    static bool canAffordNewSearch(u64 now_ns) {
        return ReferenceChainTracker::instance()->canAffordNewSearch(now_ns);
    }

    static bool shouldRunPass(u64 now_ns) {
        return ReferenceChainTracker::instance()->shouldRunPass(now_ns);
    }

    // Projection-taking overloads: threadLoop()'s single per-iteration secondsToOOM() read is
    // passed through instead of re-read.
    static bool canAffordNewSearch(u64 now_ns, double seconds_to_oom) {
        return ReferenceChainTracker::instance()->canAffordNewSearch(now_ns, seconds_to_oom);
    }

    static bool shouldRunPass(u64 now_ns, double seconds_to_oom) {
        return ReferenceChainTracker::instance()->shouldRunPass(now_ns, seconds_to_oom);
    }

    static void setSearchPainMs(u64 ms) {
        ReferenceChainTracker::instance()->_search_pain_ms = ms;
    }

    static void setCandidateFrontierTagForTest(int idx, jlong tag) {
        ReferenceChainTracker::instance()->setCandidateFrontierTagForTest(idx, tag);
    }

    static void setCandidateCountForTest(int n) {
        ReferenceChainTracker::instance()->setCandidateCountForTest(n);
    }

#ifdef UNIT_TEST
    static void setLocalStagingBudgetOverrideForTest(u32 budget) {
        ReferenceChainTracker::instance()->setLocalStagingBudgetOverrideForTest(budget);
    }
#endif
    static jlong leakTagForTest(u32 index) {
        return ReferenceChainTracker::LEAK_TAG_BASE + index;
    }

    // Canary-lane backoff state wrappers - see _canary_backoff_mult's own comment
    // (referenceChains.h).
    static int canaryBackoffMult() {
        return ReferenceChainTracker::instance()->canaryBackoffMultForTest();
    }
    static u64 lastCanaryPassNs() {
        return ReferenceChainTracker::instance()->lastCanaryPassNsForTest();
    }
    static void setCanaryBackoffForTest(int mult, u64 ema_ms, u64 last_pass_ns) {
        ReferenceChainTracker::instance()->setCanaryBackoffForTest(mult, ema_ms,
                                                                   last_pass_ns);
    }
    static void setOomRampActive(bool active) {
        ReferenceChainTracker::instance()->setOomRampActiveForTest(active);
    }

    static int passesSinceLastCandidateProgress() {
        return ReferenceChainTracker::instance()->passesSinceLastCandidateProgressForTest();
    }

    static int canaryStuckRestartCount() {
        return ReferenceChainTracker::instance()->canaryStuckRestartCountForTest();
    }

    // OOM-urgency hysteresis: isUrgent()'s latch/release machine and raw state.
    static bool isUrgentForTest() {
        return ReferenceChainTracker::instance()->isUrgentForTest();
    }
    static bool urgentLatchedForTest() {
        return ReferenceChainTracker::instance()->urgentLatchedForTest();
    }
    static int urgentReleaseTicksForTest() {
        return ReferenceChainTracker::instance()->urgentReleaseTicksForTest();
    }
    static void resetUrgencyForTest() {
        ReferenceChainTracker::instance()->resetUrgencyForTest();
    }
    // Urgent-admission growth gate: updateUrgentAdmission()'s urgent admission
    // decision (referenceChains.cpp; re-evaluated only when a new heap-floor
    // sample arrives, retained between samples) - the admission half of threadLoop()'s
    // ramp handling, testable without the BFS thread.
    static bool updateUrgentAdmissionForTest(double seconds_to_oom, bool urgent) {
        return ReferenceChainTracker::instance()->updateUrgentAdmission(seconds_to_oom,
                                                                        urgent);
    }
    // updateUrgentAdmission()'s freshness pair (referenceChains.h): the
    // heap-floor seq the ramp-band gate last evaluated, and that evaluation's
    // retained result.
    static u64 admissionSampleSeqForTest() {
        return ReferenceChainTracker::instance()->_admission_sample_seq;
    }
    static bool admissionDecisionForTest() {
        return ReferenceChainTracker::instance()->_admission_decision;
    }
    // updateUrgentAdmission()'s emergency-band seed anchor: the newest heap-floor
    // sample captured at emergency-band entry (referenceChains.cpp), or 0 (the
    // unseeded sentinel) while no seed has been taken.
    static u64 admissionGrowthBaselineForTest() {
        return ReferenceChainTracker::instance()->_admission_growth_baseline;
    }
    // True while the BFS thread (startThread()/threadLoop()) is live. start() never spawns it
    // (only startThread() does - profiler.cpp and the JNI-only resetSearchStateForTest()), so
    // gtests may drive BFS-thread-only seams after start(); tests that rely on that assert this
    // is false.
    static bool bfsThreadRunning() {
        return ReferenceChainTracker::instance()->_running.load(std::memory_order_acquire);
    }
    // threadLoop()'s publish step: ramp flag + the latch machine (once per
    // iteration on the caller's projection) + growth-gated tracking boost.
    static void publishUrgencyStateForTest(double seconds_to_oom, bool urgent) {
        ReferenceChainTracker::instance()->publishUrgencyState(seconds_to_oom, urgent);
    }
    static bool oomRampActiveForTest() {
        return ReferenceChainTracker::instance()->_oom_ramp_active;
    }
    // Projection-taking urgency decisions (consume the passed value, never re-read).
    static bool isUrgentWithProjectionForTest(double seconds_to_oom) {
        return ReferenceChainTracker::instance()->isUrgent(seconds_to_oom);
    }
    static bool hasLeakSignalForTest(double seconds_to_oom) {
        return ReferenceChainTracker::instance()->hasLeakSignal(seconds_to_oom);
    }
    // Applied vs configured CPU pain-budget refill rate (shouldRunPass()'s
    // canary-refill raise).
    static double cpuPainBudgetRefillRateForTest() {
        return ReferenceChainTracker::instance()->cpuPainBudgetRefillRateForTest();
    }
    static double basePainBudgetRefillRateForTest() {
        return ReferenceChainTracker::instance()->basePainBudgetRefillRateForTest();
    }
    static void setCandidateFoundBitsForTest(u64 bits) {
        ReferenceChainTracker::instance()->setCandidateFoundBitsForTest(bits);
    }
    static void setSearchStartedForTest(bool v) {
        ReferenceChainTracker::instance()->setSearchStartedForTest(v);
    }

    // Backdates the previous pass's end so the minimum-spacing gate stays open while a test
    // exercises one authorization lane (canary backoff, GC epoch) in isolation. Goes through the
    // tracker seam (engine lock + store(), ordered with any pass); a real pass can still overwrite
    // the seed between seed and assert - tests retry, same as forceRunningSearchForTest().
    static void setLastPassNsForTest(u64 ns) {
        ReferenceChainTracker::instance()->setLastPassNsForTest(ns);
    }

    static u64 searchPainMs() {
        return ReferenceChainTracker::instance()->_search_pain_ms;
    }

    static size_t resolvedChainCount() {
        return ReferenceChainTracker::instance()->_resolved_chains.size();
    }
    // Holds/releases the private _resolved_chains_lock, so a test can prove a seam takes
    // _engine_lock BEFORE _resolved_chains_lock (and never the reverse).
    static void lockResolvedChainsForTest() {
        ReferenceChainTracker::instance()->_resolved_chains_lock.lock();
    }
    static void unlockResolvedChainsForTest() {
        ReferenceChainTracker::instance()->_resolved_chains_lock.unlock();
    }
    // Source tags of every resolved chain - the fuzz target iterates these to
    // check for phantom/negative-tag chains (I2's sign discrimination).
    static std::vector<jlong> resolvedChainSourceTags() {
        std::vector<jlong> out;
        for (const auto &kv : ReferenceChainTracker::instance()->_resolved_chains) {
            out.push_back(kv.second.source_tag);
        }
        return out;
    }


    static void drain(std::vector<ReferenceChainEvent> *out) {
        ReferenceChainTracker::instance()->drainPendingChainEvents(out);
    }

    // Returns cacheResolvedChain()'s own verdict so tests can assert a
    // dead-owner chain is refused, not merely absent from the snapshot.
    static bool cacheChain(jlong source_tag, ReferenceChainEvent event,
                           jlong source_tag_val, u64 source_search_ns) {
        return ReferenceChainTracker::instance()->cacheResolvedChain(
            source_tag, std::move(event), source_tag_val, source_search_ns);
    }

    static int maxResolvedChains() {
        return ReferenceChainTracker::MAX_RESOLVED_CHAINS;
    }

    static int maxPendingChainInvalidations() {
        return ReferenceChainTracker::MAX_PENDING_CHAIN_INVALIDATIONS;
    }

    static int maxChainRebuildsPerPoll() {
        return ReferenceChainTracker::MAX_CHAIN_REBUILDS_PER_POLL;
    }

    // The leak-tag binding step of tagLeakInstances() (correlation of a frontier entry).
    static bool correlateAdmittedLeakTag(jlong frontier_tag, jlong leak_tag, u32 klass_id) {
        return ReferenceChainTracker::instance()->correlateAdmittedLeakTag(
            frontier_tag, leak_tag, klass_id);
    }

    // Search generation the cached chain for tag was stored under, 0 when absent.
    static u64 resolvedChainSearchNs(jlong tag) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        auto it = t->_resolved_chains.find(tag);
        return it == t->_resolved_chains.end() ? 0u : it->second.source_search_ns;
    }

    static std::vector<jlong> snapshotResolvedChainTags() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        jlong tags[ReferenceChainTracker::MAX_RESOLVED_CHAINS];
        int count = t->snapshotResolvedChainTags(tags);
        return std::vector<jlong>(tags, tags + count);
    }

    // Defaults to EVICT (noise-eviction semantics); pass rebuild=true for the improveChain/
    // reparent/root-kind-upgrade REBUILD kind.
    static void deferResolvedChainInvalidation(
        jlong tag, const std::vector<jlong> &snapshot, bool rebuild = false) {
        ReferenceChainTracker::instance()->deferResolvedChainInvalidation(
            tag, snapshot.data(), (int)snapshot.size(),
            rebuild ? ReferenceChainTracker::ChainInvalidationKind::REBUILD
                    : ReferenceChainTracker::ChainInvalidationKind::EVICT);
    }

    static size_t pendingChainInvalidationCount() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_pending_chain_invalidations_lock.lock();
        size_t count = t->_pending_chain_invalidations.size();
        t->_pending_chain_invalidations_lock.unlock();
        return count;
    }

    static size_t drainingChainInvalidationCount() {
        return ReferenceChainTracker::instance()->_draining_chain_invalidations.size();
    }

    static size_t pendingChainInvalidationCapacity() {
        return ReferenceChainTracker::instance()->_pending_chain_invalidations.capacity();
    }

    static size_t drainingChainInvalidationCapacity() {
        return ReferenceChainTracker::instance()->_draining_chain_invalidations.capacity();
    }

    static void drainPendingChainInvalidations() {
        ReferenceChainTracker::instance()->drainPendingChainInvalidations();
    }

    // Bypasses deferResolvedChainInvalidation()'s snapshot filter, so tests can fill the buffer
    // and exercise the asymmetric overflow policy directly.
    static void queueChainInvalidationForTest(jlong tag, bool rebuild) {
        ReferenceChainTracker::instance()->queueChainInvalidation(
            tag, rebuild ? ReferenceChainTracker::ChainInvalidationKind::REBUILD
                         : ReferenceChainTracker::ChainInvalidationKind::EVICT);
    }

    static void applyPendingChainInvalidationsForTest(u64 search_ns) {
        ReferenceChainTracker::instance()->applyPendingChainInvalidations(nullptr, nullptr,
                                                                          search_ns);
    }

    static void invalidateResolvedChainForTest(jlong tag) {
        ReferenceChainTracker::instance()->invalidateResolvedChain(tag);
    }

    // Raw pending-buffer encoding probes: lets a test pin the in-band kind encoding's negative-tag
    // hazard (the reason deferResolvedChainInvalidation() refuses negative source tags).
    static jlong encodePendingChainInvalidationForTest(jlong tag, bool rebuild) {
        return ReferenceChainTracker::encodePendingChainInvalidation(
            tag, rebuild ? ReferenceChainTracker::ChainInvalidationKind::REBUILD
                         : ReferenceChainTracker::ChainInvalidationKind::EVICT);
    }

    static bool isPendingChainRebuild(jlong encoded) {
        return ReferenceChainTracker::isPendingChainRebuild(encoded);
    }

    static jlong pendingChainInvalidationTag(jlong encoded) {
        return ReferenceChainTracker::pendingChainInvalidationTag(encoded);
    }

#ifdef DEBUG
    // Sets/clears the debug-only write-back recheck hook.
    static void setBetweenInvalidationScanAndWritebackForTest(void (*hook)()) {
        ReferenceChainTracker::instance()->_between_invalidation_scan_and_writeback_for_test =
            hook;
    }
#endif

#ifdef DEBUG
    // Join-result injection: stopThread()'s pthread_join() is replaced by a stub that returns the
    // configured result (0 = success) without joining a real thread, and counts its calls.
    static inline int s_join_result = 0;
    static inline int s_join_calls = 0;
    static int injectedJoinForTest(pthread_t, void **) {
        s_join_calls++;
        return s_join_result;
    }
    static void setJoinResultForTest(int result) {
        s_join_result = result;
        s_join_calls = 0;
        ReferenceChainTracker::instance()->_join_thread_for_test = &injectedJoinForTest;
    }
    static void clearJoinResultForTest() {
        ReferenceChainTracker::instance()->_join_thread_for_test = nullptr;
    }
    static int joinCallCountForTest() { return s_join_calls; }
    // Installs a caller-owned join stub (same signature as the injected one) so a test can
    // observe Profiler state at join time - e.g. that stop() closes the reference-chain gate
    // before it joins the BFS worker.
    static void setJoinHookForTest(int (*hook)(pthread_t, void **)) {
        ReferenceChainTracker::instance()->_join_thread_for_test = hook;
    }
    // Marks a worker as started-but-unjoined, the state a failed join leaves.
    static void setThreadUnjoinedForTest() {
        ReferenceChainTracker::instance()->_thread_joined = false;
    }
#endif

    static bool hasResolvedChainForTag(jlong tag) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        return t->_resolved_chains.find(tag) != t->_resolved_chains.end();
    }

    static jlong resolvedChainSourceTag(jlong tag) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        auto it = t->_resolved_chains.find(tag);
        return it == t->_resolved_chains.end() ? 0 : it->second.source_tag;
    }

    // Frontier entry's stored leak tag, or -1 when the entry does not exist.
    static jlong frontierLeakTag(jlong tag) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        FrontierEntry entry{};
        if (t->_frontier == nullptr || !t->_frontier->lookup(tag, &entry)) {
            return -1;
        }
        return entry.leak_tag;
    }

    // Ownership-period stamp captured with the entry's leak tag (FrontierEntry::
    // leak_tag_incarnation), or 0 when the entry does not exist.
    static u32 frontierLeakTagIncarnation(jlong tag) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        FrontierEntry entry{};
        if (t->_frontier == nullptr || !t->_frontier->lookup(tag, &entry)) {
            return 0;
        }
        return entry.leak_tag_incarnation;
    }

    static void setCandidateKlassIdForTest(int idx, u32 klass_id) {
        ReferenceChainTracker::instance()->setCandidateKlassIdForTest(idx, klass_id);
    }

    // Leak-tag canary found criterion - see buildDiscoveredInstanceChains().
    static u64 candidateFoundBitsForTest() {
        return ReferenceChainTracker::instance()->_candidate_found_bits;
    }

    static jlong candidateFrontierTagForTest(int slot) {
        return ReferenceChainTracker::instance()->_candidate_frontier_tags[slot];
    }

    // Overwrites slot's discovered-instance tags; count becomes tags.size() (clamped to
    // MAX_DISCOVERED_INSTANCES_PER_CLASS). Bypasses the walk's discovery path.
    static void setCandidateDiscoveredTagsForTest(int slot,
                                                  const std::vector<jlong> &tags) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        int n = (int)tags.size();
        if (n > ReferenceChainTracker::MAX_DISCOVERED_INSTANCES_PER_CLASS) {
            n = ReferenceChainTracker::MAX_DISCOVERED_INSTANCES_PER_CLASS;
        }
        for (int i = 0; i < n; i++) {
            t->_candidate_discovered_tags[slot][i] = tags[i];
        }
        t->_candidate_discovered_count[slot] = n;
    }

    static void buildDiscoveredInstanceChainsForTest(u32 klass_id,
                                                       u64 current_search_ns) {
        // jvmti/jni null is safe: resolveHopEdgeLabel() null-guards and degrades hop labels to kind
        // labels.
        ReferenceChainTracker::instance()->buildDiscoveredInstanceChains(
            nullptr, nullptr, klass_id, current_search_ns);
    }

    // ---- system harness ----
    static u8 searchStateForTest() {
        return ReferenceChainTracker::instance()->_search_state;
    }

    static u8 searchAbandonReasonForTest() {
        return ReferenceChainTracker::instance()->_abandon_reason;
    }

    // Recording-boundary test: seed an abandoned search into the pending-event queue.
    // enqueuePendingAbandonedEvent() is private (called by runPass() right after it writes
    // SearchState::ABANDONED, while buildAbandonedEvent()'s source fields are still valid), and
    // the queue peek avoids consuming the event - drainPendingAbandonedEvents() is a true drain.
    static void markSearchAbandonedForTest(u8 reason) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_search_state = SearchState::ABANDONED;
        t->_abandon_reason = reason;
    }

    static void enqueueAbandonedEventForTest() {
        ReferenceChainTracker::instance()->enqueuePendingAbandonedEvent();
    }

    // Recording-boundary tests: put the tracker into the exact state an in-flight search has when
    // Profiler::stop() reaches ReferenceChainTracker::stop() - a started, still-RUNNING search
    // with a stale TTL clock and unreleased tags (stopThread() has already joined the BFS thread
    // by then, so no pass can be in flight; the fields hold what the last pass left behind).
    static void setInFlightSearchForTest(u64 stale_start_ns) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_search_state = SearchState::RUNNING;
        t->_abandon_reason = SearchAbandonReason::NONE;
        t->_search_started = true;
        t->_search_start_ns = stale_start_ns;
        t->_tags_released = false;
    }

    // Recording-boundary tests: seed a latched urgency episode (the state the OOM-projection
    // machine leaves behind) without driving LivenessTracker's heap-floor history.
    static void setUrgencyEpisodeForTest(bool latched, int ticks) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_urgent_latched = latched;
        t->_urgent_release_ticks = ticks;
    }

    static u64 searchStartNsForTest() {
        return ReferenceChainTracker::instance()->_search_start_ns;
    }

    static void setConsecutiveEnumErrorsForTest(u32 n) {
        ReferenceChainTracker::instance()->_consecutive_enum_errors = n;
    }

    static size_t pendingAbandonedEventCountForTest() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_pending_abandoned_events_lock.lock();
        size_t n = t->_pending_abandoned_events.size();
        t->_pending_abandoned_events_lock.unlock();
        return n;
    }

    // Canary-stuck escalation law: the per-restart-sequence pass limit the CANARY_STUCK detector
    // compares against (doubles per consecutive CANARY_STUCK restart, capped - see
    // canaryStuckPassLimit()'s own comment).
    static int canaryStuckPassLimitForTest() {
        return ReferenceChainTracker::instance()->canaryStuckPassLimit();
    }

    static int sweepGateResolvedCountForTest() {
        return ReferenceChainTracker::instance()->_last_resolved_class_count;
    }

    static int sweepGateStaticCountForTest() {
        return ReferenceChainTracker::instance()->_last_static_field_class_count;
    }

    static int sweepCursorForTest() {
        return ReferenceChainTracker::instance()->_static_field_sweep_cursor;
    }

    static int passesRunForTest() {
        return ReferenceChainTracker::instance()->_passes_run;
    }

    static int candidateCountForTest() {
        return ReferenceChainTracker::instance()->_candidate_count;
    }

    static u32 candidateKlassIdForTest(int slot) {
        return ReferenceChainTracker::instance()->_candidate_klass_ids[slot];
    }

    static size_t resolvedChainCountForTest() {
        return ReferenceChainTracker::instance()->_resolved_chains.size();
    }

    static std::vector<u64> resolvedChainTargetsForTest() {
        std::vector<u64> out;
        for (auto &kv :
             ReferenceChainTracker::instance()->_resolved_chains) {
            out.push_back(kv.second.event._target_tag);
        }
        return out;
    }

    static size_t staticAnchorFreshQueueSizeForTest() {
        return ReferenceChainTracker::instance()
            ->_static_anchor_fresh_queue.size();
    }

    static jlong candidateDiscoveredTagForTest(int slot, int idx) {
        return ReferenceChainTracker::instance()->candidateDiscoveredTagForTest(slot, idx);
    }

    static int candidateDiscoveredCountForTest(int slot) {
        return ReferenceChainTracker::instance()->candidateDiscoveredCountForTest(slot);
    }

    static void recordDiscoveredInstanceForTest(u32 klass_id, jlong tag,
                                                 bool leak_correlated) {
        ReferenceChainTracker::instance()->recordDiscoveredInstance(
            klass_id, tag, leak_correlated,
            ReferenceChainTracker::CacheInvalidationMode::SYNCHRONOUS,
            nullptr, 0);
    }

    static void recordDiscoveredInstanceDeferredForTest(
        u32 klass_id, jlong tag, bool leak_correlated,
        const std::vector<jlong> &snapshot) {
        ReferenceChainTracker::instance()->recordDiscoveredInstance(
            klass_id, tag, leak_correlated,
            ReferenceChainTracker::CacheInvalidationMode::DEFERRED,
            snapshot.data(), (int)snapshot.size());
    }

    // Drive restartSearch() directly (the accessor base already set _tags_released, so its assert
    // is satisfied).
    static void restartSearchForTest() {
        ReferenceChainTracker::instance()->restartSearch();
    }

    static bool anchorIndexIsEmptyForTest() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        return t->_static_anchor_index.empty() &&
               t->_static_anchor_own_class_tags.empty() &&
               t->_local_anchor_tags.empty() &&
               t->_pending_local_anchors.empty() &&
               t->_pending_local_anchor_tags.empty() &&
               t->_static_anchor_fresh_queue.empty() &&
               t->_local_compact_backoff == 0 &&
               t->_durable_anchor_resweep_gen == t->_static_field_sweep_served_gen &&
               t->_pending_local_evict_cursor == 0 &&
               t->_pending_local_evictable_count == 0
#ifdef UNIT_TEST
               && t->_local_staging_budget_override_for_test == 0
#endif
               ;
    }

    // Local-root anchor seams (see noteLocalRootHolder()/resolvePendingLocalAnchors()).
    static void noteLocalRootHolderForTest(jlong tag, jlong class_tag) {
        ReferenceChainTracker::instance()->noteLocalRootHolder(tag, class_tag);
    }
    static void resolvePendingLocalAnchorsForTest() {
        ReferenceChainTracker::instance()->resolvePendingLocalAnchors();
    }
    static size_t anchorIndexSizeForTest() {
        return ReferenceChainTracker::instance()->_static_anchor_index.size();
    }
    static size_t localAnchorCountForTest() {
        return ReferenceChainTracker::instance()->_local_anchor_tags.size();
    }
    // Durable share: indexed tags minus the capped local share.
    static size_t durableAnchorCountForTest() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        return t->_static_anchor_indexed_count - t->_local_anchor_tags.size();
    }
    static bool localAnchorTagsAreIndexedForTest() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        for (const auto &local : t->_local_anchor_tags) {
            if (!t->anchorSidecarValid(local.first)) {
                return false;
            }
        }
        return true;
    }
    static bool anchorIndexContainsForTest(jlong tag) {
        return ReferenceChainTracker::instance()->anchorSidecarValid(tag);
    }
    // Caller keeps idx < anchorIndexSizeForTest().
    static jlong anchorIndexTagForTest(size_t idx) {
        return ReferenceChainTracker::instance()->_static_anchor_index[idx];
    }
    // Copy of the indexed holder tags, so a test can observe pruning and admission of the
    // persistent rotation index without reaching into it.
    static std::vector<jlong> staticAnchorIndexTagsForTest() {
        return ReferenceChainTracker::instance()->_static_anchor_index;
    }
    // Drops one tag from the durable index the way eviction does: the tag leaves the index and
    // its parallel views while any queued first look stays alive.
    static void evictStaticAnchorIndexEntryForTest(jlong tag) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        ReferenceChainTracker::StaticAnchorSidecarEntry *entry = t->anchorSidecarGet(tag);
        if (entry == nullptr) {
            return;
        }
        size_t pos = entry->pos;
        t->anchorSidecarErase(tag);
        t->_static_anchor_index.erase(t->_static_anchor_index.begin() + pos);
        t->_static_anchor_own_class_tags.erase(
            t->_static_anchor_own_class_tags.begin() + pos);
        for (const jlong survivor : t->_static_anchor_index) {
            ReferenceChainTracker::StaticAnchorSidecarEntry *entry =
                t->anchorSidecarGet(survivor);
            if (entry != nullptr && entry->pos > pos) {
                entry->pos--;
            }
        }
    }
    static size_t anchorOwnClassTagsSizeForTest() {
        return ReferenceChainTracker::instance()->_static_anchor_own_class_tags.size();
    }
    // The durable index's stored class tag for `tag` (0 when unindexed or un-upgraded).
    static jlong indexedAnchorClassTagForTest(jlong tag) {
        const ReferenceChainTracker::StaticAnchorSidecarEntry *entry =
            ReferenceChainTracker::instance()->anchorSidecarGet(tag);
        return entry == nullptr ? 0 : entry->class_tag;
    }
    static void indexAnchorForRotationForTest(jlong tag, jlong class_tag) {
        ReferenceChainTracker::instance()->indexAnchorForRotation(tag, class_tag);
    }
    static void replayAnchorObservationsForTest(
        const std::vector<AnchorObservation> &records) {
        ReferenceChainTracker::instance()->replayAnchorObservations(
            records.data(), (u32)records.size(), false);
    }
    static size_t pendingLocalAnchorCountForTest() {
        return ReferenceChainTracker::instance()->_pending_local_anchors.size();
    }
    static size_t freshAnchorQueueSizeForTest() {
        return ReferenceChainTracker::instance()->_static_anchor_fresh_queue.size();
    }
    static size_t freshAnchorQueueCapForTest() {
        return ReferenceChainTracker::STATIC_ANCHOR_FRESH_CAP;
    }
    static bool freshAnchorQueueContainsForTest(jlong tag) {
        const auto &queue =
            ReferenceChainTracker::instance()->_static_anchor_fresh_queue;
        return std::find_if(queue.begin(), queue.end(),
                            [tag](const auto &entry) {
                                return entry.tag == tag;
                            }) != queue.end();
    }
    // The queued first look's carried class tag (0 = admission-time, unresolved; the caller
    // checks freshAnchorQueueContainsForTest() first - an absent tag reads as 0). Durable eviction
    // must upgrade a stale 0 from the sidecar before erasing it.
    static jlong freshQueueEntryOwnClassTagForTest(jlong tag) {
        const auto &queue =
            ReferenceChainTracker::instance()->_static_anchor_fresh_queue;
        auto it = std::find_if(queue.begin(), queue.end(),
                               [tag](const auto &entry) {
                                   return entry.tag == tag;
                               });
        return it == queue.end() ? 0 : it->own_class_tag;
    }
    // Snapshot of the fresh queue in FIFO order (front first) - pins the cross-pass service order.
    static std::vector<jlong> freshQueueTagsForTest() {
        const auto &queue =
            ReferenceChainTracker::instance()->_static_anchor_fresh_queue;
        std::vector<jlong> tags;
        tags.reserve(queue.size());
        for (const auto &entry : queue) {
            tags.push_back(entry.tag);
        }
        return tags;
    }
    // The static sweep resweep request (set by durable-share eviction, served and cleared by a
    // full sweep lap): runPassManualWalk() runs admitStaticFieldRoots() while this is pending or
    // the class-count memo is stale.
    // The static sweep resweep-request state (see _durable_anchor_resweep_gen): runPassManualWalk()
    // runs admitStaticFieldRoots() while a generation is unserved or the class-count memo is stale.
    static bool durableAnchorResweepUnservedForTest() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        return t->_static_field_sweep_served_gen != t->_durable_anchor_resweep_gen;
    }
    static u64 durableAnchorResweepGenForTest() {
        return ReferenceChainTracker::instance()->_durable_anchor_resweep_gen;
    }
    // The lap's published-as-served request generation.
    static u64 staticFieldSweepServedGenForTest() {
        return ReferenceChainTracker::instance()->_static_field_sweep_served_gen;
    }
    // True while any chunk of the current lap is truncated-and-not-yet-completed-on-retry.
    static bool staticFieldLapTruncatedForTest() {
        return ReferenceChainTracker::instance()->_static_field_sweep_cycle_truncated;
    }
    // True once a chunk boundary shift has been observed in the current lap (blocks publication
    // until the lap restarts from class 0).
    static bool staticFieldLapBoundaryShiftedForTest() {
        return ReferenceChainTracker::instance()->_static_field_sweep_lap_boundary_shifted;
    }
    static void setStaticFieldSweepMemoForTest(int count) {
        ReferenceChainTracker::instance()->_last_static_field_class_count = count;
    }
    static void setStaticFieldSweepCursorForTest(int cursor) {
        ReferenceChainTracker::instance()->_static_field_sweep_cursor = cursor;
    }
    static int staticFieldSweepCursorForTest() {
        return ReferenceChainTracker::instance()->_static_field_sweep_cursor;
    }
    // The class count the last completed sweep lap published (-1 while no lap has completed).
    static int staticFieldSweptClassCountForTest() {
        return ReferenceChainTracker::instance()->_last_static_field_class_count;
    }
    static constexpr size_t kLocalAnchorIndexCap =
        ReferenceChainTracker::LOCAL_ANCHOR_INDEX_CAP;
    static constexpr size_t kDurableAnchorIndexCap =
        ReferenceChainTracker::DURABLE_ANCHOR_INDEX_CAP;
    static constexpr size_t kDurableAnchorEvictBatch =
        ReferenceChainTracker::DURABLE_ANCHOR_EVICT_BATCH;
    static constexpr size_t kPendingLocalAnchorCap =
        ReferenceChainTracker::PENDING_LOCAL_ANCHOR_CAP;
    static constexpr size_t kStaticAnchorSidecarRetainSlots =
        ReferenceChainTracker::STATIC_ANCHOR_SIDECAR_RETAIN_SLOTS;
    static constexpr size_t kStaticAnchorSidecarPageSlots =
        ReferenceChainTracker::STATIC_ANCHOR_SIDECAR_PAGE_SLOTS;
    // The tracker's private container types, standalone-constructible so tests drive their edge
    // cases without the tracker (both are self-contained value types).
    using JlongRingFifo = ReferenceChainTracker::RingFifo<jlong>;
    using PendingLocalAnchorTags = ReferenceChainTracker::PendingLocalAnchorTags;
    // Sidecar span, allocated-pages and epoch seams (restart compaction, the u32 epoch-wrap
    // guard, and the sparse-tag boundedness). Span is the directory's covered range in slots -
    // the paged sidecar's analogue of the former vector's size(); capacity counts slots backed
    // by allocated 16 KB pages, which is the actual footprint a sparse tag must not inflate.
    static size_t staticAnchorSidecarSizeForTest() {
        return ReferenceChainTracker::instance()->_static_anchor_sidecar.size() *
               ReferenceChainTracker::STATIC_ANCHOR_SIDECAR_PAGE_SLOTS;
    }
    static size_t staticAnchorSidecarCapacityForTest() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        size_t pages = 0;
        for (const auto &page : t->_static_anchor_sidecar) {
            if (page != nullptr) {
                pages++;
            }
        }
        return pages * ReferenceChainTracker::STATIC_ANCHOR_SIDECAR_PAGE_SLOTS;
    }
    static u32 staticAnchorSidecarEpochForTest() {
        return ReferenceChainTracker::instance()->_static_anchor_sidecar_epoch;
    }
    static void setStaticAnchorSidecarEpochForTest(u32 epoch) {
        ReferenceChainTracker::instance()->_static_anchor_sidecar_epoch = epoch;
    }
    static constexpr int kLocalCompactBackoff =
        ReferenceChainTracker::LOCAL_ANCHOR_COMPACT_BACKOFF;
    static constexpr size_t kLocalCompactMinReclaim =
        ReferenceChainTracker::LOCAL_ANCHOR_COMPACT_MIN_RECLAIM;
    static int localCompactBackoffForTest() {
        return ReferenceChainTracker::instance()->_local_compact_backoff;
    }
    static size_t pendingLocalEvictCursorForTest() {
        return ReferenceChainTracker::instance()->_pending_local_evict_cursor;
    }
    static u32 localStagingAbsorbableForTest() {
        return ReferenceChainTracker::instance()->localStagingAbsorbable();
    }
    static void preparePendingLocalAnchorEvictionCursorForTest() {
        ReferenceChainTracker::instance()->preparePendingLocalAnchorEvictionCursor();
    }
    // Caller keeps idx < pendingLocalAnchorCountForTest().
    static jlong pendingLocalAnchorTagForTest(size_t idx) {
        return ReferenceChainTracker::instance()->_pending_local_anchors[idx].tag;
    }
    static bool pendingLocalAnchorContainsForTest(jlong tag) {
        return ReferenceChainTracker::instance()
                   ->_pending_local_anchor_tags.contains(tag);
    }

    // Reconcile collection step (see collectUnclassifiedAnchorClassTags()).
    static constexpr int kAnchorShapeReconcileBudget =
        ReferenceChainTracker::ANCHOR_SHAPE_RECONCILE_BUDGET;
    static std::vector<jlong> unclassifiedAnchorClassTagsForTest() {
        return ReferenceChainTracker::instance()
            ->collectUnclassifiedAnchorClassTags();
    }

    static jlong discoveredTagForTest(int slot, int idx) {
        return ReferenceChainTracker::instance()
            ->_candidate_discovered_tags[slot][idx];
    }

    static int discoveredCountForTest(int slot) {
        return ReferenceChainTracker::instance()
            ->_candidate_discovered_count[slot];
    }

    static size_t priorityExpandCap() {
        return ReferenceChainTracker::PRIORITY_EXPAND_CAP;
    }

    static int maxDiscoveredPerClass() {
        return ReferenceChainTracker::MAX_DISCOVERED_INSTANCES_PER_CLASS;
    }

    static bool buildChainEventForTest(jvmtiEnv *jvmti, JNIEnv *jni,
                                      jlong tag, ReferenceChainEvent *out) {
        return ReferenceChainTracker::instance()->buildChainEvent(jvmti, jni,
                                                                   tag, out);
    }

    // Direct expandFrontier() drive for the AIMD batch test: a full runPass() drains a small graph
    // to completion and its rotation phase adds extra GetObjectsWithTags calls, so per-call AIMD
    // assertions cannot be made deterministic through runPass().
    static void pushPendingExpandForTest(jlong tag) {
        ReferenceChainTracker::instance()->_pending_expand.push_back(tag);
    }

    static void expandFrontierForTest(jvmtiEnv *jvmti, JNIEnv *jni,
                                      int *edges_admitted) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        bool truncated = false;
        bool cap_hit = false;
        u64 safepoint_ns = 0;
        t->expandFrontier(jvmti, jni, t->_hop_cap, 1000, edges_admitted,
                          &truncated, &cap_hit, &safepoint_ns);
    }

    // Same drive with a caller-chosen admission budget and the truncated flag reported back, for
    // tests that need expandFrontier() to stop mid-batch.
    static void expandFrontierWithBudgetForTest(jvmtiEnv *jvmti, JNIEnv *jni,
                                                int budget, int *edges_admitted,
                                                bool *truncated) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        bool cap_hit = false;
        u64 safepoint_ns = 0;
        *truncated = false;
        t->expandFrontier(jvmti, jni, t->_hop_cap, budget, edges_admitted,
                          truncated, &cap_hit, &safepoint_ns);
    }

    // Backdates the search start (an OS::nanotime() timestamp, see runPass()) so runPass()'s TTL
    // check can be exercised without sleeping.
    static void setSearchStartNsForTest(u64 ns) {
        ReferenceChainTracker::instance()->_search_start_ns = ns;
    }

    // Pause-time pacing controller.
    static int effectiveBudget() {
        return ReferenceChainTracker::instance()->_effective_budget;
    }

    static u64 effectiveCadenceNs() {
        return ReferenceChainTracker::instance()->_effective_cadence_ns;
    }

    static void updatePacing(u64 pass_wall_ns) {
        ReferenceChainTracker::instance()->updatePacing(pass_wall_ns);
    }

    static u64 baselineCadenceNs() { return ReferenceChainTracker::PASS_CADENCE_NS; }

    static u64 urgentCadenceNsForTest() {
        return ReferenceChainTracker::URGENT_CADENCE_NS;
    }

    // threadLoop()'s OOM ramp (applyOomRamp()), drivable without the BFS thread.
    static bool applyOomRampForTest(double seconds_to_oom) {
        return ReferenceChainTracker::instance()->applyOomRamp(seconds_to_oom);
    }

    // Every scheduling field an urgency episode (applyOomRamp()) mutates or a test seeds to drive
    // it - cadence, budget + boost flag, configured budget, configured/effective pause target, the
    // pause PidController and the search-running state the cadence ramp keys on - so a test can
    // restore the singleton exactly as it found it. Field order is fixed for aggregate init.
    struct OomRampState {
        u64 cadence_ns;
        int budget;
        bool budget_boosted;
        int configured_budget;
        long pause_target_ms;
        long effective_pause_target_ms;
        PidController pause_pid;
        bool search_started;
        u8 search_state;
    };
    static OomRampState saveOomRampStateForTest() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        return {t->_effective_cadence_ns, t->_budget, t->_urgency_budget_boosted,
                t->_configured_budget, t->_pause_target_ms, t->_effective_pause_target_ms,
                t->_pause_pid, t->_search_started, t->_search_state};
    }
    static void restoreOomRampStateForTest(const OomRampState &state) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_effective_cadence_ns = state.cadence_ns;
        t->_budget = state.budget;
        t->_urgency_budget_boosted = state.budget_boosted;
        t->_configured_budget = state.configured_budget;
        t->_pause_target_ms = state.pause_target_ms;
        t->_effective_pause_target_ms = state.effective_pause_target_ms;
        t->_pause_pid = state.pause_pid;
        t->_search_started = state.search_started;
        t->_search_state = state.search_state;
    }
    // applyOomRamp() ramps the cadence only while a search is running: seeds a started RUNNING
    // search (running) or a started COMPLETED one awaiting a restart (!running).
    static void setSearchRunningForTest(bool running) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_search_started = true;
        t->_search_state = running ? SearchState::RUNNING : SearchState::COMPLETED;
    }
    // The state restartSearch() and a fresh tracker leave: not started, RUNNING.
    static void setSearchNotStartedForTest() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_search_started = false;
        t->_search_state = SearchState::RUNNING;
    }

    // Urgency-episode budget state (applyOomRamp()'s boost/restore, stop()'s closer).
    static int budgetForTest() { return ReferenceChainTracker::instance()->_budget; }
    static int configuredBudgetForTest() {
        return ReferenceChainTracker::instance()->_configured_budget;
    }
    static bool urgencyBudgetBoostedForTest() {
        return ReferenceChainTracker::instance()->_urgency_budget_boosted;
    }
    // Seeds a closed episode with a known budget ceiling (the singleton may never have been
    // start()ed); callers wanting equal values pass the same value twice.
    static void setBudgetsForTest(int budget, int configured) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_budget = budget;
        t->_configured_budget = configured;
        t->_urgency_budget_boosted = false;
    }

    // applyOomRamp()'s pause-target ramp.
    static long effectivePauseTargetMsForTest() {
        return ReferenceChainTracker::instance()->_effective_pause_target_ms;
    }
    static long urgentPauseTargetMsForTest() {
        return ReferenceChainTracker::URGENT_PAUSE_TARGET_MS;
    }
    static void setPauseTargetsForTest(long configured_ms) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_pause_target_ms = configured_ms;
        t->_effective_pause_target_ms = configured_ms;
    }

    static u64 minEffectiveCadenceNs() {
        return ReferenceChainTracker::MIN_EFFECTIVE_CADENCE_NS;
    }

    // shouldRunPass()'s fixed minimum pass-spacing floor (referenceChains.h) - see the
    // shouldRunPass pacing law comment there.
    static u64 minPassSpacingNs() {
        return ReferenceChainTracker::MIN_PASS_SPACING_NS;
    }

    // Start the controller from a chosen below-ceiling/above-baseline point with a fresh
    // _pause_pid, so a prior sequence's integral windup cannot leak into per-step assertions.
    static void setEffectiveBudget(int v) {
        ReferenceChainTracker::instance()->_effective_budget = v;
    }

    static void setEffectiveCadenceNs(u64 v) {
        ReferenceChainTracker::instance()->_effective_cadence_ns = v;
    }

    static void resetPacingController() {
        ReferenceChainTracker::instance()->_pause_pid.reset();
    }

    // Root-enumeration raw state (shouldRunRootEnum()'s inputs) at exact values - unlike the
    // tracker's setRootEnumStateForTest(), which derives the timestamp from OS::nanotime() and
    // so cannot pin a boundary. Engine lock held (static accessor: take it explicitly). Returns
    // the previous pair so the caller can restore it - the fixture reset does not zero these.
    static std::pair<u64, u64> setRootEnumRawStateForTest(u64 last_enum_ns, u64 cost_ms) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        MutexLocker engine_guard(t->_engine_lock);
        std::pair<u64, u64> prev(t->_last_root_enum_ns, t->_last_root_enum_safepoint_ms);
        t->_last_root_enum_ns = last_enum_ns;
        t->_last_root_enum_safepoint_ms = cost_ms;
        return prev;
    }

    static std::pair<u64, u64> rootEnumRawStateForTest() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        MutexLocker engine_guard(t->_engine_lock);
        return std::pair<u64, u64>(t->_last_root_enum_ns, t->_last_root_enum_safepoint_ms);
    }

    static u64 rootEnumMinIntervalNs() { return ReferenceChainTracker::ROOT_ENUM_MIN_INTERVAL_NS; }
    static u64 rootEnumNsPerCostMs() {
        return ReferenceChainTracker::ROOT_ENUM_INTERVAL_NS_PER_COST_MS;
    }
    static u64 rootEnumMaxIntervalNs() { return ReferenceChainTracker::ROOT_ENUM_MAX_INTERVAL_NS; }

    // Live GC-finish epoch (relaxed atomic) - save/restore it; the fixture reset does not touch
    // _gc_finish_epoch (only GC callbacks advance it).
    static void setGcFinishEpochForTest(u64 v) {
        store(ReferenceChainTracker::instance()->_gc_finish_epoch, v);
    }

    // Budget-borrowing (see _borrowed_budget in referenceChains.h).
    static int borrowCeilingMultiplier() {
        return ReferenceChainTracker::BORROW_CEILING_MULTIPLIER;
    }

    static int64_t borrowedBudget() {
        return ReferenceChainTracker::instance()->_borrowed_budget;
    }

    static void setBorrowedBudget(int64_t v) {
        ReferenceChainTracker::instance()->_borrowed_budget = v;
    }

    static int consecutiveUnderTargetPasses() {
        return ReferenceChainTracker::instance()->_consecutive_under_target_passes;
    }

    static void setConsecutiveUnderTargetPasses(int v) {
        ReferenceChainTracker::instance()->_consecutive_under_target_passes = v;
    }

    static void maybeRevokeBorrowForRootEnumPass(u64 pass_wall_ns) {
        ReferenceChainTracker::instance()->maybeRevokeBorrowForRootEnumPass(
            pass_wall_ns);
    }

    static bool tagsReleased() {
        return ReferenceChainTracker::instance()->_tags_released;
    }

    // LifecycleChurn test: stopThread()'s abort request minus the pthread mechanics - the flag it
    // sets before pthread_kill() is the part an in-flight runPass() actually observes (the walk
    // callbacks abort at their next invocation, referenceChainWalk.cpp/referenceChainTraversal.cpp).
    // Cleared by startThread() in production; the test clears it at the join-equivalent point.
    static void setAbortPassRequestedForTest(bool v) {
        ReferenceChainTracker::instance()->_abort_pass_requested.store(
            v, std::memory_order_relaxed);
    }

    // LifecycleChurn test: read side of the flag above. The request is held
    // until the pass boundary, so a post-pass read can only miss a pulse whose
    // set raced the pass's last callback batch.
    static bool abortPassRequested() {
        return ReferenceChainTracker::instance()->_abort_pass_requested.load(
            std::memory_order_relaxed);
    }

    // LifecycleChurn test: read-only peeks at the per-search accounting counters restartSearch()
    // must zero (referenceChains.cpp's restartSearch() reset sites).
    static int leakTagsAssigned() {
        return ReferenceChainTracker::instance()->_leak_tags_assigned;
    }
    static int leakTagsResolved() {
        return ReferenceChainTracker::instance()->_leak_tags_resolved;
    }

    static void resolveLoadedClasses(jvmtiEnv *jvmti, JNIEnv *jni) {
        ReferenceChainTracker::instance()->resolveLoadedClasses(jvmti, jni);
    }

    static int lastResolvedClassCount() {
        return ReferenceChainTracker::instance()->_last_resolved_class_count;
    }

    // Durability re-verification seams: insertFrontierEntry() sets up an entry's exact
    // root_kind/state/parent_tag without a JVMTI heap-walk mock (production only inserts via
    // admitObject()).

    static bool insertFrontierEntry(FrontierTable *frontier, jlong tag,
                                     jlong parent_tag, u32 depth, u8 state,
                                     u8 root_kind, u32 referrer_klass = 0,
                                     jlong class_tag = 0,
                                     jint referrer_field_index = -1,
                                     u8 edge_kind = 0,
                                     jlong referrer_class_tag = 0) {
        return frontier->insert(tag, parent_tag, referrer_klass, depth,
                                 state, root_kind, class_tag,
                                 referrer_field_index, edge_kind,
                                 referrer_class_tag);
    }

    static bool maybeUpgradeRootAttachedRootKind(FrontierTable *frontier,
                                                  jlong tag,
                                                  u8 new_root_kind) {
        return ReferenceChainTracker::instance()
            ->maybeUpgradeRootAttachedRootKind(frontier, tag, new_root_kind);
    }

    static std::vector<jlong> collectStaleRootKindEntriesForRotation(
        int max_count) {
        return ReferenceChainTracker::instance()
            ->collectStaleRootKindEntriesForRotation(max_count);
    }

    static std::vector<jlong> collectStaleExpandedEntriesForRotation(
        int max_count) {
        return ReferenceChainTracker::instance()
            ->collectStaleExpandedEntriesForRotation(max_count);
    }

    // Candidate-scoped reach (descendFromAnchor()/walkCandidateThreadLocals()/
    // walkStaticFieldAnchors()): direct drives for the same reason as expandFrontierForTest() above
    // - a full runPass() drains a small graph to completion and its other phases add interference,
    // so the walk phases are exercised on their own.
    static void walkCandidateThreadLocalsForTest(jvmtiEnv *jvmti, JNIEnv *jni,
                                                 int budget,
                                                 int *edges_admitted) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        bool truncated = false;
        bool cap_hit = false;
        u64 safepoint_ns = 0;
        t->walkCandidateThreadLocals(jvmti, jni, budget, edges_admitted,
                                     &truncated, &cap_hit, &safepoint_ns);
    }

    static void walkStaticFieldAnchorsForTest(jvmtiEnv *jvmti, JNIEnv *jni,
                                               const std::vector<jlong> &tags,
                                               int budget,
                                               int *edges_admitted) {
        walkStaticAnchorFifoForTest(jvmti, jni, tags, budget, edges_admitted,
                                    nullptr);
    }

    static std::vector<jlong>
    collectStaticFieldAnchorsForRotationForTest(
        int max_count,
        std::vector<ReferenceChainTracker::FreshAnchor> *fresh_picked =
            nullptr) {
        return ReferenceChainTracker::instance()
            ->collectStaticFieldAnchorsForRotation(max_count, fresh_picked);
    }

    static void addToStaticAnchorIndexForTest(jlong tag, jlong own_class_tag,
                                               u8 root_kind) {
        ReferenceChainTracker::instance()
            ->addToStaticAnchorIndex(tag, own_class_tag, root_kind);
    }

    // Prime the class-shape cache as if reconcileAnchorClassShapes() had classified `class_tag`
    // (tests script shapes instead of driving classification, which needs real classes).
    static void primeClassShapeForTest(jlong class_tag, bool container) {
        ReferenceChainTracker::instance()->_class_shape_cache[class_tag] =
            container
                ? static_cast<u8>(ReferenceChainTracker::AnchorClassShape::CONTAINER)
                : static_cast<u8>(ReferenceChainTracker::AnchorClassShape::NON_CONTAINER);
    }

    // Points the cached interface global refs at the mock jclasses so
    // classImplementsContainerOrMap()'s IsAssignableFrom calls hit the fixture's scripted
    // (klass, iface) answers (ReferenceChainsMockHeap::is_assignable).
    static void setContainerInterfacesForTest(jclass collection, jclass map) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_collection_iface_class = collection;
        t->_map_iface_class = map;
    }

    static u8 classifyAnchorClassForTest(JNIEnv *jni, jclass klass) {
        return static_cast<u8>(
            ReferenceChainTracker::instance()->classImplementsContainerOrMap(
                jni, klass));
    }

    static bool resolveContainerInterfacesForTest(JNIEnv *jni) {
        return ReferenceChainTracker::instance()->resolveContainerInterfaces(
            jni);
    }

    static jclass collectionInterfaceForTest() {
        return ReferenceChainTracker::instance()->_collection_iface_class;
    }

    static jclass mapInterfaceForTest() {
        return ReferenceChainTracker::instance()->_map_iface_class;
    }

    static bool isContainerClassShapeForTest(u8 shape) {
        return shape == static_cast<u8>(
                            ReferenceChainTracker::AnchorClassShape::CONTAINER);
    }

    static bool isNonContainerClassShapeForTest(u8 shape) {
        return shape == static_cast<u8>(
                            ReferenceChainTracker::AnchorClassShape::NON_CONTAINER);
    }

    // At-risk static-anchor FIFO (see _static_anchor_fifo in referenceChains.h).
    using AtRiskAnchor = ReferenceChainTracker::AtRiskAnchor;
    static constexpr u32 kAtRiskPerKlassCap =
        ReferenceChainTracker::STATIC_ANCHOR_ATRISK_PER_KLASS_CAP;

    static void pushStaticAnchorFifoForTest(jlong tag, u32 klass_id) {
        ReferenceChainTracker::instance()->pushAtRiskStaticAnchor(tag,
                                                                  klass_id);
    }

    static int drainStaticAnchorFifoForTest(
            int max_count,
            std::vector<ReferenceChainTracker::AtRiskAnchor> &out) {
        return ReferenceChainTracker::instance()->drainStaticAnchorFifo(
            max_count, out);
    }

    static void requeueStaticAnchorFifoFrontForTest(
            const std::vector<ReferenceChainTracker::AtRiskAnchor> &entries) {
        ReferenceChainTracker::instance()->requeueStaticAnchorFifoFront(
            entries);
    }

    using FreshAnchor = ReferenceChainTracker::FreshAnchor;

    static void requeueStaticAnchorFreshFrontForTest(
            const std::vector<FreshAnchor> &entries) {
        ReferenceChainTracker::instance()->requeueStaticAnchorFreshFront(
            entries);
    }

    static size_t staticAnchorFifoSizeForTest() {
        return ReferenceChainTracker::instance()->_static_anchor_fifo.size();
    }

    static bool staticAnchorFifoContainsForTest(jlong tag) {
        return ReferenceChainTracker::instance()
            ->_static_anchor_fifo_set.contains(tag);
    }
    static bool atRiskAnchorNeedsObservationForTest(jlong tag, u32 klass_id) {
        return ReferenceChainTracker::instance()->atRiskAnchorNeedsObservation(
            tag, klass_id);
    }

    static void walkStaticAnchorFifoForTest(jvmtiEnv *jvmti, JNIEnv *jni,
                                             const std::vector<jlong> &tags,
                                             int budget, int *edges_admitted,
                                             std::vector<jlong> *unwalked,
                                             bool *anchor_observation_overflow = nullptr) {
        walkStaticFieldAnchorsWithPrefillForTest(jvmti, jni, 0, tags, budget,
                                                 edges_admitted, unwalked,
                                                 anchor_observation_overflow);
    }

    // Direct walkStaticFieldAnchors() drive with the walk's own scope pre-filled to
    // `journal_prefill` records, so a test can force a mid-descent journal overflow after a
    // controlled number of admitted edges.
    static void walkStaticFieldAnchorsWithPrefillForTest(
            jvmtiEnv *jvmti, JNIEnv *jni, size_t journal_prefill,
            const std::vector<jlong> &tags, int budget, int *edges_admitted,
            std::vector<jlong> *unwalked,
            bool *anchor_observation_overflow = nullptr) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        bool truncated = false;
        bool cap_hit = false;
        u64 safepoint_ns = 0;
        bool overflow = false;
        // The scope is the caller-side owner: its destructor replays the accepted prefix.
        ReferenceChainAnchorObservationScope scope(t);
        if (journal_prefill > 0) {
            ReferenceChainPassContext fill_ctx(scope);
            fill_ctx.tracker = t;
            fill_ctx.frontier = t->frontierTable();
            fillAnchorJournalForTest(fill_ctx, journal_prefill);
        }
        t->walkStaticFieldAnchors(jvmti, jni, scope, tags, budget, edges_admitted,
                                  &truncated, &cap_hit, &safepoint_ns, &overflow,
                                  unwalked);
        if (anchor_observation_overflow != nullptr) {
            *anchor_observation_overflow = overflow;
        }
    }

    // Direct candidate-slot seeding (the production path fills these via pollWatchedTargets()'s
    // snapshot loop - see _candidate_qualifying_tids' own comment): the walk phase tests need
    // exactly one (slot, klass, tid) combination without driving LivenessTracker's hysteresis
    // machinery.
    static void seedCandidateSlotForTest(int slot, u32 klass_id,
                                          const jint *tids, int tid_count) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_candidate_klass_ids[slot] = klass_id;
        for (int i = 0; i < tid_count; i++) {
            t->_candidate_qualifying_tids[slot][i] = tids[i];
        }
        t->_candidate_qualifying_tid_count[slot] = tid_count;
        if (slot + 1 > t->_candidate_count) {
            t->_candidate_count = slot + 1;
        }
    }

    // tid -> Thread registry observers (_thread_objects / _thread_refs_pending_delete): the
    // Profiler thread-lifecycle wiring test asserts registration/unregistration through these.
    static jobject threadObjectForTest(int tid) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        MutexLocker ml(t->_thread_objects_lock);
        auto it = t->_thread_objects.find(tid);
        return it == t->_thread_objects.end() ? nullptr : it->second;
    }

    static size_t classTagsAtCapacityForTest() {
        return ReferenceChainTracker::instance()->_class_tags_at_capacity.size();
    }

    static size_t pendingThreadRefDeletesForTest() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        MutexLocker ml(t->_thread_objects_lock);
        return t->_thread_refs_pending_delete.size();
    }

    static int candidateQualifyingTidCountForTest(int slot) {
        return ReferenceChainTracker::instance()
            ->_candidate_qualifying_tid_count[slot];
    }

    static jlong getTagForTest(jvmtiEnv *jvmti, jobject obj) {
        return ReferenceChainTracker::instance()->getTag(jvmti, obj);
    }

    // Snapshot of _priority_expand's current contents, in queue order - used by tests to check for
    // duplicate tags after both rotation collectors have run against it within the same simulated
    // pass.
    static std::vector<jlong> priorityExpandContents() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        return std::vector<jlong>(t->_priority_expand.begin(),
                                   t->_priority_expand.end());
    }

    // Backing-buffer capacity of the priority lane - 0 once stop()'s release has swapped
    // the buffer out, so a test can tell an emptied lane from a released one.
    static size_t pendingExpandCapacityForTest() {
        return ReferenceChainTracker::instance()->_priority_expand.capacity();
    }

    // Report a root without running a whole pass, so its scheduling effect can
    // be checked independently of the ordinary rotation collectors.
    static jvmtiIterationControl reportHeapRootForTest(
        jvmtiHeapRootKind kind, jlong class_tag, jlong *tag, void *context) {
        return ReferenceChainTracker::heapRootCallback(kind, class_tag, 0, tag,
                                                       context);
    }

    // Direct heapReferenceCallback driver for the static sweep's class -> field rediscovery of an
    // already-admitted holder: negative class-object referrer (treated as root-like), holder as
    // tag_ptr.
    static jint reportStaticFieldEdgeForTest(
        jlong referrer_class_tag, jlong *tag, void *context,
        jlong class_tag = 0) {
        jlong rtag = referrer_class_tag;
        return ReferenceChainTracker::heapReferenceCallback(
            JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*reference_info=*/nullptr,
            class_tag, /*referrer_class_tag=*/0, /*size=*/0, tag, &rtag,
            /*length=*/0, context);
    }

    // Deliver an observed edge through the production heap callback.
    static jint reportHeapReferenceForTest(jvmtiHeapReferenceKind kind,
                                          jlong class_tag, jlong *tag,
                                          jlong *referrer_tag, void *context) {
        return ReferenceChainTracker::heapReferenceCallback(
            kind, /*reference_info=*/nullptr, class_tag, 0, 0, tag,
            referrer_tag, -1, context);
    }

    // Simulates a tag left in _priority_expand by a prior pass's truncated expandFrontier()
    // batch without a full expandFrontier()/JVMTI round-trip.
    static void pushPriorityExpand(jlong tag) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_priority_expand.push_back(tag);
        t->_priority_expand_set.insert(tag);
    }

    // Simulates expandFrontier() having fully drained _priority_expand at the end of a pass, so
    // collectStaleExpandedEntriesForRotation() can be called fresh per simulated pass.
    static void clearPriorityExpand() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        t->_priority_expand.clear();
        t->_priority_expand_set.clear();
    }

    static void setRootKindRotationCursor(jlong tag) {
        ReferenceChainTracker::instance()->_root_kind_rotation_cursor = tag;
    }

    static jlong rootKindRotationCursor() {
        return ReferenceChainTracker::instance()->_root_kind_rotation_cursor;
    }

    static int rootKindRotationBudget() {
        return ReferenceChainTracker::ROOT_KIND_ROTATION_BUDGET;
    }

    static int staleExpandedRotationBudget() {
        return ReferenceChainTracker::STALE_EXPANDED_ROTATION_BUDGET;
    }

    static size_t priorityExpandSize() {
        return ReferenceChainTracker::instance()->_priority_expand.size();
    }

    // Snapshot of _pending_expand's current contents, in queue order - used by the rolling-resume
    // smoke test to verify that a truncated expandFrontier() batch pops fully-processed entries
    // (mark EXPANDED) and leaves only the partially-processed and unvisited entries at the front of
    // the queue for the next pass to retry.
    static std::vector<jlong> pendingExpandContents() {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        return std::vector<jlong>(t->_pending_expand.begin(),
                                  t->_pending_expand.end());
    }

    static size_t pendingExpandSize() {
        return ReferenceChainTracker::instance()->_pending_expand.size();
    }

    // Self-calibrating adaptive batch size (AIMD): read/write the per-call EMA and live batch size
    // so tests can verify the AIMD dynamics.
    static u64 gotwEmaCallNs() {
        return ReferenceChainTracker::instance()->_gotw_ema_call_ns;
    }

    static void setGotwEmaCallNs(u64 v) {
        ReferenceChainTracker::instance()->_gotw_ema_call_ns = v;
    }

    static size_t gotwBatchSize() {
        return ReferenceChainTracker::instance()->_gotw_batch_size;
    }

    static void setGotwBatchSize(size_t v) {
        ReferenceChainTracker::instance()->_gotw_batch_size = v;
    }

    // Root-enumeration pause-cap ladder seams: force the cap (deterministic end-to-end cap
    // truncation in runPass()), read it back (ladder assertions), and arm/disarm the absolute
    // deadline the root callbacks check.
    static void setRootEnumPauseCapForTest(u64 ns) {
        ReferenceChainTracker::instance()->_root_enum_pause_cap_ns = ns;
    }

    static u64 rootEnumPauseCapForTest() {
        return ReferenceChainTracker::instance()->_root_enum_pause_cap_ns;
    }

    static void escalateRootEnumCapForTest() {
        ReferenceChainTracker::instance()->onRootEnumCapTruncated();
    }

    static void completeRootEnumCapForTest(u64 elapsed_ns) {
        ReferenceChainTracker::instance()->onRootEnumCompleted(elapsed_ns);
    }

    static void setRootEnumDeadlineForTest(u64 ns) {
        ReferenceChainTracker::instance()->_root_enum_deadline_ns = ns;
    }

    static void setPassDeadlineForTest(u64 ns) {
        ReferenceChainTracker::instance()->_pass_deadline_ns = ns;
    }

    // The ladder constants and the overshoot target (private statics) - the interval test asserts
    // the calibration contract against them.
    static u64 rootEnumPauseCapInitForTest() {
        return ReferenceChainTracker::ROOT_ENUM_PAUSE_CAP_INIT_NS;
    }

    static u64 rootEnumPauseCapMaxForTest() {
        return ReferenceChainTracker::ROOT_ENUM_PAUSE_CAP_MAX_NS;
    }

    static u64 deadlineOvershootTargetNsForTest() {
        return ReferenceChainTracker::DEADLINE_OVERSHOOT_TARGET_NS;
    }

    static u32 deadlineCheckIntervalMinForTest() {
        return ReferenceChainTracker::DEADLINE_CHECK_INTERVAL_MIN;
    }

    static u32 deadlineCheckIntervalMaxForTest() {
        return ReferenceChainTracker::DEADLINE_CHECK_INTERVAL_MAX;
    }

    static u32 deadlineCheckIntervalInitForTest() {
        return ReferenceChainTracker::DEADLINE_CHECK_INTERVAL_INIT;
    }

    // Amortized deadline-check seams: drive the EMA/interval update with synthetic times (the
    // formula is deterministic), read back the calibrated interval, or pin it.
    static void noteDeadlineCheckForTest(u64 now_ns, u32 calls) {
        ReferenceChainTracker::instance()->noteDeadlineCheck(now_ns, calls);
    }

    static u32 deadlineCheckIntervalForTest() {
        return ReferenceChainTracker::instance()->_deadline_check_interval;
    }

    static void setDeadlineCheckIntervalForTest(u32 v) {
        ReferenceChainTracker::instance()->_deadline_check_interval = v;
    }

    static u64 callbackCostEmaForTest() {
        return ReferenceChainTracker::instance()->_callback_cost_ema_ns;
    }

    static void setDeadlineCheckMarkForTest(u64 ns) {
        ReferenceChainTracker::instance()->_deadline_check_mark_ns = ns;
    }

    static u64 deadlineCheckMarkForTest() {
        return ReferenceChainTracker::instance()->_deadline_check_mark_ns;
    }

    // Per-op safepoint-duration accounting peeks. The VmOpKind enum is private, so the tests get
    // the kind ids through these peeks rather than naming the enum.
    static int vmOpKindRootEnumForTest() {
        return ReferenceChainTracker::VM_OP_ROOT_ENUM;
    }

    static int vmOpKindExpandForTest() {
        return ReferenceChainTracker::VM_OP_EXPAND;
    }

    static u64 vmOpCountForTest(int kind) {
        return ReferenceChainTracker::instance()->_vm_op_stats[kind].count;
    }

    static u64 vmOpTotalNsForTest(int kind) {
        return ReferenceChainTracker::instance()->_vm_op_stats[kind].total_ns;
    }

    static u64 vmOpMaxNsForTest(int kind) {
        return ReferenceChainTracker::instance()->_vm_op_stats[kind].max_ns;
    }

    static int vmOpKindCountForTest() {
        return ReferenceChainTracker::VM_OP_KIND_COUNT;
    }

    // Feeds a synthetic duration through the production accounting path.
    static void recordVmOpForTest(int kind, u64 elapsed_ns) {
        ReferenceChainTracker::instance()->recordVmOp(
            static_cast<ReferenceChainTracker::VmOpKind>(kind), elapsed_ns);
    }

    // Per-pass view runPass() logs (zeroed at each pass's walk start).
    static u64 passVmOpCountForTest(int kind) {
        return ReferenceChainTracker::instance()->_pass_vm_op_stats[kind].count;
    }

    static u64 passVmOpTotalNsForTest(int kind) {
        return ReferenceChainTracker::instance()->_pass_vm_op_stats[kind].total_ns;
    }

    static u64 passVmOpMaxNsForTest(int kind) {
        return ReferenceChainTracker::instance()->_pass_vm_op_stats[kind].max_ns;
    }

    // Totals for the perf harness's per-phase cpu attribution; resets the whole stat (count,
    // total and max) after reading, so the next phase starts from zero on every field.
    static void vmOpDumpForTest(u64 out[/*VM_OP_KIND_COUNT*/]) {
        for (int k = 0; k < ReferenceChainTracker::VM_OP_KIND_COUNT; k++) {
            out[k] = ReferenceChainTracker::instance()->_vm_op_stats[k].total_ns;
            ReferenceChainTracker::instance()->_vm_op_stats[k] = ReferenceChainTracker::VmOpStat{};
        }
    }

    // Read-only peeks at the batch-control constants (private statics - friendship applies inside
    // this class's methods, not in test bodies).
    static u64 gotwCpuBudgetNs() {
        return ReferenceChainTracker::GOTW_CPU_BUDGET_NS;
    }

    static size_t gotwInitialBatchSize() {
        return (size_t)ReferenceChainTracker::GOTW_INITIAL_BATCH_SIZE;
    }

    static size_t gotwMinBatch() {
        return ReferenceChainTracker::GOTW_MIN_BATCH;
    }

    static size_t gotwMaxBatch() {
        return ReferenceChainTracker::GOTW_MAX_BATCH;
    }

    static size_t gotwBacklogMinDepth() {
        return ReferenceChainTracker::GOTW_BACKLOG_MIN_DEPTH;
    }

    static u64 gotwBacklogWindowMult() {
        return ReferenceChainTracker::GOTW_BACKLOG_WINDOW_MULT;
    }

    // gotwWindowNs() is a pure function of (remaining window, lane depth) and the seeded EMA -
    // directly unit-testable without a mock JVMTI call.
    static u64 gotwWindowNs(u64 remaining_ns, size_t lane_depth) {
        return ReferenceChainTracker::instance()->gotwWindowNs(remaining_ns,
                                                                lane_depth);
    }

    static void setPassDeadlineNs(u64 v) {
        ReferenceChainTracker::instance()->_pass_deadline_ns = v;
    }

    static bool expandLanePreferPriority() {
        return ReferenceChainTracker::instance()->_expand_lane_prefer_priority;
    }

    static jlong leakTagBase() {
        return ReferenceChainTracker::LEAK_TAG_BASE;
    }

    // Leak-accumulation rotation test seams (collectLeakAccumulationCandidatesForRotation()).
    static void setWatchedLeakKlassIdsForTest(const std::vector<u32> &ids) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        int n = (int)std::min(ids.size(),
                               (size_t)ReferenceChainTracker::MAX_WATCHED_LEAK_KLASSES);
        for (int i = 0; i < n; i++) {
            t->_watched_leak_klass_ids[i] = ids[i];
        }
        t->_watched_leak_klass_count = n;
    }

    static void trackLeakAccumulation(FrontierTable *frontier, u32 referrer_klass,
                                       jlong parent_tag, jlong tag) {
        ReferenceChainTracker::instance()->trackLeakAccumulation(
            frontier, referrer_klass, parent_tag, tag);
    }

    static std::vector<jlong> collectLeakAccumulationCandidatesForRotation(
        int max_count) {
        return ReferenceChainTracker::instance()
            ->collectLeakAccumulationCandidatesForRotation(max_count);
    }

    static int leakAccumulationRotationBudget() {
        return ReferenceChainTracker::LEAK_ACCUMULATION_ROTATION_BUDGET;
    }

    static u32 leakSignatureTotal(u32 leaf_klass_id, u32 parent_class_id) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        u64 key = t->leakSignatureKey(leaf_klass_id, parent_class_id);
        auto it = t->_leak_signature_totals.find(key);
        return it != t->_leak_signature_totals.end() ? it->second : 0;
    }

    static u32 leakParentFanout(jlong parent_tag) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        auto it = t->_leak_parent_fanout.find(parent_tag);
        return it != t->_leak_parent_fanout.end() ? it->second.fanout : 0;
    }

    // Full fanout entry copy; outputs stay untouched on a miss so callers can
    // distinguish "absent" from "present with zeroed fields".
    static bool leakParentFanoutEntry(jlong parent_tag, u64 *signature_key,
                                       u32 *fanout,
                                       bool *ancestors_recorded) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        auto it = t->_leak_parent_fanout.find(parent_tag);
        if (it == t->_leak_parent_fanout.end()) {
            return false;
        }
        *signature_key = it->second.signature_key;
        *fanout = it->second.fanout;
        *ancestors_recorded = it->second.ancestors_recorded;
        return true;
    }

    // Exposes the production signature-key packing for tests that must
    // precompute exact keys without duplicating the bit layout.
    static u64 leakSignatureKeyForTest(u32 leaf_klass_id, u32 parent_class_id) {
        return ReferenceChainTracker::instance()->leakSignatureKey(
            leaf_klass_id, parent_class_id);
    }

    // Direct admitStaticFieldRoots() drive with a caller-chosen admission budget, like
    // expandFrontierWithBudgetForTest(). *truncated is reset to false before the drive, and
    // admitStaticFieldRoots() resets it again at its own entry, so a caller preset never survives.
    static void admitStaticFieldRootsForTest(jvmtiEnv *jvmti, JNIEnv *jni,
                                              int budget,
                                              int *edges_admitted,
                                              bool *truncated) {
        ReferenceChainTracker *t = ReferenceChainTracker::instance();
        bool cap_hit = false;
        bool cycle_complete = false;
        u64 safepoint_ns = 0;
        *truncated = false;
        t->admitStaticFieldRoots(jvmti, jni, t->_hop_cap, budget,
                                  edges_admitted, truncated, &cap_hit,
                                  &cycle_complete, &safepoint_ns);
    }

    static void eraseLeakParentFanout(jlong parent_tag) {
        ReferenceChainTracker::instance()->_leak_parent_fanout.erase(parent_tag);
    }

    static size_t leakSignatureCount() {
        return ReferenceChainTracker::instance()->_leak_signature_totals.size();
    }

    static void seedLeakAccumulationForNewlyWatchedKlass(u32 klass_id) {
        ReferenceChainTracker::instance()
            ->seedLeakAccumulationForNewlyWatchedKlass(klass_id);
    }

    static void pesClear() {
        ReferenceChainTracker::instance()->_priority_expand_set.clear();
    }

    static bool pesContains(jlong tag) {
        return ReferenceChainTracker::instance()->_priority_expand_set.contains(tag);
    }

    static bool pesInsert(jlong tag) {
        return ReferenceChainTracker::instance()->_priority_expand_set.insert(tag);
    }

    static void pesRebuildFrom(const std::deque<jlong> &queue) {
        ReferenceChainTracker::instance()->_priority_expand_set.rebuildFrom(queue);
    }
};

#endif // REFERENCE_CHAINS_TEST_ACCESSORS_H
