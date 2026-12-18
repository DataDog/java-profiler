/*
 * Copyright The async-profiler authors
 * Copyright 2025, 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _PROFILER_H
#define _PROFILER_H

#include "arch.h"
#include "taskBlockDiagnostics.h"
#include "nativeMem.h"
#include "arguments.h"
#include "callTraceStorage.h"
#include "codeCache.h"
#include "common.h"
#include "dictionary.h"
#include "faultInjection.h"
#include "stringDictionary.h"
#include "engine.h"
#include "event.h"
#include "flightRecorder.h"
#include "guards.h"
#include "libraries.h"
#include "log.h"
#include "mutex.h"
#include "os.h"
#include "objectSampler.h"
#include "samplerChoice.h"
#include "spinLock.h"
#include "threadLocalData.h"
#include "threadFilter.h"
#include "threadInfo.h"
#include "trap.h"
#include "tsc.h"
#include "vmEntry.h"
#include "wallClockBlockTracker.h"
#include <atomic>
#include <iostream>
#include <map>
#include <time.h>

// avoid linking against newer symbols here for wide compatibility
#ifdef __GLIBC__
#ifdef __aarch64__
__asm__(".symver log,log@GLIBC_2.17");
__asm__(".symver exp,exp@GLIBC_2.17");
#endif
#endif

// A "hook-prefixed" sample (malloc, socket I/O, ...) is one whose native
// callchain starts inside the profiler's own PLT/libc hook and must be
// trimmed up to the MARK_JAVA_PROFILER boundary frame before symbolication.
// Single source of truth for that predicate across both BCI_* (FP/DWARF path)
// and EventType (walkVM path) representations.
inline bool isHookPrefixedSample(jint bci) {
  return bci == BCI_NATIVE_MALLOC || bci == BCI_NATIVE_SOCKET;
}

inline bool isHookPrefixedSample(EventType event_type) {
  return event_type == MALLOC_SAMPLE || event_type == SOCKET_SAMPLE;
}

#ifdef DEBUG
#include <signal.h>
static const char* force_stackwalk_crash_env = getenv("DDPROF_FORCE_STACKWALK_CRASH");
#endif

const int MAX_NATIVE_FRAMES = 128;
const int RESERVED_FRAMES   = 10;  // for synthetic frames

union CallTraceBuffer {
  ASGCT_CallFrame _asgct_frames[1];
  jvmtiFrameInfo _jvmti_frames[1];

  static constexpr int MAX_VERIFICATION_DEPTH = 1024;

  static int verificationDepth(int max_depth) {
    return max_depth < MAX_VERIFICATION_DEPTH ? max_depth : MAX_VERIFICATION_DEPTH;
  }

  static size_t capacity(int max_depth, AllocStack mode) {
    return static_cast<size_t>(max_depth) + RESERVED_FRAMES +
           (mode == ALLOCSTACK_VERIFY ? verificationDepth(max_depth) : 0);
  }

  // The union's Java and JVMTI arrays overlap; verification needs a separate tail.
  jvmtiFrameInfo* verificationFrames(int max_depth, size_t available_frames) {
    if (available_frames < capacity(max_depth, ALLOCSTACK_VERIFY)) {
      return nullptr;
    }
    return reinterpret_cast<jvmtiFrameInfo*>(this + max_depth + RESERVED_FRAMES);
  }
};

class FrameName;
class StackContext;
class VM;

enum State { NEW, IDLE, RUNNING, TERMINATED, ERROR };

// Where a TaskBlock exit's stack starts. A calibrated exit also lists the methods the probes saw
// at depth - 1 (one per call-chain entry); the stack is trimmed only at one of them.
struct StackStart {
  static const int kMaxAnchors = 4;
  // How far an anchor may move from depth - 1 and still be trimmed at. OpenJ9 8/11 add one
  // MethodHandle thunk frame; the second frame is margin for a chain that differs by one more.
  static const int kMaxDepthShift = 2;
  int depth;
  jmethodID anchors[kMaxAnchors];
  StackStart(int depth = 1) : depth(depth), anchors() {}

  bool anchored() const { return anchors[0] != nullptr; }

  bool matches(jmethodID method) const {
    for (int i = 0; i < kMaxAnchors && anchors[i] != nullptr; i++) {
      if (anchors[i] == method) return true;
    }
    return false;
  }

  // Index in [from, to] of the innermost anchor frame that has a frame below it to keep, or -1.
  int findAnchor(const ASGCT_CallFrame* frames, int count, int from, int to) const {
    int last = to < count - 2 ? to : count - 2;
    for (int i = from > 0 ? from : 0; i <= last; i++) {
      if (matches(frames[i].method_id)) return i;
    }
    return -1;
  }
};

struct WallSampleRequest {
  ThreadFilter::SlotID slot_id = -1;
  int tid = -1;
  u64 lifecycle_generation = 0;
  ThreadFilter::RecordingEpoch registry_epoch = 0;
  u32 trace_epoch = 0;
  u64 sampling_epoch_start = 0;
  u64 block_generation = 0;
  OSThreadState observed_state = OSThreadState::UNKNOWN;
  OSThreadState arm_state = OSThreadState::UNKNOWN;
  bool unowned_sample = false;
  bool flush_tail = false;
  bool context_captured = false;
  bool force_unowned_ordinary = false;
  u64 context_publication = 0;
  Context context{};
};

struct WallSampleResult {
  bool ordinary_recorded = false;
  bool tail_recorded = false;
};

// Aligned to satisfy SpinLock member alignment requirement (64 bytes)
// Required because this class contains the _locks[] SpinLock array.
class alignas(alignof(SpinLock)) Profiler {
  friend VM;
  friend class ProfilerTestAccessor;
  friend class CTimer;

private:
  // Unregistrations that arrived while a ThreadTablesFreeze was closed, in the
  // order they were skipped. Written only inside a freeze, which waits for every
  // unregistration call to leave before its owner continues. CTimer replays the
  // record after listing threads. 256 entries; cleared at each start().
  static void recordSkippedUnregistration(int tid);
  static int skippedUnregistrationCount();
  static int skippedUnregistration(int index);
  // Unregistrations that did not fit the record since the last clear.
  static int droppedSkippedUnregistrations();
  static void clearSkippedUnregistrations();
  // signal handlers
  static volatile bool _signals_initialized;
  static std::atomic<bool> _fault_handlers_installed;

  // JDK_8313796 workaround for unfixed versions
  static volatile bool _need_JDK_8313796_workaround;

#if defined(DEBUG) || defined(UNIT_TEST)
  TaskBlockDiagnostics _task_block_diagnostics;
#endif
  Mutex _state_lock;
  std::atomic<State> _state;
  // Thread-registration gates; the contract is in ProfilingEngines.md.
  // Registration gate: open iff the CPU engine started, and it admits only that
  // engine. Set by openThreadRegistration() and cleared by start(),
  // closeThreadRegistration() and ThreadTablesFreeze.
  std::atomic<bool> _engines_ready;
  // Unregistration gate: open except inside a ThreadTablesFreeze, so PerfEvents'
  // fds survive stop(). An exit that arrives while it is closed is recorded
  // (recordSkippedUnregistration()) and replayed by CTimer.
  std::atomic<bool> _thread_tables_stable;
  // In-flight hook calls per gate. closeThreadRegistration() waits for
  // registration calls only; ThreadTablesFreeze waits for both. Kept on its own
  // cache line: every native thread start and exit writes these.
  alignas(DEFAULT_CACHE_LINE_SIZE) std::atomic<int> _register_calls_inflight;
  std::atomic<int> _unregister_calls_inflight;
  // Wait budget of waitForHookCalls(); HOOK_CALLS_DRAIN_TIMEOUT_NS (1 s) in
  // profiler.cpp. Written only by the friend test accessor. long long: test
  // budgets of several seconds must not overflow a 32-bit long.
  static long long _hook_drain_timeout_ns;

  // Closes the registration gate and waits for the registration calls already
  // past it to leave the engines. Returns false if one is still in flight
  // after the wait budget (logged); the caller must not free or replace any
  // table then. stop() and startCpuEngine() put the profiler in ERROR on that
  // result only for an engine whose table outlives stop().
  bool closeThreadRegistration();
  // Waits until no registration call (and, with include_unregistration, no
  // unregistration call) is inside an engine, for at most
  // _hook_drain_timeout_ns. Returns false on timeout (logged); the caller
  // must not free or replace any table then.
  bool waitForHookCalls(bool include_unregistration);
  // Gate checks and engine calls behind registerThread()/unregisterThread(),
  // run with thread cancellation disabled.
  static int registerThreadInEngines(int tid);
  static void unregisterThreadInEngines(int tid);
  // class unload hook
  Trap _class_unload_hook_trap;
  typedef void (*NotifyClassUnloadedFunc)(void *);
  NotifyClassUnloadedFunc _notify_class_unloaded_func;
  // --

  // Caps the number of distinct class names _class_map will ever hold.
  // rotate()/clearStandby() carry the full accumulated set forward on every
  // JFR chunk (only clearAll() on profiler restart truly resets it), so
  // without a cap a workload with unbounded distinct-class churn (e.g. heavy
  // dynamic class generation) grows this dictionary for the lifetime of the
  // process. 256K distinct classes is far beyond any real application's
  // class count.
  static const int MAX_CLASS_MAP_SIZE = 1 << 18;

  ThreadInfo _thread_info;
  StringDictionary _class_map{1};
  StringDictionary _string_label_map{2};
  StringDictionary _context_value_map{3};
  // Set when a fresh start resets _context_value_map (clearAll), reassigning encodings. Consumed by
  // the Java layer to drop its process-wide ContextValueCache so no stale encoding is reused. See
  // JavaProfiler.execute / ContextValueCache.
  std::atomic<bool> _context_value_dict_reset{false};
  // Intern gate for callers outside the recording's engines (recordTrace0,
  // recordQueueEnd0, allocation callbacks): open while recording, so none
  // re-allocates a dictionary releaseRecordingMemory() released.
  SpinLock _intern_lock;
  std::atomic<bool> _intern_open{false};
  ThreadFilter _thread_filter;
  WallClockBlockTracker _block_tracker;
  CallTraceStorage _call_trace_storage;
  FlightRecorder _jfr;
  // CPU engine is only replaced by start(), while thread unregistration is open, so the
  // hook paths (registerThreadInEngines(), unregisterThreadInEngines()) load
  // them with acquire and start() stores them with release. check() selects
  // into locals and runs only while IDLE, where the slots still route exits
  // to the previous recording's engine.
  Engine *_cpu_engine;
  Engine *_wall_engine = NULL;
  Engine *_alloc_engine;
  int _event_mask;
  // Subset of _event_mask whose engine actually activated on the last
  // start() (mixed-success starts leave some requested engines never
  // started). stop() must gate teardown on this, not on _event_mask,
  // or it calls stop() on an engine whose start() never ran.
  int _activated_mask;

  time_t _start_time;
  time_t _stop_time;
  u32 _epoch;
  u32 _session;
  WaitableMutex _timer_lock;
  void *_timer_id;

  volatile u64 _total_samples;
  // On a separate cache line: incremented from every signal handler via
  // recordSampleDelegated; must not share a line with _failures (written by
  // ASGCT paths) or _total_samples (written by every recording path).
  alignas(DEFAULT_CACHE_LINE_SIZE) volatile u64 _sample_seq;
  alignas(DEFAULT_CACHE_LINE_SIZE) u64 _failures[ASGCT_FAILURE_TYPES];
  bool _wall_precheck = false;
  // True between a Profiler::start() that activated the reference-chain
  // tracker and the matching stop(): gates stopThread()/stop() in
  // Profiler::stop() so a recording started without the tracker never tears
  // it down (the tracker is only started when allocation sampling activated
  // AND referencechains=true - see Profiler::start()). Atomic: also read by
  // onThreadStart()/onThreadEnd() on JVMTI thread-lifecycle callbacks.
  std::atomic<bool> _reference_chains_active{false};
  std::atomic<bool> _task_block_enabled{false};
  std::atomic<bool> _task_block_monitor_events_enabled{false};
  static constexpr u64 TASK_BLOCK_CLOSED = 1ULL << 63;
  std::atomic<u64> _task_block_activity_state{0};
  // Contended TaskBlock exits run on normal threads and hold no stripe while
  // waiting; the budget is far below beginTaskBlockRotation()'s 200ms timeout.
  static constexpr u64 TASK_BLOCK_STRIPE_WAIT_NS = 100000;

  // The walkers' sigsetjmp scopes are inside recordSampleLocked(), so their
  // recovery returns through this owner rather than jumping past its destructor.
  class RecordingStripe {
    SpinLock* _locks;
    u32 _base;
    u32 _index;
    bool _owned;

    // Tries the home stripe, then two fallbacks.
    bool tryCandidates(bool allow_fallback) {
      _index = _base;
      if (_locks[_index].tryLock()) return true;
      return allow_fallback &&
          (_locks[_index = (_index + 1) % CONCURRENCY_LEVEL].tryLock() ||
           _locks[_index = (_index + 2) % CONCURRENCY_LEVEL].tryLock());
    }

  public:
    RecordingStripe(SpinLock* locks, u32 index, bool allow_fallback = true)
        : _locks(locks), _base(index), _index(index) {
      _owned = tryCandidates(allow_fallback);
    }

#ifdef UNIT_TEST
    // Runs after the first pass failed and before the retries, so a test can free a stripe.
    static inline void (*afterWaitCountedForTest)() = nullptr;
#endif

    // TaskBlock exits on normal threads only: after every candidate fails,
    // counts TASK_BLOCK_STRIPE_WAITED once, then retries them with spinPause()
    // for wait_ns. The deadline uses OS::nanotime(): raw TSC can differ across
    // CPUs, so a migrated waiter could spin far past its budget.
    RecordingStripe(SpinLock* locks, u32 index, u64 wait_ns)
        : _locks(locks), _base(index), _index(index) {
      _owned = tryCandidates(true);
      if (_owned) return;
      Counters::increment(TASK_BLOCK_STRIPE_WAITED);
#ifdef UNIT_TEST
      if (afterWaitCountedForTest != nullptr) afterWaitCountedForTest();
#endif
      u64 deadline = OS::nanotime() + wait_ns;
      do {
        spinPause();
        _owned = tryCandidates(true);
      } while (!_owned && OS::nanotime() < deadline);
    }
    ~RecordingStripe() { if (_owned) _locks[_index].unlock(); }
    RecordingStripe(const RecordingStripe&) = delete;
    RecordingStripe& operator=(const RecordingStripe&) = delete;
    bool owned() const { return _owned; }
    u32 index() const { return _index; }
  };

  class RecordingLocks {
    Profiler* _profiler;

  public:
    explicit RecordingLocks(Profiler* profiler) : _profiler(profiler) {
      _profiler->lockAll();
    }
    ~RecordingLocks() { _profiler->unlockAll(); }
    RecordingLocks(const RecordingLocks&) = delete;
    RecordingLocks& operator=(const RecordingLocks&) = delete;
  };

  // Counts a skipped sample (and resets the PerfEvents ring buffer); returns false.
  bool dropSample(int tid, jint event_type);
  bool recordSampleLocked(u32 lock_index, void* ucontext, u64 counter, int tid,
                          jint event_type, u64 call_trace_id, Event* event,
                          u64* recorded_call_trace_id, const Context* context = nullptr);
  bool writeSampleEvent(u32 lock_index, int tid, u64 trace_id, jint type, Event* event,
                        const Context* context = nullptr);
  // Partial writes consume only accepted segments, retaining the original payload for retries.
  bool flushWallTailLocked(u32 lock_index, int tid, ThreadFilter::SlotID slot_id,
                           bool preserve_cadence);
  bool flushWallTail(ThreadFilter::SlotID slot_id, int tid, bool blocking);
  // Never fails: each retained tail is written, kept by quarantined output, or its
  // weight is counted as dropped.
  void flushUnownedTailsAtStop();
  WallClockBlockTracker::BlockState* wallSampleSlot(const WallSampleRequest& request);
  bool writeUnownedBlockedTail(u32 lock_index, int tid, ThreadFilter::SlotID slot_id,
                               WallClockBlockTracker::BlockState* block,
                               const WallSampleRequest* request);

  SpinLock _locks[CONCURRENCY_LEVEL];
  CallTraceBuffer *_calltrace_buffer[CONCURRENCY_LEVEL];
  int _max_stack_depth;
  size_t _calltrace_buffer_capacity[CONCURRENCY_LEVEL];
  StackWalkFeatures _features;
  int _safe_mode;
  CStack _cstack;
  bool _force_jmethodID;

  volatile jvmtiEventMode _thread_events_state;
  // enablePersistentJvmtiEvents() steps that succeeded, one bit per event.
  u8 _persistent_jvmti_events = 0;

  Libraries* _libs;
  u32 _num_context_attributes;
  bool _omit_stacktraces;
  // How allocation/live-heap samples capture their stack (allocstack), resolved
  // at start: never ALLOCSTACK_AUTO.
  AllocStack _alloc_stack;
  bool _remote_symbolication;  // Enable remote symbolication for native frames
  bool _sanity_check_failed;
  // _sanity_check_message points into SanityChecker's static error buffer.
  // That buffer has process lifetime, so the pointer stays valid.
  const char *_sanity_check_message;
  // Set by start() before _jfr.start(); read under _state_lock or on the start() thread.
  bool _j9_asgct_deadlock_risk;

  // dlopen() hook support
  void **_dlopen_entry;
  static void *dlopen_hook(const char *filename, int flags);
  void switchLibraryTrap(bool enable);
  static bool prewarmUnwinder();
  static bool verifyAllocStack(const ASGCT_CallFrame* frames, int num_frames, jthread thread,
                               int max_depth, jvmtiFrameInfo* expected);

  void disableEngines();
  // Starts _cpu_engine. On success opens thread registration (idempotent for
  // engines that already opened it); on failure closes it again and logs the
  // error. If closing times out, an engine whose table outlives stop() also
  // puts the profiler in ERROR. Returns
  // whether the engine started.
  bool startCpuEngine(Arguments &args);
  // Installs next as _cpu_engine. When it replaces another engine, the
  // previous one releases the per-thread resources it keeps across stop()
  // (Engine::releaseThreads()) under a ThreadTablesFreeze. Returns false,
  // replacing nothing, if hook calls do not drain.
  bool replaceCpuEngine(Engine *next);
  // Undoes start()'s setup after _jfr.start() when start() then fails. Returns the
  // _jfr.stop() error; a recording it retains puts the profiler in ERROR.
  Error rollBackStart();
  // On a failed start(), releases the recording memory, or only closes the intern
  // gate while a retained recording still references that memory.
  class RecordingMemoryScope {
    Profiler *_profiler;

  public:
    bool armed = true;
    explicit RecordingMemoryScope(Profiler *profiler) : _profiler(profiler) {}
    RecordingMemoryScope(const RecordingMemoryScope &) = delete;
    RecordingMemoryScope &operator=(const RecordingMemoryScope &) = delete;
    ~RecordingMemoryScope();
  };
  // Enables the CPU engine's events iff EM_CPU is in activated.
  void enableCpuEngine(int activated);

  void onThreadStart(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread);
  void onThreadEnd(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread);

  u32 getLockIndex(int tid) {
    u32 lock_index = tid;
    lock_index ^= lock_index >> 8;
    lock_index ^= lock_index >> 4;
    return lock_index % CONCURRENCY_LEVEL;
  }
  int getNativeTrace(void *ucontext, ASGCT_CallFrame *frames, int event_type,
                     int tid, StackContext *java_ctx, bool *truncated, int lock_index);
  void updateThreadName(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread,
                        bool self = false);
  void updateJavaThreadNames();
  // Publish the native-symbol (CodeCache) memory counters and NativeMem gauge
  // from the current library set. Called before each JFR chunk is finalized
  // (dump and stop) so the emitted counters reflect the latest libraries.
  void updateNativeLibMemStats();
  void mangle(const char *name, char *buf, size_t size);

  // choice, when non-null, receives why a JVM-specific ASGCT gate (today only
  // J9's) picked or rejected ASGCT; it stays NONE where no such gate applies.
  Engine *selectCpuEngine(Arguments &args, SamplerChoice *choice = nullptr);
  Engine *selectWallEngine(Arguments &args, SamplerChoice *choice = nullptr);
  void reportJ9SamplerRisks(SamplerChoice cpu, SamplerChoice wall);
  Engine *selectAllocEngine(Arguments &args);
  Error checkJvmCapabilities();

  void lockAll();
  // Resets the dictionaries, the call trace storage and the counters for a
  // fresh recording; returns how many dictionaries were left unchanged because
  // their drain timed out.
  int resetRecordingState();
  // Counts and logs a dictionary reset or standby clear skipped on a drain
  // timeout.  The dictionaries only report the result; this is the one place
  // that turns it into DICTIONARY_DRAIN_TIMEOUTS and a warning.
  void reportDrainTimeout(const char *what);
  void unlockAll();
  void setTaskBlockEnabled(bool enabled);
  bool beginTaskBlockRotation();
  void endTaskBlockRotation();

  // Holds every stripe lock for its scope.
  class AllStripesLock {
    Profiler *_profiler;
  public:
    explicit AllStripesLock(Profiler *profiler) : _profiler(profiler) { _profiler->lockAll(); }
    ~AllStripesLock() { _profiler->unlockAll(); }
    AllStripesLock(const AllStripesLock &) = delete;
    AllStripesLock &operator=(const AllStripesLock &) = delete;
  };

  // Placeholder outer lock for callers that need none (stop()).
  struct NoOuterLock {
    int operator()() const { return 0; }
  };

  // Rotate dictionaries and run jfr_op under lockAll(); failed output retains roots.
  //
  // rotate() drains concurrent JNI readers itself (RefCountGuard), and
  // SignalBlocker prevents profiling signals on this thread from inserting
  // into old_active between Phase 1 and Phase 2.  It must not run concurrently
  // with another rotate(), clearStandby() or clearAll() on the same
  // dictionary: they share the dictionary's record of a buffer whose clear
  // was skipped.  Callers serialise them with _state_lock.
  //
  // lockAll() wraps jfr_op only — to gate call-trace writers (signal handlers
  // and JNI paths that write to CallTraceStorage) from racing with the dump.
  // Dictionary writers that bypass lockAll() (e.g. recordTrace0) are handled
  // by the dictionary's own RefCountGuard protocol, not by lockAll().
  //
  // make_outer_lock returns a guard that is held across lockAll() and jfr_op
  // only, so the wall timer (which touches no dictionary) is never blocked by
  // the RefCountGuard drains in rotate() and clearStandby().  Lock order:
  // outer lock -> stripes -> _rec_lock.
  template<typename F, typename L = NoOuterLock>
  Error rotateDictsAndRun(F jfr_op, L make_outer_lock = L()) {
    SignalBlocker blocker;
    if (!_class_map.rotate()) {
      reportDrainTimeout("Class map reused a standby buffer it could not clear");
    }
    if (!_string_label_map.rotate()) {
      reportDrainTimeout("String label map reused a standby buffer it could not clear");
    }
    if (!_context_value_map.rotate()) {
      reportDrainTimeout("Context value map reused a standby buffer it could not clear");
    }
    Error error = Error::OK;
    {
      [[maybe_unused]] auto outer = make_outer_lock();
      AllStripesLock stripes(this);
      error = jfr_op();
    }
    if (error) return error;
    if (!_class_map.clearStandby()) {
      reportDrainTimeout("Class map standby buffer not cleared");
    }
    if (!_string_label_map.clearStandby()) {
      reportDrainTimeout("String label map standby buffer not cleared");
    }
    if (!_context_value_map.clearStandby()) {
      reportDrainTimeout("Context value map standby buffer not cleared");
    }
    return Error::OK;
  }

  static int crashHandlerInternal(int signo, siginfo_t *siginfo, void *ucontext, CrashBootstrapFence& bootstrap_fence);
  static void check_JDK_8313796_workaround();

  static Profiler *const _instance;

  inline State state() const {
    return _state.load(std::memory_order_relaxed);
  }

public:
  // Closes both thread-registration gates (see _engines_ready) and waits for
  // the hook calls already past them. Construct it only around an actual
  // table replacement (CTimer::sizeTimerTable()) or a CPU engine change
  // (replaceCpuEngine()), never for a whole start(): exits that arrive while
  // it is alive are recorded, not delivered (recordSkippedUnregistration()).
  // The destructor reopens unregistration; registration reopens only when the
  // CPU engine starts.
  class ThreadTablesFreeze {
  public:
    explicit ThreadTablesFreeze(Profiler *profiler)
        : _profiler(profiler), _drained(false) {
      // Both gates: registerThread() must not reach a table being replaced
      // or released either.
      _profiler->_engines_ready.store(false, std::memory_order_seq_cst);
      _profiler->_thread_tables_stable.store(false, std::memory_order_seq_cst);
      _drained = _profiler->waitForHookCalls(/*include_unregistration=*/true);
    }
    ~ThreadTablesFreeze() {
      _profiler->_thread_tables_stable.store(true, std::memory_order_seq_cst);
    }
    // false if hook calls were still in flight after the wait budget; the
    // caller must then fail without replacing any table.
    bool drained() const { return _drained; }
    ThreadTablesFreeze(const ThreadTablesFreeze &) = delete;
    ThreadTablesFreeze &operator=(const ThreadTablesFreeze &) = delete;

  private:
    Profiler *_profiler;
    bool _drained;
  };

  Profiler()
      : _state_lock(), _state(State::NEW), _engines_ready(false),
        _thread_tables_stable(true), _register_calls_inflight(0),
        _unregister_calls_inflight(0),
        _class_unload_hook_trap(2),
        _notify_class_unloaded_func(NULL), _thread_info(), _class_map(1),
        _string_label_map(2), _context_value_map(3), _thread_filter(),
        _call_trace_storage(), _jfr(), _cpu_engine(NULL), _wall_engine(NULL),
        _alloc_engine(NULL), _event_mask(0), _activated_mask(0),
        _start_time(0), _stop_time(0), _epoch(0), _session(0), _timer_id(NULL),
        _total_samples(0), _sample_seq(0), _failures(),
        _max_stack_depth(0), _calltrace_buffer_capacity(), _features(), _safe_mode(0), _cstack(CSTACK_NO),
        _force_jmethodID(true),
        _thread_events_state(JVMTI_DISABLE),
        _libs(Libraries::instance()),
        _num_context_attributes(0), _omit_stacktraces(false), _alloc_stack(ALLOCSTACK_JVMTI),
        _remote_symbolication(false), _sanity_check_failed(false),
        _sanity_check_message(NULL), _j9_asgct_deadlock_risk(false),
        _dlopen_entry(NULL) {

#if defined(DEBUG) || defined(UNIT_TEST)
    NativeMem::record(NM_MISC, sizeof(_task_block_diagnostics));
#endif
    for (int i = 0; i < CONCURRENCY_LEVEL; i++) {
      _calltrace_buffer[i] = NULL;
    }
    _thread_filter.setBlockTracker(&_block_tracker);
    _block_tracker.setTailFlush([this](ThreadFilter::SlotID slot_id, int tid, bool blocking) {
      return flushWallTail(slot_id, tid, blocking);
    });
    _call_trace_storage.registerLivenessChecker(
        [this](CallTraceIdSet& live) { _block_tracker.collectLiveTraceIds(live); },
        [this](const CallTraceIdSet& failed) { _block_tracker.onUnpreservedTraceIds(failed); });
  }

