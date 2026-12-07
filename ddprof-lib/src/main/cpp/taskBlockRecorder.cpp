/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "taskBlockRecorder.h"

#include "activeRootTable.h"
#include "context_api.h"
#include "jvmSupport.h"
#include "mutex.h"
#include "signalSafety.h"
#include "threadLocalData.inline.h"
#include "tsc.h"

#include <atomic>
#include <cstdint>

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

bool recordTaskBlockAtExit(ProfiledThread* current, ThreadFilter* thread_filter,
                           WallClockBlockTracker* tracker, jthread thread,
                           int start_depth, u64 block_token, u64 blocker,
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
                           int start_depth, u64 block_token, u64 start_ticks,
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

  TASK_BLOCK_DIAGNOSTIC(EXIT_ELIGIBLE, diagnostic_ptr, 0);
  return recordTaskBlockIfEligible(
      current->tid(), thread, start_depth, start_ticks, end_ticks, context,
      blocker, unblocking_span_id, snapshot.active_state, true, nullptr, nullptr
      TASK_BLOCK_DIAGNOSTIC_ONLY(, diagnostic_ptr));
}

// The caller measured elapsed_nanos with System.nanoTime(); only the duration crosses clocks.
// Saturates: a frequency above 1 GHz can push the product past 64 bits.
static u64 nanosToTicks(u64 nanos) {
  unsigned __int128 ticks =
      static_cast<unsigned __int128>(nanos) * taskBlockTscFrequency() / NANOTIME_FREQ;
  return ticks > UINT64_MAX ? UINT64_MAX : static_cast<u64>(ticks);
}

bool recordVirtualParkExit(int tid, jthread thread, const VirtualThreadIdentity& identity,
                           u64 elapsed_nanos, u64 blocker, u64 unblocking_span_id,
                           u64 end_ticks) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  Profiler* profiler = Profiler::instance();
  // Held through the record, so stop() cannot finish and a later start() cannot move the
  // start tick between the check below and the write.
  TaskBlockActivity activity;
  if (!activity.active() || !profiler->taskBlockEnabled()) return false;
  if (end_ticks == 0) end_ticks = TSC::ticks();
  u64 recording_start = profiler->taskBlockStartTicks();
  u64 elapsed_ticks = nanosToTicks(elapsed_nanos);
  if (end_ticks < recording_start || end_ticks - recording_start < elapsed_ticks) {
    Counters::increment(TASK_BLOCK_VIRTUAL_SKIPPED_BEFORE_RECORDING);
    return false;
  }
  // The carrier's TLS context belongs to this virtual thread while it is mounted.
  Context context = ContextApi::snapshot();
  // start_depth 1 skips the native hook frame, as the platform park exit does.
  return recordTaskBlockIfEligible(tid, thread, 1, end_ticks - elapsed_ticks, end_ticks, context,
                                   blocker, unblocking_span_id, OSThreadState::CONDVAR_WAIT,
                                   true, &identity);
}

bool recordTracedTaskBlock(int tid, jthread thread, const VirtualThreadIdentity* identity,
                           OSThreadState state, u64 elapsed_nanos, u64 blocker,
                           u64 unblocking_span_id, u32 blocked_task_id, u32 unblocking_task_id) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  if (!ActiveRootTable::enabled()) return false;
  Profiler* profiler = Profiler::instance();
  // Held through the record, so stop() cannot finish between the start check and the write.
  TaskBlockActivity activity;
  if (!activity.active()) return false;
  u64 end_ticks = TSC::ticks();
  u64 recording_start = profiler->taskBlockStartTicks();
  u64 elapsed_ticks = nanosToTicks(elapsed_nanos);
  if (end_ticks < recording_start || end_ticks - recording_start < elapsed_ticks) {
    if (identity != nullptr) Counters::increment(TASK_BLOCK_VIRTUAL_SKIPPED_BEFORE_RECORDING);
    return false;
  }
  Context context = ContextApi::snapshot();
  // An untraced wait belongs to the owned-block producers: recording it here would repeat it.
  if (context.spanId == 0) return false;
  TaskBlockCpaLinks links{blocked_task_id, unblocking_task_id};
  // start_depth 1 skips the native hook frame, as the platform park exit does.
  return recordTaskBlockIfEligible(tid, thread, 1, end_ticks - elapsed_ticks, end_ticks, context,
                                   blocker, unblocking_span_id, state, true, identity, &links);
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

