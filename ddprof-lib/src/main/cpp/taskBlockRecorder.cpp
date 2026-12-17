/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "taskBlockRecorder.h"
#include "context_api.h"

#include "context_api.h"
#include "jvmSupport.h"
#include "mutex.h"
#include "threadLocalData.inline.h"
#include "tsc.h"

#include <atomic>
#include <string.h>

static const u64 kMinTaskBlockNanos = 1000000;
static std::atomic<u64> g_min_task_block_ticks{0};

#ifdef UNIT_TEST
static std::atomic<TaskBlockFrequencySource> g_test_frequency_source{nullptr};

void resetTaskBlockDurationThresholdForTest() {
  g_min_task_block_ticks.store(0, std::memory_order_release);
}

void setTaskBlockFrequencySourceForTest(TaskBlockFrequencySource source) {
  g_test_frequency_source.store(source, std::memory_order_release);
}
#endif

static u64 taskBlockTscFrequency() {
#ifdef UNIT_TEST
  TaskBlockFrequencySource source =
      g_test_frequency_source.load(std::memory_order_acquire);
  if (source != nullptr) return source();
#endif
  return TSC::frequency();
}

static u64 computeMinTaskBlockTicks() {
  return (taskBlockTscFrequency() * kMinTaskBlockNanos) / NANOTIME_FREQ;
}

void initializeTaskBlockDurationThreshold() {
  g_min_task_block_ticks.store(computeMinTaskBlockTicks(), std::memory_order_release);
}

TaskBlockDurationCheck checkTaskBlockDuration(u64 start_ticks, u64 end_ticks) {
  u64 min_ticks = g_min_task_block_ticks.load(std::memory_order_acquire);
  if (min_ticks == 0) min_ticks = computeMinTaskBlockTicks();
  // The threshold is 0 when TSC::frequency() is below 1 kHz, for example 0
  // when uncalibrated. Comparing against 0 would accept every block, so
  // reject instead. A separate result lets the caller count this as
  // TASK_BLOCK_THRESHOLD_INVALID, not as TASK_BLOCK_SKIPPED_TOO_SHORT.
  if (min_ticks == 0) return TaskBlockDurationCheck::THRESHOLD_INVALID;
  return end_ticks > start_ticks && end_ticks - start_ticks >= min_ticks
             ? TaskBlockDurationCheck::ELIGIBLE
             : TaskBlockDurationCheck::TOO_SHORT;
}

bool recoverAbandonedTaskBlock(ProfiledThread* current,
                               WallClockBlockTracker* tracker,
                               ThreadFilter::SlotID current_slot) {
  u64 abandoned = current->abandonTaskBlock();
  if (abandoned == 0) return false;
  Counters::increment(TASK_BLOCK_RECOVERED_ABANDONED);
  ThreadFilter::SlotID slot_id = -1;
  u64 generation = 0;
  if (WallClockBlockTracker::decodeBlockRunToken(abandoned, slot_id, generation) &&
      slot_id == current_slot) {
    tracker->exitBlockedRun(slot_id, generation);
  }
  return true;
}

u64 enterOwnedBlockRun(ProfiledThread* current, ThreadFilter::SlotID slot_id,
                       OSThreadState state, BlockRunOwner owner
                       TASK_BLOCK_DIAGNOSTIC_ONLY(, TaskBlockDiagnosticRecord* diagnostic)) {
  Profiler* profiler = Profiler::instance();
  ThreadFilter* registry = profiler->threadFilter();
  WallClockBlockTracker* tracker = profiler->blockTracker();
  WallClockBlockTracker::BlockState* slot = tracker->slotForId(slot_id);
  if (slot == nullptr) return 0;

  bool fallback_enabled = slot->pauseUnownedBlockedFallback();
  if (fallback_enabled &&
      slot->unowned_blocked_pending_weight.load(std::memory_order_acquire) != 0) {
    // Signal handlers normally own this write path. A producer needs the
    // same stop/dump exclusion before replaying a cached trace into JFR.
    TaskBlockActivity activity;
    if (!activity.active() || !registry->unfilteredWallTrackingActive() ||
        registry->activeSlotForId(slot_id, current->tid()) == nullptr) {
      slot->resumeUnownedBlockedFallback();
      return 0;
    }
    CriticalSection cs(current);
    // The stripe-held writer retains the original context and epoch segments.
    // Admission must not erase pending provenance when a write cannot commit.
    if (!profiler->recordUnownedBlockedTail(current->tid(), slot_id)) {
      slot->resumeUnownedBlockedFallback();
      return 0;
    }
  }

  u64 token = tracker->enterBlockedRun(registry, slot_id, state, owner TASK_BLOCK_DIAGNOSTIC_ONLY(, diagnostic));
  if (token == 0 && fallback_enabled) slot->resumeUnownedBlockedFallback();
  return token;
}