#if defined(DEBUG) || defined(UNIT_TEST)
  TaskBlockDiagnostics& taskBlockDiagnostics() { return _task_block_diagnostics; }
#endif
  // Test-only capability probe for the default synchronous wall-clock API tests.
  bool taskBlockSupportedForTest(JNIEnv* env, jthread thread);
  // Test-only probe: whether the default wall engine can track unfiltered owners,
  // which park producers need; it does not classify the calling thread.
  bool wallRegistryTrackingSupportedForTest();

  static inline Profiler *instance() {
    return _instance;
  }

#ifdef UNIT_TEST
  CallTraceStorage* callTraceStorageForTest() { return &_call_trace_storage; }
  using SampleWriteHook = bool (*)(u32, u64, Event*, const Context*, void*);
  SampleWriteHook sampleWriteHookForTest = nullptr;
  void* sampleWriteHookArgForTest = nullptr;
  // Runs before each stop-time tail flush backoff sleep.
  void (*stopTailBackoffHookForTest)(void*) = nullptr;
  void* stopTailBackoffHookArgForTest = nullptr;
  u32 exchangeNumContextAttributesForTest(u32 count);
#endif
#if defined(DEBUG) || defined(UNIT_TEST)
  RecordingLocks recordingLocksForTest() { return RecordingLocks(this); }
