/*
 * Copyright The async-profiler authors
 * Copyright 2024, 2026 Datadog, Inc
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cassert>
#include <climits>
#include "profiler.h"
#include "signalSafety.h"
#include "asyncSampleMutex.h"
#include "mallocTracer.h"
#include "nativeSocketSampler.h"
#include "nativeSocketInterposer.h"
#include "context.h"
#include "guards.h"
#include "common.h"
#include "counters.h"
#include "context_api.h"
#include "nativeMem.h"
#include "ctimer.h"
#include "signalInflight.h"
#include "dwarf.h"
#include "faultInjection.h"
#include "flightRecorder.h"
#include "itimer.h"
#include "hotspot/vmStructs.inline.h"
#include "hotspot/hotspotSupport.h"
#include "j9/j9Support.h"
#include "j9/j9WallClock.h"
#include "jniHelper.h"
#include "jvmSupport.h"
#include "jvmSupport.inline.h"
#include "jvmThread.h"
#include "libraryPatcher.h"
#include "objectSampler.h"
#include "os.h"
#include "perfEvents.h"
#include "referenceChains.h"
#include "safeAccess.h"
#include "samplerPerf.h"
#include "stackFrame.h"
#include "stackWalker.h"
#include "stackWalker.inline.h"
#include "symbols.h"
#include "taskBlockRecorder.h"
#include "taskBlockSegments.h"
#include "threadLocalData.inline.h"
#include "tsc.h"
#include "utils.h"
#include "wallClock.h"
#include "wallClockCounters.h"
#include "signalSafety.h"
#include "frames.h"
#include "sanityCheck.h"

#include <algorithm>
#include <dlfcn.h>
#include <errno.h>
#include <fstream>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/param.h>
#include <time.h>
#include <unistd.h>

// Budget for waitForHookCalls(). Hook calls do a few syscalls per engine, so
// a full second means a call is stuck (or the in-flight count leaked).
static const long HOOK_CALLS_DRAIN_TIMEOUT_NS = 1000000000L;

// The instance is not deleted on purpose, since profiler structures
// can be still accessed concurrently during VM termination
Profiler *const Profiler::_instance = new Profiler();
long long Profiler::_hook_drain_timeout_ns = HOOK_CALLS_DRAIN_TIMEOUT_NS;
volatile bool Profiler::_signals_initialized = false;
std::atomic<bool> Profiler::_fault_handlers_installed{false};
volatile bool Profiler::_need_JDK_8313796_workaround = true;

static void (*orig_segvHandler)(int signo, siginfo_t *siginfo, void *ucontext);
static void (*orig_busHandler)(int signo, siginfo_t *siginfo, void *ucontext);

static Engine noop_engine;
static MallocTracer malloc_tracer;
static PerfEvents perf_events;
static WallClockASGCT wall_asgct_engine;
static WallClockJvmti wall_jvmti_engine;
static J9WallClock j9_engine;
static ITimer itimer;
static ITimerJvmti itimer_jvmti;
static CTimer ctimer;
static CTimerJvmti ctimer_jvmti;

void Profiler::onThreadStart(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread) {
  // JVMTI callback - outside signal handler
  ProfiledThread* current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr) {
    return;
  }

  current->setJavaThread(true);
  if (thread != nullptr && jvmti != nullptr && jni != nullptr) {
    JVMSupport::isJvmInternalThread(current, jni, thread);
  }
  int tid = current->tid();
  // Context-filtered recordings pre-register Java threads. Unfiltered wall
  // tracking binds lazily in context/block/park hooks, so an idle thread that
  // never uses those hooks does not reserve one of the bounded registry slots.
  // The wall timer only looks up entries; it never allocates them.
  if (_thread_filter.enabled()) {
    int slot_id = _thread_filter.registerThread(tid, current->logicalContextWindowState());
    current->setFilterSlotId(slot_id);
  }
  if (thread != NULL) {
    updateThreadName(jvmti, jni, thread, true);
    if (_reference_chains_active) {
      // Register this thread's live java.lang.Thread object so a leak
      // candidate whose tid belongs to a thread started after recording
      // start still has a _thread_objects entry for
      // walkCandidateThreadLocals() to walk (see referenceChains.h's
      // _thread_objects comment).
      ReferenceChainTracker::instance()->registerThreadObject(jni, tid, thread);
    }
  }

  // Through the same gate and in-flight count as the pthread hook: disabling
  // the JVMTI event in stop() does not wait for callbacks already running.
  registerThread(tid);
}

#ifdef UNIT_TEST
void (*Profiler::threadEndMarkedForTest)() = nullptr;
void (*Profiler::threadNameLookupForTest)() = nullptr;
void (*Profiler::crashHandlerAdmittedForTest)() = nullptr;
#endif

void Profiler::onThreadEnd(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread) {
  // Stop sampler admission before publishing the exit identity: a marked
  // thread's crash-handler faults chain out without SafeAccess/checkFault
  // recovery, so a walk must never fault once the thread is marked. The
  // pre-block window keeps only the pre-registry handler-bootstrap exposure.
  blockProfilingForExit();
  // Thread teardown: no point to initialize TLS if not yet initialized
  ProfiledThread *current = ProfiledThread::current();
  int tid = current != nullptr ? current->tid() : JVMThread::nativeThreadId(jni, thread);
  // The name lookup reads HotSpot structures through SafeAccess, so it
  // finishes before the mark disables fault recovery.
#ifdef UNIT_TEST
  if (threadNameLookupForTest != nullptr) threadNameLookupForTest();
#endif
  if (tid >= 0 && thread != nullptr) {
    updateThreadName(jvmti, jni, thread, false);
  }
  ThreadExitRegistry::markCurrent();
#ifdef UNIT_TEST
  if (threadEndMarkedForTest != nullptr) threadEndMarkedForTest();
#endif
  if (tid < 0) {
    // No ProfiledThread AND can't get tid from JVMTI - nothing we can do
    return;
  }

  if (current != nullptr) {
    // ProfiledThread is alive - do full cleanup and use efficient tid access
    int slot_id = current->filterSlotId();

    if (slot_id >= 0) {
      _thread_filter.unregisterThread(slot_id, tid);
      current->setFilterSlotId(-1);
    } else {
      _thread_filter.unregisterThreadByTid(tid);
    }

    if (_reference_chains_active) {
      // Queue this thread's global ref for deferred deletion so a dead
      // thread's ref doesn't pin the Thread object or anchor a reused tid
      // (see referenceChains.h's _thread_objects/_thread_refs_pending_delete
      // comments).
      ReferenceChainTracker::instance()->unregisterThreadObject(jni, tid);
    }
    // Engine unregistration and TLS release run under the block taken at
    // entry, so a sampling signal cannot observe the partially torn-down
    // thread (PROF-14674).
    unregisterThread(tid);
    LivenessTracker::instance()->releaseThreadLocalState();
    ProfiledThread::release();
    return;
  }

  // ProfiledThread already cleaned up: tid came from JVMTI.
  _thread_filter.unregisterThreadByTid(tid);
  if (_reference_chains_active) {
    ReferenceChainTracker::instance()->unregisterThreadObject(jni, tid);
  }
  unregisterThread(tid);
  LivenessTracker::instance()->releaseThreadLocalState();
}

// Skipped unregistrations: see Profiler::recordSkippedUnregistration().
static const int SKIPPED_UNREGISTRATIONS_CAPACITY = 256;
static std::atomic<int> g_skipped_tids[SKIPPED_UNREGISTRATIONS_CAPACITY];
static std::atomic<int> g_skipped_count;
static std::atomic<int> g_skipped_dropped;

void Profiler::recordSkippedUnregistration(int tid) {
  int index = g_skipped_count.fetch_add(1, std::memory_order_relaxed);
  if (index < SKIPPED_UNREGISTRATIONS_CAPACITY) {
    g_skipped_tids[index].store(tid, std::memory_order_release);
  } else {
    g_skipped_dropped.fetch_add(1, std::memory_order_relaxed);
  }
}

int Profiler::skippedUnregistrationCount() {
  int count = g_skipped_count.load(std::memory_order_acquire);
  return count < SKIPPED_UNREGISTRATIONS_CAPACITY ? count : SKIPPED_UNREGISTRATIONS_CAPACITY;
}

int Profiler::skippedUnregistration(int index) {
  return g_skipped_tids[index].load(std::memory_order_acquire);
}

int Profiler::droppedSkippedUnregistrations() {
  return g_skipped_dropped.load(std::memory_order_relaxed);
}

void Profiler::clearSkippedUnregistrations() {
  // Silent: records left by stop()'s freeze name timers it already deleted.
  // The replay, the only consumer, warns about drops that matter.
  g_skipped_dropped.store(0, std::memory_order_relaxed);
  g_skipped_count.store(0, std::memory_order_relaxed);
}

// Marks a hook call as in flight on its gate's counter. Either the call sees the
// gate closed, or the closer sees the call and waits for it; both sides are
// seq_cst.
class HookCallScope {
public:
  explicit HookCallScope(std::atomic<int> &inflight) : _inflight(inflight) {
    _inflight.fetch_add(1, std::memory_order_seq_cst);
  }
  ~HookCallScope() { _inflight.fetch_sub(1, std::memory_order_release); }
  HookCallScope(const HookCallScope &) = delete;
  HookCallScope &operator=(const HookCallScope &) = delete;

private:
  std::atomic<int> &_inflight;
};

void Profiler::openThreadRegistration() {
  _thread_tables_stable.store(true, std::memory_order_seq_cst);
  _engines_ready.store(true, std::memory_order_seq_cst);
}

bool Profiler::closeThreadRegistration() {
  _engines_ready.store(false, std::memory_order_seq_cst);
  return waitForHookCalls(/*include_unregistration=*/false);
}

bool Profiler::waitForHookCalls(bool include_unregistration) {
  // Hook calls only do a few syscalls per engine, so the wait is short. It is
  // bounded so that a call that never leaves (or a leaked in-flight count)
  // fails the caller instead of wedging it under _state_lock.
  // clock_gettime() rather than OS::nanotime(): see SamplerPerf::primeClock()
  // in start().
  auto inflight = [this, include_unregistration]() {
    int calls = _register_calls_inflight.load(std::memory_order_seq_cst);
    if (include_unregistration) {
      calls += _unregister_calls_inflight.load(std::memory_order_seq_cst);
    }
    return calls;
  };
  if (inflight() == 0) {
    return true;
  }
  long long budget = _hook_drain_timeout_ns;
  struct timespec deadline;
  if (clock_gettime(CLOCK_MONOTONIC, &deadline) != 0) {
    Log::warn("Profiler: clock_gettime(CLOCK_MONOTONIC) failed (errno=%d) "
              "waiting for thread hook calls", errno);
    return false;
  }
  // Division/modulo rather than a single carry: the budget may exceed 2 s.
  long long nsec = (long long)deadline.tv_nsec + budget;
  deadline.tv_sec += (time_t)(nsec / 1000000000LL);
  deadline.tv_nsec = (long)(nsec % 1000000000LL);

  while (inflight() != 0) {
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
      Log::warn("Profiler: clock_gettime(CLOCK_MONOTONIC) failed (errno=%d) "
                "waiting for thread hook calls", errno);
      return false;
    }
    if (now.tv_sec > deadline.tv_sec ||
        (now.tv_sec == deadline.tv_sec && now.tv_nsec >= deadline.tv_nsec)) {
      int remaining = inflight();
      Log::warn("Profiler: timed out after %ldms waiting for %d in-flight "
                "thread hook call(s)", (long)(budget / 1000000LL), remaining);
      return false;
    }
    sched_yield();
  }
  return true;
}

// Cancellation is disabled for the whole hook call: the engine calls reach
// cancellation points, and acting on one there would unwind through
// ~HookCallScope() or leave the in-flight count raised. The restore is a plain
// call, not a guard: glibc acts on a pending request as soon as it is
// re-enabled, and a destructor is implicitly noexcept.
int Profiler::registerThread(int tid) {
  int cancel_state;
  pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &cancel_state);
  int result = registerThreadInEngines(tid);
  pthread_setcancelstate(cancel_state, nullptr);
  return result;
}

void Profiler::unregisterThread(int tid) {
  int cancel_state;
  pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &cancel_state);
  unregisterThreadInEngines(tid);
  pthread_setcancelstate(cancel_state, nullptr);
}

int Profiler::registerThreadInEngines(int tid) {
  // The counter is raised before the gate is read, both seq_cst, so the
  // closing side either sees this call in flight or this call sees the gate
  // closed. A thread created before the gate opens is covered by the CPU
  // engine's start(), which lists threads after opening it.
  HookCallScope scope(_instance->_register_calls_inflight);
  if (!_instance->_engines_ready.load(std::memory_order_seq_cst)) {
    return -1; // not registered, as Engine::registerThread() reports it
  }
  // The gate admits only the CPU engine (see _engines_ready).
  Engine *cpu = __atomic_load_n(&_instance->_cpu_engine, __ATOMIC_ACQUIRE);
  return cpu->registerThread(tid);
}
#ifdef UNIT_TEST
u32 Profiler::exchangeNumContextAttributesForTest(u32 count) {
  assert(count <= DD_TAGS_CAPACITY);
  u32 previous = _num_context_attributes;
  _num_context_attributes = count;
  return previous;
}

static std::atomic<int> g_test_last_unregistered_tid{-1};
static std::atomic<Profiler::TaskBlockRecordOverride>
    g_test_task_block_record_override{nullptr};

int Profiler::lastUnregisteredTidForTest() {
    return g_test_last_unregistered_tid.load(std::memory_order_relaxed);
}
void Profiler::resetUnregisterObservableForTest() {
    g_test_last_unregistered_tid.store(-1, std::memory_order_relaxed);
}

void Profiler::setTaskBlockRecordOverrideForTest(
    TaskBlockRecordOverride override) {
  g_test_task_block_record_override.store(override, std::memory_order_release);
}

static std::atomic<Profiler::TaskBlockActivityHook> g_test_task_block_activity_hook{nullptr};

void Profiler::setTaskBlockActivityHookForTest(TaskBlockActivityHook hook) {
  g_test_task_block_activity_hook.store(hook, std::memory_order_release);
}

void Profiler::runTaskBlockActivityHookForTest(TaskBlockActivityStage stage) {
  TaskBlockActivityHook hook = g_test_task_block_activity_hook.load(std::memory_order_acquire);
  if (hook != nullptr) hook(stage);
}
#endif

void Profiler::unregisterThreadInEngines(int tid) {
  HookCallScope scope(_instance->_unregister_calls_inflight);
  // Closed only inside a ThreadTablesFreeze (see _thread_tables_stable). The
  // engine that owns the freeze replays the tid after it lists the threads.
  if (!_instance->_thread_tables_stable.load(std::memory_order_seq_cst)) {
    recordSkippedUnregistration(tid);
    return;
  }
#ifdef UNIT_TEST
    // In gtest, _cpu_engine/_wall_engine are null (profiler not started).
    // Record the tid so integration tests can verify the call passed the gate
    // without crashing on the null engine dereference.  This bypasses the real
    // engine unregister path, so that path is covered only by JVM-level tests,
    // not by these gtests.  UNIT_TEST is defined solely for the gtest binaries
    // (see GtestTaskBuilder); the shipped library never compiles this branch.
    g_test_last_unregistered_tid.store(tid, std::memory_order_relaxed);
    return;
#endif
  // start() may replace the engine slots concurrently. Either engine is safe
  // to call: unregisterThread() releases only the exiting thread's own slot.
  // A NULL slot is skipped: the persistent hook is normally installed by the
  // first start(), but any Libraries::updateSymbols() ->
  // LibraryPatcher::patch_libraries() after init() may install it earlier.
  Engine *cpu = __atomic_load_n(&_instance->_cpu_engine, __ATOMIC_ACQUIRE);
  Engine *wall = __atomic_load_n(&_instance->_wall_engine, __ATOMIC_ACQUIRE);
  if (cpu != NULL) {
    cpu->unregisterThread(tid);
  }
  if (wall != NULL) {
    wall->unregisterThread(tid);
  }
}

const char *Profiler::asgctError(int code) {
  switch (code) {
  case ticks_no_Java_frame:
  case ticks_unknown_not_Java:
    // Not in Java context at all; this is not an error
    return NULL;
  case ticks_thread_exit:
    // The last Java frame has been popped off, only native frames left
    return NULL;
  case ticks_GC_active:
    return "GC_active";
  case ticks_unknown_Java:
    return "unknown_Java";
  case ticks_not_walkable_Java:
    return "not_walkable_Java";
  case ticks_not_walkable_not_Java:
    return "not_walkable_not_Java";
  case ticks_deopt:
    return "deoptimization";
  case ticks_safepoint:
    return "safepoint";
  case ticks_skipped:
    return "skipped";
  case ticks_unknown_state:
    // Zing sometimes returns it
    return "unknown_state";
  default:
    // Should not happen
    return "unexpected_state";
  }
}

void Profiler::mangle(const char *name, char *buf, size_t size) {
  char *buf_end = buf + size;
  strcpy(buf, "_ZN");
  buf += 3;

  const char *c;
  while ((c = strstr(name, "::")) != NULL && buf + (c - name) + 4 < buf_end) {
    int n = snprintf(buf, buf_end - buf, "%d", (int)(c - name));
    if (n < 0 || n >= buf_end - buf) {
      if (n < 0) {
        Log::debug("Error in snprintf.");
      }
      goto end;
    }
    buf += n;
    memcpy(buf, name, c - name);
    buf += c - name;
    name = c + 2;
  }
  if (buf < buf_end) {
    snprintf(buf, buf_end - buf, "%d%sE*", (int)strlen(name), name);
  }

end:
  buf_end[-1] = '\0';
}

const void *Profiler::resolveSymbol(const char *name) {
  char mangled_name[256];
  if (strstr(name, "::") != NULL) {
    mangle(name, mangled_name, sizeof(mangled_name));
    name = mangled_name;
  }

  size_t len = strlen(name);
  const CodeCacheArray& native_libs = _libs->native_libs();
  int native_lib_count = native_libs.count();
  if (len > 0 && name[len - 1] == '*') {
    for (int i = 0; i < native_lib_count; i++) {
      CodeCache *lib = native_libs[i];
      if (lib != NULL) {
        const void *address = lib->findSymbolByPrefix(name, len - 1);
        if (address != NULL) {
          return address;
        }
      }
    }
  } else {
    for (int i = 0; i < native_lib_count; i++) {
      CodeCache *lib = native_libs[i];
      if (lib != NULL) {
        const void *address = lib->findSymbol(name);
        if (address != NULL) {
          return address;
        }
      }
    }
  }

  return NULL;
}

// For BCI_NATIVE_FRAME, library index is encoded ahead of the symbol name
const char *Profiler::getLibraryName(const char *native_symbol) {
  short lib_index = NativeFunc::libIndex(native_symbol);
  const CodeCacheArray& native_libs = _libs->native_libs();
  if (lib_index >= 0 && lib_index < native_libs.count()) {
    CodeCache *lib = native_libs[lib_index];
    if (lib != NULL) {
      const char *s = lib->name();
      if (s != NULL) {
        const char *p = strrchr(s, '/');
        return p != NULL ? p + 1 : s;
      }
    }
  }
  return NULL;
}

const char *Profiler::findNativeMethod(const void *address) {
  CodeCache *lib = _libs->findLibraryByAddress(address);
  const char *name = NULL;
  if (lib != NULL) {
    lib->binarySearch(address, &name);
  }
  return name;
}