#if defined(DEBUG) || defined(UNIT_TEST)
static TaskBlockDiagnosticRecord taskBlockExitIdentity(ProfiledThread* current, ThreadFilter* registry, u64 block_token, u64 blocker) {
  TaskBlockDiagnosticRecord diagnostic = current->taskBlockDiagnosticOrigin();
  if (diagnostic.words[TaskBlockDiagnosticRecord::TOKEN] != block_token) {
    diagnostic.words[TaskBlockDiagnosticRecord::ORIGIN_EPOCH] = 0;
    diagnostic.words[TaskBlockDiagnosticRecord::LIFECYCLE] = 0;
    diagnostic.words[TaskBlockDiagnosticRecord::OWNER] = 0;
    diagnostic.words[TaskBlockDiagnosticRecord::STATE] = 0;
    diagnostic.words[TaskBlockDiagnosticRecord::START] = 0;
    diagnostic.words[TaskBlockDiagnosticRecord::VALID] &= ~(TaskBlockDiagnosticRecord::HAS_ORIGIN | TaskBlockDiagnosticRecord::HAS_IDENTITY);
  }
  diagnostic.words[TaskBlockDiagnosticRecord::TID] = current->tid();
  diagnostic.words[TaskBlockDiagnosticRecord::TOKEN] = block_token;
  diagnostic.words[TaskBlockDiagnosticRecord::BLOCKER] = blocker;
  diagnostic.words[TaskBlockDiagnosticRecord::CURRENT_EPOCH] = registry->recordingEpoch();
  diagnostic.words[TaskBlockDiagnosticRecord::CURRENT_SLOT] = static_cast<u64>(current->filterSlotId());
  auto* slot = registry->slotForId(current->filterSlotId());
  if (slot != nullptr) {
    diagnostic.words[TaskBlockDiagnosticRecord::SLOT_EPOCH] = slot->recordingEpoch();
    diagnostic.words[TaskBlockDiagnosticRecord::OBSERVED_LIFECYCLE] = slot->lifecycleGeneration();
    diagnostic.words[TaskBlockDiagnosticRecord::VALID] |= TaskBlockDiagnosticRecord::HAS_SLOT;
  }
  return diagnostic;
}
#endif

static std::atomic<int> g_exit_start_depth[kExitStackKinds] = {{1}, {1}};
static std::atomic<jmethodID> g_exit_anchors[kExitStackKinds][StackStart::kMaxAnchors] = {};

int exitStartDepth(ExitStackKind kind) {
  return g_exit_start_depth[static_cast<int>(kind)].load(std::memory_order_acquire);
}

// The depth is published last (release) and read first (acquire), so a reader that sees a
// calibrated depth also sees its anchors. A depth without anchors is not trusted: it reads as 1.
StackStart exitStackStart(ExitStackKind kind) {
  int i = static_cast<int>(kind);
  int depth = g_exit_start_depth[i].load(std::memory_order_acquire);
  StackStart start(1);
  for (int a = 0; a < StackStart::kMaxAnchors; a++) {
    start.anchors[a] = g_exit_anchors[i][a].load(std::memory_order_relaxed);
  }
  if (start.anchored()) start.depth = depth;
  return start;
}

int exitMarkerDepth(const char* const* method_names, int count) {
  for (int i = 2; i < count; i++) {
    if (method_names[i] != nullptr && strcmp(method_names[i], kExitStackMarker) == 0) {
      return i;
    }
  }
  return -1;
}