#endif

  // Resolve names of native (non-Java) threads from /proc. Idempotent and
  // allocation-light (no-op for already-named tids), so it is safe to call
  // periodically from the Libraries refresher thread to capture transient
  // compiler/GC threads before they exit. Must NOT be called from a signal
  // handler: thread enumeration uses opendir/readdir/malloc.
  //
  // When defer_initializing is true (periodic refresher), a thread whose comm
  // still equals the process's own (inherited) name is skipped: it is most
  // likely still initializing and has not yet set its final pthread name.
  // Recording it now would latch that provisional name permanently
  // (ThreadInfo::updateThreadName is first-writer-wins). A later scan, or the
  // dump-time pass (which passes false), records the final name instead.
  void updateNativeThreadNames(bool defer_initializing = false);

  inline void incFailure(int type) {
    if (type < ASGCT_FAILURE_TYPES) {
      atomicIncRelaxed(_failures[type]);
    }
  }

  int status(char* status, int max_len);
  static const char *asgctError(int code);

  
  inline int safe_mode() const {
    return _safe_mode;
  }

  inline const Libraries* libraries() const {
    return _libs;
  }

  inline CStack cstackMode() const {
    return _cstack;
  }

  inline bool forceJmethodID() const {
    return _force_jmethodID;
  }

  inline const StackWalkFeatures& stackWalkFeatures() const {
    return _features;
  }

  inline bool isRunning() {
    return _state.load(std::memory_order_acquire) == RUNNING;
  }

  // Check internOpen(), do the JNI work, then hold a shared lock on
  // internLock() (OptionalSharedLockGuard, SpinLock::NO_SPIN_BUDGET) around
  // the inserts and re-check internOpen() under it. See _intern_lock.
  SpinLock *internLock() { return &_intern_lock; }
  bool internOpen() const {
    return _intern_open.load(std::memory_order_acquire);
  }

  u64 total_samples() { return _total_samples; }
  int max_stack_depth() { return _max_stack_depth; }
  time_t uptime() { return time(NULL) - _start_time; }
  Engine *cpuEngine() { return _cpu_engine; }
  Engine *wallEngine() { return _wall_engine; }

  StringDictionary *classMap() { return &_class_map; }
  // Same cap lookupClass() enforces for sample-time inserts; dump-time
  // insertions (Lookup::_classes->lookupDuringDump in flightRecorder.cpp)
  // must use this too so _class_map cannot grow past it via that path.
  static int maxClassMapSize() { return MAX_CLASS_MAP_SIZE; }
  StringDictionary *stringLabelMap() { return &_string_label_map; }
  StringDictionary *contextValueMap() { return &_context_value_map; }
  // Atomically reads and clears the "context value dictionary was reset" flag (see the member).
  bool consumeContextValueDictReset() {
    return _context_value_dict_reset.exchange(false, std::memory_order_acq_rel);
  }
  u32 numContextAttributes() { return _num_context_attributes; }
  ThreadFilter *threadFilter() { return &_thread_filter; }
  WallClockBlockTracker *blockTracker() { return &_block_tracker; }

  const char* cstack() const;
  int lookupClass(const char *key, size_t length);
  void processCallTraces(std::function<void(const CallTraceSet&)> processor) {
    if (!_omit_stacktraces) {
      _call_trace_storage.processTraces(processor);
    } else {
      // If stack traces are omitted, call processor with empty set
      static CallTraceSet empty_traces;
      processor(empty_traces);
    }
  }
  
  u64 registerLivenessChecker(LivenessChecker checker) {
    return _call_trace_storage.registerLivenessChecker(std::move(checker));
  }
  void unregisterLivenessChecker(u64 token) {
    _call_trace_storage.unregisterLivenessChecker(token);
  }
