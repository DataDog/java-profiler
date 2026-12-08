/*
 * Copyright 2025, 2026 Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef THREAD_LOCAL_DATA_H
#define THREAD_LOCAL_DATA_H

#include "activeRootTable.h"
#include "common.h"
#include "taskBlockDiagnostics.h"
#include "context.h"
#include "context_api.h"
#include "nativeMem.h"
#include "otel_context.h"
#include "os.h"
#include "threadLocal.h"
#include "threadState.h"
#include "unwindStats.h"
#include "xorshift.h"
#include <atomic>
#include <cstdint>
#include <cstring>
#include <jvmti.h>
#include <pthread.h>
#include <setjmp.h>
#include <stdlib.h>
#include <sys/types.h>
#include <vector>

class ThreadLocalData {
protected:
  bool _unwinding_Java;

public:
  ThreadLocalData() : _unwinding_Java(false) {}
  virtual bool is_unwinding_Java() final { return _unwinding_Java; }

  virtual void set_unwinding_Java(bool unwinding_Java) final {
    _unwinding_Java = unwinding_Java;
  }
};

class ProfiledThread : public ThreadLocalData {
  friend class ThreadLocalDataPool;

  // PTHREAD_KEY_2NDLEVEL_SIZE is an internal macro set to 32 in the GNU C Library (glibc) NPTL
  // implementation. Slot indexes less than PTHREAD_KEY_2NDLEVEL_SIZE are pre-allocated.
  // glibc-specific: only meaningful under the __GLIBC__ branch of supportPriming()
  // (threadLocalData.cpp). Other libcs (musl, macOS libpthread) don't share this
  // layout and must not be routed through this constant.
  static constexpr int PTHREAD_KEY_2NDLEVEL_SIZE = 32;

public:
  enum ThreadType : u32 {
    TYPE_UNKNOWN = 0,
    TYPE_JAVA_THREAD = 0x1,
    TYPE_NOT_JAVA_THREAD = 0x2,
    TYPE_MASK = TYPE_JAVA_THREAD | TYPE_NOT_JAVA_THREAD
  };

  static constexpr u32 FLAG_PARKED = 0x4u; // next free bit after TYPE_MASK (0x1|0x2)
  static constexpr u32 FLAG_CLAIMED = 0x8u; // Used by ThreadLocalDataPool only
  static constexpr u32 FLAG_MONITOR_BLOCKED = 0x10u;
  static constexpr u32 FLAG_TASK_BLOCKED = 0x20u;
  static constexpr u32 FLAG_JVM_INTERNAL_THREAD = 0x40u;
  static constexpr u32 FLAG_JVM_INTERNAL_CLASSIFIED = 0x80u;

  // We are allowing several levels of nesting because we can be
  // eg. in a crash handler when wallclock signal kicks in,
  // catching sigseg while also triggering CPU signal handler
  // which would also potentially trigger sigseg we need to handle.
  // This means 3 levels but we allow for some wiggling space, just in case.
  // Even with a 5-level cap we can still encounter highly recursive signal handlers.
  static constexpr u32 CRASH_HANDLER_NESTING_LIMIT = 5;
private:
  static void freeValue(void* value);

  static ThreadLocal<ProfiledThread*, nullptr, freeValue>  _current_thread;
  // siglongjmp buffer. Used by hotspot only at this moment.
  // Published in HotspotSupport::walkVM()/walkJavaStack() and StackWalker::walkFP()/walkDwarf() (all VMs),
  // consumed in Profiler::checkFault() from an asynchronous SEGV-handler context on the same thread
  std::atomic<sigjmp_buf*> _jmp_buf;

  u64 _pc;
  u64 _sp;
  u64 _span_id;  // Wall-clock collapsing cache: last-seen span ID (not a context store — read from _otel_ctx_record on each signal, cached here to detect "same as last time")
  u32 _wall_task_id;  // Wall-clock collapsing cache: CPA task id of the cached sample

  // The counter should be updated atomically, as signal can interrupt the updates
  volatile u32 _crash_depth;
  int _tid;
  u32 _cpu_epoch;
  u32 _wall_epoch;
  u64 _call_trace_id;
  u32 _recording_epoch;
  volatile u32 _misc_flags;
  // Park, generic task-block and monitor machines gate their own payload slot
  // with a dedicated FLAG_* bit in _misc_flags.
  struct BlockSlot {
    u64 start_ticks{0};
    Context context{};
    u64 blocker{0};
    u64 block_token{0};
    OSThreadState block_state{OSThreadState::UNKNOWN};
  };
  struct BlockSlots {
    BlockSlot park;
    BlockSlot task_block;
    BlockSlot monitor;
  };
  // Owns the slots, allocated by the first enter holding an owner registry slot.
  // A set FLAG_* bit implies non-null, except FLAG_PARKED after parkEnterWithoutPayload().
  // Only the owner thread touches them, never from a signal handler.
  class BlockSlotsOwner {
  public:
    BlockSlotsOwner() = default;
    ~BlockSlotsOwner() { reset(); }
    BlockSlotsOwner(const BlockSlotsOwner&) = delete;
    BlockSlotsOwner& operator=(const BlockSlotsOwner&) = delete;
    BlockSlots* get() const { return _slots; }
    // Returns null and counts TASK_BLOCK_STATE_ALLOC_FAILED when allocation fails.
    BlockSlots* getOrCreate();
    void reset();

  private:
    BlockSlots* _slots{nullptr};
  };
  BlockSlotsOwner _block_slots;
  u64 _block_recording_epoch;
#if defined(DEBUG) || defined(UNIT_TEST)
  struct TaskBlockDiagnosticOrigin {
    u64 token = 0;
    u64 lifecycle = 0;
    u64 epoch = 0;
    u64 owner = 0;
    u64 state = 0;
  } _task_block_diagnostic_origin;
#endif
  int _filter_slot_id; // Slot ID for thread filtering
  uint8_t _init_window; // Countdown for JVM thread init race window (PROF-13072)
  volatile int _signal_depth; // Nested signal-handler depth (see SignalHandlerScope)
  // Debug only due to memory overhead
  DEBUG_ONLY(UnwindFailures _unwind_failures;)
  // xorshift64 PRNG state for compile-time fault injection (faultInjection.h).
  // Per-thread, so the signal-path draw needs no lock/atomic; must never be 0.
  FAULT_INJECTION_ONLY(u64 _fi_rng;)

  bool _otel_ctx_initialized;
  // alignas(8) + sizeof(OtelThreadContextRecord)==640 (multiple of 8) guarantee
  // _otel_tag_encodings sits at +640 with no padding, so the three fields form one
  // 688-byte contiguous region.
  alignas(8) OtelThreadContextRecord _otel_ctx_record;
  // 8-byte aligned so VarHandle long views over this region require no unaligned access.
  // Read invariant: sidecar readers must gate on record->valid (see ContextApi::get).
  alignas(8) u32 _otel_tag_encodings[DD_TAGS_CAPACITY];
  u64 _otel_local_root_span_id;
  // CPA Layer 1 membership and Layer 2 task id; both read by this thread's own signal handlers.
  ActiveRootRef _active_root;
  u32 _cpa_task_id;
  // A JVMTI monitor wait of the CPA task, timed by taskBlockRecorder.cpp; UNKNOWN state = none.
  // Owner-thread only: JVMTI callbacks and JNI calls of this thread, never signal handlers.
  struct CpaWaitSlot {
    u64 start_ticks{0};
    u32 task_id{0};
    OSThreadState state{OSThreadState::UNKNOWN};
  };
  CpaWaitSlot _cpa_wait;
  bool _in_cpa_wait_admission;

  // Native-owner lifetime, not recording lifetime. Only the owner's normal
  // context hooks transition this packed (version << 1) | membership word.
  // Keep it outside the contiguous OTEL record/sidecar region.
  std::atomic<u64> _logical_context_window_state;
  static_assert(std::atomic<u64>::is_always_lock_free,
                "Logical membership publication must be lock-free");

  ProfiledThread(int tid)
      : ThreadLocalData(), _jmp_buf(nullptr), _pc(0), _sp(0), _span_id(0), _wall_task_id(0), _crash_depth(0), _tid(tid), _cpu_epoch(0),
        _wall_epoch(0), _call_trace_id(0), _recording_epoch(0), _misc_flags(0),
        _block_slots(), _block_recording_epoch(0),
        _filter_slot_id(-1),
        _init_window(0),
        _signal_depth(0),
        _otel_ctx_initialized(false),
        _otel_ctx_record{}, _otel_tag_encodings{}, _otel_local_root_span_id(0),
        _active_root(), _cpa_task_id(0), _cpa_wait{}, _in_cpa_wait_admission(false),
        _logical_context_window_state(0) {
#ifdef __FAULT_INJECTION__
    _fi_rng = xorshift::seed((u64)(uintptr_t)this, (u64)tid);
#endif
  };

  virtual ~ProfiledThread() {
    // Mirrors unclaimAndReset()'s otel_thread_ctx_v1 null-out (see
    // threadLocalData.cpp) for the sibling teardown path: this runs when
    // ThreadLocalDataPool::release() (called from freeValue() or
    // deleteForTest()) reports the instance isn't pool-owned and falls back
    // to `delete pt` instead. Always the current thread's own ProfiledThread,
    // for the same reason given there.
    __atomic_store_n(&otel_thread_ctx_v1, nullptr, __ATOMIC_SEQ_CST);
    // Same teardown contract as unclaimAndReset(): an exiting thread leaves its root.
    ActiveRootTable::clear(_active_root);
  }

  inline bool isClaimed() const {
    return (__atomic_load_n(&_misc_flags, __ATOMIC_RELAXED) & FLAG_CLAIMED) == FLAG_CLAIMED;
  }

  void unclaimAndReset();
  
  inline bool claimAcquire(int tid);
public:
  static ProfiledThread *forTid(int tid) {
    ProfiledThread *pt = new ProfiledThread(tid);
    NativeMem::record(NM_THREAD_LOCAL, (long long)sizeof(ProfiledThread));
#ifdef UNIT_TEST
    // Lets a test simulate a malloc hook (e.g. nativemem profiling's
    // MallocTracer::maybeRecord) reentering here via the `new` above, before
    // initCurrentThread() has published `pt` to TLS — see initCurrentThread()
    // in threadLocalData.cpp for the race this exists to reproduce.
    if (forTidTestHook != nullptr) {
      forTidTestHook();
    }
#endif
    return pt;
  }
  static bool isThreadKeyValid() {
    return _current_thread.isKeyValid();
  }

  static bool supportPriming();

#ifdef UNIT_TEST
  // Test-only hook invoked at the end of forTid(), see above.
  static void (*forTidTestHook)();
  // Observes the registry before the fallback TSD mark can hide a missing early mark.
  static void (*beforeFreeValueForTest)();

  // Exposes the private isClaimed() so a test can confirm a
  // ThreadLocalDataPool slot was released rather than left orphaned.
  bool isClaimedForTest() const { return isClaimed(); }

  // Simulates the moment inside release() after pthread_setspecific(NULL) but
  // before delete — the race window the clearCurrentThreadTLS fix covers.
  // Returns the detached pointer so the caller can delete it after assertions.
  static ProfiledThread* clearCurrentThreadTLS();
  // Deletes a ProfiledThread returned by clearCurrentThreadTLS().
  // Needed because the destructor is private. This stands in for the delete
  // that freeValue() performs in production, so it mirrors freeValue()'s
  // NM_THREAD_LOCAL decrement to keep the accounting balanced in tests.
  static void deleteForTest(ProfiledThread *pt);

  // Exposes unclaimAndReset() directly, without needing a ThreadLocalDataPool
  // round-trip (see threadLocalDataPool_ut.cpp's reclaimedSlotHasResetState
  // for the pool-mediated equivalent).
  void unclaimAndResetForTest() { unclaimAndReset(); }

  // Snapshot of every field unclaimAndReset() is responsible for, so a test
  // can assert its output matches a freshly-constructed instance's state.
  // _tid is deliberately excluded: it's reseeded by claimAcquire() on the
  // next claim, not by unclaimAndReset(), so it's 0 post-reset regardless of
  // the tid a freshly-constructed instance was given.
  struct ResetStateForTest {
    bool unwinding_java;
    sigjmp_buf* jmp_buf;
    u64 pc, sp, span_id;
    u32 wall_task_id;
    u32 crash_depth;
    u32 cpu_epoch, wall_epoch;
    u64 call_trace_id;
    u32 recording_epoch;
    u32 misc_flags;
    bool block_slots_allocated;
    BlockSlot park_slot;
    BlockSlot monitor_slot;
    u64 task_block_start_ticks;
    u64 task_block_token;
    Context task_block_context;
    u64 block_recording_epoch;
    int filter_slot_id;
    u64 logical_context_window_state;
    uint8_t init_window;
    int signal_depth;
    bool in_critical_section;
    bool otel_ctx_initialized;
    u64 otel_local_root_span_id;
    CpaWaitSlot cpa_wait;
    bool in_cpa_wait_admission;
  };

  // Normal-thread-only seed for version-wrap tests; no concurrent handlers.
  void setLogicalContextWindowStateForTest(u64 raw) {
    _logical_context_window_state.store(raw, std::memory_order_release);
  }

  ResetStateForTest snapshotForTest() const {
    const BlockSlots* slots = _block_slots.get();
    const BlockSlots empty{};
    const BlockSlots& view = slots != nullptr ? *slots : empty;
    return ResetStateForTest{
      _unwinding_Java, _jmp_buf.load(), _pc, _sp, _span_id, _wall_task_id,
      __atomic_load_n(&_crash_depth, __ATOMIC_RELAXED),
      _cpu_epoch, _wall_epoch, _call_trace_id, _recording_epoch,
      __atomic_load_n(&_misc_flags, __ATOMIC_RELAXED),
      slots != nullptr, view.park, view.monitor, view.task_block.start_ticks,
      view.task_block.block_token, view.task_block.context, _block_recording_epoch, _filter_slot_id, logicalContextWindowState(), _init_window,
      __atomic_load_n(&_signal_depth, __ATOMIC_RELAXED),
      _in_critical_section, _otel_ctx_initialized, _otel_local_root_span_id,
      _cpa_wait, _in_cpa_wait_admission
    };
  }

  // While true, BlockSlotsOwner::getOrCreate() behaves as if allocation failed.
  static bool failBlockSlotsAllocationForTest;
  static constexpr size_t blockSlotsBytesForTest() { return sizeof(BlockSlots); }
#endif
  // initCurrentThread() and release() are not async-signal-safe:
  // must be called outside of a signal handler with signal blocked
  static ProfiledThread* initCurrentThread();
  static void release();

  // This version blocks signals, so that initialization cannot
  // be interrupted by signals
  // This method is used for initializing ProfiledThread for known JNI entry points,
  // in case that the Java threads were started before thread creation interceptor
  // is fully initialized, so that ProfiledThreads were not setup for the threads.
  static ProfiledThread* initCurrentThreadSignalSafe();

  // Signal-handler friendly (no allocation): returns existing TLS or nullptr.
  static inline ProfiledThread *current();
  // signal-handler friendly with priming: return existing TLS or acquire and set
  // ProfiledThread from ThreadLocalDataPool.
  static inline ProfiledThread* acquireCurrent();

  static int currentTid();
  inline int tid() { return _tid; }

  inline u64 logicalContextWindowState() const {
    return _logical_context_window_state.load(std::memory_order_acquire);
  }

  // Owner-only. Handlers never write this source, so an interrupted transition
  // cannot lose a competing update. Registry slots carry published snapshots.
  inline bool enterLogicalContextWindow() {
    u64 current = _logical_context_window_state.load(std::memory_order_relaxed);
    if ((current & 1) != 0) return false;
    _logical_context_window_state.store(current + 3, std::memory_order_release);
    return true;
  }

  inline bool exitLogicalContextWindow() {
    u64 current = _logical_context_window_state.load(std::memory_order_relaxed);
    if ((current & 1) == 0) return false;
    _logical_context_window_state.store(current + 1, std::memory_order_release);
    return true;
  }

  inline u64 noteCPUSample(u32 recording_epoch) {
    _recording_epoch = recording_epoch;
    return ++_cpu_epoch;
  }

  /**
   * Attempts to reuse a cached call trace ID for wallclock sample collapsing.
   * Collapsing is allowed only when the execution state (PC, SP), trace
   * context (spanId, rootSpanId) and CPA task id are identical to the previous
   * sample. The task id is part of the key because a virtual-thread carrier can
   * reach the same PC and SP in another task's frames.
   *
   * @param pc Program counter from ucontext
   * @param sp Stack pointer from ucontext
   * @param recording_epoch Current profiling session epoch
   * @param context_valid True if the OTEP valid flag was set; controls whether _otel_local_root_span_id is updated
   * @param span_id Current trace span ID
   * @param root_span_id Current trace root span ID
   * @return Cached call_trace_id if collapsing is allowed, 0 otherwise
   */
  u64 lookupWallclockCallTraceId(u64 pc, u64 sp, u32 recording_epoch,
                                  bool context_valid, u64 span_id, u64 root_span_id) {
    u32 task_id = cpaTaskId();
    if (_pc == pc && _sp == sp && _span_id == span_id && _wall_task_id == task_id &&
        _otel_local_root_span_id == root_span_id && _recording_epoch == recording_epoch &&
        _call_trace_id != 0) {
      return _call_trace_id;
    }
    _pc = pc;
    _sp = sp;
    _span_id = span_id;
    _wall_task_id = task_id;
    // Only update the sidecar when context is valid (valid=1). If the signal fires
    // between detach() and attach() in Java, ContextApi::get returns valid=0 with
    // root_span_id=0; writing that would clobber the value Java just stored.
    if (context_valid) {
      // Plain store is safe: naturally-aligned u64 stores/loads are atomic on
      // x86-64 and aarch64 (the only supported targets). The Java writer uses
      // sidecarBuffer.putLong() which is a single aligned 8-byte store.
      _otel_local_root_span_id = root_span_id;
    }
    _recording_epoch = recording_epoch;
    return 0;
  }

  // Only the wall-clock path stores it: an id from another event would pair this
  // key with a stack that sample did not have.
  inline void recordCallTraceId(u64 call_trace_id) {
    _call_trace_id = call_trace_id;
  }

  // this is called in the crash handler to avoid recursing
  bool enterCrashHandler() {
    u32 depth = __atomic_add_fetch(&_crash_depth, 1, __ATOMIC_RELAXED);
    if (depth <= CRASH_HANDLER_NESTING_LIMIT) {
      return true;
    }
    __atomic_sub_fetch(&_crash_depth, 1, __ATOMIC_RELAXED);
    return false;
  }

  // needs to be called when the crash handler exits
  void exitCrashHandler() {
    if (__atomic_load_n(&_crash_depth, __ATOMIC_RELAXED) > 0) {
      __atomic_sub_fetch(&_crash_depth, 1, __ATOMIC_RELAXED);
    }
  }

  void resetCrashHandler() {
    __atomic_store_n(&_crash_depth, 0u, __ATOMIC_RELAXED);
  }

  bool isDeepCrashHandler() {
    return __atomic_load_n(&_crash_depth, __ATOMIC_RELAXED) > CRASH_HANDLER_NESTING_LIMIT;
  }

  inline void setJmpCtx(sigjmp_buf* buf) {
    _jmp_buf = buf;
  }

  inline sigjmp_buf* getJmpCtx() const {
    return _jmp_buf;
  }

  inline bool isProtected() const {
    return _jmp_buf != nullptr;
  }

  // Signal-handler depth counter used by SignalHandlerScope (guards.h).
  // Atomic operations to prevent another signal interrupt load-modify-store.
  inline int signalDepth() const { return __atomic_load_n(&_signal_depth, __ATOMIC_RELAXED); }
  inline void enterSignalScope()    { __atomic_fetch_add(&_signal_depth, 1, __ATOMIC_RELAXED); }
  inline void exitSignalScope()     {
    int depth = __atomic_fetch_sub(&_signal_depth, 1, __ATOMIC_RELAXED);
    assert(depth > 0 && "Unmatched exitSignalScope");
  }