// Probes run on application threads; the lock keeps a concurrent same-depth probe from
// clearing an anchor the other one just stored. Readers stay lock-free.
static Mutex g_exit_calibration_mutex;

bool setExitStartDepth(ExitStackKind kind, int depth, jmethodID anchor) {
  if (depth < 2) return false;
  MutexLocker calibrating(g_exit_calibration_mutex);
  int i = static_cast<int>(kind);
  std::atomic<jmethodID>* anchors = g_exit_anchors[i];
  bool new_depth = depth != g_exit_start_depth[i].load(std::memory_order_relaxed);
  if (new_depth) {
    // Readers see depth 1 while the anchors of the old depth are replaced.
    g_exit_start_depth[i].store(1, std::memory_order_release);
    for (int a = 0; a < StackStart::kMaxAnchors; a++) anchors[a].store(nullptr, std::memory_order_relaxed);
  }
  // Probes through other entries of the same chain share the depth and add their anchor.
  bool stored = anchor == nullptr;
  for (int a = 0; !stored && a < StackStart::kMaxAnchors; a++) {
    jmethodID expected = nullptr;
    stored = anchors[a].compare_exchange_strong(expected, anchor, std::memory_order_relaxed) ||
             expected == anchor;
  }
  // A full list drops the extra anchor: its exits then retry at depth 1.
  if (!stored) Counters::increment(TASK_BLOCK_EXIT_ANCHOR_OVERFLOW);
  if (new_depth) g_exit_start_depth[i].store(depth, std::memory_order_release);
  return true;
}

bool calibrateExitStartDepth(jvmtiEnv* jvmti, ExitStackKind kind) {
  static const int kMaxProbeFrames = 64;
  jvmtiFrameInfo frames[kMaxProbeFrames];
  char* names[kMaxProbeFrames] = {};
  jint count = 0;
  if (jvmti->GetStackTrace(nullptr, 0, kMaxProbeFrames, frames, &count) != JVMTI_ERROR_NONE) {
    return false;
  }
  for (int i = 0; i < count; i++) {
    if (jvmti->GetMethodName(frames[i].method, &names[i], nullptr, nullptr) != JVMTI_ERROR_NONE) {
      names[i] = nullptr;
    }
  }
  int depth = exitMarkerDepth(names, count);
  for (int i = 0; i < count; i++) {
    if (names[i] != nullptr) jvmti->Deallocate(reinterpret_cast<unsigned char*>(names[i]));
  }
  // The frame below the marker is the innermost one the probe shares with real exits.
  return depth >= 0 && setExitStartDepth(kind, depth, frames[depth - 1].method);
}

void resetExitStartDepthsForTest() {
  MutexLocker calibrating(g_exit_calibration_mutex);
  for (int i = 0; i < kExitStackKinds; i++) {
    g_exit_start_depth[i].store(1, std::memory_order_release);
    for (int a = 0; a < StackStart::kMaxAnchors; a++) {
      g_exit_anchors[i][a].store(nullptr, std::memory_order_relaxed);
    }
  }
}

bool recordTaskBlockAtExit(ProfiledThread* current, ThreadFilter* thread_filter,
                           WallClockBlockTracker* tracker, jthread thread,
                           StackStart start_depth, u64 block_token, u64 blocker,
                           u64 unblocking_span_id) {
#if defined(DEBUG) || defined(UNIT_TEST)
  TaskBlockDiagnosticRecord diagnostic{};
  TaskBlockDiagnosticRecord* diagnostic_ptr = &diagnostic;
  diagnostic = taskBlockExitIdentity(current, thread_filter, block_token, blocker);
#endif
  TASK_BLOCK_DIAGNOSTIC(EXIT_CALLED, diagnostic_ptr, 0);
  u64 start_ticks = 0;
  Context context{};
  if (!current->taskBlockExit(block_token, start_ticks, context)) {
#if defined(DEBUG) || defined(UNIT_TEST)
    if (block_token == 0) {
      TASK_BLOCK_DIAGNOSTIC(EXIT_ZERO_TOKEN, diagnostic_ptr, 0);
    } else {
      TASK_BLOCK_DIAGNOSTIC(EXIT_TLS_TOKEN_MISMATCH, diagnostic_ptr, current->taskBlockTokenForDiagnostic());
    }
#endif
    return false;
  }
  TASK_BLOCK_DIAGNOSTIC(EXIT_TLS_EXTRACTED, diagnostic_ptr, start_ticks);

  return finishTaskBlockAtExit(
      current, thread_filter, tracker, thread, start_depth, block_token,
      start_ticks, context, blocker, unblocking_span_id);
}