int Profiler::getNativeTrace(void *ucontext, ASGCT_CallFrame *frames,
                             int event_type, int tid, StackContext *java_ctx,
                             bool *truncated, int lock_index) {
  if (_cstack == CSTACK_NO ||
      (event_type == BCI_ALLOC || event_type == BCI_ALLOC_OUTSIDE_TLAB) ||
      (event_type != BCI_CPU && event_type != BCI_WALL &&
       !isHookPrefixedSample(event_type) &&
       _cstack == CSTACK_DEFAULT)) {
    return 0;
  }
  int max_depth = min(_max_stack_depth, MAX_NATIVE_FRAMES);
  const void *callchain[max_depth + 1]; // we can read one frame past when trying to figure out whether the result is truncated
  int native_frames = 0;

  if (event_type == BCI_CPU && _cpu_engine == &perf_events) {
    native_frames +=
        PerfEvents::walkKernel(tid, callchain + native_frames,
                               max_depth - native_frames, java_ctx);
  }
  if (_cstack >= CSTACK_VM) {
    return 0;
  } else if (_cstack == CSTACK_DWARF) {
    native_frames += StackWalker::walkDwarf(ucontext, callchain + native_frames,
                                            max_depth - native_frames,
                                            java_ctx, truncated);
  } else {
    native_frames += StackWalker::walkFP(ucontext, callchain + native_frames,
                                         max_depth - native_frames,
                                         java_ctx, truncated);
  }

  bool skip_hook_prefix = isHookPrefixedSample(event_type);
  return convertNativeTrace(native_frames, callchain, frames, lock_index,
                            skip_hook_prefix);
}

/**
 * Populates an ASGCT_CallFrame with remote symbolication data.
 *
 * Packs pc_offset, mark, and lib_index into the jmethodID field for deferred
 * symbol resolution during JFR serialization. This approach defers expensive
 * symbol lookups to post-processing while still capturing marks needed for
 * correct stack walk termination.
 *
 * The emitted pc_offset is the attribution address (see the convention note
 * on StackWalker in stackWalker.h): every walker already hands over an
 * address inside the call instruction for frames loaded from a return-address
 * slot, and the exact pc otherwise. An off-process symbolizer must therefore
 * not apply its own return-address adjustment.
 *
 * @param frame The ASGCT_CallFrame to populate
 * @param pc The program counter address
 * @param lib The CodeCache library containing build-ID information
 * @param mark The mark value (0 for regular frames, non-zero for JVM internals)
 */
void Profiler::populateRemoteFrame(ASGCT_CallFrame* frame, uintptr_t pc, CodeCache* lib, char mark) {
  uintptr_t pc_offset = pc - (uintptr_t)lib->imageBase();
  uint32_t lib_index = (uint32_t)lib->libIndex();

  unsigned long packed = RemoteFramePacker::pack(pc_offset, mark, lib_index);

  TEST_LOG("populateRemoteFrame: lib=%s, build_id=%s, pc=0x%lx, pc_offset=0x%lx, mark=%d, lib_index=%u, packed=0x%zx",
           lib->name(), lib->buildId(), pc, pc_offset, (int)mark, lib_index, packed);

  frame->bci = BCI_NATIVE_FRAME_REMOTE;
  frame->packed_remote_frame = packed;

  // Track remote symbolication usage
  Counters::increment(REMOTE_SYMBOLICATION_FRAMES);
}

/**
 * Resolve native frame for upstream StackWalker (called from signal handler).
 * Returns resolution decision without writing to ASGCT_CallFrame.
 *
 * For remote symbolication with build-ID:
 * - Does symbol resolution to check marks (O(log n) binarySearch + O(1) mark check)
 * - Packs mark + lib_index + pc_offset into method_id field
 * - Returns is_marked=true if mark indicates termination (MARK_INTERPRETER, etc.)
 *
 * For traditional symbolication:
 * - Does symbol resolution via binarySearch() on the found library
 * - Checks marks after symbol resolution (same O(log n) + O(1) cost)
 * - If no symbol found but PC is in a known library, packs as
 *   BCI_NATIVE_FRAME_REMOTE for library-relative rendering ([lib+0xoffset])
 *
 * Range-based lookups (findLibraryByAddress, binarySearch) key off the
 * attribution address, so a call that is the last instruction of its caller
 * still selects the caller rather than whatever follows it. The emitted
 * pc_offset is derived from that same address, which is what makes every
 * frame in a trace mean the same thing: see the convention note on
 * StackWalker in stackWalker.h.
 */
Profiler::NativeFrameResolution Profiler::resolveNativeFrameForWalkVM(uintptr_t pc, bool pc_is_return_address, int lock_index) {
  const void* lookup_pc = attributionPC((const void*)pc, pc_is_return_address);
  CodeCache* lib = _libs->findLibraryByAddress(lookup_pc);

  if (_remote_symbolication && lib != nullptr && lib->hasBuildId()) {
    // Get symbol name and check mark
    const char *method_name = nullptr;
    lib->binarySearch(lookup_pc, &method_name);
    char mark = (method_name != nullptr) ? NativeFunc::read_mark(method_name) : 0;

    if (mark != 0) {
      return NativeFrameResolution(nullptr, BCI_NATIVE_FRAME, mark);  // Marked - caller dispatches on mark
    }

    // Pack remote symbolication data using utility struct
    uintptr_t pc_offset = (uintptr_t)lookup_pc - (uintptr_t)lib->imageBase();
    uint32_t lib_index = (uint32_t)lib->libIndex();
    unsigned long packed = RemoteFramePacker::pack(pc_offset, mark, lib_index);

    return NativeFrameResolution(packed, BCI_NATIVE_FRAME_REMOTE);
  }

  // Traditional symbol resolution
  const char *method_name = nullptr;
  if (lib != nullptr) {
    lib->binarySearch(lookup_pc, &method_name);
  }
  if (method_name != nullptr) {
    char mark = NativeFunc::read_mark(method_name);
    if (mark != 0) {
      return NativeFrameResolution(nullptr, BCI_NATIVE_FRAME, mark);
    }
  }

  // No symbol but known library: pack for library-relative identification.
  // Reuses BCI_NATIVE_FRAME_REMOTE encoding; resolveMethod() in flightRecorder.cpp
  // distinguishes remote vs local rendering via hasBuildId() && isRemoteSymbolication().
  if (method_name == nullptr && lib != nullptr) {
    uintptr_t pc_offset = (uintptr_t)lookup_pc - (uintptr_t)lib->imageBase();
    uint32_t lib_index = (uint32_t)lib->libIndex();
    unsigned long packed = RemoteFramePacker::pack(pc_offset, 0, lib_index);
    return NativeFrameResolution(packed, BCI_NATIVE_FRAME_REMOTE);
  }

  return NativeFrameResolution(method_name, BCI_NATIVE_FRAME);
}

/**
 * Converts a native callchain to ASGCT_CallFrame array.
 *
 * For libraries with build-IDs, uses remote symbolication (deferred resolution).
 * For libraries without build-IDs, performs traditional symbol resolution.
 *
 * In both cases, performs symbol resolution via binarySearch() to check for
 * marked frames (JVM internals) that should terminate the stack walk.
 */
int Profiler::convertNativeTrace(int native_frames, const void **callchain,
                                 ASGCT_CallFrame *frames, int lock_index,
                                 bool skip_hook_prefix) {
  int depth = 0;
  void* prev_identifier = NULL;  // Can be jmethodID or frame pointer for remote
  // skip_hook_prefix: the walk started inside profiler-internal code (e.g. the
  // malloc/socket hook call chain), not at an interrupted user PC. Discard frames
  // until the hook wrapper's own MARK_JAVA_PROFILER-marked frame is reached, then
  // resume normally from the real caller. Other mark kinds still terminate the
  // scan immediately, same as the non-skipping case.
  bool skipping = skip_hook_prefix;

  for (int i = 0; i < native_frames; i++) {
    uintptr_t pc = (uintptr_t)callchain[i];

    // Try remote symbolication first if enabled
    if (_remote_symbolication) {
      CodeCache* lib = _libs->findLibraryByAddress((void*)pc);
      if (lib != nullptr && lib->hasBuildId()) {
        // Check for marked frames via symbol resolution
        // binarySearch() returns symbol name, then we check mark (O(1))
        const char *method_name = nullptr;
        lib->binarySearch((void*)pc, &method_name);
        char mark = (method_name != nullptr) ? NativeFunc::read_mark(method_name) : 0;

        if (mark != 0) {
          if (skip_hook_prefix && mark == MARK_JAVA_PROFILER) {
            depth = 0;
            skipping = false;
            continue;
          }
          if (skipping) {
            // A non-MARK_JAVA_PROFILER mark terminated the scan before the
            // hook boundary was ever found; the sample has no native stack.
            Counters::increment(NATIVE_TRACE_HOOK_PREFIX_NOT_FOUND);
          }
          // Terminate scan at marked frame
          return depth;
        }
        if (skipping) continue;

        // Populate remote frame inline - no allocation needed!
        // Pass the mark we already retrieved to avoid duplicate binarySearch
        populateRemoteFrame(&frames[depth], pc, lib, mark);

        // Use frame address as identifier for duplicate detection
        void* current_identifier = (void*)&frames[depth];
        if (current_identifier != prev_identifier || _cstack != CSTACK_LBR) {
          prev_identifier = current_identifier;
          depth++;
        }
        continue;
      }
    }

    // Fallback: Traditional symbol resolution
    const char *method_name = findNativeMethod((void*)pc);
    if (method_name != nullptr) {
      char mark = NativeFunc::read_mark(method_name);
      if (mark != 0) {
        if (skip_hook_prefix && mark == MARK_JAVA_PROFILER) {
          depth = 0;
          skipping = false;
          continue;
        }
        if (skipping) {
          // A non-MARK_JAVA_PROFILER mark terminated the scan before the
          // hook boundary was ever found; the sample has no native stack.
          Counters::increment(NATIVE_TRACE_HOOK_PREFIX_NOT_FOUND);
        }
        // Terminate scan at marked frame
        return depth;
      }
    }
    if (skipping) continue;

    // Store standard frame
    jmethodID current_method = (jmethodID)method_name;
    if (current_method == prev_identifier && _cstack == CSTACK_LBR) {
      prev_identifier = NULL;
    } else if (current_method != NULL) {
      frames[depth].bci = BCI_NATIVE_FRAME;
      frames[depth].method_id = current_method;
      prev_identifier = current_method;
      depth++;
    }
  }

  if (skipping) {
    // The hook-boundary (MARK_JAVA_PROFILER) frame was never found in the
    // callchain; every frame was discarded and the sample has no native stack.
    Counters::increment(NATIVE_TRACE_HOOK_PREFIX_NOT_FOUND);
  }
  return depth;
}

int Profiler::captureJVMTIFrames(jthread thread, int start_depth,
                                 CallTraceBuffer* buffer, bool& truncated) {
  truncated = false;
  ASGCT_CallFrame *frames = buffer->_asgct_frames;
  jvmtiFrameInfo *jvmti_frames = buffer->_jvmti_frames;
  jint num_frames = 0;
  int limit = _max_stack_depth + (_max_stack_depth < INT_MAX);
  if (VM::jvmti()->GetStackTrace(thread, start_depth, limit,
                                 jvmti_frames, &num_frames) != JVMTI_ERROR_NONE ||
      num_frames <= 0) {
    return 0;
  }
  truncated = num_frames > _max_stack_depth;
  if (truncated) num_frames = _max_stack_depth;
  copyJvmtiFrames(frames, jvmti_frames, num_frames);
  // A VT's logical stack omits carrier frames. Mark a detected continuation
  // boundary when there is room, rather than reporting it as missing frames.
  if (VM::isHotspot() && VM::hotspot_version() >= 21 &&
      num_frames < _max_stack_depth) {
    VMThread* carrier = VMThread::current();
    if (carrier != nullptr && carrier->isCarryingVirtualThread()) {
      frames[num_frames].bci = BCI_NATIVE_FRAME;
      frames[num_frames].method_id = (jmethodID) "JVM Continuation";
      LP64_ONLY(frames[num_frames].padding = 0;)
      num_frames++;
    }
  }
  return num_frames;
}

// allocstack=verify: checks a VM-walked allocation stack against JVMTI
// GetStackTrace on the same thread, frame by frame (method and bci), counting
// ALLOC_STACK_VERIFIED / ALLOC_STACK_MISMATCH. Diagnostics and tests only:
// GetStackTrace allocates, which is what the VM walker avoids. Returns false
// when GetStackTrace fails and nothing was compared.
bool Profiler::verifyAllocStack(const ASGCT_CallFrame* frames, int num_frames, jthread thread,
                             int max_depth, jvmtiFrameInfo* expected) {
  jint depth = CallTraceBuffer::verificationDepth(max_depth);
  jint expected_count = 0;
  if (VM::jvmti()->GetStackTrace(thread, 0, depth, expected, &expected_count) != JVMTI_ERROR_NONE) {
    return false;
  }
  int walked = num_frames;
  int compared = walked < expected_count ? walked : expected_count;
  int first_diff = (walked == expected_count || compared == depth) ? -1 : compared;
  for (int i = 0; i < compared; i++) {
    int expected_bci = expected[i].location < 0 ? 0 : (int)expected[i].location;
    // With fjmethodid=false the walker may record a raw Method* instead of a
    // jmethodID; such a frame is compared by bci only.
    bool same_method = FrameType::isRawPointer(frames[i].bci) || frames[i].method_id == expected[i].method;
    if (!same_method || FrameType::bci(frames[i].bci) != expected_bci) {
      first_diff = i;
      break;
    }
  }
  Counters::increment(ALLOC_STACK_VERIFIED);
  if (first_diff >= 0) {
    Counters::increment(ALLOC_STACK_MISMATCH);
    TEST_LOG("allocstack mismatch: vm frames=%d jvmti frames=%d first difference at %d", walked, expected_count, first_diff);
  }
  return true;
}

u64 Profiler::recordJVMTISample(u64 counter, int tid, jthread thread, jint event_type, Event *event,
                                bool deferred, u32 recording_session) {
  // Called from non-signal based sampler
  ProfiledThread* prof_thread = ProfiledThread::initCurrentThreadSignalSafe();
  if (prof_thread == nullptr) {
    Counters::increment(SAMPLES_DROPPED_THREAD_LOCAL);
    return 0;
  }

  // Protect JVMTI sampling operations to prevent signal handler interference
  CriticalSection cs(prof_thread);
  atomicIncRelaxed(_total_samples);

  u32 lock_index = getLockIndex(tid);
  if (!_locks[lock_index].tryLock() &&
      !_locks[lock_index = (lock_index + 1) % CONCURRENCY_LEVEL].tryLock() &&
      !_locks[lock_index = (lock_index + 2) % CONCURRENCY_LEVEL].tryLock()) {
    // Too many concurrent signals already
    atomicIncRelaxed(_failures[-ticks_skipped]);

    return 0;
  }
  // The caller resolved event's ids before a stop: they may be stale in the
  // current recording. Checked and emitted under the same stripe lock, which
  // the bump in releaseRecordingMemory() excludes.
  if (__atomic_load_n(&_session, __ATOMIC_RELAXED) != recording_session) {
    atomicIncRelaxed(_failures[-ticks_skipped]);
    _locks[lock_index].unlock();
    return 0;
  }
  u64 call_trace_id = 0;
  if (!_omit_stacktraces) {
    // Null while idle: stop() frees the buffers, and an allocation callback can
    // still be running after the engine stopped. Drop the sample.
    CallTraceBuffer *buf = _calltrace_buffer[lock_index];
    if (buf == nullptr) {
      atomicIncRelaxed(_failures[-ticks_skipped]);
      _locks[lock_index].unlock();
      return 0;
    }
#ifdef COUNTERS
    u64 startTime = TSC::ticks();
#endif // COUNTERS
    ASGCT_CallFrame *frames = buf->_asgct_frames;

    int num_frames = 0;
    bool truncated = false;

    // The VM walker reads the stack in place. GetStackTrace builds a vframe
    // per frame in this thread's resource area, which deep stacks grow by
    // malloc'd chunks: on the allocating application threads, across all
    // their glibc arenas.
    int walked = 0;
    bool deopt_recovered = false;
    if (_alloc_stack != ALLOCSTACK_JVMTI) {
      if (jniIsVirtualThread(VM::jni(), thread, VM::java_version())) {
        Counters::increment(ALLOC_STACK_VIRTUAL_THREAD);
      } else {
        StackWalkRequest request = {event_type, lock_index, nullptr,
                                    frames, _max_stack_depth, nullptr, &truncated, &deopt_recovered};
        walked = JVMSupport::walkCurrentJavaStack(request);
        if (walked == 0) {
          Counters::increment(ALLOC_STACK_VM_FALLBACK);
          truncated = false;
        }
      }
    }
    if (walked > 0) {
      num_frames = walked;
      Counters::increment(ALLOC_STACK_VM);
      if (_alloc_stack == ALLOCSTACK_VERIFY) {
        // Buffer replacement and mode publication happen separately at restart.
        // A late callback must not verify against a stripe without scratch space.
        jvmtiFrameInfo* expected = buf->verificationFrames(
            _max_stack_depth, _calltrace_buffer_capacity[lock_index]);
        if (expected != nullptr &&
            verifyAllocStack(frames, num_frames, thread, _max_stack_depth, expected) && deopt_recovered) {
          Counters::increment(ALLOC_STACK_VERIFIED_DEOPT);
        }
      }
    } else {
      num_frames = captureJVMTIFrames(thread, 0, buf, truncated);
    }

    call_trace_id = _call_trace_storage.put(num_frames, frames, truncated, counter);
#ifdef COUNTERS
    u64 duration = TSC::ticks() - startTime;
    if (duration > 0) {
      Counters::increment(UNWINDING_TIME_JVMTI, duration);
    }
#endif // COUNTERS
  }
  if (!deferred) {
    _jfr.recordEvent(lock_index, tid, call_trace_id, event_type, event);
  }

  _locks[lock_index].unlock();
  return call_trace_id;
}

void Profiler::recordDeferredSample(int tid, u64 call_trace_id, jint event_type, Event *event) {
  atomicIncRelaxed(_total_samples);

  u32 lock_index = getLockIndex(tid);
  if (!_locks[lock_index].tryLock() &&
      !_locks[lock_index = (lock_index + 1) % CONCURRENCY_LEVEL].tryLock() &&
      !_locks[lock_index = (lock_index + 2) % CONCURRENCY_LEVEL].tryLock()) {
    // Too many concurrent signals already
    atomicIncRelaxed(_failures[-ticks_skipped]);
    return;
  }

  writeSampleEvent(lock_index, tid, call_trace_id, event_type, event);

  _locks[lock_index].unlock();
}

bool Profiler::writeSampleEvent(u32 lock_index, int tid, u64 trace_id, jint type, Event* event,
                                const Context* context) {
#ifdef UNIT_TEST
  if (sampleWriteHookForTest != nullptr) {
    return sampleWriteHookForTest(lock_index, trace_id, event, context, sampleWriteHookArgForTest);
  }
#endif
  if (type == BCI_WALL && context != nullptr) {
    return _jfr.recordWallSample(lock_index, tid, trace_id, static_cast<ExecutionEvent*>(event), *context);
  }
  return _jfr.recordEvent(lock_index, tid, trace_id, type, event);
}

WallClockBlockTracker::BlockState* Profiler::wallSampleSlot(const WallSampleRequest& request) {
  auto* identity = _thread_filter.activeSlotForId(request.slot_id, request.tid);
  if (identity == nullptr || identity->lifecycleGeneration() != request.lifecycle_generation ||
      _thread_filter.recordingEpoch() != request.registry_epoch) return nullptr;
  return _block_tracker.slotForId(request.slot_id);
}