static Mutex g_cpa_admission_lock;
static jclass g_cpa_admission_class = nullptr;
static jmethodID g_cpa_admit = nullptr;
static jmethodID g_thread_get_name = nullptr;
static jmethodID g_thread_get_id = nullptr;
// Released after the four handles above are set; they are never cleared.
static std::atomic<bool> g_cpa_admission_ready{false};

#ifdef UNIT_TEST
static std::atomic<CpaWaitAdmissionForTest> g_cpa_admission_for_test{nullptr};

void setCpaWaitAdmissionForTest(CpaWaitAdmissionForTest admission) {
  g_cpa_admission_for_test.store(admission, std::memory_order_release);
}
#endif

bool resolveCpaWaitAdmission(JNIEnv *env, jclass profiler_class) {
  MutexLocker ml(g_cpa_admission_lock);
  if (g_cpa_admission_ready.load(std::memory_order_acquire)) return true;
  // Each lookup runs only after the previous one succeeded: a failed one leaves an exception pending.
  jmethodID admit = env->GetStaticMethodID(profiler_class, "admitCpaWait", "(I)Z");
  jclass thread_class = admit == nullptr ? nullptr : env->FindClass("java/lang/Thread");
  jmethodID get_name = thread_class == nullptr
      ? nullptr : env->GetMethodID(thread_class, "getName", "()Ljava/lang/String;");
  jmethodID get_id = get_name == nullptr ? nullptr : env->GetMethodID(thread_class, "getId", "()J");
  jclass global = get_id == nullptr ? nullptr : static_cast<jclass>(env->NewGlobalRef(profiler_class));
  if (thread_class != nullptr) env->DeleteLocalRef(thread_class);
  if (env->ExceptionCheck()) env->ExceptionClear();
  if (global == nullptr) return false;
  g_cpa_admission_class = global;
  g_cpa_admit = admit;
  g_thread_get_name = get_name;
  g_thread_get_id = get_id;
  g_cpa_admission_ready.store(true, std::memory_order_release);
  return true;
}

// Marks the thread as running admission Java: a monitor event that Java raises is not the task's wait.
class CpaWaitAdmissionScope {
  ProfiledThread *_current;

 public:
  explicit CpaWaitAdmissionScope(ProfiledThread *current) : _current(current) {
    _current->setInCpaWaitAdmission(true);
  }
  ~CpaWaitAdmissionScope() { _current->setInCpaWaitAdmission(false); }
  CpaWaitAdmissionScope(const CpaWaitAdmissionScope &) = delete;
  CpaWaitAdmissionScope &operator=(const CpaWaitAdmissionScope &) = delete;
};

// Asks the tracer, on the waiting thread, whether task_id still runs there and its trace budget
// has a slot for the wait. Never called with a pending exception, which the call would clear.
static bool admitCpaWait(JNIEnv *jni, ProfiledThread *current, u32 task_id) {
  CpaWaitAdmissionScope scope(current);
#ifdef UNIT_TEST
  CpaWaitAdmissionForTest admission = g_cpa_admission_for_test.load(std::memory_order_acquire);
  if (admission != nullptr) return admission(task_id);
#endif
  if (!g_cpa_admission_ready.load(std::memory_order_acquire) || jni->ExceptionCheck()) return false;
  jboolean admitted = jni->CallStaticBooleanMethod(g_cpa_admission_class, g_cpa_admit,
                                                   static_cast<jint>(task_id));
  if (jni->ExceptionCheck()) {
    jni->ExceptionClear();
    return false;
  }
  return admitted != JNI_FALSE;
}