#ifdef __FAULT_INJECTION__
  // Plain member r/w is AS-safe: signals are delivered to the owning thread.
  inline u64 nextFiRandom() { return xorshift::next(_fi_rng); }
  // Test hook: force a deterministic PRNG stream for rate/recovery assertions.
  inline void setFiRng(u64 seed) { _fi_rng = xorshift::nonZero(seed); }
#endif

#ifdef DEBUG
  UnwindFailures* unwindFailures(bool reset = true) {
    if (reset) {
      _unwind_failures.clear();
    }
    return &_unwind_failures;
  }
#endif // DEBUG

  int filterSlotId() { return _filter_slot_id; }
  void setFilterSlotId(int slotId) { _filter_slot_id = slotId; }

  // JVM thread init race window (PROF-13072): skip at most one signal that fires
  // between Profiler::registerThread() and the JVM's pd_set_thread() call.
  // Pure native threads (e.g. NativeThreadCreator) also see nullptr from
  // JVMThread::current(), so the window auto-expires after one skip, allowing
  // their subsequent samples through.
  inline bool inInitWindow() const { return _init_window > 0; }
  inline void startInitWindow() { _init_window = 1; }
  inline void tickInitWindow() { if (_init_window > 0) --_init_window; }

  // Signal handler reentrancy protection
  bool tryEnterCriticalSection() {
    // Uses GCC atomic builtin (no malloc, async-signal-safe)
    bool expected = false;
    return __atomic_compare_exchange_n(&_in_critical_section, &expected, true, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED);
  }
  void exitCriticalSection() {
    // Uses GCC atomic builtin (no malloc, async-signal-safe)
    __atomic_store_n(&_in_critical_section, false, __ATOMIC_RELEASE);
  }
  
  // Context TLS (OTEP #4947)
  inline void markContextInitialized() {
    _otel_ctx_initialized = true;
  }

  inline bool isContextInitialized() {
    return _otel_ctx_initialized;
  }

  inline OtelThreadContextRecord* getOtelContextRecord() {
    return &_otel_ctx_record;
  }

  // CAS RMW to update only TYPE_MASK bits without clobbering FLAG_PARKED, which
  // is managed independently by the Java park hooks on the owning thread.
  inline void setJavaThread(bool is_java) {
    const u32 type_bits = is_java ? static_cast<u32>(TYPE_JAVA_THREAD) : static_cast<u32>(TYPE_NOT_JAVA_THREAD);
    u32 cur = __atomic_load_n(&_misc_flags, __ATOMIC_RELAXED);
    u32 desired;
    do {
      desired = (cur & ~static_cast<u32>(TYPE_MASK)) | type_bits;
    } while (!__atomic_compare_exchange_n(&_misc_flags, &cur, desired,
                                          /*weak=*/true,
                                          __ATOMIC_ACQ_REL, __ATOMIC_RELAXED));
  }

  inline enum ThreadType threadType() const {
    u32 flags = __atomic_load_n(&_misc_flags, __ATOMIC_ACQUIRE);
    return static_cast<ThreadType>(flags & TYPE_MASK);
  }

  inline void setJvmInternalThread(bool is_internal) {
    u32 cur = __atomic_load_n(&_misc_flags, __ATOMIC_RELAXED);
    u32 desired;
    do {
      desired = (cur & ~FLAG_JVM_INTERNAL_THREAD) | FLAG_JVM_INTERNAL_CLASSIFIED |
          (is_internal ? FLAG_JVM_INTERNAL_THREAD : 0);
    } while (!__atomic_compare_exchange_n(&_misc_flags, &cur, desired, true,
                                          __ATOMIC_ACQ_REL, __ATOMIC_RELAXED));
  }

  inline bool isJvmInternalClassified() const {
    return (__atomic_load_n(&_misc_flags, __ATOMIC_ACQUIRE) & FLAG_JVM_INTERNAL_CLASSIFIED) != 0;
  }

  inline bool isJvmInternalThread() const {
    return (__atomic_load_n(&_misc_flags, __ATOMIC_ACQUIRE) & FLAG_JVM_INTERNAL_THREAD) != 0;
  }

  // JFR tag encoding sidecar — populated by JNI thread, read by signal handler
  // (flightRecorder.cpp writeCurrentContext / wallClock.cpp collapsing).
  inline u32* getOtelTagEncodingsPtr() { return _otel_tag_encodings; }
  inline u32 getOtelTagEncoding(u32 idx) const {
    return idx < DD_TAGS_CAPACITY ? _otel_tag_encodings[idx] : 0;
  }
  inline u64 getOtelLocalRootSpanId() const { return _otel_local_root_span_id; }

  // CPA state. activeRoot() is mutated only by this thread outside signal context.
  inline ActiveRootRef &activeRoot() { return _active_root; }
  inline u32 cpaActiveCount() const { return ActiveRootTable::activeCount(_active_root); }
  // A pending CPA wait belongs to the task it started in: any publication drops it, so a
  // virtual thread remounted mid-wait cannot end another task's wait. Returns whether one was dropped.
  inline bool setCpaTaskId(u32 task_id) {
    bool dropped = _cpa_wait.state != OSThreadState::UNKNOWN;
    _cpa_wait = {};
    __atomic_store_n(&_cpa_task_id, task_id, __ATOMIC_RELAXED);
    return dropped;
  }
  inline u32 cpaTaskId() const { return __atomic_load_n(&_cpa_task_id, __ATOMIC_RELAXED); }
  inline OSThreadState cpaWaitState() const { return _cpa_wait.state; }
  inline void cpaWaitEnter(u64 start_ticks, u32 task_id, OSThreadState state) {
    _cpa_wait = {start_ticks, task_id, state};
  }
  // Takes the pending wait when it is in `state`, so nested contention cannot end an Object.wait.
  inline bool cpaWaitExit(OSThreadState state, u64& start_ticks, u32& task_id) {
    if (_cpa_wait.state != state) return false;
    start_ticks = _cpa_wait.start_ticks;
    task_id = _cpa_wait.task_id;
    _cpa_wait = {};
    return true;
  }
  inline bool inCpaWaitAdmission() const { return _in_cpa_wait_admission; }
  inline void setInCpaWaitAdmission(bool in_admission) { _in_cpa_wait_admission = in_admission; }
  // Leaves the thread's root and task: a cleared context must not carry a task into the next.
  inline void clearCpaState() {
    ActiveRootTable::clear(_active_root);
    setCpaTaskId(0);
  }

  inline void clearOtelSidecar() {
    memset(_otel_tag_encodings, 0, sizeof(_otel_tag_encodings));
    _otel_local_root_span_id = 0;
  }