bool finishTaskBlockAtExit(ProfiledThread* current,
                           ThreadFilter* thread_filter,
                           WallClockBlockTracker* tracker, jthread thread,
                           StackStart start_depth, u64 block_token, u64 start_ticks,
                           const Context& context, u64 blocker,
                           u64 unblocking_span_id, u64 end_ticks) {
  if (end_ticks == 0) end_ticks = TSC::ticks();
  Profiler* profiler = Profiler::instance();
#if defined(DEBUG) || defined(UNIT_TEST)
  TaskBlockDiagnosticRecord diagnostic{};
  TaskBlockDiagnosticRecord* diagnostic_ptr = &diagnostic;
  diagnostic = taskBlockExitIdentity(current, thread_filter, block_token, blocker);
  diagnostic.words[TaskBlockDiagnosticRecord::START] = start_ticks;
  diagnostic.words[TaskBlockDiagnosticRecord::END] = end_ticks;
  diagnostic.words[TaskBlockDiagnosticRecord::BLOCKER] = blocker;
  diagnostic.words[TaskBlockDiagnosticRecord::CURRENT_EPOCH] = thread_filter->recordingEpoch();
#endif
  TASK_BLOCK_DIAGNOSTIC(EXIT_VALIDATION_BEGIN, diagnostic_ptr, 0);
  TaskBlockActivity activity(false TASK_BLOCK_DIAGNOSTIC_ONLY(, diagnostic_ptr));
  bool recording_enabled = profiler->taskBlockEnabled();

  ThreadFilter::SlotID slot_id = WallClockBlockTracker::tokenSlotId(block_token);
  u64 generation = WallClockBlockTracker::tokenGeneration(block_token);
  // A stopped registry still owns its native identities. End that cached run
  // without allocating; active recordings instead revalidate owner projection.
  ThreadFilter::SlotID current_slot = thread_filter->ensureOwnerSlot(*current);
  if (current_slot < 0 && !thread_filter->registryActive()) {
    auto* identity = thread_filter->slotForId(current->filterSlotId());
    if (identity != nullptr && identity->nativeTid() == current->tid()) {
      current_slot = current->filterSlotId();
      TASK_BLOCK_DIAGNOSTIC(EXIT_CACHED_SLOT_FALLBACK, diagnostic_ptr, current_slot);
    }
  }
#if defined(DEBUG) || defined(UNIT_TEST)
  diagnostic.words[TaskBlockDiagnosticRecord::CURRENT_EPOCH] = thread_filter->recordingEpoch();
  diagnostic.words[TaskBlockDiagnosticRecord::CURRENT_SLOT] = static_cast<u64>(current_slot);
  auto* identity_slot = thread_filter->slotForId(current_slot);
  if (identity_slot != nullptr) {
    diagnostic.words[TaskBlockDiagnosticRecord::SLOT_EPOCH] = identity_slot->recordingEpoch();
    diagnostic.words[TaskBlockDiagnosticRecord::OBSERVED_LIFECYCLE] = identity_slot->lifecycleGeneration();
    diagnostic.words[TaskBlockDiagnosticRecord::VALID] |= TaskBlockDiagnosticRecord::HAS_SLOT;
  }
  if (current_slot < 0) {
    TASK_BLOCK_DIAGNOSTIC(OWNER_SLOT_UNAVAILABLE, diagnostic_ptr, 0);
  } else if (current_slot != slot_id) {
    TASK_BLOCK_DIAGNOSTIC(OWNER_SLOT_MISMATCH, diagnostic_ptr, slot_id);
  }
#endif
  BlockRunSnapshot snapshot;
  bool exited = current_slot == slot_id &&
      tracker->snapshotAndExitBlockedRun(thread_filter, slot_id, generation,
                                         &snapshot TASK_BLOCK_DIAGNOSTIC_ONLY(, diagnostic_ptr));
#ifdef UNIT_TEST
  Profiler::runTaskBlockActivityHookForTest(
      Profiler::TaskBlockActivityStage::AFTER_EXIT);
#endif

  if (!activity.active()) {
    // tryEnterTaskBlockActivity() already counted the admission rejection.
    TASK_BLOCK_DIAGNOSTIC(EXIT_ACTIVITY_REJECTED, diagnostic_ptr, 0);
    return false;
  }
  if (!recording_enabled) {
    TASK_BLOCK_DIAGNOSTIC(EXIT_RECORDING_DISABLED, diagnostic_ptr, 0);
    return false;
  }
  if (!exited) {
    TASK_BLOCK_DIAGNOSTIC(EXIT_VALIDATION_REJECTED, diagnostic_ptr, 0);
    return false;
  }
  if (!snapshot.context_eligible) {
    TASK_BLOCK_DIAGNOSTIC(EXIT_CONTEXT_WINDOW_INELIGIBLE, diagnostic_ptr, 0);
    Counters::increment(TASK_BLOCK_SKIPPED_CONTEXT_WINDOW);
    return false;
  }

  // The entry context was untraced; a span activated since then would put traced time in the interval.
  u64 exit_span_id = 0, exit_root_span_id = 0;
  if (ContextApi::get(exit_span_id, exit_root_span_id) && exit_span_id != 0) {
    TASK_BLOCK_DIAGNOSTIC(REJECT_TRACE_CONTEXT, diagnostic_ptr, exit_span_id);
    Counters::increment(TASK_BLOCK_SKIPPED_TRACE_CONTEXT);
    return false;
  }

  TASK_BLOCK_DIAGNOSTIC(EXIT_ELIGIBLE, diagnostic_ptr, 0);
  return recordTaskBlockIfEligible(
      current->tid(), thread, start_depth, start_ticks, end_ticks, context,
      blocker, unblocking_span_id, snapshot.active_state, true TASK_BLOCK_DIAGNOSTIC_ONLY(, diagnostic_ptr));
}