// Names a virtual thread's wait after the virtual thread, not its carrier.
static bool loadVirtualIdentity(JNIEnv *jni, ProfiledThread *current, jthread thread,
                                VirtualThreadName &name, VirtualThreadIdentity &identity) {
  if (!g_cpa_admission_ready.load(std::memory_order_acquire)) return false;
  CpaWaitAdmissionScope scope(current);
  jlong java_id = jni->CallLongMethod(thread, g_thread_get_id);
  jstring java_name = jni->ExceptionCheck()
      ? nullptr : static_cast<jstring>(jni->CallObjectMethod(thread, g_thread_get_name));
  bool loaded = !jni->ExceptionCheck() && name.load(jni, java_name);
  if (jni->ExceptionCheck()) jni->ExceptionClear();
  if (java_name != nullptr) jni->DeleteLocalRef(java_name);
  if (loaded) identity = name.identity(java_id);
  return loaded;
}

// Arms a CPA wait: a monitor wait of the thread's sampled CPA task inside a trace context, which the
// owned producer skips. Unlike it, needs no wall precheck or thread filter, and admits virtual
// threads. False leaves the callback to the owned producer.
static bool cpaWaitEnter(ProfiledThread *current, OSThreadState state) {
  u32 task_id = current->cpaTaskId();
  u64 span_id = 0;
  u64 root_span_id = 0;
  if (task_id == 0 || !ContextApi::get(span_id, root_span_id) || span_id == 0) return false;
  if (current->inCpaWaitAdmission()) return true;
  // Contention to re-enter the monitor after Object.wait belongs to the wait interval.
  if (state == OSThreadState::MONITOR_WAIT &&
      current->cpaWaitState() == OSThreadState::OBJECT_WAIT) {
    return true;
  }
  current->cpaWaitEnter(monitorTicks(), task_id, state);
  return true;
}

// Ends the CPA wait in `state` and records it as a traced TaskBlock when it lasted 1 ms, started in
// this recording and the tracer admits it. False when no CPA wait in `state` is pending.
static bool cpaWaitExit(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread, jobject object,
                        OSThreadState state) {
  ProfiledThread *current = ProfiledThread::current();
  u64 start_ticks = 0;
  u32 task_id = 0;
  if (current == nullptr || !current->cpaWaitExit(state, start_ticks, task_id)) return false;
  u64 end_ticks = monitorTicks();
  Profiler *profiler = Profiler::instance();
  if (!profiler->cpaMonitorWaitsEnabled() ||
      checkTaskBlockDuration(start_ticks, end_ticks) != TaskBlockDurationCheck::ELIGIBLE) {
    return true;
  }
  // Off HotSpot at JNI >= 19 a virtual thread cannot be told apart: record nothing.
  bool platform = JVMSupport::isPlatformThread(jni, thread);
  if (!platform && !VM::isHotspot()) return true;
  if (!admitCpaWait(jni, current, task_id)) {
    Counters::increment(TASK_BLOCK_CPA_WAIT_REFUSED);
    return true;
  }
  VirtualThreadName name;
  VirtualThreadIdentity identity{};
  if (!platform && !loadVirtualIdentity(jni, current, thread, name, identity)) return true;
  // Held through the record, so stop() cannot finish between the start check and the write.
  TaskBlockActivity activity;
  if (!activity.active() || start_ticks < profiler->taskBlockStartTicks()) return true;
  TaskBlockCpaLinks links{task_id, 0};
  recordTaskBlockIfEligible(current->tid(), thread, 0, start_ticks, end_ticks,
                            ContextApi::snapshot(), monitorBlockerHash(jvmti, object), 0, state,
                            true, platform ? nullptr : &identity, &links);
  return true;
}

// Entry takes no jvmtiEnv: monitorBlockExit resolves the blocker hash after filtering.
// GetObjectHashCode mutates HotSpot's object mark word, so short intervals avoid it.
static void monitorBlockEnter(JNIEnv *jni, jthread thread,
                              OSThreadState state) {
  Profiler *profiler = Profiler::instance();
  if (profiler->cpaMonitorWaitsEnabled()) {
    // current(), not initCurrentThreadSignalSafe(): a thread with a CPA task already has one.
    ProfiledThread *existing = ProfiledThread::current();
    if (existing != nullptr && cpaWaitEnter(existing, state)) return;
  }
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
  if (cpaWaitExit(jvmti, jni, thread, object, state)) return;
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