bool Profiler::flushWallTail(ThreadFilter::SlotID slot_id, int tid, bool blocking) {
  if (tid < 0) return false;
  // Stop and owner teardown can race; the same TID must use one exact stripe.
  // Signal writers have drained at stop, or lost registry visibility at retirement.
  u32 index = getLockIndex(tid);
  if (blocking) {
    ExclusiveLockGuard stripe(&_locks[index]);
    return flushWallTailLocked(index, tid, slot_id, false);
  }
  RecordingStripe stripe(_locks, index, false);
  return stripe.owned() && flushWallTailLocked(stripe.index(), tid, slot_id, false);
}

void Profiler::flushUnownedTailsAtStop() {
  // The timer closes and prunes epochs only under this mutex, so the origin epoch of a tail
  // being flushed cannot change under it. The stop thread holds no stripe and signal writers
  // are drained, so waiting here only waits out a normal-thread writer.
  auto epoch_lock = BaseWallClock::samplingEpochLock();
  bool flushed = _thread_filter.flushUnownedTails(true);
  // Reuse full tables without losing old event references; bound retries against concurrent refills.
  constexpr int max_capacity_retries = 1 + ThreadFilter::kMaxThreads / ThreadIdTable::capacity();
  // A retiring owner may still be between its tid claim and queuing; give it time.
  constexpr int max_backoffs = 3;
  constexpr u64 backoff_ns = 1000000;
  int backoffs = 0;
  for (int retry = 0; !flushed && !_jfr.outputQuarantined() && retry < max_capacity_retries; ++retry) {
    if (!_jfr.recoverThreadTableCapacity()) {
      if (++backoffs > max_backoffs) break;
#ifdef UNIT_TEST
      if (stopTailBackoffHookForTest != nullptr) stopTailBackoffHookForTest(stopTailBackoffHookArgForTest);
#endif
      OS::sleep(backoff_ns);
    }
    flushed = _thread_filter.flushUnownedTails(true);
  }
  // Retained quarantined output keeps tail custody; stop() also skips the memory release then.
  if (!flushed && !_jfr.outputQuarantined()) {
    // Every stripe excludes a concurrent retirement flush, so no tail is both written and dropped.
    AllStripesLock stripes(this);
    u64 dropped = _block_tracker.resetUnownedBlockedTails();
    if (dropped != 0) Counters::increment(WC_UNOWNED_TAIL_DROPPED_AT_STOP, dropped);
  }
}

bool Profiler::flushWallTailLocked(u32 lock_index, int tid, ThreadFilter::SlotID slot_id,
                                  bool preserve_cadence) {
  auto* block = _block_tracker.slotForId(slot_id);
  if (block == nullptr ||
      block->unowned_blocked_pending_weight.load(std::memory_order_acquire) == 0) return true;
  // Retired slots retain custody without an active identity to revalidate.
  bool all_recorded = writeUnownedBlockedTail(lock_index, tid, slot_id, block, nullptr);
  bool complete = all_recorded &&
      block->unowned_blocked_pending_weight.load(std::memory_order_acquire) == 0;
  if (complete) {
    if (preserve_cadence) block->clearUnownedBlockedTailKeepingCadence();
    else block->resetUnownedBlockedSampling();
  }
  return complete;
}

// Caller owns the recording stripe. Commit only successful epoch segments so
// retries preserve the original context and never replay already-delivered units.
bool Profiler::writeUnownedBlockedTail(u32 lock_index, int tid, ThreadFilter::SlotID slot_id,
                                      WallClockBlockTracker::BlockState* block,
                                      const WallSampleRequest* request) {
  Context origin{};
  u64 publication = 0, tail_id = 0, tail_weight = 0;
  OSThreadState tail_state = OSThreadState::UNKNOWN;
  if (!_block_tracker.readUnownedContext(slot_id, origin, publication) ||
      !block->peekUnownedBlockedTail(tail_id, tail_weight, tail_state)) return false;
  WallClockBlockTracker::WeightSegment segments[WallClockBlockTracker::kMaxWeightSegments];
  size_t count = _block_tracker.copyUnownedWeightSegments(slot_id, segments);
  bool all_recorded = count != 0;
  for (size_t i = 0; i < count; ++i) {
    ExecutionEvent deferred;
    deferred._thread_state = tail_state;
    deferred._execution_mode = ExecutionMode::UNKNOWN;
    deferred._weight = segments[i].weight;
    deferred._sample_ticks = segments[i].epoch_start;
    atomicIncRelaxed(_total_samples);
    bool recorded = writeSampleEvent(lock_index, tid, tail_id,
                                    BCI_WALL, &deferred, &origin);
    if (request != nullptr && wallSampleSlot(*request) != block) return false;
    if (recorded) {
      _block_tracker.commitUnownedWeightSegment(slot_id, segments[i]);
      Counters::increment(WC_UNOWNED_BLOCKED_TAIL_RECORDED);
    } else {
      all_recorded = false;
    }
  }
  return all_recorded &&
      block->unowned_blocked_pending_weight.load(std::memory_order_acquire) == 0;
}

bool Profiler::recordUnownedBlockedTail(int tid, ThreadFilter::SlotID slot_id) {
  auto* identity = _thread_filter.activeSlotForId(slot_id, tid);
  if (identity == nullptr) return false;
  WallSampleRequest request{};
  request.tid = tid;
  request.slot_id = slot_id;
  request.lifecycle_generation = identity->lifecycleGeneration();
  request.registry_epoch = identity->recordingEpoch();
  RecordingStripe stripe(_locks, getLockIndex(tid));
  if (!stripe.owned()) return false;
  auto* block = wallSampleSlot(request);
  if (block == nullptr || !writeUnownedBlockedTail(stripe.index(), tid, slot_id, block, &request)) return false;
  block->resetUnownedBlockedSampling();
  return true;
}

WallSampleResult Profiler::recordWallSample(void* ucontext, u64 counter, u64 call_trace_id,
                                           ExecutionEvent* event, const WallSampleRequest& request) {
  WallSampleResult result;
  atomicIncRelaxed(_total_samples);
  RecordingStripe stripe(_locks, getLockIndex(request.tid));
  if (!stripe.owned()) {
    atomicIncRelaxed(_failures[-ticks_skipped]);
    return result;
  }

  // Dump holds every stripe while pruning. Use the current window, not a
  // precheck snapshot that may precede a completed close and chunk switch.
  const u64 sampling_epoch_start = WallClockCounters::samplingEpochStart();
  auto* block = wallSampleSlot(request);
  Context origin{};
  u64 publication = 0;
  bool origin_readable = block != nullptr && request.context_captured &&
      _block_tracker.readUnownedContext(request.slot_id, origin, publication);
  bool publishable = block != nullptr && request.context_captured &&
      _block_tracker.canPublishUnownedContext(request.slot_id);
  bool matching_periodic = request.unowned_sample && origin_readable && publishable &&
      !request.force_unowned_ordinary && publication == request.context_publication &&
      origin.equals(request.context) &&
      _block_tracker.unownedWeightMatchesEpoch(request.slot_id, sampling_epoch_start);
  if (block != nullptr && request.unowned_sample) {
    event->_weight = matching_periodic
        ? block->unowned_blocked_pending_weight.load(std::memory_order_acquire) + 1 : 1;
    if (matching_periodic && event->_weight > 1) event->_sample_ticks = sampling_epoch_start;
  }
  // A dump can invalidate the ordinary collapsing cache before this stripe
  // is acquired. Preserved unowned roots, unlike that cache, survive a dump.
  if (recordingEpoch() != request.trace_epoch) {
    call_trace_id = 0;
  }
  u64 recorded_id = 0;
  result.ordinary_recorded = recordSampleLocked(stripe.index(), ucontext, counter,
      request.tid, BCI_WALL, call_trace_id, event, &recorded_id,
      request.context_captured ? &request.context : nullptr);
  if (block == nullptr || wallSampleSlot(request) != block) {
    return result;
  }
  if (matching_periodic && result.ordinary_recorded) {
    // Pending provenance remains intact until the weighted write succeeds.
    block->unowned_blocked_pending_weight.store(0, std::memory_order_release);
    _block_tracker.clearUnownedWeightSegments(request.slot_id);
  }
  if (result.ordinary_recorded && request.arm_state != OSThreadState::UNKNOWN &&
      block->blockGeneration() == request.block_generation &&
      block->activeBlockState() == request.arm_state) {
    block->markBlockGenerationSampled(request.block_generation);
  }

  u64 tail_id = 0, tail_weight = 0;
  OSThreadState tail_state = OSThreadState::UNKNOWN;
  bool has_tail = block->peekUnownedBlockedTail(tail_id, tail_weight, tail_state);
  if (!matching_periodic && origin_readable && has_tail &&
      (request.flush_tail || request.unowned_sample)) {
    result.tail_recorded = writeUnownedBlockedTail(stripe.index(), request.tid, request.slot_id, block, &request);
    if (wallSampleSlot(request) != block) return result;
    if (result.tail_recorded) {
      if (request.unowned_sample) {
        block->clearUnownedBlockedTailKeepingCadence();
      } else {
        block->resetUnownedBlockedSampling();
      }
    }
  }
  if (request.unowned_sample && result.ordinary_recorded) {
    // Never replace A's positive tail merely because B's ordinary write worked.
    // Missing metadata also retains A rather than recapturing live TLS for it.
    bool no_origin = block->unowned_blocked_call_trace_id.load(std::memory_order_acquire) == 0 &&
        block->unowned_blocked_pending_weight.load(std::memory_order_acquire) == 0;
    if (publishable && (matching_periodic || no_origin ||
        (origin_readable && (!has_tail || result.tail_recorded)))) {
      _block_tracker.publishUnownedTrace(request.slot_id, recorded_id,
                                        request.observed_state, request.context);
    }
    Counters::increment(WC_UNOWNED_BLOCKED_RECORDED);
  }
  return result;
}

bool Profiler::dropSample(int tid, jint event_type) {
  atomicIncRelaxed(_failures[-ticks_skipped]);
  if (event_type == BCI_CPU && _cpu_engine == &perf_events) {
    // Need to reset PerfEvents ring buffer, even though we discard the
    // collected trace
    PerfEvents::resetBuffer(tid);
  }
  return false;
}

bool Profiler::recordSample(void *ucontext, u64 counter, int tid,
                            jint event_type, u64 call_trace_id, Event *event,
                            const u32 *recording_session) {
  atomicIncRelaxed(_total_samples);

  RecordingStripe stripe(_locks, getLockIndex(tid));
  if (!stripe.owned()) {
    // Too many concurrent signals already
    return dropSample(tid, event_type);
  }
  // Checked under the stripe lock, which the bump in releaseRecordingMemory() excludes.
  if (recording_session != nullptr &&
      __atomic_load_n(&_session, __ATOMIC_RELAXED) != *recording_session) {
    return dropSample(tid, event_type);
  }

  return recordSampleLocked(stripe.index(), ucontext, counter, tid, event_type,
                            call_trace_id, event, nullptr);
}

bool Profiler::recordSampleLocked(u32 lock_index, void* ucontext, u64 counter, int tid,
                                  jint event_type, u64 call_trace_id, Event* event,
                                  u64* recorded_call_trace_id, const Context* context) {
  bool truncated = false;
  // in lightweight mode we're just sampling the the context associated with the
  // passage of CPU or wall time, we use the same event definitions but we
  // record a null stacktrace we can skip the unwind if we've got a
  // call_trace_id determined to be reusable at a higher level

  if (!_omit_stacktraces && call_trace_id == 0) {
    // Null while the profiler is idle (stop() frees the buffers); like the
    // other readers, drop the sample rather than dereference it.
    CallTraceBuffer *buf = _calltrace_buffer[lock_index];
    if (buf == nullptr) {
      return dropSample(tid, event_type);
    }
#ifdef COUNTERS
    u64 startTime = TSC::ticks();
#endif // COUNTERS
    ASGCT_CallFrame *frames = buf->_asgct_frames;

    int num_frames = 0;

    StackContext java_ctx = {0};
    ASGCT_CallFrame *native_stop = frames + num_frames;
    num_frames += getNativeTrace(ucontext, native_stop, event_type, tid,
                                 &java_ctx, &truncated, lock_index);
    assert(num_frames >= 0);

    int max_remaining = _max_stack_depth - num_frames;
    if (max_remaining > 0) {
      StackWalkRequest request = {event_type, lock_index, ucontext, frames + num_frames, max_remaining, &java_ctx, &truncated, nullptr};
      num_frames += JVMSupport::walkJavaStack(request);
    }
  
    assert(num_frames >= 0);
    if (num_frames == 0) {
      num_frames += makeFrame(frames + num_frames, BCI_ERROR, "no_Java_frame");
    }

    call_trace_id =
        _call_trace_storage.put(num_frames, frames, truncated, counter);
    ProfiledThread *thread = ProfiledThread::current();
    if (thread != nullptr) {
      thread->recordCallTraceId(call_trace_id);
    }
#ifdef COUNTERS
    u64 duration = TSC::ticks() - startTime;
    if (duration > 0) {
      Counters::increment(UNWINDING_TIME_ASYNC, duration);
    }
#endif // COUNTERS
  }
  bool recorded = writeSampleEvent(lock_index, tid, call_trace_id, event_type, event, context);
  if (recorded && recorded_call_trace_id != nullptr) {
    *recorded_call_trace_id = call_trace_id;
  }

  return recorded;
}

bool Profiler::recordSampleDelegated(void *ucontext, u64 weight, int tid,
                                     jint event_type, Event *event) {
  if (!VM::canRequestStackTrace()) {
    return false;
  }

  // Reserve the correlation ID up-front so we can pass the same value to the
  // JVM (as user_data) and to our own event.
  u64 correlation_id = atomicIncRelaxed(_sample_seq);

  jvmtiError rc = VM::requestStackTrace(ucontext, (jlong)correlation_id);
  if (rc != JVMTI_ERROR_NONE) {
    if (rc == JVMTI_ERROR_INVALID_THREAD) {
      return false; // The admission drop is counted by VM::requestStackTrace.
    }
    if (rc == JVMTI_ERROR_WRONG_PHASE) {
      Counters::increment(JVMTI_STACKS_FAILED_WRONG_PHASE);
    } else {
      Counters::increment(JVMTI_STACKS_FAILED_OTHER);
    }
    return false;
  }

  atomicIncRelaxed(_total_samples);
  u32 lock_index = getLockIndex(tid);
  if (!_locks[lock_index].tryLock() &&
      !_locks[lock_index = (lock_index + 1) % CONCURRENCY_LEVEL].tryLock() &&
      !_locks[lock_index = (lock_index + 2) % CONCURRENCY_LEVEL].tryLock()) {
    atomicIncRelaxed(_failures[-ticks_skipped]);
    Counters::increment(JVMTI_STACKS_DROPPED_LOCK);
    // The JVM-side stack trace request is already in flight; we just drop our
    // sample event. The dangling StackTraceRequest entry in the JVM recording
    // will simply have no matching datadog event, which is harmless.
    return false;
  }

  bool recorded =
      _jfr.recordEventDelegated(lock_index, tid, correlation_id, event_type, event);
  _locks[lock_index].unlock();
  return recorded;
}

bool Profiler::deferUnownedWallSample(WallSampleRequest& request) {
  RecordingStripe stripe(_locks, getLockIndex(request.tid));
  if (!stripe.owned() || wallSampleSlot(request) == nullptr) return false;
  // Dump pruning holds every stripe. Re-read after acquisition so a paused
  // precheck cannot publish a segment whose closed metadata was already pruned.
  request.sampling_epoch_start = WallClockCounters::samplingEpochStart();
  return _block_tracker.deferUnownedWeight(request.slot_id, request.sampling_epoch_start);
}

void Profiler::recordWallClockEpoch(int tid, WallClockEpochEvent *event, u64 next_epoch_start,
                                   bool stripes_held) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  SignalBlocker signals;
  auto publish = [&] {
    bool prune_due = _jfr.wallClockEpoch(getLockIndex(tid), event);
    // Publish the successor before dump can prune this epoch without pending units.
    WallClockCounters::beginSamplingEpoch(next_epoch_start);
    return prune_due;
  };
  if (stripes_held) {
    // Only chunk sealing holds every stripe, and switchChunk() prunes next.
    publish();
    return;
  }
  bool prune_due;
  {
    ExclusiveLockGuard stripe(&_locks[getLockIndex(tid)]);
    prune_due = publish();
  }
  if (prune_due) pruneClosedWallEpochs();
}

void Profiler::pruneClosedWallEpochs() {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  // A deferral reads the epoch and commits its segment under one stripe. Once the
  // successor is published, cycling each stripe waits out deferrals of closed epochs.
  for (int i = 0; i < CONCURRENCY_LEVEL; i++) {
    ExclusiveLockGuard stripe(&_locks[i]);
  }
  // The threshold spaces prunes thousands of closes apart, so this buffer is rare.
  WallClockBlockTracker::EpochStarts pending;
  _block_tracker.collectUnownedEpochStarts(pending);
  _jfr.pruneWallEpochs(pending);
}

void Profiler::recordTraceRoot(int tid, TraceRootEvent *event) {
  u32 lock_index = getLockIndex(tid);
  if (!_locks[lock_index].tryLock() &&
      !_locks[lock_index = (lock_index + 1) % CONCURRENCY_LEVEL].tryLock() &&
      !_locks[lock_index = (lock_index + 2) % CONCURRENCY_LEVEL].tryLock()) {
    return;
  }
  _jfr.recordTraceRoot(lock_index, tid, event);
  _locks[lock_index].unlock();
}

void Profiler::recordQueueTime(int tid, QueueTimeEvent *event) {
  u32 lock_index = getLockIndex(tid);
  if (!_locks[lock_index].tryLock() &&
      !_locks[lock_index = (lock_index + 1) % CONCURRENCY_LEVEL].tryLock() &&
      !_locks[lock_index = (lock_index + 2) % CONCURRENCY_LEVEL].tryLock()) {
    return;
  }
  _jfr.recordQueueTime(lock_index, tid, event);
  _locks[lock_index].unlock();
}