#ifdef UNIT_TEST
  void setContextForTest(u64 span_id, u64 root_span_id) {
    ContextApi::initializeContextTLS(this);
    for (int i = 7; i >= 0; i--) {
      _otel_ctx_record.span_id[i] = static_cast<uint8_t>(span_id & 0xff);
      span_id >>= 8;
    }
    _otel_local_root_span_id = root_span_id;
    __atomic_store_n(&_otel_ctx_record.valid, 1, __ATOMIC_RELEASE);
  }

  void clearContextForTest() {
    if (_otel_ctx_initialized) {
      __atomic_store_n(&_otel_ctx_record.valid, 0, __ATOMIC_RELEASE);
    }
    clearOtelSidecar();
  }
#endif

  // Called by the owning thread before admitting a producer interval. Registry
  // identities survive restart, but their old producer payload must not: an
  // exit callback may have been disabled while the thread was blocked.
  inline void refreshBlockState(u64 recording_epoch) {
    if (_block_recording_epoch == recording_epoch) return;
    __atomic_fetch_and(&_misc_flags,
                       ~(FLAG_PARKED | FLAG_TASK_BLOCKED | FLAG_MONITOR_BLOCKED),
                       __ATOMIC_ACQ_REL);
    BlockSlots* slots = _block_slots.get();
    if (slots != nullptr) *slots = {};
    _block_recording_epoch = recording_epoch;
  }

  inline bool parkEnter(u64 start_ticks, const Context& context) {
    return blockSlotEnter<FLAG_PARKED, &BlockSlots::park>(
        start_ticks, context, /*blocker=*/0, OSThreadState::UNKNOWN);
  }