#ifdef UNIT_TEST
  size_t livenessCheckerCountForTest() {
    return _call_trace_storage.livenessCheckerCountForTest();
  }
#endif

  // Bumped under lockAll() by dump() and releaseRecordingMemory(), and by
  // start() before its engines: call trace ids cached under an older value are stale.
  inline u32 recordingEpoch() {
    return __atomic_load_n(&_epoch, __ATOMIC_RELAXED);
  }

  // Bumped only by releaseRecordingMemory(), after it closes the intern gate:
  // class ids resolved under an older value may name freed dictionaries. A dump
  // keeps them. Acquire pairs with the release bump, before the gate is read.
  inline u32 recordingSession() {
    return __atomic_load_n(&_session, __ATOMIC_ACQUIRE);
  }

  Error init();
  Error run(Arguments &args);
  Error runInternal(Arguments &args, std::ostream &out);
  Error restart(Arguments &args);
  void shutdown(Arguments &args);
  Error check(Arguments &args);
  Error start(Arguments &args, bool reset);
  Error stop();
  Error dump(const char *path, const int length);
  Error checkState();
  void logStats();
  void switchThreadEvents(jvmtiEventMode mode);
  // Enables the JVMTI events that track JVM metadata (CLASS_LOAD, CLASS_PREPARE,
  // DYNAMIC_CODE_GENERATED, COMPILED_METHOD_LOAD) until all succeed; never disabled.
  void enablePersistentJvmtiEvents();
  // Frees the call-trace storage and buffers, the liveness state and the class
  // and string-label dictionaries once a recording is over (not the
  // context-value one). acquireRecordingMemory() reallocates the storage.
  void releaseRecordingMemory();
  // Stops new dictionary interning and waits out the callers already inside.
  void closeInternGate();
  bool acquireRecordingMemory();
  /**
   * Opens both thread-registration gates (see _engines_ready). A CPU engine
   * with a per-thread table calls it from its start() once the table is sized
   * and before it lists the existing threads, so the hook covers a thread
   * that starts or exits while start() registers the existing ones.
   * startCpuEngine() calls it again once the CPU engine started. Idempotent.
   */
  void openThreadRegistration();

  /**
   * Remote symbolication packed data layout (BCI_NATIVE_FRAME_REMOTE):
   *
   * When remote symbolication is enabled and a library has a build-ID, we defer
   * full symbol resolution to post-processing and pack essential data into the
   * 64-bit jmethodID field:
   *
   *   Bits 0-43:   pc_offset (44 bits, 16 TB range)
   *   Bits 44-46:  mark (3 bits, 0-7 values)
   *   Bits 47-61:  lib_index (15 bits, 32K libraries)
   *.  Bits 62-63:  reserved
   *
   * Mark values identify JVM-internal frames the caller must dispatch on;
   * they don't all mean "terminate the walk":
   *   0 = no mark (regular native frame)
   *   MARK_VM_RUNTIME = 1      -- terminates the scan
   *   MARK_INTERPRETER = 2     -- terminates the scan
   *   MARK_COMPILER_ENTRY = 3  -- inserts a pseudo JIT-compile-task frame, then resumes unwinding
   *   MARK_JAVA_PROFILER = 4  -- resets depth and resumes unwinding above the hook boundary
   *
   * During stack walking, we perform symbol resolution (binarySearch) to check
   * marks and pack the mark value for later use. The performance is O(log n) for
   * binarySearch + O(1) for mark extraction, same as traditional symbolication
   * but simpler than maintaining a separate marked ranges index.
   */
  struct RemoteFramePacker {
    static const int PC_OFFSET_BITS = 44;
    static const int MARK_BITS = 3;
    static const int LIB_INDEX_BITS = 15;

    static const unsigned long PC_OFFSET_MASK = (1ULL << PC_OFFSET_BITS) - 1;  // 0xFFFFFFFFFFF (44 bits)
    static const unsigned long MARK_MASK = (1ULL << MARK_BITS) - 1;             // 0x7 (3 bits)
    static const unsigned long LIB_INDEX_MASK = (1ULL << LIB_INDEX_BITS) - 1;   // 0x7FFF (15 bits)

    /**
     * Pack remote symbolication data into a 64-bit jmethodID.
     * Layout: pc_offset (44 bits) | mark (3 bits) | lib_index (15 bits)
     */
    static inline unsigned long pack(uintptr_t pc_offset, char mark, uint32_t lib_index) {
      return (unsigned long)(
        (pc_offset & PC_OFFSET_MASK) |                                             // Bits 0-43
        (((unsigned long)mark & MARK_MASK) << PC_OFFSET_BITS) |                        // Bits 44-46
        (((unsigned long)lib_index & LIB_INDEX_MASK) << (PC_OFFSET_BITS + MARK_BITS))  // Bits 47-62
      );
    }

    /**
     * Unpack pc_offset from packed data.
     */
    static inline uintptr_t unpackPcOffset(unsigned long packed) {
      return (uintptr_t)(packed & PC_OFFSET_MASK);
    }

    /**
     * Unpack mark from packed data.
     */
    static inline char unpackMark(unsigned long packed) {
      return (char)((packed >> PC_OFFSET_BITS) & MARK_MASK);
    }

    /**
     * Unpack lib_index from packed data.
     */
    static inline uint32_t unpackLibIndex(unsigned long packed) {
      return (uint32_t)((packed >> (PC_OFFSET_BITS + MARK_BITS)) & LIB_INDEX_MASK);
    }
  };

  // Result of resolving a native frame for symbolication
  struct NativeFrameResolution {
    union {
      unsigned long packed_remote_frame;  // Packed remote frame data (pc_offset|mark|lib_index)
      const char* method_name;            // Resolved method name
    };
    int bci;                            // BCI_NATIVE_FRAME_REMOTE or BCI_NATIVE_FRAME
    char mark;                         // Value domain: 0 (unmarked) or one of the Mark
                                        // enum constants (codeCache.h), currently 1-5.
                                        // Kept as char rather than Mark since it is
                                        // packed into RemoteFramePacker's 3-bit field.
    // True if this frame carries a JVM-internal mark; caller must inspect
    // `mark` to decide whether to terminate the walk or dispatch/resume
    // (see the Mark values table above resolveNativeFrameForWalkVM).
    bool is_marked() const { return mark != 0; }
    NativeFrameResolution(const char* name, int bci_type, char mark_value = 0)
      : method_name(name), bci(bci_type), mark(mark_value) {}
    NativeFrameResolution(unsigned long packed, int bci_type, char mark_value = 0)
      : packed_remote_frame(packed), bci(bci_type), mark(mark_value) {}
  };

  void populateRemoteFrame(ASGCT_CallFrame* frame, uintptr_t pc, CodeCache* lib, char mark);
  NativeFrameResolution resolveNativeFrameForWalkVM(uintptr_t pc, bool pc_is_return_address, int lock_index);
  int convertNativeTrace(int native_frames, const void **callchain,
                         ASGCT_CallFrame *frames, int lock_index,
                         bool skip_hook_prefix);
  WallSampleResult recordWallSample(void* ucontext, u64 counter, u64 call_trace_id,
                                    ExecutionEvent* event, const WallSampleRequest& request);

  // Producer-side tail flush; the caller holds TaskBlockActivity and pauses fallback.
  bool recordUnownedBlockedTail(int tid, ThreadFilter::SlotID slot_id);

  // recording_session: if set, recordingSession() read before the caller started; the
  // sample is dropped when the recording memory was released since.
  bool recordSample(void *ucontext, u64 weight, int tid, jint event_type,
                    u64 call_trace_id, Event *event,
                    const u32 *recording_session = nullptr);
  // Delegated sample path: stack-walking is performed by the HotSpot JFR
  // RequestStackTrace extension (the JVM emits the stack trace into its own
  // JFR recording). We only emit the CPU/wall sample event with no
  // stack-trace reference, tagged by the correlation ID we passed to
  // RequestStackTrace as user_data.
  bool recordSampleDelegated(void *ucontext, u64 weight, int tid,
                             jint event_type, Event *event);
  // Caller holds its stripe lock and supplies CallTraceBuffer::capacity() space,
  // including the one-extra-frame truncation probe. Converts to ASGCT format and
  // marks detected continuation roots; returns 0 on error/empty capture.
  // extra_frames raises the limit for leading frames the caller drops afterwards.
  int captureJVMTIFrames(jthread thread, int start_depth, CallTraceBuffer* buffer,
                         bool& truncated, int extra_frames = 0);
  // recording_session: recordingSession() read before the caller resolved
  // anything recording-scoped in event (a class id); a moved one drops the sample.
  u64 recordJVMTISample(u64 weight, int tid, jthread thread, jint event_type, Event *event,
                        bool deferred, u32 recording_session);
  void recordDeferredSample(int tid, u64 call_trace_id, jint event_type, Event *event);
  void recordExternalSample(u64 weight, int tid, int num_frames,
                            ASGCT_CallFrame *frames, bool truncated,
                            jint event_type, Event *event);
  // Bounded signal-side publication; dump excludes it with all recording stripes.
  bool deferUnownedWallSample(WallSampleRequest& request);
  // Normal timer/dump threads: metadata and the successor start publish together.
  // stripes_held requires every recording stripe, as held by chunk sealing.
  void recordWallClockEpoch(int tid, WallClockEpochEvent *event, u64 next_epoch_start,
                            bool stripes_held = false);
  // Sampling-epoch mutex holder, no stripe held: drops closed epochs without segments.
  void pruneClosedWallEpochs();
  void recordTraceRoot(int tid, TraceRootEvent *event);
  void recordQueueTime(int tid, QueueTimeEvent *event);
  enum class TaskBlockRecordResult {
    RECORDED,
    STACK_CAPTURE_FAILED,
    RECORD_FAILED,
  };
  TaskBlockRecordResult recordTaskBlock(int tid, jthread thread,
                                        StackStart start,
                                        TaskBlockEvent *event
                                        TASK_BLOCK_DIAGNOSTIC_ONLY(, const TaskBlockDiagnosticRecord* diagnostic = nullptr,
                                                                   TaskBlockStage* rejection = nullptr));