Profiler::TaskBlockRecordResult Profiler::recordTaskBlock(
    int tid, jthread thread, int start_depth, TaskBlockEvent *event
    TASK_BLOCK_DIAGNOSTIC_ONLY(, const TaskBlockDiagnosticRecord* diagnostic, TaskBlockStage* rejection)) {
  TASK_BLOCK_DIAGNOSTIC(RECORD_REQUEST, diagnostic, 0);
#ifdef UNIT_TEST
  TaskBlockRecordOverride override =
      g_test_task_block_record_override.load(std::memory_order_acquire);
  if (override != nullptr) {
    return override(tid, thread, start_depth, event);
  }
#endif
  CriticalSection cs;
  RecordingStripe stripe(_locks, getLockIndex(tid), TASK_BLOCK_STRIPE_WAIT_NS);
  if (!stripe.owned()) {
    TASK_BLOCK_REJECTION(REJECT_STRIPE_BUSY, diagnostic, 0, rejection);
    return TaskBlockRecordResult::RECORD_FAILED;
  }
  u32 lock_index = stripe.index();

  // Lightweight recordings intentionally encode an absent stack trace as
  // constant-pool ID 0, as the regular CPU and wall-clock sample paths do.
  if (!_omit_stacktraces) {
    if (_max_stack_depth <= 0) {
      TASK_BLOCK_REJECTION(REJECT_STACK_DEPTH_NONPOSITIVE, diagnostic, _max_stack_depth, rejection);
      return TaskBlockRecordResult::STACK_CAPTURE_FAILED;
    }
    if (_calltrace_buffer[lock_index] == nullptr) {
      TASK_BLOCK_REJECTION(REJECT_CALLTRACE_BUFFER_MISSING, diagnostic, lock_index, rejection);
      return TaskBlockRecordResult::STACK_CAPTURE_FAILED;
    }

    CallTraceBuffer *buffer = _calltrace_buffer[lock_index];
#ifdef COUNTERS
    u64 stack_start = TSC::ticks();
#endif
    bool truncated = false;
    int num_frames = captureJVMTIFrames(thread, start_depth, buffer, truncated);
    if (num_frames <= 0) {
      TASK_BLOCK_REJECTION(REJECT_STACK_CAPTURE_EMPTY_OR_ERROR, diagnostic, num_frames, rejection);
      return TaskBlockRecordResult::STACK_CAPTURE_FAILED;
    }

    u64 call_trace_id =
        _call_trace_storage.put(num_frames, buffer->_asgct_frames, truncated, 1);
#ifdef COUNTERS
    u64 stack_duration = TSC::ticks() - stack_start;
    if (stack_duration > 0) {
      Counters::increment(UNWINDING_TIME_JVMTI, stack_duration);
    }
#endif
    if (call_trace_id == 0) {
      TASK_BLOCK_REJECTION(REJECT_CALLTRACE_STORAGE_ZERO, diagnostic, 0, rejection);
      return TaskBlockRecordResult::STACK_CAPTURE_FAILED;
    }

    event->_callTraceId = call_trace_id;
    TASK_BLOCK_DIAGNOSTIC(STACK_READY, diagnostic, call_trace_id);
  } else {
    TASK_BLOCK_DIAGNOSTIC(STACK_OMITTED_INTENTIONALLY, diagnostic, 0);
  }
  bool recorded = _jfr.recordTaskBlock(lock_index, tid, event TASK_BLOCK_DIAGNOSTIC_ONLY(, diagnostic, rejection));
  return recorded ? TaskBlockRecordResult::RECORDED
                  : TaskBlockRecordResult::RECORD_FAILED;
}

bool Profiler::storeTaskBlockSegmentTrace(int tid, const jvmtiFrameInfo* frames, int num_frames,
                                          u64& call_trace_id) {
  call_trace_id = 0;
  // Lightweight recordings encode an absent stack as trace id 0, as recordTaskBlock() does.
  if (_omit_stacktraces) return true;
  CallTraceBuffer* buffer = _calltrace_buffer[getLockIndex(tid)];
  if (frames == nullptr || num_frames <= 0 || buffer == nullptr || _max_stack_depth <= 0) {
    return false;
  }
  // The capture probed one extra frame, as captureJVMTIFrames() does.
  bool truncated = num_frames > _max_stack_depth;
  if (truncated) num_frames = _max_stack_depth;
  copyJvmtiFrames(buffer->_asgct_frames, frames, num_frames);
  call_trace_id = _call_trace_storage.put(num_frames, buffer->_asgct_frames, truncated, 1);
  return call_trace_id != 0;
}

bool Profiler::recordTaskBlockSegment(int tid, TaskBlockEvent* event) {
  return _jfr.recordTaskBlock(getLockIndex(tid), tid, event);
}

namespace {
class ProfilerSegmentSink : public TaskBlockSegmentSink {
  Profiler* _profiler;
 public:
  explicit ProfilerSegmentSink(Profiler* profiler) : _profiler(profiler) {}
  bool storeTrace(int tid, const jvmtiFrameInfo* frames, int num_frames, u64& id) override {
    return _profiler->storeTaskBlockSegmentTrace(tid, frames, num_frames, id);
  }
  bool record(int tid, TaskBlockEvent* event) override {
    return _profiler->recordTaskBlockSegment(tid, event);
  }
};
}  // namespace

bool Profiler::tryEnterTaskBlockActivity(TASK_BLOCK_DIAGNOSTIC_ONLY(const TaskBlockDiagnosticRecord* diagnostic)) {
  u64 state = _task_block_activity_state.load(std::memory_order_acquire);
  if (state & TASK_BLOCK_CLOSED) {
    TASK_BLOCK_DIAGNOSTIC(ACTIVITY_CLOSED_INITIAL, diagnostic, state);
    Counters::increment(TASK_BLOCK_DROPPED_ROTATION);
    return false;
  }
#ifdef UNIT_TEST
  runTaskBlockActivityHookForTest(TaskBlockActivityStage::BEFORE_RESERVATION);
#endif
  // Admission and closure share one atomic modification order. A successful
  // CAS before closure contributes to the count rotation drains; a CAS after
  // closure fails and cannot add a reservation while the closed bit is set.
  // Match SpinLock's 256-attempt signal-handler shared-acquisition budget.
  // Exhaustion drops only this observation: failed CAS attempts never reserve
  // activity, so there is no count to release or for rotation to drain. This
  // bounds retries, not wall-clock latency, without waiting or taking a lock.
  bool admitted = false;
  int failures = 0;
  while (!(state & TASK_BLOCK_CLOSED) &&
         failures < SpinLock::DEFAULT_SHARED_SPIN_BUDGET) {
#ifdef UNIT_TEST
    runTaskBlockActivityHookForTest(TaskBlockActivityStage::BEFORE_RESERVATION_CAS);
#endif
    if (_task_block_activity_state.compare_exchange_weak(
            state, state + 1, std::memory_order_acq_rel, std::memory_order_acquire)) {
      admitted = true;
      break;
    }
    ++failures;
  }
  if (!admitted) {
#if defined(DEBUG) || defined(UNIT_TEST)
    if (state & TASK_BLOCK_CLOSED) {
      TASK_BLOCK_DIAGNOSTIC(ACTIVITY_CLOSED_DURING_CAS, diagnostic, state);
    } else {
      TASK_BLOCK_DIAGNOSTIC(ACTIVITY_CAS_BUDGET_EXHAUSTED, diagnostic, failures);
    }
#endif
    Counters::increment((state & TASK_BLOCK_CLOSED) ? TASK_BLOCK_DROPPED_ROTATION
                                                 : TASK_BLOCK_DROPPED_ADMISSION);
  }
#if defined(DEBUG) || defined(UNIT_TEST)
  else {
    TASK_BLOCK_DIAGNOSTIC(ACTIVITY_ADMITTED, diagnostic, state + 1);
  }
#endif
#ifdef UNIT_TEST
  runTaskBlockActivityHookForTest(TaskBlockActivityStage::AFTER_RESERVATION);
#endif
  return admitted;
}

void Profiler::leaveTaskBlockActivity() {
  _task_block_activity_state.fetch_sub(1, std::memory_order_release);
}

bool Profiler::beginTaskBlockRotation() {
  static const long TASK_BLOCK_ROTATION_TIMEOUT_NS = 200000000L; // 200ms, matches SignalInflight::drain()
  u64 state = _task_block_activity_state.fetch_or(TASK_BLOCK_CLOSED, std::memory_order_acq_rel);
#ifdef UNIT_TEST
  runTaskBlockActivityHookForTest(TaskBlockActivityStage::AFTER_CLOSURE);
#endif
  if ((state & ~TASK_BLOCK_CLOSED) == 0) {
    return true; // fast path: nothing in flight
  }

  struct timespec deadline;
  if (clock_gettime(CLOCK_MONOTONIC, &deadline) != 0) {
    Log::error("Profiler::beginTaskBlockRotation: clock_gettime(CLOCK_MONOTONIC) failed "
               "(errno=%d). Skipping task-block rotation to avoid a stuck wait.", errno);
    _task_block_activity_state.fetch_and(~TASK_BLOCK_CLOSED, std::memory_order_release);
    return false;
  }
  deadline.tv_nsec += TASK_BLOCK_ROTATION_TIMEOUT_NS;
  if (deadline.tv_nsec >= 1000000000L) {
    deadline.tv_sec += 1;
    deadline.tv_nsec -= 1000000000L;
  }

  // The acquire load of the drained count observes the recorders' release
  // decrements before teardown. Timeout reopens admission without losing count.
  while ((_task_block_activity_state.load(std::memory_order_acquire) & ~TASK_BLOCK_CLOSED) != 0) {
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
      Log::error("Profiler::beginTaskBlockRotation: clock_gettime(CLOCK_MONOTONIC) failed "
                 "(errno=%d). Skipping task-block rotation to avoid a stuck wait.", errno);
      _task_block_activity_state.fetch_and(~TASK_BLOCK_CLOSED, std::memory_order_release);
      return false;
    }
    if (now.tv_sec > deadline.tv_sec ||
        (now.tv_sec == deadline.tv_sec && now.tv_nsec >= deadline.tv_nsec)) {
      u64 remaining = _task_block_activity_state.load(std::memory_order_acquire) & ~TASK_BLOCK_CLOSED;
      Log::error("Profiler::beginTaskBlockRotation: timed out after %ldms waiting for "
                 "%llu in-flight TaskBlock recording(s). Skipping task-block rotation; "
                 "a recorder may be waiting at a safepoint in its JVMTI stack capture "
                 "or stuck in its record path.",
                 TASK_BLOCK_ROTATION_TIMEOUT_NS / 1000000L,
                 (unsigned long long)remaining);
      Counters::increment(TASK_BLOCK_ROTATION_TIMEOUT);
      _task_block_activity_state.fetch_and(~TASK_BLOCK_CLOSED, std::memory_order_release);
      return false;
    }
    std::this_thread::yield();
  }
  return true;
}

void Profiler::endTaskBlockRotation() {
  _task_block_activity_state.fetch_and(~TASK_BLOCK_CLOSED, std::memory_order_release);
}

void Profiler::recordExternalSample(u64 weight, int tid, int num_frames,
                                    ASGCT_CallFrame *frames, bool truncated,
                                    jint event_type, Event *event) {
  // This is a non-signal based sampler
  ProfiledThread* current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr) {
    Counters::increment(SAMPLES_DROPPED_THREAD_LOCAL);
    return;
  }

  // Protect external sampling operations to prevent signal handler interference
  CriticalSection cs(current);
  atomicIncRelaxed(_total_samples);

  u32 lock_index = getLockIndex(tid);
  if (!_locks[lock_index].tryLock() &&
      !_locks[lock_index = (lock_index + 1) % CONCURRENCY_LEVEL].tryLock() &&
      !_locks[lock_index = (lock_index + 2) % CONCURRENCY_LEVEL].tryLock()) {
    atomicIncRelaxed(_failures[-ticks_skipped]);
    return;
  }

  CallTraceBuffer *buf = _calltrace_buffer[lock_index];
  if (buf == nullptr) {
    atomicIncRelaxed(_failures[-ticks_skipped]);
    _locks[lock_index].unlock();
    return;
  }
  // External samplers (like ObjectSampler) provide standard frames only
  ASGCT_CallFrame *extended_frames = buf->_asgct_frames;
  for (int i = 0; i < num_frames; i++) {
    extended_frames[i] = frames[i];
  }

  u64 call_trace_id =
      _call_trace_storage.put(num_frames, extended_frames, truncated, weight);
  _jfr.recordEvent(lock_index, tid, call_trace_id, event_type, event);

  _locks[lock_index].unlock();
}

void Profiler::writeLog(LogLevel level, const char *message) {
  _jfr.recordLog(level, message, strlen(message));
}

void Profiler::writeLog(LogLevel level, const char *message, size_t len) {
  _jfr.recordLog(level, message, len);
}

void Profiler::writeDatadogProfilerSetting(int tid, int length,
                                           const char *name, const char *value,
                                           const char *unit) {
  u32 lock_index = getLockIndex(tid);
  if (!_locks[lock_index].tryLock() &&
      !_locks[lock_index = (lock_index + 1) % CONCURRENCY_LEVEL].tryLock() &&
      !_locks[lock_index = (lock_index + 2) % CONCURRENCY_LEVEL].tryLock()) {
    return;
  }
  _jfr.recordDatadogSetting(lock_index, length, name, value, unit);
  _locks[lock_index].unlock();
}

void Profiler::writeHeapUsage(long value, bool live) {
  int tid = ProfiledThread::currentTid();
  if (tid < 0) {
    return;
  }
  u32 lock_index = getLockIndex(tid);
  if (!_locks[lock_index].tryLock() &&
      !_locks[lock_index = (lock_index + 1) % CONCURRENCY_LEVEL].tryLock() &&
      !_locks[lock_index = (lock_index + 2) % CONCURRENCY_LEVEL].tryLock()) {
    return;
  }
  _jfr.recordHeapUsage(lock_index, value, live);
  _locks[lock_index].unlock();
}

bool Profiler::prewarmUnwinder() {
#ifdef __linux__
  // Force libgcc_s.so.1 to load now and report whether that succeeded. This
  // closes two separate lazy-load landmines that happen to share the same
  // library and the same fix:
  //
  // 1. J9's DWARF unwinder can lazily dlopen libgcc_s.so.1 while walking a
  //    stack (e.g. on aarch64). Our sampling stack walks run from a signal
  //    handler, so that dlopen call can fire our PLT-patched dlopen_hook()
  //    from signal context, where it does Mutex::lock/malloc — both
  //    AS-unsafe. Other JVM-internal lazy loads (observed under Graal on
  //    aarch64) can trigger the same path. Forcing the load here, before any
  //    signal handler is installed, means the JVM's later resolve finds
  //    libgcc_s already mapped and this lazy-load path never runs.
  //
  // 2. Separately, glibc's pthread_exit()/pthread_cancel() call
  //    __pthread_unwind(), which invokes _Unwind_ForcedUnwind()
  //    unconditionally. glibc does not hard-link libgcc_s into
  //    libc/libpthread; it lazily resolves that symbol via its own private
  //    __libc_dlopen(LIBGCC_S_SO) the first time a thread exits or is
  //    cancelled — including our own worker/sampler threads, whose
  //    start_routine_wrapper (libraryPatcher_linux.cpp) calls pthread_exit().
  //    If that lazy load fails, glibc itself calls __libc_fatal("libgcc_s.
  //    so.1 must be installed for pthread_exit to work\n"), aborting the
  //    whole process — observed in production on hardened/distroless images
  //    that ship without libgcc_s.so.1.
  //    __libc_dlopen is glibc's private loader, not the public PLT-visible
  //    dlopen, so unlike (1) this does not route through dlopen_hook().
  //
  // Whether a load failure here is actually fatal is decided by the caller
  // (see checkState()): only landmine (2) is glibc-specific, so a musl host
  // missing libgcc_s.so.1 is not at risk and should not fail profiler
  // startup over it.
  //
  // The handle is intentionally leaked: keeping the refcount > 0 prevents the
  // library from being unmapped for the remainder of the process lifetime.
  //
  // SONAME note: "libgcc_s.so.1" is hardcoded deliberately. Referencing
  // _Unwind_Backtrace from C++ would normally let the linker resolve the
  // SONAME implicitly, but our release build uses -static-libgcc
  // (ConfigurationPresets.kt: "-static-libgcc"), which embeds the unwinder
  // into libjavaProfiler.so and removes libgcc_s.so from our NEEDED entries
  // — so a symbol reference would not trigger the shared-library load.
  // dlopen by SONAME is the only mechanism that works under static-libgcc.
  // libgcc_s.so.1 has been the stable SONAME since 2002; a bump would
  // constitute a glibc/GCC C++ ABI break and is treated as a fixed contract.
  //
  // INJECT_FAULT_BOOL_HIGH lets fault-injection builds force this to
  // report failure without the library actually being absent, so
  // checkState()'s "Missing libgcc_s.so" path can be exercised in CI.
  return INJECT_FAULT_BOOL_HIGH(dlopen("libgcc_s.so.1", RTLD_LAZY | RTLD_GLOBAL) != nullptr);
#else
  return true;
#endif
}

void *Profiler::dlopen_hook(const char *filename, int flags) {
  void *result = dlopen(filename, flags);

  if (result != NULL) {
    if (!isInTrackedSignalContext()) {
      // Either confirmed non-signal context, or no ProfiledThread on this
      // thread (uninstrumented JVM internals — VM Thread, JIT, GC).  We
      // prefer synchronous refresh for the null-PT case too because (a)
      // those threads call dlopen synchronously during normal JVM
      // operation, and (b) wasmtime's broken sigaction patching depends
      // on switchLibraryTrap running its work inline (the original reason
      // for the trap).  The residual risk — an uninstrumented thread
      // calling dlopen from inside a foreign signal handler — is small:
      // prewarmUnwinder() closes the known libgcc_s lazy-load case, and
      // mainstream JVM signal handlers are AS-safe by design.
      Libraries::instance()->refresh();
    } else {
      // Confirmed signal context (one of our SignalHandlerScopes is on
      // the stack).  refresh() must NOT run here — parseLibraries
      // acquires a Mutex and calls malloc, both AS-unsafe.  Mark the
      // library set dirty; the Libraries refresher thread picks it up
      // within REFRESH_INTERVAL_NS (500 ms).
      Libraries::instance()->markDirty();
    }
  }

  return result;
}

const char* Profiler::cstack() const {
  switch (_cstack) {
    case CSTACK_DEFAULT: return "default";
    case CSTACK_NO: return "no";
    case CSTACK_FP: return "fp";
    case CSTACK_DWARF: return "dwarf";
    case CSTACK_LBR: return "lbr";
    case CSTACK_VM: {
      return _features.mixed ? "vmx" : "vm";
    }
    default: return "default";
  }
}

void Profiler::switchLibraryTrap(bool enable) {
  if (_dlopen_entry == NULL) {
    return;  // Not initialized yet, nothing to do
  }
  void *impl = enable ? (void *)dlopen_hook : (void *)dlopen;
  __atomic_store_n(_dlopen_entry, impl, __ATOMIC_RELEASE);
}

void Profiler::disableEngines() {
  _cpu_engine->enableEvents(false);
  _wall_engine->enableEvents(false);
}

// Keeps the registration gate open iff the CPU engine started (see
// _engines_ready): an engine that failed must never see the hook. Opening it
// here is a no-op for engines that opened it in their start() (CTimer,
// PerfEvents), and opens it for the table-less ones (ITimer, ITimerJvmti, J9).
bool Profiler::startCpuEngine(Arguments &args) {
  Error error = _cpu_engine->start(args);
  if (error) {
    Log::warn("%s", error.message());
    // The engine may have opened the gate before failing. If a registration
    // call is still inside it after the wait budget, only an engine whose
    // table outlives stop() can have that table replaced under the call, so
    // only that engine puts the profiler in ERROR.
    if (!closeThreadRegistration()) {
      Log::error("Profiler: a thread registration call did not leave the CPU "
                 "engine");
      if (_cpu_engine->keepsThreadStateAcrossStop()) {
        _state.store(ERROR, std::memory_order_release);
      }
    }
    return false;
  }
  openThreadRegistration();
  return true;
}

// Undoes what start() set up once _jfr.start() succeeded, when start() then
// fails without a running recording: engine events, the library trap and the
// refresher, the JFR recording, and the library patches. The patches are
// restored after JFR stops, as in stop(); a later start() patches again from
// Libraries::updateSymbols(). Without this, a start() that left the profiler
// in ERROR would leave the hooks patched for the rest of the process.
//
// Unlike stop(), this runs _jfr.stop() WITHOUT SignalInflight::drain().
// The registration-failure and nativemem-only paths precede every
// enableEvents(true). The no-activated-engine path can follow the wall
// enable cycle, but wall start() fails only before creating its timer
// thread, so no SIGVTALRM can be in flight; CPU events enable only on
// the success path, which never rolls back. A new call site that can
// leave signal handlers in flight MUST drain before _jfr.stop().
Error Profiler::rollBackStart() {
  _thread_filter.deactivateRecording();
  disableEngines();
  switchLibraryTrap(false);
  _libs->stopRefresher();
  Error output_error = Error::OK;
  {
    AllStripesLock stripes(this);
    output_error = _jfr.stop();
  }
  LibraryPatcher::unpatch_recording_hooks();
  // As in stop(): retained output is terminal, so no later start() reuses its memory.
  if (_jfr.active()) {
    _state.store(ERROR, std::memory_order_release);
  }
  return output_error;
}