#ifdef UNIT_TEST
  inline bool parkEnter() { return parkEnter(0, Context{}); }
#endif

  // Parks with no owned run: sets only FLAG_PARKED and never allocates slots.
  // Zeroing an existing park token keeps the exit from reporting a run.
  inline bool parkEnterWithoutPayload() {
    BlockSlots* slots = _block_slots.get();
    u32 flags = __atomic_load_n(&_misc_flags, __ATOMIC_ACQUIRE);
    while ((flags & FLAG_PARKED) == 0) {
      if (slots != nullptr) slots->park.block_token = 0;
      if (__atomic_compare_exchange_n(&_misc_flags, &flags, flags | FLAG_PARKED,
                                      true, __ATOMIC_RELEASE,
                                      __ATOMIC_ACQUIRE)) {
        return true;
      }
    }
    return false;
  }

  // Only after a successful parkEnter(), which allocated the slots.
  inline void setParkBlockToken(u64 token) {
    _block_slots.get()->park.block_token = token;
  }

#if defined(DEBUG) || defined(UNIT_TEST)
  void setTaskBlockDiagnosticOrigin(const TaskBlockDiagnosticRecord& diagnostic) {
    _task_block_diagnostic_origin = {diagnostic.words[TaskBlockDiagnosticRecord::TOKEN],
        diagnostic.words[TaskBlockDiagnosticRecord::LIFECYCLE], diagnostic.words[TaskBlockDiagnosticRecord::ORIGIN_EPOCH],
        diagnostic.words[TaskBlockDiagnosticRecord::OWNER], diagnostic.words[TaskBlockDiagnosticRecord::STATE]};
    TaskBlockDiagnosticRecord armed = diagnostic;
    armed.words[TaskBlockDiagnosticRecord::START] = taskBlockSlotField(&BlockSlot::start_ticks);
    TASK_BLOCK_DIAGNOSTIC(TLS_ARMED, &armed, 0);
  }
  TaskBlockDiagnosticRecord taskBlockDiagnosticOrigin() const {
    TaskBlockDiagnosticRecord diagnostic{};
    diagnostic.words[TaskBlockDiagnosticRecord::TOKEN] = _task_block_diagnostic_origin.token;
    diagnostic.words[TaskBlockDiagnosticRecord::LIFECYCLE] = _task_block_diagnostic_origin.lifecycle;
    diagnostic.words[TaskBlockDiagnosticRecord::ORIGIN_EPOCH] = _task_block_diagnostic_origin.epoch;
    diagnostic.words[TaskBlockDiagnosticRecord::OWNER] = _task_block_diagnostic_origin.owner;
    diagnostic.words[TaskBlockDiagnosticRecord::STATE] = _task_block_diagnostic_origin.state;
    diagnostic.words[TaskBlockDiagnosticRecord::START] = taskBlockSlotField(&BlockSlot::start_ticks);
    if (_task_block_diagnostic_origin.token != 0) {
      diagnostic.words[TaskBlockDiagnosticRecord::VALID] = TaskBlockDiagnosticRecord::HAS_IDENTITY | TaskBlockDiagnosticRecord::HAS_ORIGIN;
    }
    return diagnostic;
  }
  u64 taskBlockTokenForDiagnostic() const { return taskBlockToken(); }