#ifdef UNIT_TEST
static u64 g_monitor_ticks_for_test = 0;

void setMonitorTaskBlockTicksForTest(u64 ticks) {
  g_monitor_ticks_for_test = ticks;
}
#endif

static inline u64 monitorTicks() {
#ifdef UNIT_TEST
  if (g_monitor_ticks_for_test != 0) return g_monitor_ticks_for_test;
#endif
  return TSC::ticks();
}

static u64 monitorBlockerHash(jvmtiEnv *jvmti, jobject object) {
  if (object == NULL) return 0;
  jint hash = 0;
  if (jvmti->GetObjectHashCode(object, &hash) != JVMTI_ERROR_NONE) return 0;
  return static_cast<u64>(static_cast<uint32_t>(hash));
}

// Entry takes no jvmtiEnv: monitorBlockExit resolves the blocker hash after filtering.
// GetObjectHashCode mutates HotSpot's object mark word, so short intervals avoid it.
static void monitorBlockEnter(JNIEnv *jni, jthread thread,
                              OSThreadState state) {
  Profiler *profiler = Profiler::instance();
  if (!profiler->taskBlockEnabled() ||
      !profiler->nativeMonitorTaskBlockEnabled()) {
    return;
  }
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr || !JVMSupport::isPlatformThread(jni, thread)) return;
  Context context = ContextApi::snapshot();
  if (context.spanId != 0) {
    Counters::increment(TASK_BLOCK_SKIPPED_TRACE_CONTEXT);
    return;
  }

  ThreadFilter *tf = profiler->threadFilter();
  ThreadFilter::SlotID slot_id = tf->ensureOwnerSlot(*current);
  if (!tf->unfilteredWallTrackingActive() || slot_id < 0) return;
  current->refreshBlockState(tf->slotForId(slot_id)->recordingEpoch());
  if (!current->monitorEnter(monitorTicks(), context, /*blocker=*/0, state)) {
    // No slots means the allocation just failed and was counted; retrying would count it twice.
    if (!current->hasBlockSlots()) return;
    u64 token = current->monitorBlockToken();
    bool current_owner = false;
    if (token != 0) {
      ThreadFilter::SlotID slot_id = WallClockBlockTracker::tokenSlotId(token);
      ThreadFilter::Slot *slot = current->filterSlotId() == slot_id
          ? tf->activeSlotForId(slot_id, current->tid())
          : nullptr;
      if (slot != nullptr) {
        WallClockBlockTracker::BlockState *block_state = profiler->blockTracker()->slotForId(slot_id);
        current_owner = block_state != nullptr &&
            block_state->activeBlockState() != OSThreadState::UNKNOWN &&
            block_state->activeBlockOwner() == BlockRunOwner::JVMTI &&
            block_state->blockGeneration() == WallClockBlockTracker::tokenGeneration(token);
      }
    }
    if (current_owner) {
      return;
    }
    current->clearMonitorBlock();
    if (!current->monitorEnter(monitorTicks(), context, /*blocker=*/0, state)) {
      return;
    }
  }

  u64 token = enterOwnedBlockRun(current, slot_id, state, BlockRunOwner::JVMTI);
  if (token == 0) {
    ThreadFilter::Slot *slot = tf->slotForId(slot_id);
    if (slot != nullptr && slot->inContextWindow()) {
      Counters::increment(TASK_BLOCK_SKIPPED_CONTEXT_WINDOW);
    }
    current->clearMonitorBlock();
    return;
  }
  current->setMonitorBlockToken(token);
}