Profiler::RecordingMemoryScope::~RecordingMemoryScope() {
  if (!armed) return;
  if (_profiler->_jfr.active()) {
    _profiler->closeInternGate();
  } else {
    _profiler->releaseRecordingMemory();
  }
}

// stop() leaves an engine's per-thread resources in place (PerfEvents keeps
// its fds so that unregisterThread() closes them when threads exit). Once the
// slot points at another engine, thread exits no longer reach the previous
// one, so it releases them first. The freeze keeps registerThread() and
// unregisterThread() off both engines meanwhile.
bool Profiler::replaceCpuEngine(Engine *next) {
  Engine *previous = _cpu_engine;
  if (previous != NULL && previous != next) {
    ThreadTablesFreeze freeze(this);
    if (!freeze.drained()) {
      return false;
    }
    previous->releaseThreads();
    __atomic_store_n(&_cpu_engine, next, __ATOMIC_RELEASE);
    return true;
  }
  __atomic_store_n(&_cpu_engine, next, __ATOMIC_RELEASE);
  return true;
}

void Profiler::enableCpuEngine(int activated) {
  // Only when the CPU engine itself started: another mode may have activated
  // after it failed, and fds or timers left armed by an earlier recording
  // (PerfEvents keeps its fds across stop()) would otherwise emit CPU samples
  // into this recording.
  if (activated & EM_CPU) {
    _cpu_engine->enableEvents(true);
  }
}

// All-zero sigaction: sa_handler == SIG_DFL and a zeroed sa_mask is the empty
// set on Linux and macOS (bit-array sigset_t). Zero-initialized, so building
// it involves no runtime constructor that would be unsafe in signal context.
static const struct sigaction kDefaultAction = {};

// Early fault path (JVM-owned fault or exiting thread): hand the fault to
// whoever owned it before us.
// With no prior handler, the pre-profiler behavior is the default action, so
// restore it and re-raise (both sigaction() and raise() are async-signal-safe).
static void chainOrTerminate(int signo, siginfo_t *siginfo, void *ucontext,
                             SigAction chain, SigAction orig) {
  if (chain != nullptr) {
    chain(signo, siginfo, ucontext);
  } else if (orig != nullptr) {
    orig(signo, siginfo, ucontext);
  } else {
    sigaction(signo, &kDefaultAction, nullptr);
    raise(signo);
  }
}

static std::atomic<uintptr_t> profiler_min_address{0};
static std::atomic<uintptr_t> profiler_max_address{0};

// Every case crashHandlerInternal() handles is identified by the fault PC; the
// checks are address comparisons on static state, with no TLS or syscall.
bool Profiler::isProfilerOwnedFault(uintptr_t pc) {
  const uintptr_t min = profiler_min_address.load(std::memory_order_relaxed);
  const uintptr_t max = profiler_max_address.load(std::memory_order_relaxed);
  if (min == 0 || (pc >= min && pc < max)) return true;  // range unknown: stay conservative
  if (WX_MEMORY && Trap::isFaultInstruction(pc)) return true;
  return VM::isHotspot() && _need_JDK_8313796_workaround &&
         VMStructs::isInterpretedFrameValidFunc(reinterpret_cast<const void*>(pc));
}

void Profiler::segvHandler(int signo, siginfo_t *siginfo, void *ucontext) {
  // JVM-owned faults (implicit null checks, polling pages) chain before any
  // syscall or TLS read; chainOrTerminate keeps the no-handler default action.
  if (!isProfilerOwnedFault(static_cast<uintptr_t>(StackFrame(ucontext).pc())) ||
      // Raw mark, not isCurrentExiting(): its TLS read can fault during
      // pthread teardown and re-enter this handler.
      ThreadExitRegistry::contains(ThreadExitRegistry::currentId())) {
    chainOrTerminate(signo, siginfo, ucontext, OS::getSegvChainTarget(), orig_segvHandler);
    return;
  }
  CrashBootstrapFence bootstrap_fence;
  // J9 installs a SIGSEGV handler that uses siglongjmp() to recover from
  // null-pointer-check faults during normal Java execution.  When we chain to
  // it, that siglongjmp unwinds past our stack frame and skips the RAII
  // destructor, permanently leaking depth on the thread.  Release the guard
  // before chaining so depth is correct whether the chained handler returns
  // or siglongjmps.
  //
  // Sanitizer-coverage note: this also means depth == 0 inside the chained
  // handler, so DEBUG_ASSERT_NOT_IN_SIGNAL() will NOT fire for AS-unsafe
  // code reachable from a chained handler that returns normally.  This is
  // the lesser of two evils — leaking depth on siglongjmp would silently
  // break the production deferred-refresh gate, while the sanitizer gap
  // is bounded to third-party signal handler code we don't own.
  SIGNAL_HANDLER_GUARD_NO_SAMPLE();
  if (crashHandlerInternal(signo, siginfo, ucontext, bootstrap_fence)) {
    return;  // Handled — destructor decrements depth
  }
  SIGNAL_HANDLER_GUARD_RELEASE();
  // Not handled, chain to next handler (may siglongjmp; never return through us)
  SigAction chain = OS::getSegvChainTarget();
  if (chain != nullptr) {
    chain(signo, siginfo, ucontext);
  } else if (orig_segvHandler != nullptr) {
    orig_segvHandler(signo, siginfo, ucontext);
  }
}

void Profiler::busHandler(int signo, siginfo_t *siginfo, void *ucontext) {
  // See segvHandler: JVM-owned faults and exiting threads chain before TLS.
  if (!isProfilerOwnedFault(static_cast<uintptr_t>(StackFrame(ucontext).pc())) ||
      ThreadExitRegistry::contains(ThreadExitRegistry::currentId())) {
    chainOrTerminate(signo, siginfo, ucontext, OS::getBusChainTarget(), orig_busHandler);
    return;
  }
  CrashBootstrapFence bootstrap_fence;
  // See segvHandler: release before chaining in case the chained handler
  // siglongjmps through us.
  SIGNAL_HANDLER_GUARD_NO_SAMPLE();
  if (crashHandlerInternal(signo, siginfo, ucontext, bootstrap_fence)) {
    return;  // Handled — destructor decrements depth
  }
  SIGNAL_HANDLER_GUARD_RELEASE();
  // Not handled, chain to next handler
  SigAction chain = OS::getBusChainTarget();
  if (chain != nullptr) {
    chain(signo, siginfo, ucontext);
  } else if (orig_busHandler != nullptr) {
    orig_busHandler(signo, siginfo, ucontext);
  }
}

// Returns: 0 = not handled (chain to next handler), non-zero = handled
int Profiler::crashHandlerInternal(int signo, siginfo_t *siginfo, void *ucontext,
                                   CrashBootstrapFence& bootstrap_fence) {
  ProfiledThread* thrd = ProfiledThread::current();
  bool have_tls_protection = thrd != nullptr && thrd->enterCrashHandler();
  bootstrap_fence.disarm();
#ifdef UNIT_TEST
  if (crashHandlerAdmittedForTest != nullptr) crashHandlerAdmittedForTest();
#endif

  // Admission is fenced, but safefetch must run before rejection: a nested
  // recovery may occur at the crash-depth limit. Undo any successful admission.
  if (SafeAccess::handle_safefetch(signo, ucontext)) {
    if (have_tls_protection) {
      thrd->exitCrashHandler();
    }
    return 1;
  }
  if (thrd != nullptr && !have_tls_protection) {
    return 0;
  }

  StackFrame frame(ucontext);
  uintptr_t pc = frame.pc();

  uintptr_t fault_address = (uintptr_t)siginfo->si_addr;
  if (pc == fault_address) {
    // it is 'pc' that is causing the fault; can not access it safely
    if (have_tls_protection) {
      thrd->exitCrashHandler();
    }
    return 0;  // not handled, safe to chain
  }

  if (WX_MEMORY && Trap::isFaultInstruction(pc)) {
    if (have_tls_protection) {
      thrd->exitCrashHandler();
    }
    return 1;  // handled
  }

  // Profiler::checkFault has its own check if we're in a protected stack walk.
  // If the fault is from our protected walk, it will siglongjmp and never return.
  // If it returns, the fault wasn't from our code.
  Profiler::checkFault(thrd, siginfo, ucontext);

  if (VM::isHotspot()) {
    // the following checks require vmstructs and therefore HotSpot

    // Workaround for JDK-8313796 if needed. Setting cstack=dwarf also helps
    if (_need_JDK_8313796_workaround &&
        VMStructs::isInterpretedFrameValidFunc((const void *)pc) &&
        frame.skipFaultInstruction()) {
      if (have_tls_protection) {
        thrd->exitCrashHandler();
      }
      return 1;  // handled
    }
  }

  if (have_tls_protection) {
    thrd->exitCrashHandler();
  }
  return 0;  // not handled, safe to chain
}

#ifdef UNIT_TEST
void Profiler::setAddressRangeForTest(uintptr_t min, uintptr_t max) {
  profiler_min_address.store(min, std::memory_order_relaxed);
  profiler_max_address.store(max, std::memory_order_relaxed);
}

void Profiler::resetAddressRangeForTest() {
  profiler_min_address.store(0, std::memory_order_relaxed);
  profiler_max_address.store(0, std::memory_order_relaxed);
}
#endif

void Profiler::setupSignalHandlers() {
  // Do not re-run the signal setup (run only when VM has not been loaded yet)
  if (__sync_bool_compare_and_swap(&_signals_initialized, false, true)) {
      // Initialize infrastructure before enabling signal handler

      // Eagerly initialize the Counters singleton off the signal path, before any
      // handler that increments counters is installed. The crash handler
      // (crashHandlerInternal -> SafeAccess::handle_safefetch) bumps
      // SAFEFETCH_FAILED / SAFESTORE_FAILED / SAFECOPY_FAILED /
      // SAFECSTRING_FAILED, and other async handlers bump the STACKWALK*
      // counters. The first touch of the singleton lazily runs
      // aligned_alloc + memset and takes the C++ static-init guard lock — none of
      // which are async-signal-safe. Forcing that construction here guarantees the
      // signal path only ever performs lock-free atomic increments on the
      // already-allocated array.
      (void)Counters::getCounters();

      // Get address range of java profiler library
      Libraries* libs = Libraries::instance();
      CodeCache* prof_lib = libs->findLibraryByAddress((const void*)&Profiler::setupSignalHandlers);
      assert(prof_lib != nullptr);
      profiler_min_address = reinterpret_cast<uintptr_t>(prof_lib->minAddress());
      profiler_max_address = reinterpret_cast<uintptr_t>(prof_lib->maxAddress());
      // Prevents the compiler from moving profiler_min_address/profiler_max_address stores pass
      // signal handler setup.
      std::atomic_signal_fence(std::memory_order_release);

      #ifdef __FAULT_INJECTION__
      // Reserve the PROT_NONE guard region used to poison memory-access sites.
      // Done here (off the signal path) once handlers are installed.
      faultinj::init();
      #endif

      // Installed on every JVM: SafeAccess reads and sigsetjmp-protected walks recover only
      // here, and run on every JVM. A fault we do not recover is chained to the next handler.
      // IMPORTANT: protectSignalHandlers must be called BEFORE replaceSigsegvHandler so that
      // the original (JVM's) handlers are saved before we install ours. This way, when we
      // intercept other libraries' sigaction calls and return oldact, we return the JVM's
      // handler (not ours), preventing infinite chaining loops.
      OS::protectSignalHandlers(segvHandler, busHandler);
      orig_segvHandler = OS::replaceSigsegvHandler(segvHandler);
      orig_busHandler = OS::replaceSigbusHandler(busHandler);
      // Patch sigaction GOT in libraries with broken signal handlers (already loaded)
      LibraryPatcher::patch_sigaction();
      _fault_handlers_installed.store(true, std::memory_order_release);
  }
}


/**
 * Update thread name for the given thread
 */
void Profiler::updateThreadName(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread,
                                bool self) {
  JitWriteProtection jit(true); // workaround for JDK-8262896
  jvmtiThreadInfo thread_info;
  int native_thread_id = -1;

  if (self) {
    // if updating the current thread, use the native thread id from the
    // ProfilerThread, it is faster and safer.
    native_thread_id = ProfiledThread::currentTid();
    assert(native_thread_id != -1);
  } else {
    native_thread_id = JVMThread::nativeThreadId(jni, thread);
    if (jni->ExceptionCheck()) {
      jni->ExceptionClear();
    }
  }

  if (native_thread_id >= 0 &&
    jvmti->GetThreadInfo(thread, &thread_info) == 0) {
    jlong java_thread_id = JVMThread::javaThreadId(jni, thread);
    _thread_info.set(native_thread_id, thread_info.name, java_thread_id);
    jvmti->Deallocate((unsigned char *)thread_info.name);
  }
}

void Profiler::updateJavaThreadNames() {
  jvmtiEnv *jvmti = VM::jvmti();
  jint thread_count;
  jthread *thread_objects;
  if (jvmti->GetAllThreads(&thread_count, &thread_objects) != 0) {
    return;
  }

  JNIEnv *jni = VM::jni();
  for (int i = 0; i < thread_count; i++) {
    if (thread_objects[i] == nullptr) {
      continue;
    }
    updateThreadName(jvmti, jni, thread_objects[i]);
    jni->DeleteLocalRef(thread_objects[i]);
  }

  jvmti->Deallocate((unsigned char *)thread_objects);
}

void Profiler::updateNativeThreadNames(bool defer_initializing) {
  ThreadList *thread_list = OS::listThreads();
  constexpr size_t buffer_size = 64;
  char name_buf[buffer_size];  // Stack-allocated buffer

  // A freshly cloned thread inherits the creating thread's comm until it sets
  // its own name; for the threads we want here that creator is typically the
  // main thread, so the inherited name is the process name. When deferring, we
  // skip recording it and let a later pass capture the final name.
  char proc_name[buffer_size];
  bool have_proc_name =
      defer_initializing && OS::threadName(OS::processId(), proc_name, buffer_size);

  while (thread_list->hasNext()) {
    int tid = thread_list->next();
    _thread_info.updateThreadName(
        tid, [&](int tid) -> std::string {
          if (OS::threadName(tid, name_buf, buffer_size)) {
            // Skip a thread still showing the inherited process name: it is
            // probably mid-initialization. Recording it would latch a
            // provisional name (updateThreadName is first-writer-wins).
            if (have_proc_name && strcmp(name_buf, proc_name) == 0) {
              return std::string();
            }
            // name_buf is NUL-terminated by OS::threadName; let
            // std::string find the length rather than storing the
            // full 64-byte buffer (NUL + trailing garbage).
            return std::string(name_buf);
          }
          return std::string();
        });
  }

  delete thread_list;
}

static void recordSamplerChoice(SamplerChoice *choice, SamplerChoice value) {
  if (choice != nullptr) {
    *choice = value;
  }
}

Engine *Profiler::selectCpuEngine(Arguments &args, SamplerChoice *choice) {
  recordSamplerChoice(choice, SamplerChoice::NONE);
  if (args._cpu < 0 &&
      (args._event == NULL || strcmp(args._event, EVENT_NOOP) == 0)) {
    return &noop_engine;
  } else if (args._cpu >= 0 || strcmp(args._event, EVENT_CPU) == 0) {
    if (VM::isOpenJ9()) {
      bool jvmti_requested = !J9Support::shouldUseAsgct();
      if (jvmti_requested || !J9Support::can_use_ASGCT()) {
        recordSamplerChoice(choice, jvmti_requested
                                        ? SamplerChoice::JVMTI_REQUESTED
                                        : SamplerChoice::JVMTI_GATED);
        if (!J9Support::is_jvmti_jmethodid_safe()) {
          LOG_WARN("Safe jmethodID access is not available on this JVM. Using "
                    "CPU profiler on your own risk. Use -XX:+KeepJNIIDs=true JVM "
                    "flag to make access to jmethodIDs safe, if your JVM supports it");
        }
        TEST_LOG("J9[cpu]=jvmti");
        return &j9_engine;
      }
      TEST_LOG("J9[cpu]=asgct");
      recordSamplerChoice(choice, SamplerChoice::ASGCT);
    }
    // Prefer the JVMTI JFR-delegated engine when the HotSpot extension is
    // available and the user opted into jvmtistacks.  On Linux, CTimerJvmti
    // uses per-thread CPU timers.  On other platforms (e.g. macOS) it is not
    // supported, so fall back to ITimerJvmti which uses setitimer(ITIMER_PROF).
    if (args._jvmtistacks) {
      if (!ctimer_jvmti.check(args)) {
        TEST_LOG("HS[cpu]=ctimer_jvmti");
        return &ctimer_jvmti;
      }
      if (!itimer_jvmti.check(args)) {
        TEST_LOG("HS[cpu]=itimer_jvmti");
        return &itimer_jvmti;
      }
      Log::warn("jvmtistacks requested but no JVMTI CPU engine is available; falling back to ASGCT");
    }
    return !ctimer.check(args)
               ? (Engine *)&ctimer
               : (!perf_events.check(args) ? (Engine *)&perf_events
                                           : (Engine *)&itimer);
  } else if (strcmp(args._event, EVENT_WALL) == 0) {
    return &noop_engine;
  }
  // Explicit CPU events skip the J9 sampler gate above and always use ASGCT.
  if (VM::isOpenJ9()) {
    recordSamplerChoice(choice, SamplerChoice::ASGCT);
  }
  if (strcmp(args._event, EVENT_ITIMER) == 0) {
    return &itimer;
  } else if (strcmp(args._event, EVENT_CTIMER) == 0) {
    return &ctimer;
  } else {
    return &perf_events;
  }
}

bool Profiler::wallRegistryTrackingSupportedForTest() {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  Arguments args;
  args._wall = 1000000;
  return selectWallEngine(args)->supportsUnfilteredThreadRegistryTracking();
}

bool Profiler::taskBlockSupportedForTest(JNIEnv* env, jthread thread) {
  return wallRegistryTrackingSupportedForTest() && JVMSupport::isPlatformThread(env, thread);
}

Engine *Profiler::selectWallEngine(Arguments &args, SamplerChoice *choice) {
  recordSamplerChoice(choice, SamplerChoice::NONE);
  if (args._wall < 0 &&
      (args._event == NULL || strcmp(args._event, EVENT_WALL) != 0)) {
    return &noop_engine;
  }
  if (VM::isOpenJ9()) {
    bool jvmti_requested = args._wallclock_sampler == JVMTI || !J9Support::shouldUseAsgct();
    if (jvmti_requested || !J9Support::can_use_ASGCT()) {
      recordSamplerChoice(choice, jvmti_requested
                                      ? SamplerChoice::JVMTI_REQUESTED
                                      : SamplerChoice::JVMTI_GATED);
      if (!J9Support::is_jvmti_jmethodid_safe()) {
        LOG_WARN("Safe jmethodID access is not available on this JVM. Using "
                  "wallclock profiler on your own risk. Use -XX:+KeepJNIIDs=true JVM "
                  "flag to make access to jmethodIDs safe, if your JVM supports it");
      }
      j9_engine.sampleIdleThreads();
      TEST_LOG("J9[wall]=jvmti");
      return (Engine *)&j9_engine;
    } else {
      TEST_LOG("J9[wall]=asgct");
      recordSamplerChoice(choice, SamplerChoice::ASGCT);
      return (Engine *)&wall_asgct_engine;
    }
  }
  // jvmtistacks overrides _wallclock_sampler when the HotSpot extension is available.
  if (args._jvmtistacks && VM::canRequestStackTrace()) {
    TEST_LOG("HS[wall]=jvmti");
    return (Engine *)&wall_jvmti_engine;
  }
  switch (args._wallclock_sampler) {
        case JVMTI:
            fprintf(stderr, "[ddprof] [WARN] JVMTI wallclock is not available on this JVM, fallback to ASGCT wallclock\n");
            [[fallthrough]];
        case ASGCT:
        default:
            return (Engine*)&wall_asgct_engine;
    }
}