#endif
  inline bool taskBlockEnter(u64 token, u64 start_ticks,
                             const Context& context) {
    if (token == 0) return false;
    if (!blockSlotEnter<FLAG_TASK_BLOCKED, &BlockSlots::task_block>(
            start_ticks, context, /*blocker=*/0, OSThreadState::UNKNOWN)) {
      return false;
    }
    _block_slots.get()->task_block.block_token = token;
#if defined(DEBUG) || defined(UNIT_TEST)
    _task_block_diagnostic_origin = {};
#endif
    return true;
  }

  // Drops the pending TASK_BLOCK interval and returns its token, or 0 when
  // none is pending. Lets beginTaskBlock0 recover an interval whose
  // endTaskBlock0 was never reached; without this, taskBlockEnter() keeps
  // failing for the rest of the thread's life.
  inline u64 abandonTaskBlock() {
    u64 token = taskBlockToken();
    clearTaskBlock();
    return token;
  }

  inline bool taskBlockExit(u64 token, u64& start_ticks, Context& context) {
    if (token == 0 || taskBlockToken() != token) return false;
    u64 blocker_unused, token_unused;
    return blockSlotExit<FLAG_TASK_BLOCKED, &BlockSlots::task_block>(
        OSThreadState::UNKNOWN, start_ticks, context, blocker_unused,
        token_unused);
  }

  inline u64 taskBlockToken() const { return taskBlockSlotField(&BlockSlot::block_token); }

  inline void clearTaskBlock() {
    __atomic_fetch_and(&_misc_flags, ~FLAG_TASK_BLOCKED, __ATOMIC_ACQ_REL);
    BlockSlots* slots = _block_slots.get();
    if (slots != nullptr) slots->task_block.block_token = 0;
  }

  // Returns false if the thread was not parked (idempotent).
  inline bool parkExit(u64& start_ticks, Context& context,
                       u64& park_block_token) {
    if (_block_slots.get() == nullptr) {
      // Only a payload-free park sets FLAG_PARKED without slots; it owns no run.
      u32 prev = __atomic_fetch_and(&_misc_flags, ~FLAG_PARKED, __ATOMIC_ACQ_REL);
      if ((prev & FLAG_PARKED) == 0) return false;
      start_ticks = 0;
      context = {};
      park_block_token = 0;
      return true;
    }
    u64 blocker_unused;
    return blockSlotExit<FLAG_PARKED, &BlockSlots::park>(
        OSThreadState::UNKNOWN, start_ticks, context, blocker_unused,
        park_block_token);
  }