#ifdef UNIT_TEST
  using TaskBlockRecordOverride = TaskBlockRecordResult (*)(
      int tid, jthread thread, int start_depth, TaskBlockEvent *event);
  bool setTaskBlockEnabledForTest(bool enabled) {
    return _task_block_enabled.exchange(enabled, std::memory_order_acq_rel);
  }
  static void setTaskBlockRecordOverrideForTest(
      TaskBlockRecordOverride override);
  enum class TaskBlockActivityStage {
    BEFORE_RESERVATION, BEFORE_RESERVATION_CAS, AFTER_RESERVATION, AFTER_CLOSURE, AFTER_EXIT
  };
  using TaskBlockActivityHook = void (*)(TaskBlockActivityStage stage);
  static void setTaskBlockActivityHookForTest(TaskBlockActivityHook hook);
  static void runTaskBlockActivityHookForTest(TaskBlockActivityStage stage);
#endif
  bool tryEnterTaskBlockActivity(TASK_BLOCK_DIAGNOSTIC_ONLY(const TaskBlockDiagnosticRecord* diagnostic = nullptr));
  void leaveTaskBlockActivity();
  bool omitStacktraces() const { return _omit_stacktraces; }

  bool taskBlockEnabled() const {
    return _task_block_enabled.load(std::memory_order_acquire);
  }
  bool nativeMonitorTaskBlockEnabled() const {
    return _task_block_monitor_events_enabled.load(std::memory_order_acquire);
  }
  void writeLog(LogLevel level, const char *message);
  void writeLog(LogLevel level, const char *message, size_t len);
  void writeDatadogProfilerSetting(int tid, int length, const char *name,
                                   const char *value, const char *unit);
  void writeHeapUsage(long value, bool live);
  int eventMask() const { return _event_mask; }
  bool isRemoteSymbolication() const { return _remote_symbolication; }
  bool sanityCheckFailed() const { return _sanity_check_failed; }
  const char *sanityCheckMessage() const { return _sanity_check_message; }
  bool j9AsgctDeadlockRisk() const { return _j9_asgct_deadlock_risk; }

  const void *resolveSymbol(const char *name);
  const char *getLibraryName(const char *native_symbol);
  const char *findNativeMethod(const void *address);

  static void segvHandler(int signo, siginfo_t *siginfo, void *ucontext);
  static void busHandler(int signo, siginfo_t *siginfo, void *ucontext);
  // True iff a fault at pc can be one crashHandlerInternal() handles.
  static bool isProfilerOwnedFault(uintptr_t pc);
  static void setupSignalHandlers();
  // True once setupSignalHandlers() has installed the SIGSEGV/SIGBUS handlers
  // through which SafeAccess and sigsetjmp-protected walks recover from faults.
  static bool faultHandlersInstalled() {
    return _fault_handlers_installed.load(std::memory_order_acquire);
  }
  static void checkFault(ProfiledThread* thrd, siginfo_t *siginfo, void *ucontext);

  static int registerThread(int tid);
  static void unregisterThread(int tid);