void Profiler::reportJ9SamplerRisks(SamplerChoice cpu, SamplerChoice wall) {
  _j9_asgct_deadlock_risk = false;
  if (!VM::isOpenJ9()) {
    return;
  }
  TEST_LOG("J9[choice] cpu=%s wall=%s", samplerChoiceName(cpu),
           samplerChoiceName(wall));
  J9VersionProps props = J9Support::readVersionProps(VM::jvmti(), VM::jni());
  TEST_LOG("J9[props] vm=%s runtime=%s", props.vm_version.c_str(),
           props.runtime_version.c_str());
  _j9_asgct_deadlock_risk =
      J9Support::reportSamplerRisks(cpu, wall, props).deadlock_risk;
}

Engine *Profiler::selectAllocEngine(Arguments &args) {
  if (VM::canSampleObjects()) {
    return static_cast<Engine *>(ObjectSampler::instance());
  } else {
    Log::info("Not enabling the alloc profiler, SampledObjectAlloc is not "
              "supported on this JVM");
    return &noop_engine;
  }
}

Error Profiler::checkJvmCapabilities() {
  if (!JVMThread::hasJavaThreadId()) {
    return Error("Could not find Thread ID field. Unsupported JVM?");
  }

  if (VM::isUseAdaptiveGCBoundarySet()) {
    return Error(
        "The user has explicitly set -XX:+UseAdaptiveGCBoundary so the "
        "profiler has been disabled to avoid the risk of crashing.");
  }

  if (_dlopen_entry == NULL) {
    CodeCache *lib = _libs->findJvmLibrary("libj9prt");
    if (lib == NULL || (_dlopen_entry = lib->findImport(im_dlopen)) == NULL) {
      return Error("Could not set dlopen hook. Unsupported JVM?");
    }
  }

  if (!VM::libjvm()->hasDebugSymbols()) {
    Log::warn("Install JVM debug symbols to improve profile accuracy");
  }

  return Error::OK;
}

void Profiler::check_JDK_8313796_workaround() {
  int java_version = VM::java_version();
  int java_update_version = VM::java_update_version();

  // JDK-8313796 has been fixed in JDK 22 and backported to
  // JDK versions 11.0.21, 17.0.9 and 21.0.1
  bool fixed_version = java_version >= 22 ||
                         (java_version == 11 && java_update_version >= 21) ||
                         (java_version == 17 && java_update_version >= 9) ||
                         (java_version == 21 && java_update_version >= 1);
    _need_JDK_8313796_workaround = !fixed_version;
}

Error Profiler::checkState() {
  State s = state();
  if (s == ERROR) {
    return Error("Profiler encountered fatal error");
  } else if (s == NEW) {
    // prewarmUnwinder() closes a glibc-specific pthread_exit/pthread_cancel
    // landmine (see its comment) by force-loading libgcc_s.so.1 up front.
    // A failure only matters on glibc, where that landmine is real; musl
    // never hits the code path that needs libgcc_s, so a missing library
    // there is not a reason to fail profiler startup.
    if (!prewarmUnwinder() && !OS::isMusl()) {
      _state.store(ERROR, std::memory_order_release);
      return Error("Missing libgcc_s.so.1");
    }

    // Make sure JVMSupport is initialized
    // In theory, it should be initialized in JVMTI::VMInit() callback,
    // but the callback arrives too late, after this method is called.
    if (!JVMSupport::initialize()) {
      _state.store(ERROR, std::memory_order_release);
      return Error("Profiler encountered fatal error");
    }
  } else if (s > IDLE) {
    return Error("Profiler already started");
  }
  return Error::OK;
}

Error Profiler::init() {
  MutexLocker ml(_state_lock);

  State s = state();
  if (s == ERROR) {
    return Error("Profiler encountered fatal error");
  } else if (s == NEW) {
    // Make sure JVMSupport is initialized
    // In theory, it should be initialized in JVMTI::VMInit() callback,
    // but the callback arrives too late, after this method is called.
    if (!JVMSupport::initialize()) {
      _state.store(ERROR, std::memory_order_release);
      return Error("Profiler encountered fatal error");
    }

    // Arms the persistent pthread_create patch (the first start() installs it).
    // After JVMSupport::initialize(): the hook needs ProfiledThread TLS.
    // On glibc the hooked threads end with pthread_exit(), which loads libgcc_s
    // lazily: do not arm the hook unless prewarmUnwinder() has loaded it, as
    // checkState() requires before start() arms it.
    if (prewarmUnwinder() || OS::isMusl()) {
      LibraryPatcher::initialize_persistent();
    }

    // The idle footprint before the first start().
    NativeMem::logLive("after init");
  }
  // Unlike checkState(), init() does not reject a RUNNING/TERMINATED
  // profiler: it is idempotent per-thread setup for the Java API
  // (e.g. JavaProfiler.getInstance()), not a state transition, and the
  // agent may already be RUNNING by the time it is called (VMInit can
  // auto-start the profiler before Java code gets a chance to call in).

  // JNI down call, outside signal handler
  ProfiledThread::initCurrentThreadSignalSafe();
  return Error::OK;
}

void Profiler::setTaskBlockEnabled(bool enabled) {
  if (enabled) {
    // Keep callback admission closed until native setup has either completed
    // or rolled back, so partial event enablement cannot create paired state.
    bool monitor_events_enabled = setNativeMonitorTaskBlockEventsEnabled(true);
    _task_block_monitor_events_enabled.store(monitor_events_enabled,
                                             std::memory_order_release);
    _task_block_enabled.store(true, std::memory_order_release);
    return;
  }

  _task_block_enabled.store(false, std::memory_order_release);
  // Clear callback admission before teardown. Failed setup and rollback can leave
  // JVMTI events enabled while this flag is false, so teardown is unconditional.
  _task_block_monitor_events_enabled.exchange(false, std::memory_order_acq_rel);
  setNativeMonitorTaskBlockEventsEnabled(false);
}

Error Profiler::start(Arguments &args, bool reset) {
  MutexLocker ml(_state_lock);
  Error error = checkState();
  if (error) {
    return error;
  }
  // Reject before resetRecordingState() can clear roots retained by failed output.
  if (_jfr._rec != nullptr || _jfr._uncertain_create_fd >= 0) {
    return Error("Previous recording output is still owned");
  }
  _task_block_enabled.store(false, std::memory_order_release);
  // A previous mixed-success or failed start must not leave a stale mask that a
  // later stop() would act on; success publishes `activated` below.
  _activated_mask = 0;

  // The idle footprint this start() begins from.
  NativeMem::logLive("before start");

  // Sanity checks run at most once per process, across start and stop cycles.
  // Profiler::start() sets sanity_checked to true before it checks
  // _skip_sanity_checks, not after. If it set the flag only when the checks
  // ran, a nosanity start would leave sanity_checked false. A later start
  // without nosanity would then run the checks unexpectedly and could fail.
  //
  // A failed check does not abort startup. The resource estimate is
  // inherently approximate, so Profiler::start() logs a warning and records
  // the failure as a JFR setting (see Recording::writeSettings) instead of
  // refusing to profile.
  static bool sanity_checked = false;
  if (!sanity_checked) {
    sanity_checked = true;
    if (!args._skip_sanity_checks) {
      Error sanity_result = SanityChecker::runChecks(args);
      if (sanity_result) {
        _sanity_check_failed = true;
        _sanity_check_message = sanity_result.message();
        LOG_WARN("Continuing to start profiler despite failed sanity check "
                 "(see JFR settings for details).");
      }
    }
  }

  error = checkJvmCapabilities();
  if (error) {
    return error;
  }

  _omit_stacktraces = args._lightweight;
  _remote_symbolication = args._remote_symbolication;
  _libs->setRemoteSymbolication(_remote_symbolication);
  _wall_precheck = args._wall_precheck;
  _event_mask =
      ((args._event != NULL && strcmp(args._event, EVENT_NOOP) != 0) ? EM_CPU
                                                                     : 0) |
      (args._cpu >= 0 ? EM_CPU : 0) | (args._wall >= 0 ? EM_WALL : 0) |
      (args._record_allocations || args._record_liveness || args._gc_generations
           ? EM_ALLOC
           : 0) |
      (args._nativemem >= 0 ? EM_NATIVEMEM : 0) |
      (args._nativesocket ? EM_NATIVESOCKET : 0);

  if (_event_mask == 0) {
    return Error("No profiling events specified");
  }

  // Recording-scoped liveness and allocation metadata must not survive when the new recording
  // does not activate the optional allocation engine.
  LivenessTracker::instance()->resetSession();
  ObjectSampler::instance()->resetSession();

  // Commit _features before the reset block so any signal-handler code that
  // reads _features.* observes the correct enabled state once profiling
  // engines start.
  _features = args._features;
  if (VM::hotspot_version() < 8) {
      _features.java_anchor = 0;
      _features.gc_traces = 0;
  }
  if (!VMStructs::hasClassNames()) {
      _features.vtable_target = 0;
  }
  if (!VMStructs::hasCompilerStructs()) {
      _features.comp_task = 0;
  }

  if (reset || _start_time == 0) {
    // Reset counters. _sample_seq is intentionally not reset: it is a
    // monotonically increasing uniqueness generator for correlation IDs and
    // must not repeat values across recording sessions.
    _total_samples = 0;
    memset(_failures, 0, sizeof(_failures));

    resetRecordingState();
    WallClockCounters::reset();

    // Reset thread names and IDs
    _thread_info.clearAll();
  }

  // Storage stop() or the reset above released. After Counters::reset(), so
  // the storage counters count exactly this allocation.
  if (!acquireRecordingMemory()) {
    return Error("Failed to allocate call trace storage; retry start()");
  }
  // Covers every failed start() from here on; disarmed once the recording runs.
  RecordingMemoryScope recording_memory(this);
  // Before any engine starts, so no call trace id is cached under the old value.
  __atomic_add_fetch(&_epoch, 1, __ATOMIC_RELAXED);
  // Defensive: a cached tail id names call-trace storage released at stop();
  // drop it before an engine can flush it into this recording.
  _thread_filter.resetUnownedBlockedTails();
  // Open before any engine starts, so early allocation callbacks can intern.
  _intern_open.store(true, std::memory_order_release);

  // (Re-)allocate calltrace buffers, also after stop() freed them
  size_t nelem = CallTraceBuffer::capacity(args._jstackdepth, args._alloc_stack);
  if (_max_stack_depth != args._jstackdepth || _calltrace_buffer_capacity[0] != nelem ||
      _calltrace_buffer[0] == NULL) {
    size_t prev_nelem = _calltrace_buffer_capacity[0];

    // Phase 1: allocate all replacements up front; on a failure free them and
    // fail with no partial swap. recording_memory then releases the old
    // buffers too, leaving the idle state stop() leaves.
    CallTraceBuffer *fresh[CONCURRENCY_LEVEL];
    for (int i = 0; i < CONCURRENCY_LEVEL; i++) {
      fresh[i] = (CallTraceBuffer*)calloc(nelem, sizeof(CallTraceBuffer));
      if (fresh[i] == NULL) {
        for (int j = 0; j < i; j++) {
          free(fresh[j]);
        }
        // recording_memory frees what acquireRecordingMemory() allocated
        // above and the old buffers, back to the idle state.
        return Error("Not enough memory to allocate stack trace buffers (try "
                     "smaller jstackdepth)");
      }
    }

    // Phase 2: all allocations succeeded — commit. Swap each shard under its
    // per-shard lock (readers acquire it via tryLock before reading
    // _calltrace_buffer, so none observes a freed pointer mid-replacement),
    // then free the old buffer and reconcile accounting.
    _max_stack_depth = args._jstackdepth;
    for (int i = 0; i < CONCURRENCY_LEVEL; i++) {
      NativeMem::record(NM_CALLTRACE, (long long)(nelem * sizeof(CallTraceBuffer)));
      _locks[i].lock();
      CallTraceBuffer *prev = _calltrace_buffer[i];
      _calltrace_buffer[i] = fresh[i];
      _calltrace_buffer_capacity[i] = nelem;
      _locks[i].unlock();
      if (prev != NULL) {
        free(prev);
        // Account the free after it has happened, consistent with the other
        // decrement sites (FlightRecorder::stop, ~ThreadFilter).
        NativeMem::record(NM_CALLTRACE, -(long long)(prev_nelem * sizeof(CallTraceBuffer)));
      }
    }
  }

  // Remote symbolication is now inline in ASGCT_CallFrame
  // No separate pool allocation needed!

  _safe_mode = args._safe_mode;
  if (VM::hotspot_version() < 8 || VM::isZing()) {
    _safe_mode |= GC_TRACES | LAST_JAVA_PC;
  }

  // Registration stays closed until the CPU engine starts; unregistration
  // stays open (see _engines_ready). No wait here: only replaceCpuEngine() and
  // the CPU engine's table sizing touch per-thread tables, each behind its own
  // ThreadTablesFreeze.
  _engines_ready.store(false, std::memory_order_seq_cst);
  // Records left by an earlier recording's freezes must not be replayed now.
  clearSkippedUnregistrations();
  SamplerChoice cpu_choice;
  SamplerChoice wall_choice;
  if (!replaceCpuEngine(selectCpuEngine(args, &cpu_choice))) {
    // Nothing replaced or released yet. Retryable, like the earlier error
    // returns in this function.
    return Error("thread hook calls did not drain; retry start()");
  }
  __atomic_store_n(&_wall_engine, selectWallEngine(args, &wall_choice), __ATOMIC_RELEASE);
  // Before _jfr.start(): Recording::writeSettings() records the result.
  reportJ9SamplerRisks(cpu_choice, wall_choice);

  // Java API starts opt in after the bridge's startup-argument probe has run.
  // Enable the extension before a selected delegated engine can request stacks.
  if (args._jvmtistacks &&
      (((_event_mask & EM_CPU) &&
        (_cpu_engine == &ctimer_jvmti || _cpu_engine == &itimer_jvmti)) ||
       ((_event_mask & EM_WALL) && _wall_engine == &wall_jvmti_engine)) &&
      !VM::initializeRequestStackTrace()) {
    return Error("Failed to initialize JVM delegated stack traces");
  }

  const char *filter = args._filter != nullptr ? args._filter : "0";
  _block_tracker.setUnownedContextSnapshotsNeeded(
      (_event_mask & EM_WALL) != 0 && args._wall_precheck &&
      _wall_engine == &wall_asgct_engine && !_omit_stacktraces);
  const bool track_unfiltered_wall =
      (_event_mask & EM_WALL) != 0 && args._wall_precheck &&
      args._filter != nullptr && args._filter[0] == '\0' &&
      _wall_engine->supportsUnfilteredThreadRegistryTracking();
  _thread_filter.init(filter, track_unfiltered_wall);

  // Both modes retain native identities across recordings. Unfiltered owners
  // refresh payload lazily against the new recording epoch; context-filtered
  // recordings must clear membership before threads opt in again.
  if (_thread_filter.enabled()) {
    _thread_filter.clearActive();
  }

  // Set up the sampled thread's TLS in both modes. Only context-filtered
  // recordings (enabled()) eagerly register the calling thread. In
  // unfiltered-wall-precheck mode the caller binds lazily through
  // ThreadFilter::ensureOwnerSlot() on its first hook, like every other thread.
  // Retained unfiltered slots stay ineligible until their owner refreshes
  // against the new recording epoch.
  if (_thread_filter.registryActive()) {
    ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
    assert(current != nullptr);
    int tid = current->tid();
    if (_thread_filter.enabled() &&
        _thread_filter.activeSlotForId(current->filterSlotId(), tid) == nullptr) {
      current->setFilterSlotId(_thread_filter.registerThread(tid, current->logicalContextWindowState()));
    }
  }

  _cstack = args._cstack;
  _force_jmethodID = args._force_jmethodID;
  if (_cstack == CSTACK_DEFAULT) {
    if (VMStructs::hasStackStructs() && OS::isLinux()) {
      _cstack = CSTACK_VM;
    } else if (DWARF_SUPPORTED) {
      _cstack = CSTACK_DWARF;
    }
  }
  if (_cstack == CSTACK_DWARF && !DWARF_SUPPORTED) {
    _cstack = CSTACK_NO;
    Log::warn("DWARF unwinding is not supported on this platform. Defaulting "
              "to no native call stack unwinding.");
  } else if (_cstack == CSTACK_LBR && _cpu_engine != &perf_events) {
    _cstack = CSTACK_NO;
    Log::warn("Branch stack is supported only with PMU events");
  } else if (_cstack == CSTACK_VM) {
    if (!VMStructs::hasStackStructs()) {
      _cstack = DWARF_SUPPORTED ? CSTACK_DWARF : CSTACK_NO;
      Log::error("VMStructs stack walking is not supported on this JVM/platform, defaulting to the default native call stack unwinding mode.");
    }
  }

  args._cstack = _cstack;

  // Before initExecution(): its jmethodID preload snapshots the loaded
  // classes, so CLASS_PREPARE must be on by then. Events before it sets the
  // load state are ignored; the snapshot covers those classes.
  enablePersistentJvmtiEvents();

  // Allocation/live-heap stacks: the VM walker needs the VMStructs stack walking
  // cstack=vm uses, so by default it follows cstack.
  _alloc_stack = args._alloc_stack;
  if (_alloc_stack == ALLOCSTACK_AUTO) {
    _alloc_stack = VM::isHotspot() && _cstack == CSTACK_VM ? ALLOCSTACK_VM : ALLOCSTACK_JVMTI;
  } else if (_alloc_stack != ALLOCSTACK_JVMTI && !(VM::isHotspot() && VMStructs::hasStackStructs())) {
    Log::warn("allocstack=vm/verify needs HotSpot VMStructs stack walking; using allocstack=jvmti");
    _alloc_stack = ALLOCSTACK_JVMTI;
  }

  // Prepare JVMSupport for execution. Must follow the _cstack resolution
  // above: initExecution() picks the jmethodID mode from cstackMode().
  JVMSupport::initExecution(args, VM::jvmti(), VM::jni());

  // An -agentpath session never calls init(). Idempotent; before the first
  // updateSymbols(), so its scan installs the persistent patches.
  LibraryPatcher::initialize_persistent();

  // Kernel symbols are useful only for perf_events without --all-user
  _libs->updateSymbols(_cpu_engine == &perf_events && (args._ring & RING_KERNEL));

  // Extract build-ids for remote symbolication if enabled
  if (_remote_symbolication) {
    _libs->updateBuildIds();
  }

  // Refresher must be running before the trap fires: dlopen_hook's
  // signal-context branch only marks dirty and relies on the refresher
  // to call refresh() within REFRESH_INTERVAL_NS (500 ms).
  _libs->startRefresher();
  // The refresher's pthread_create() binds the profiler's own PLT slot, which
  // updateSymbols() may have found unbound (see capture_plt_binding()).
  LibraryPatcher::patch_libraries_awaiting_plt_binding();

  // Always enable library trap to catch wasmtime loading and patch its broken sigaction
  switchLibraryTrap(true);

  if (args._context_attributes.size() > DD_TAGS_CAPACITY) {
    Log::warn("attributes: %zu attributes requested but capacity is %u; extra attributes will be ignored",
               args._context_attributes.size(), DD_TAGS_CAPACITY);
    args._context_attributes.resize(DD_TAGS_CAPACITY);
  }
  JfrMetadata::reset();
  JfrMetadata::initialize(args._context_attributes);
  _num_context_attributes = args._context_attributes.size();
  error = _jfr.start(args, reset);
  if (error) {
    _thread_filter.deactivateRecording();
    switchLibraryTrap(false);
    _libs->stopRefresher();
    return error;
  }
  initializeTaskBlockDurationThreshold();

  // Must precede every signal-based engine's start() below: SamplerPerfProbe
  // (samplerPerf.h) calls OS::nanotime() from inside the signal handler, and
  // on macOS that can be the lazy, non-atomic first-call init of
  // mach_timebase_info (os_macos.cpp). Priming it here, synchronously on this
  // thread, means it is already initialized by the time any SIGPROF/SIGALRM
  // can fire.
  SamplerPerf::primeClock();

  // A CPU engine failure is recoverable and logged by startCpuEngine().
  int activated = 0;
  if ((_event_mask & EM_CPU) && _cpu_engine != &noop_engine &&
      startCpuEngine(args)) {
    activated |= EM_CPU;
  }
  if (state() == ERROR) {
    // startCpuEngine() could not close the registration gate after the CPU
    // engine failed. Nothing else has started; undo the setup above.
    Error retained = rollBackStart();
    return retained ? retained : Error("thread hook calls did not drain; the profiler is disabled");
  }
  if ((_event_mask & EM_WALL) && _wall_engine != &noop_engine) {
    // Enable wall clock BEFORE starting its pthread: timerLoopCommon() checks
    // _enabled once at startup and exits early if false, so the pthread would
    // otherwise die immediately and wall profiling would be silently dead for
    // the recording. JFR is already initialized by this point (_jfr.start()
    // ran above).
    _wall_engine->enableEvents(true);
    error = _wall_engine->start(args);
    if (error) {
      Log::warn("%s", error.message());
      _wall_engine->enableEvents(false);
      error = Error::OK; // recoverable
    } else {
      activated |= EM_WALL;
    }
  }
  if (_event_mask & EM_ALLOC) {
    _alloc_engine = selectAllocEngine(args);
    if (_alloc_engine != &noop_engine) {
      error = _alloc_engine->start(args);
      if (error) {
        Log::warn("%s", error.message());
        error = Error::OK; // recoverable
      } else {
        activated |= EM_ALLOC;
      }
    }
  }
  if (args._reference_chains) {
    // Reference-chain tracking chases LivenessTracker's leak-tagged
    // candidates, so it only runs when allocation sampling actually
    // activated. Must run AFTER ObjectSampler::start() ->
    // LivenessTracker::start() (ordering noted in referenceChains.cpp) -
    // the block above is that ordering point.
    bool chains_active = false;
    if (activated & EM_ALLOC) {
      error = ReferenceChainTracker::instance()->start(args);
      if (error) {
        Log::warn("%s", error.message());
        error = Error::OK; // recoverable - recording continues without chains
      } else {
        ReferenceChainTracker::instance()->startThread();
        // Pre-existing threads are registered below, once thread events are on.
        _reference_chains_active = true;
        chains_active = true;
      }
    }
    if (!chains_active) {
      // initialize() may have armed the leak signal (and stamped burn-in) for the
      // (liveness && reference_chains) leg; with chains not active - alloc engine did not
      // activate, or the tracker failed to start - that leg has no consumer. Clear it
      // (generations keeps its own leg).
      LivenessTracker::instance()->disableChainOnlyLeakSignal();
    }
  }
  if (_event_mask & EM_NATIVEMEM) {
    error = malloc_tracer.start(args);
    if (error) {
      Log::warn("%s", error.message());
      if (_event_mask == EM_NATIVEMEM) {
        // nativemem is the only requested mode: propagate the real error
        Error retained = rollBackStart();
        return retained ? retained : error;
      }
      error = Error::OK; // recoverable when other modes are also active
    } else {
      activated |= EM_NATIVEMEM;
    }
  }
  if (_event_mask & EM_NATIVESOCKET) {
    error = NativeSocketSampler::instance()->start(args);
    if (error) {
      Log::warn("%s", error.message());
      error = Error::OK; // recoverable
    } else {
      activated |= EM_NATIVESOCKET;
    }
  }

  // A recoverable wall-engine failure must not leave registry work enabled for
  // unrelated engines that did start successfully.
  if (track_unfiltered_wall && (activated & EM_WALL) == 0) {
    _thread_filter.deactivateRecording();
  }

  _activated_mask = activated;

  if (activated) {
    switchThreadEvents(JVMTI_ENABLE);

    if (_reference_chains_active) {
      // Pre-existing threads must be registered from the profiler lifecycle
      // (registerExistingThreads()'s own comment): onThreadStart() only sees
      // threads started after the recording began. Runs after thread events
      // are enabled so a thread started after the GetAllThreads() snapshot is
      // registered by onThreadStart() and a snapshot thread that exits is
      // unregistered by onThreadEnd(); a thread seen by both is re-registered
      // under the same tid, which registerThreadObject() handles.
      ReferenceChainTracker::instance()->registerExistingThreads(VM::jvmti(),
                                                                 VM::jni());
    }

    // Initialize this thread
    // Note: passing all nullptrs results in not able to resolve the thread name here.
    //      However, the thread name will be updated later in updateJavaThreadNames().
    // TODO: find a better way to resolve the thread name.
    onThreadStart(nullptr, nullptr, nullptr);

    // Enable CPU profiling last. CPU SIGPROF handlers write JFR events, so
    // _enabled must not become true until _jfr.start() has completed; we also
    // wait until after _cpu_engine->start() so the very first signal a thread
    // ever sees finds the engine fully wired. Unlike wall clock, CPU handlers
    // re-check _enabled on every signal, so enabling here (rather than before
    // start()) does not lose samples.
    // Paired with SignalInflight::drain() on the stop side. enableCpuEngine() enables
    // it only if the CPU engine itself started.
    enableCpuEngine(activated);

    setTaskBlockEnabled(
        (activated & EM_WALL) && args._wall_precheck && track_unfiltered_wall);
    if (taskBlockEnabled()) {
      _open_segments_collectable.store(true, std::memory_order_release);
      Error native_io_error = NativeSocketInterposer::instance()->start();
      if (native_io_error) Log::warn("%s", native_io_error.message());
    }
    _state.store(RUNNING, std::memory_order_release);
    _start_time = time(NULL);
    // What the recording allocated on top of "before start".
    recording_memory.armed = false;
    NativeMem::logLive("after start");
    return Error::OK;
  }
  // no engine was activated; perform cleanup
  Error retained = rollBackStart();
  return retained ? retained
                  : Error("Neither CPU, wallclock nor allocation profiling could be started");
}