#ifdef UNIT_TEST
  inline bool parkExit(u64& park_block_token) {
    u64 start_ticks = 0;
    Context context{};
    return parkExit(start_ticks, context, park_block_token);
  }
#endif

  // Object.wait owns its interval until MonitorWaited. HotSpot 21 posts that
  // callback before monitor reacquisition (ObjectMonitor::wait()). A nested
  // contention callback must not overwrite an interval that is still open.
  inline bool monitorEnter(u64 start_ticks, const Context& context, u64 blocker,
                           OSThreadState state) {
    return blockSlotEnter<FLAG_MONITOR_BLOCKED, &BlockSlots::monitor>(
        start_ticks, context, blocker, state);
  }

  // Only after a successful monitorEnter(), which allocated the slots.
  inline void setMonitorBlockToken(u64 token) {
    _block_slots.get()->monitor.block_token = token;
  }

  inline u64 monitorBlockToken() const {
    const BlockSlots* slots = _block_slots.get();
    return slots != nullptr ? slots->monitor.block_token : 0;
  }

  inline bool hasBlockSlots() const { return _block_slots.get() != nullptr; }

  inline void clearMonitorBlock() {
    __atomic_fetch_and(&_misc_flags, ~FLAG_MONITOR_BLOCKED, __ATOMIC_ACQ_REL);
    BlockSlots* slots = _block_slots.get();
    if (slots == nullptr) return;
    slots->monitor.block_token = 0;
    slots->monitor.block_state = OSThreadState::UNKNOWN;
  }

  inline bool monitorExit(OSThreadState expected_state, u64& start_ticks,
                          Context& context, u64& blocker,
                          u64& monitor_block_token) {
    return blockSlotExit<FLAG_MONITOR_BLOCKED, &BlockSlots::monitor>(
        expected_state, start_ticks, context, blocker, monitor_block_token);
  }

  Context snapshotContext(size_t numAttrs);