#ifdef UNIT_TEST
  // Runs the reset steps of a fresh start() in isolation.  Compiled only into
  // gtest binaries.
  // Observe admission/disarm and ThreadEnd before any JVM-dependent teardown.
  static void (*crashHandlerAdmittedForTest)();
  static void (*threadEndMarkedForTest)();
  static void (*threadNameLookupForTest)();
  void onThreadEndForTest() { onThreadEnd(nullptr, nullptr, nullptr); }
  int resetRecordingStateForTest() { return resetRecordingState(); }

  bool beginTaskBlockRotationForTest() { return beginTaskBlockRotation(); }
  void endTaskBlockRotationForTest() { endTaskBlockRotation(); }
  bool taskBlockRotationActiveForTest() const {
    return (_task_block_activity_state.load(std::memory_order_acquire) & TASK_BLOCK_CLOSED) != 0;
  }
  u64 taskBlockInflightForTest() const {
    return _task_block_activity_state.load(std::memory_order_acquire) & ~TASK_BLOCK_CLOSED;
  }

  // Returns the tid most recently passed to unregisterThread(), or -1 if it
  // has never been called (or since the last resetUnregisterObservableForTest).
  // Used by integration tests to assert that cleanup_unregister wired
  // Profiler::unregisterThread correctly without needing live engine instances.
  static int  lastUnregisteredTidForTest();
  static void resetUnregisterObservableForTest();

  // Reads back the name recorded for a tid in _thread_info, or an empty string
  // if none was recorded. Lets integration tests observe the result of
  // updateNativeThreadNames() (notably the defer_initializing skip) without
  // exposing the private _thread_info. Compiled only into gtest binaries.
  std::string threadNameForTest(int tid) {
    std::pair<std::shared_ptr<std::string>, u64> info = _thread_info.get(tid);
    return info.first != nullptr ? *info.first : std::string();
  }

  // Overrides the profiler address range checkFault() uses to decide
  // whether a recovered fault actually originated from profiler code.
  // setupSignalHandlers() never runs in gtest binaries, so the real
  // profiler_min_address/profiler_max_address stay 0 there and checkFault's
  // range check short-circuits via its "not initialized" fallback -- these
  // let tests install a real, non-zero range so the pc < min || pc >= max
  // comparison itself gets exercised, instead of being skipped entirely.
  static void setAddressRangeForTest(uintptr_t min, uintptr_t max);
  static void resetAddressRangeForTest();
#endif


  static void JNICALL ThreadStart(jvmtiEnv *jvmti, JNIEnv *jni,
                                  jthread thread) {
    instance()->onThreadStart(jvmti, jni, thread);
  }

  static void JNICALL ThreadEnd(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread) {
    instance()->onThreadEnd(jvmti, jni, thread);
  }

  // Keep backward compatibility with the upstream async-profiler
  inline CodeCache* findLibraryByAddress(const void *address) {
#ifdef DEBUG
    // we need this code to simulate segfault during stackwalking
    // this is a safe place to do it since this wrapper is used solely from the 'vm' stackwalker implementation
    if (force_stackwalk_crash_env) {
      TEST_LOG("FORCE_SIGSEGV");
      crashNow();
    }
#endif
    return Libraries::instance()->findLibraryByAddress(address);
  }

  friend class Recording;
};

#endif // _PROFILER_H