void Profiler::collectOpenSegments(OpenTaskBlockSegments& open_segments, bool final_dump) {
  if (!openSegmentsCollectable()) return;
#ifdef UNIT_TEST
  if (stacklessOpenSegmentsForTest) {
    open_segments.collectWithoutStacksForTest(&_thread_filter, &_block_tracker, TSC::ticks(),
                                              final_dump);
    return;
  }
#endif
  open_segments.collect(&_thread_filter, &_block_tracker, final_dump);
}

Error Profiler::stop() {
  MutexLocker ml(_state_lock);
  if (state() != RUNNING) {
    return Error("Profiler is not active");
  }
  // Stop is a final dump: capture open intervals before TaskBlock is disabled. Gated on
  // _open_segments_collectable: a retried stop() runs with taskBlockEnabled() already off.
  OpenTaskBlockSegments open_segments(_max_stack_depth);
  collectOpenSegments(open_segments, true);
  setTaskBlockEnabled(false);

  // Order matters: disable engines first so the _enabled check inside signal
  // handlers will fail for any new signal delivered from now on. drain() then
  // waits for handlers that already passed the check to leave their JFR write
  // path. Only once those are gone is it safe to run the rest of the teardown
  // (engine stops, JFR teardown) without risking use-after-free.
  disableEngines();

  bool drained = SignalInflight::drain();
#ifdef UNIT_TEST
  if (stopDrainFailuresForTest > 0) {
    --stopDrainFailuresForTest;
    drained = false;
  }
#endif
  if (!drained) {
    // Signal handlers stuck past the timeout. Leave state == RUNNING so the
    // caller cannot start() against half-torn-down JFR and so engine stops
    // (notably BaseWallClock::stop()'s pthread_join) are not double-invoked.
    // The operation is idempotent on retry: disableEngines() above is an atomic
    // store, and no other engine stop has run yet.
    return Error("signal handlers did not drain; teardown skipped, retry stop()");
  }

  // Prevent existing paired intervals from recording during teardown. New
  // intervals were disabled above; this also drains endTaskBlock calls that
  // already entered their snapshot-and-record activity.
  if (!beginTaskBlockRotation()) {
    return Error("task-block rotation did not drain; teardown skipped, retry stop()");
  }

  // Close the reference-chain heap paths BEFORE joining the BFS thread: the flag gates the
  // thread-object registry and dump() emission, so flipping it first means nothing past the
  // flip stages anchor observations or thread-object registrations for a consumer that is about
  // to stop existing. A callback that already read the flag is handled downstream
  // (releaseAllThreadObjects() closes the registry; SignalInflight::drain() covers signal-path
  // writers). The BFS thread is the only FollowReferences caller, so the join below drains any
  // walk that read the flag before the flip.
  bool reference_chains_was_active = _reference_chains_active.load(
      std::memory_order_acquire);
  if (reference_chains_was_active) {
    _reference_chains_active.store(false, std::memory_order_release);
  }
  if (reference_chains_was_active &&
      !ReferenceChainTracker::instance()->stopThread()) {
    // Reopen the gate: teardown was skipped, so the recording stays intact and a retried
    // stop() re-enters this path (the join itself is idempotent for that retry).
    _reference_chains_active.store(true, std::memory_order_release);
    // Threads started while the gate was closed were never registered (onThreadStart gates on
    // the flag): re-run the start()-time snapshot over the reopened gate. A thread seen by both
    // the snapshot and a later onThreadStart is re-registered under the same tid, which
    // registerThreadObject() handles - the same reconciliation start() relies on.
    ReferenceChainTracker::instance()->registerExistingThreads(VM::jvmti(),
                                                               VM::jni());
    endTaskBlockRotation();
    return Error("reference chain BFS thread did not join; teardown skipped, retry stop()");
  }

  flushUnownedTailsAtStop();

  // Close the registration gate and wait for the calls already past it, so no
  // thread arms a timer or opens an fd after the engines below stop.
  // Unregistration stays open (see _thread_tables_stable). The engine stops
  // below tolerate a concurrent unregisterThread(): CTimer releases slots with a
  // per-slot CAS and frees its table only under its own ThreadTablesFreeze, and
  // PerfEvents::stop() is a no-op. For the same reason the stop still
  // completes if a registration call is stuck inside an engine after the wait
  // budget. Only an engine whose table outlives stop() can have that table
  // replaced under the call, so the profiler goes to ERROR for it alone (see
  // the end of stop()). Unregistration calls are not waited for here: they may
  // keep arriving during stop() under thread churn.
  bool hooks_drained = closeThreadRegistration();

  // A requested engine may fail while another starts; stop only activated engines.
  if (_activated_mask & EM_ALLOC)
    _alloc_engine->stop();
  if (reference_chains_was_active) {
    // The flag was flipped before the BFS join (above): new onThreadStart()/onThreadEnd() calls
    // skip the thread-object registry; a call that already read the flag is handled by
    // releaseAllThreadObjects() closing the registry.
    // The BFS thread was joined at the top of stop(); stop() below resets the
    // per-recording caches.
    // Write the tracker's still-undrained events into the final chunk before stop() clears
    // the queues - otherwise abandonment events queued since the last dump() are dropped for
    // good, and the final chunk's live-object/leak-tag events (written by
    // LivenessTracker::stop() via _alloc_engine->stop() above) have no ReferenceChain events
    // to match. Same writer shape as dump(): per-lock lock, drain, record, unlock; runs after
    // SignalInflight::drain() so no signal-path writer can contend, and the BFS thread is
    // already joined by stopThread() above so no new events can appear mid-drain.
    {
      int dump_tid = ProfiledThread::currentTid();
      u32 lock_index = getLockIndex(dump_tid >= 0 ? dump_tid : 0);
      _locks[lock_index].lock();
      std::vector<ReferenceChainEvent> chain_events;
      ReferenceChainTracker::instance()->drainPendingChainEvents(&chain_events);
      for (auto &event : chain_events) {
        _jfr.recordReferenceChain(lock_index, &event);
      }
      std::vector<ReferenceChainAbandonedEvent> abandoned_events;
      ReferenceChainTracker::instance()->drainPendingAbandonedEvents(
          &abandoned_events);
      for (auto &event : abandoned_events) {
        _jfr.recordReferenceChainAbandoned(lock_index, &event);
      }
      _locks[lock_index].unlock();
    }
    ReferenceChainTracker::instance()->stop();
    // BFS thread is joined by stopThread() above, so no walk can be holding a
    // copied ref: every registered/pending Thread global ref can be deleted
    // now instead of leaking until (and across) the next recording.
    ReferenceChainTracker::instance()->releaseAllThreadObjects(VM::jni());
  }
  // Stop the refresher BEFORE malloc and socket unpatch: the refresher calls
  // install_socket_hooks() which re-reads _socket_active before acquiring the
  // patch lock.  If the refresher runs concurrently with unpatch_socket_functions()
  // it can see _socket_active=true, wait for the lock, then re-patch PLT slots
  // that unpatch just restored.  Stopping the refresher here closes that window.
  _libs->stopRefresher();
  NativeSocketInterposer::instance()->stop();
  // The refresher also re-installs malloc hooks (MallocTracer::installHooks()).
  if (_activated_mask & EM_NATIVEMEM) {
    malloc_tracer.stop();
  }
  if (_activated_mask & EM_NATIVESOCKET)
    NativeSocketSampler::instance()->stop();
  if (_activated_mask & EM_WALL)
    _wall_engine->stop();
  if (_activated_mask & EM_CPU)
    _cpu_engine->stop();

  _thread_filter.deactivateRecording();

  switchLibraryTrap(false);
  switchThreadEvents(JVMTI_DISABLE);
  Libraries::instance()->refresh();
  updateJavaThreadNames();
  updateNativeThreadNames();
  // Refresh native-symbol counters so the final chunk (emitted by _jfr.stop()
  // below) reflects them even when stop() runs without a preceding dump().
  updateNativeLibMemStats();

  // If jvmtistacks delegation was used this recording, surface likely
  // misconfigurations. The JVM returns WRONG_PHASE when JFR is not recording
  // and NOT_AVAILABLE when JFR is recording but the StackTraceRequest event is
  // disabled. If the request was accepted the JVM will have written the
  // stack trace, so no warning is needed.
  if (VM::canRequestStackTrace()) {
    long long requested =
        Counters::getCounter(JVMTI_STACKS_REQUESTED);
    long long wrong_phase =
        Counters::getCounter(JVMTI_STACKS_FAILED_WRONG_PHASE);
    long long other =
        Counters::getCounter(JVMTI_STACKS_FAILED_OTHER);
    long long dropped_lock =
        Counters::getCounter(JVMTI_STACKS_DROPPED_LOCK);
    if (requested > 0 && wrong_phase * 2 >= requested) {
      fprintf(stderr,
              "[java-profiler] jvmtistacks: %lld of %lld stack-trace requests "
              "were rejected with WRONG_PHASE, so no async stack traces were "
              "emitted by the JVM. Start JFR (e.g. "
              "-XX:StartFlightRecording=...) before or as the profiler starts.\n",
              wrong_phase, requested);
    } else if (requested > 0 && other * 2 >= requested) {
      fprintf(stderr,
              "[java-profiler] jvmtistacks: %lld of %lld stack-trace requests "
              "were rejected with NOT_AVAILABLE. The jdk.StackTraceRequest event "
              "is likely disabled; enable it in the JFR configuration, e.g. "
              "-XX:StartFlightRecording=...,+jdk.StackTraceRequest#enabled=true.\n",
              other, requested);
    }
    if (dropped_lock > 0) {
      fprintf(stderr,
              "[java-profiler] jvmtistacks: %lld of %lld stack-trace requests "
              "were dropped due to lock contention; the corresponding "
              "jdk.StackTraceRequest events will have no matching profiler event.\n",
              dropped_lock, requested);
    }
  }

  // Per-sampler timing report. A no-op unless built with -PenableSamplerPerf.
  // Emitted before _jfr.stop() so the same counters are also correct in the
  // final JFR chunk.
  SamplerPerf::report();

  // writing these out before stopping the JFR recording allows to report the
  // correct counts in the recording
  _thread_info.reportCounters();

  Error output_error = rotateDictsAndRun([&]{
    ProfilerSegmentSink sink(this);
    open_segments.emit(&sink, &_thread_filter, &_block_tracker, TSC::ticks(), true);
    return _jfr.stop();
  });
  _open_segments_collectable.store(false, std::memory_order_release);
  // The final chunk is written: nothing reads the call traces or the
  // dictionaries until the next start(). Retained output keeps them: start() is
  // refused while it is owned, and the release would also drop uncommitted tails.
  if (!output_error && !_jfr.outputQuarantined()) {
    releaseRecordingMemory();
  } else {
    closeInternGate();
  }
  endTaskBlockRotation();

  // Unpatch libraries AFTER JFR serialization completes
  // Remote symbolication RemoteFrameInfo structs contain pointers to build-ID strings
  // owned by library metadata, so we must keep library patches active until after serialization
  LibraryPatcher::unpatch_recording_hooks();

  // Quarantined output cannot recover: stop producers but retain the recording
  // and its roots, and prevent a later start from reusing their state.
  if (_jfr.outputQuarantined() ||
      (!hooks_drained && _cpu_engine->keepsThreadStateAcrossStop())) {
    _state.store(ERROR, std::memory_order_release);
  } else {
    _state.store(IDLE, std::memory_order_release);
  }
  if (!hooks_drained) {
    return Error("thread hook calls did not drain; the profiler is stopped");
  }
  return output_error;
}