private:
  inline u64 taskBlockSlotField(u64 BlockSlot::*field) const {
    const BlockSlots* slots = _block_slots.get();
    return slots != nullptr ? slots->task_block.*field : 0;
  }

  // FLAG selects the caller's _misc_flags bit and SLOT its payload; UNKNOWN
  // clears any stored state. monitorExit gates clearing by state so nested
  // contention cannot clear Object.wait.
  template <u32 FLAG, BlockSlot BlockSlots::*SLOT>
  inline bool blockSlotEnter(u64 start_ticks, const Context& context,
                             u64 blocker, OSThreadState state) {
    BlockSlots* slots = _block_slots.getOrCreate();
    if (slots == nullptr) return false;
    BlockSlot& slot = slots->*SLOT;
    u32 flags = __atomic_load_n(&_misc_flags, __ATOMIC_ACQUIRE);
    while ((flags & FLAG) == 0) {
      slot.start_ticks = start_ticks;
      slot.context = context;
      slot.blocker = blocker;
      slot.block_token = 0;
      slot.block_state = state;
      if (__atomic_compare_exchange_n(&_misc_flags, &flags, flags | FLAG,
                                      true, __ATOMIC_RELEASE,
                                      __ATOMIC_ACQUIRE)) {
        return true;
      }
    }
    return false;
  }

  template <u32 FLAG, BlockSlot BlockSlots::*SLOT>
  inline bool blockSlotExit(OSThreadState expected_state, u64& start_ticks,
                            Context& context, u64& blocker, u64& block_token) {
    u32 flags = __atomic_load_n(&_misc_flags, __ATOMIC_ACQUIRE);
    if ((flags & FLAG) == 0) return false;
    BlockSlot& slot = _block_slots.get()->*SLOT;
    if (expected_state != OSThreadState::UNKNOWN &&
        slot.block_state != expected_state) {
      return false;
    }
    u32 prev = __atomic_fetch_and(&_misc_flags, ~FLAG, __ATOMIC_ACQ_REL);
    if ((prev & FLAG) == 0) return false;
    start_ticks = slot.start_ticks;
    context = slot.context;
    blocker = slot.blocker;
    block_token = slot.block_token;
    slot.block_token = 0;
    slot.block_state = OSThreadState::UNKNOWN;
    return true;
  }

  // Atomic flag for signal handler reentrancy protection within the same thread
  // Must be atomic because a signal handler can interrupt normal execution mid-instruction,
  // and both contexts may attempt to enter the critical section. Without atomic exchange(),
  // both could see the flag as false and both would think they successfully entered.
  // The atomic exchange() is uninterruptible, ensuring only one context succeeds.
  bool _in_critical_section{false};
};

#endif // THREAD_LOCAL_DATA_H