static void monitorBlockExit(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread,
                             jobject object, OSThreadState state) {
  Profiler *profiler = Profiler::instance();
  ProfiledThread *current = ProfiledThread::current();
  if (current == nullptr) return;
  if (!JVMSupport::isPlatformThread(jni, thread)) return;

  u64 start_ticks = 0;
  Context context{};
  // The entry side no longer records a blocker; it is resolved lazily below.
  u64 blocker = 0;
  u64 token = 0;
  if (!current->monitorExit(state, start_ticks, context, blocker, token) ||
      token == 0) {
    return;
  }

  // Filter before GetObjectHashCode can mutate the object's mark word.
  // Share end_ticks with taskBlockPassesBasicEligibility to avoid boundary drift.
  u64 end_ticks = monitorTicks();
  if (profiler->taskBlockEnabled() && profiler->nativeMonitorTaskBlockEnabled() &&
      context.spanId == 0 &&
      checkTaskBlockDuration(start_ticks, end_ticks) == TaskBlockDurationCheck::ELIGIBLE) {
    blocker = monitorBlockerHash(jvmti, object);
  }

  finishTaskBlockAtExit(current, profiler->threadFilter(),
                        profiler->blockTracker(), thread, 0, token,
                        start_ticks, context, blocker, 0, end_ticks);
}

void JNICALL MonitorContendedEnter(jvmtiEnv *jvmti, JNIEnv *jni,
                                   jthread thread, jobject object) {
  monitorBlockEnter(jni, thread, OSThreadState::MONITOR_WAIT);
}

void JNICALL MonitorContendedEntered(jvmtiEnv *jvmti, JNIEnv *jni,
                                     jthread thread, jobject object) {
  monitorBlockExit(jvmti, jni, thread, object, OSThreadState::MONITOR_WAIT);
}

void JNICALL MonitorWait(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread,
                         jobject object, jlong timeout) {
  if (!VM::monitorWaitEventsDelegated()) {
    monitorBlockEnter(jni, thread, OSThreadState::OBJECT_WAIT);
  }
}

void JNICALL MonitorWaited(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread,
                           jobject object, jboolean timed_out) {
  if (!VM::monitorWaitEventsDelegated()) {
    monitorBlockExit(jvmti, jni, thread, object, OSThreadState::OBJECT_WAIT);
  }
}

bool setNativeMonitorTaskBlockEventsEnabled(bool enabled) {
  if (enabled) {
    return VM::nativeMonitorEventsAvailable() &&
        VM::setNativeMonitorEventsEnabled(true);
  }
  VM::setNativeMonitorEventsEnabled(false);
  return false;
}