Error Profiler::check(Arguments &args) {
  MutexLocker ml(_state_lock);
  Error error = checkState();
  if (error) {
    return error;
  }

  error = checkJvmCapabilities();

  // check() runs while the profiler is IDLE, after stop(): unregistration is
  // still open then, and the previous recording's engine may hold fds that
  // only its unregisterThread() closes. Selecting into the slots here would
  // route those exits to the new engine and leak the fds, so check() selects
  // into locals. checkState() rejects a RUNNING profiler before this point.
  // start() treats a CPU engine failure as recoverable when another mode
  // carries the recording, so the preflight skips a rejected CPU engine and
  // only fails when no other requested mode validates.
  Engine *cpu_engine = NULL;
  bool cpu_rejected = false;
  bool other_mode_ok = false;
  if (!error && (args._event != NULL || args._cpu >= 0)) {
    cpu_engine = selectCpuEngine(args);
    if (cpu_engine->enforcesCpuSamplerInterval() &&
        args.cpuSamplerInterval() <= 0) {
      cpu_rejected = true;
    } else {
      error = cpu_engine->check(args);
    }
  }
  if (!error && args._wall >= 0) {
    Engine *wall_engine = selectWallEngine(args);
    error = wall_engine->check(args);
    // A no-op engine validates but start() skips it: it carries nothing.
    other_mode_ok = other_mode_ok || (wall_engine != &noop_engine && !error);
  }
  if (!error && args._memory >= 0) {
    Engine *alloc_engine = selectAllocEngine(args);
    error = alloc_engine->check(args);
    other_mode_ok = other_mode_ok || (alloc_engine != &noop_engine && !error);
  }
  if (!error && args._nativemem >= 0) {
    error = malloc_tracer.check(args);
    other_mode_ok = other_mode_ok || !error;
  }
  if (!error && args._nativesocket) {
    error = NativeSocketSampler::instance()->check(args);
    other_mode_ok = other_mode_ok || !error;
  }
  if (!error && cpu_rejected && !other_mode_ok) {
    return Error("interval must be positive");
  }
  if (!error) {
    if (args._cstack == CSTACK_DWARF && !DWARF_SUPPORTED) {
      return Error("DWARF unwinding is not supported on this platform");
    } else if (args._cstack == CSTACK_LBR && cpu_engine != &perf_events) {
      return Error("Branch stack is supported only with PMU events");
    } else if (_cstack >= CSTACK_VM && !(VMStructs::hasStackStructs() && OS::isLinux())) {
      return Error(
          "VMStructs stack walking is not supported on this JVM/platform");
    }
  }

  return error;
}

void Profiler::updateNativeLibMemStats() {
  // CodeCache here is the profiler's native-symbol tables (not the JVM code
  // cache). memoryUsage() is now an O(1) read of each library's running
  // total (see CodeCache::_memory_usage), not a rescan, so reading it here
  // for the Counters:: mirrors below is cheap even though this itself is
  // only called from stop()/dump().
  //
  // Deliberately does NOT also write NM_NATIVE_SYMBOLS, or its allocator
  // overhead, here: both are maintained incrementally at publish time
  // (CodeCacheArray::add(), an atomic add per library). Overwriting either with
  // a fresh recompute from this
  // function -- which can run concurrently with the background refresher
  // thread publishing a new library, since neither takes a common lock --
  // would reintroduce exactly the stale-overwrite race the publish-time
  // accounting was built to avoid.
  const CodeCacheArray& native_libs = _libs->native_libs();
  long long usage = (long long)native_libs.memoryUsage();
  Counters::set(CODECACHE_NATIVE_COUNT, native_libs.count());
  Counters::set(CODECACHE_NATIVE_SIZE_BYTES, usage);
  // The runtime-stubs cache is a distinct HotSpot cache, not the native-symbol
  // tables. Routed through JVMSupport so the HotSpot-only implementation stays
  // behind the VM abstraction (0 on J9/Zing).
  Counters::set(CODECACHE_RUNTIME_STUBS_SIZE_BYTES,
                JVMSupport::runtimeStubsMemoryUsage());
}

Error Profiler::dump(const char *path, const int length) {
  MutexLocker ml(_state_lock);
  State cur_state = state();
  if (cur_state != IDLE && cur_state != RUNNING) {
    return Error("Profiler has not started");
  }

  if (cur_state == RUNNING) {
    std::set<int> thread_ids;
    // flush the liveness tracker instance and note all the threads referenced
    // by the live objects
    LivenessTracker::instance()->flush(thread_ids);

    // Emit the reference-chain tracker's pending events into this dumping
    // chunk: chain events are snapshot-and-kept (re-emitted into every chunk
    // while the sample stays live), abandonment events are a true drain.
    // Runs before rotateDictsAndRun() so the events land inside the chunk
    // being written, and under a profiler lock like every other
    // recording-buffer writer (dump runs on a normal thread holding only
    // _state_lock; the _state_lock -> _locks order is the codebase's).
    if (_reference_chains_active) {
      // Guarded so a recording that did not activate reference chains (flag
      // off, or allocation sampling off) never re-emits a prior recording's
      // cached chains/abandonments; stop() also clears both queues, so this
      // is a belt-and-braces check against emitting a stale cache.
      int dump_tid = ProfiledThread::currentTid();
      u32 lock_index = getLockIndex(dump_tid >= 0 ? dump_tid : 0);
      _locks[lock_index].lock();
      std::vector<ReferenceChainEvent> chain_events;
      ReferenceChainTracker::instance()->drainPendingChainEvents(&chain_events);
      for (auto &event : chain_events) {
        _jfr.recordReferenceChain(lock_index, &event);
      }
      std::vector<ReferenceChainAbandonedEvent> abandoned_events;
      ReferenceChainTracker::instance()->drainPendingAbandonedEvents(
          &abandoned_events);
      for (auto &event : abandoned_events) {
        _jfr.recordReferenceChainAbandoned(lock_index, &event);
      }
      _locks[lock_index].unlock();
    }

    Libraries::instance()->refresh();
    updateJavaThreadNames();
    updateNativeThreadNames();

    updateNativeLibMemStats();

    Error err = Error::OK;
    // Stacks of open TaskBlock intervals are captured before any stripe is held; gated like
    // stop(), since a failed stop() leaves the profiler running with TaskBlock off.
    OpenTaskBlockSegments open_segments(_max_stack_depth);
    collectOpenSegments(open_segments, false);
    // Normal-thread order: epoch mutex -> all recording stripes -> _rec_lock.
    // TaskBlock rotation drains paired writers before settlement and sealing.
    // The epoch mutex is taken after dictionary rotation, so the timer never waits on
    // a RefCountGuard drain, and is held through settlement and sealing.
    if (beginTaskBlockRotation()) {
      err = rotateDictsAndRun([&]{
        ProfilerSegmentSink sink(this);
        open_segments.emit(&sink, &_thread_filter, &_block_tracker, TSC::ticks(), false);
        BaseWallClock::settleSamplingEpoch();
        Error delivered = _jfr.dump(path, length);
        __atomic_add_fetch(&_epoch, 1, __ATOMIC_SEQ_CST);
        return delivered;
      }, BaseWallClock::samplingEpochLock);
      endTaskBlockRotation();
    } else {
      err = Error("task-block rotation did not drain; dump skipped");
    }
    if (err) {
      TEST_LOG("Profiler::dump _jfr.dump failed: %s", err.message());
    }

    if (!err) {
      // A retired thread's retained tail is written later and still needs its name.
      _thread_filter.collectRetainedTailTids(thread_ids);
      _thread_info.clearAll(thread_ids);
    }
    _thread_info.reportCounters();

    // reset unwinding counters
    Counters::set(UNWINDING_TIME_ASYNC, 0);
    Counters::set(UNWINDING_TIME_JVMTI, 0);

    return err;
  }

  return Error::OK;
}

void Profiler::lockAll() {
  for (int i = 0; i < CONCURRENCY_LEVEL; i++)
    _locks[i].lock();
}

void Profiler::unlockAll() {
  for (int i = 0; i < CONCURRENCY_LEVEL; i++)
    _locks[i].unlock();
}

void Profiler::switchThreadEvents(jvmtiEventMode mode) {
  if (_thread_events_state != mode) {
    jvmtiEnv *jvmti = VM::jvmti();
    jvmti->SetEventNotificationMode(mode, JVMTI_EVENT_THREAD_START, NULL);
    jvmti->SetEventNotificationMode(mode, JVMTI_EVENT_THREAD_END, NULL);
    _thread_events_state = mode;
  }
}

void Profiler::enablePersistentJvmtiEvents() {
  // Never disabled once on. Each event is enabled, then replayed, on its own,
  // so one failure blocks no other; a failed step is retried by the next start().
  struct PersistentEvent {
    jvmtiEvent event;
    const char *name;
    bool needed;
    bool replay;
  };
  // NATIVE_METHOD_BIND is enabled at agent load instead (VM::initProfilerBridge()):
  // bindings cannot be replayed.
  const PersistentEvent events[] = {
      // jmethodID preloading for AsyncGetCallTrace (JVMSupport::loadMethodIDsIfNeeded).
      {JVMTI_EVENT_CLASS_LOAD, "CLASS_LOAD", true, false},
      {JVMTI_EVENT_CLASS_PREPARE, "CLASS_PREPARE", true, false},
      // Stubs and adapters, including HotSpot's bootstrap stubs generated before
      // any loading mode gets here: call_stub bounds and stub unwind info.
      {JVMTI_EVENT_DYNAMIC_CODE_GENERATED, "DYNAMIC_CODE_GENERATED", true, true},
      // JIT-compiled methods, only without CodeHeap (JDK-8173361 workaround).
      {JVMTI_EVENT_COMPILED_METHOD_LOAD, "COMPILED_METHOD_LOAD",
       VM::hotspot_version() == 0 || !CodeHeap::available(), true},
  };
  static_assert(sizeof(events) / sizeof(events[0]) <= 8, "one bit per event");

  jvmtiEnv *jvmti = VM::jvmti();
  for (size_t i = 0; i < sizeof(events) / sizeof(events[0]); i++) {
    const PersistentEvent &e = events[i];
    const u8 bit = static_cast<u8>(1u << i);
    if (!e.needed || (_persistent_jvmti_events & bit) != 0) {
      continue;
    }
    if (e.event == JVMTI_EVENT_COMPILED_METHOD_LOAD) {
      TEST_LOG("CompiledMethodLoad workaround: hotspot_version=%d CodeHeap::available=%d",
               VM::hotspot_version(), CodeHeap::available());
    }
    jvmtiError err = jvmti->SetEventNotificationMode(JVMTI_ENABLE, e.event, NULL);
    const char *step = "enabling";
    if (err == JVMTI_ERROR_NONE && e.replay) {
      err = jvmti->GenerateEvents(e.event);
      step = "replaying";
    }
    if (err != JVMTI_ERROR_NONE) {
      Log::warn("Persistent JVMTI events: %s %s failed (error %d); will retry on next start",
                step, e.name, static_cast<int>(err));
      continue;
    }
    _persistent_jvmti_events |= bit;
    if (e.event == JVMTI_EVENT_CLASS_PREPARE) {
      TEST_LOG("Persistent JVMTI events: CLASS_PREPARE enabled");
    }
  }
}

Error Profiler::runInternal(Arguments &args, std::ostream &out) {
  switch (args._action) {
  case ACTION_START:
  case ACTION_RESUME: {
    Error error = start(args, args._action == ACTION_START);
    if (error) {
      return error;
    }
    out << "Profiling started\n";
    break;
  }
  case ACTION_STOP: {
    Error error = stop();
    if (error) {
      return error;
    }
    break;
  }

  case ACTION_CHECK: {
    Error error = check(args);
    if (error) {
      return error;
    }
    out << "OK\n";
    break;
  }
  case ACTION_STATUS: {
    MutexLocker ml(_state_lock);
    if (state() == RUNNING) {
      out << "Profiling is running for " << uptime() << " seconds\n";
    } else {
      out << "Profiler is not active\n";
    }
    break;
  }
  case ACTION_LIST: {
    out << "Basic events:" << std::endl;
    out << "  " << EVENT_CPU << std::endl;
    out << "  " << EVENT_ALLOC << std::endl;
    out << "  " << EVENT_WALL << std::endl;
    out << "  " << EVENT_ITIMER << std::endl;

    out << "Java method calls:\n";
    out << "  ClassName.methodName\n";

    if (perf_events.check(args)) {
      out << "Perf events:\n";
      // The first perf event is "cpu" which is already printed
      for (int event_id = 1;; event_id++) {
        const char *event_name = PerfEvents::getEventName(event_id);
        if (event_name == NULL)
          break;
        out << "  " << event_name << "\n";
      }
    }
    break;
  }
  case ACTION_VERSION:
    out << PROFILER_VERSION;
    out.flush();
    break;
  default:
    break;
  }
  return Error::OK;
}

Error Profiler::run(Arguments &args) { return runInternal(args, std::cout); }

Error Profiler::restart(Arguments &args) {
  MutexLocker ml(_state_lock);

  Error error = stop();
  if (error) {
    return error;
  }

  return Error::OK;
}

void Profiler::shutdown(Arguments &args) {
  MutexLocker ml(_state_lock);

  // The last chance to dump profile before VM terminates
  if (state() == RUNNING) {
    args._action = ACTION_STOP;
    Error error = run(args);
    if (error) {
      Log::error("%s", error.message());
    }
  }

  _state.store(TERMINATED, std::memory_order_release);
}

void Profiler::closeInternGate() {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  // New callers see the flag; the exclusive acquire waits for those holding the
  // lock, and a later acquirer re-checks the flag under it.
  _intern_open.store(false, std::memory_order_seq_cst);
  ExclusiveLockGuard drain(&_intern_lock);
}

void Profiler::releaseRecordingMemory() {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  // Before any release: _state is still RUNNING during stop().
  closeInternGate();

  // First, while getLiveTraceIds() is no longer consulted (the final chunk is
  // written) and the reference-chain BFS thread is joined. A no-op if nothing
  // was allocated (a start() that failed before LivenessTracker::start()).
  LivenessTracker::instance()->release(VM::jni());

  // Detach the stripe buffers under the stripe locks (readers check for NULL
  // under them) and free them after: signal handlers share these locks.
  CallTraceBuffer *buffers[CONCURRENCY_LEVEL];
  size_t capacities[CONCURRENCY_LEVEL];
  {
    AllStripesLock stripes(this);
    // Invalidates ids resolved or cached (wall-clock call_trace_id) against the
    // storage freed below; start() bumps again before its engines start.
    __atomic_add_fetch(&_epoch, 1, __ATOMIC_RELAXED);
    // Release: a callback that acquires the new value sees the closed gate.
    __atomic_add_fetch(&_session, 1, __ATOMIC_RELEASE);
    for (int i = 0; i < CONCURRENCY_LEVEL; i++) {
      buffers[i] = _calltrace_buffer[i];
      capacities[i] = _calltrace_buffer_capacity[i];
      _calltrace_buffer[i] = NULL;
      _calltrace_buffer_capacity[i] = 0;
    }
    // A cached tail id names the call-trace storage released below. Under the
    // stripes, so a teardown flushWallTail() cannot write one after the release.
    _thread_filter.resetUnownedBlockedTails();
  }
  // Outside the locks too: release() unpublishes each table and drains its
  // guards before deleting it, so a late put() just drops its trace.
  _call_trace_storage.release();
  for (int i = 0; i < CONCURRENCY_LEVEL; i++) {
    if (buffers[i] != NULL) {
      free(buffers[i]);
      NativeMem::record(NM_CALLTRACE,
                        -static_cast<long long>(capacities[i] * sizeof(CallTraceBuffer)));
    }
  }

  // StringDictionary::release() drains its accessors itself; callers outside
  // the engines intern only through the intern gate closed above. A dictionary
  // whose drain times out keeps its storage until the next stop().
  if (!_class_map.release()) {
    reportDrainTimeout("Class map not released");
  }
  if (!_string_label_map.release()) {
    reportDrainTimeout("String label map not released");
  }
  // Not _context_value_map: threads cache its encodings (the tag-encoding
  // sidecar) across stop()/start(); rotate() carries every entry into the next
  // constant pool, and only a fresh start's clearAll() resets it.
}

bool Profiler::acquireRecordingMemory() {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  // The dictionaries need nothing here: they allocate on demand.
  AllStripesLock stripes(this);
  return _call_trace_storage.acquire();
}

int Profiler::resetRecordingState() {
  // StringDictionary::clearAll() manages its own synchronisation (RefCountGuard
  // drain) internally; no external lock is needed.  A dictionary whose drain
  // times out is left unchanged rather than reset under an accessor that may
  // still be using it; it stays consistent and keeps its ids.
  bool class_map_reset = _class_map.clearAll();
  bool string_label_map_reset = _string_label_map.clearAll();
  bool context_value_map_reset = _context_value_map.clearAll();
  if (context_value_map_reset) {
    // Signal the Java layer that context-value encodings have been reassigned so it can drop its
    // process-wide ContextValueCache (consumed in JavaProfiler.execute after this start returns).
    _context_value_dict_reset.store(true, std::memory_order_release);
  }

  {
    RecordingLocks locks(this);
    // Fresh-start clearing invalidates every cached root, including context-
    // filtered slots whose registry epoch is zero. stop() has drained handlers;
    // a repeated start is rejected before reaching this reset.
    _block_tracker.resetAll();
  }
  // Normally a no-op. A table still allocated must go before Counters::reset(),
  // or freeing it later drives the CALLTRACE_STORAGE_* counters negative.
  // No lockAll(): see releaseRecordingMemory().
  _call_trace_storage.release();

  Counters::reset();
  // Counters::reset() zeroes the dictionary memory gauges, but the dictionaries
  // keep their root tables and first arena chunks, and all of their storage if
  // a reset was skipped; without this, freeing that storage later would drive
  // the gauges negative.
  _class_map.reseedCounters();
  _string_label_map.reseedCounters();
  _context_value_map.reseedCounters();

  // Reported only now, so Counters::reset() cannot erase the timeouts.
  int failed = 0;
  if (!class_map_reset) {
    reportDrainTimeout("Class map not reset");
    failed++;
  }
  if (!string_label_map_reset) {
    reportDrainTimeout("String label map not reset");
    failed++;
  }
  if (!context_value_map_reset) {
    reportDrainTimeout("Context value map not reset");
    failed++;
  }
  return failed;
}

void Profiler::reportDrainTimeout(const char *what) {
  Counters::increment(DICTIONARY_DRAIN_TIMEOUTS);
  Log::warn("%s: still in use after drain timeout", what);
}

int Profiler::lookupClass(const char *key, size_t length) {
  // StringDictionary::bounded_lookup() is internally thread-safe via
  // _accepting + RefCountGuard; no external lock required. Bounded to
  // MAX_CLASS_MAP_SIZE so unbounded distinct-class churn cannot grow this
  // dictionary for the lifetime of the process.
  u32 id = _class_map.bounded_lookup(key, length, MAX_CLASS_MAP_SIZE);
  if (id == 0) {
    Counters::increment(CLASS_MAP_AT_CAPACITY);
    return -1;
  }
  return static_cast<int>(id);
}

int Profiler::status(char* status, int max_len) {
  return snprintf(status, max_len,
    "== Java-Profiler Status ===\n"
    " Running          : %s\n"
    " CPU Engine       : %s\n"
    " WallClock Engine : %s\n"
    " Allocations      : %s\n",
    state() == RUNNING ? "true" : "false",
    _cpu_engine != nullptr ? _cpu_engine->name() : "None",
    _wall_engine != nullptr ? _wall_engine->name() : "None",
    _alloc_engine != nullptr ? _alloc_engine->name() : "None");
}

void Profiler::checkFault(ProfiledThread* thrd, siginfo_t *siginfo, void *ucontext) {
    (void)siginfo;
    // Check if siglongjmp is setup for this thread
    if (thrd == nullptr || !thrd->isProtected()) {
        return;
    }

    // Check if the fault is originated from java profiler
    const uintptr_t pc = (uintptr_t)StackFrame(ucontext).pc();
    const uintptr_t min = profiler_min_address.load(std::memory_order_relaxed);
    const uintptr_t max = profiler_max_address.load(std::memory_order_relaxed);

    // If the profiler address range is not initialized (e.g. unit tests), fall back
    // to recovering unconditionally when a protection context is installed.
    #if !defined(UNIT_TEST)
      assert(min != 0 && max != 0);
    #endif
    if ((min != 0 && max != 0) && (pc < min || pc >= max)) {
      return;
    }

    thrd->resetCrashHandler();
    Counters::increment(STACKWALK_LONGJMP_RECOVERED);
    siglongjmp(*thrd->getJmpCtx(), 1);
}
