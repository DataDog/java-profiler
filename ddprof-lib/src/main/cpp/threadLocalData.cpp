/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "faultInjection.h"
#include "threadExitRegistry.h"
#include "threadLocalData.inline.h"
#include "threadLocalDataPool.h"
#include "context_api.h"
#include "counters.h"
#include "guards.h"
#include "otel_context.h"
#include "os.h"
#include "profiler.h"
#include "signalSafety.h"
#include <cassert>
#include <cstring>
#include <new>
#include <time.h>


// Namespace-scope static: the ctor (pthread_key_create) runs during library
// load — single-threaded, before profiling signals or the pthread_create
// interceptor are armed. So current()/isThreadKeyValid() may read _key without
// synchronization: the ctor's write happens-before any later thread/signal that
// reads it.
ThreadLocal<ProfiledThread*, nullptr, ProfiledThread::freeValue>  ProfiledThread::_current_thread;

#ifdef UNIT_TEST
void (*ProfiledThread::forTidTestHook)() = nullptr;
bool ProfiledThread::failBlockSlotsAllocationForTest = false;
#endif

ProfiledThread::BlockSlots* ProfiledThread::BlockSlotsOwner::getOrCreate() {
  if (_slots != nullptr) return _slots;
  DEBUG_ASSERT_NOT_IN_SIGNAL();
#ifdef UNIT_TEST
  BlockSlots* slots = failBlockSlotsAllocationForTest ? nullptr : new (std::nothrow) BlockSlots();
#else
  BlockSlots* slots = new (std::nothrow) BlockSlots();
#endif
  if (slots == nullptr) {
    Counters::increment(TASK_BLOCK_STATE_ALLOC_FAILED);
    return nullptr;
  }
  NativeMem::record(NM_THREAD_LOCAL, static_cast<long long>(sizeof(BlockSlots)));
  _slots = slots;
  return _slots;
}

// Reached from unclaimAndReset() and ~ProfiledThread(), both outside signal
// handlers: thread teardown after blockProfilingForExit(), or a primed-slot
// release with profiling signals blocked.
void ProfiledThread::BlockSlotsOwner::reset() {
  if (_slots == nullptr) return;
  delete _slots;
  _slots = nullptr;
  NativeMem::record(NM_THREAD_LOCAL, -static_cast<long long>(sizeof(BlockSlots)));
}

bool ProfiledThread::supportPriming() {
  // Key must be valid
  assert(_current_thread.isKeyValid());
  if (OS::isMusl()) {
    return true;
  }
#ifdef __GLIBC__
  bool rc = _current_thread.key() < PTHREAD_KEY_2NDLEVEL_SIZE;
  return INJECT_FAULT_BOOL_HIGH(rc);
#else
  // Neither musl nor glibc (e.g. macOS libpthread): PTHREAD_KEY_2NDLEVEL_SIZE
  // is a glibc NPTL implementation detail (see threadLocalData.h) that doesn't
  // describe this libc's pthread_key_t allocation scheme. Fail safe by
  // disabling signal-handler TLS priming rather than assuming glibc-compatible
  // pthread_setspecific behavior.
  return false;
#endif
}

ProfiledThread* ProfiledThread::initCurrentThread() {
  if (!isThreadKeyValid()) {
    return nullptr;
  }
  ProfiledThread* tls = _current_thread.get();
  if (tls == nullptr) {
    int tid = OS::threadId();
    tls = ProfiledThread::forTid(tid);
    // forTid()'s `new` can recurse into a malloc hook (e.g. nativemem
    // profiling) that calls acquireCurrent() before we get here. Seeing TLS
    // still unset, it claims a ThreadLocalDataPool slot and publishes it to
    // TLS. Release that slot instead of silently clobbering it below, or it
    // stays claimed forever and the pool leaks one slot per occurrence.
    //
    // Not a signal race: initCurrentThread() is documented above as callable
    // only with profiling signals already blocked on this thread (the
    // SignalBlocker in initCurrentThreadSignalSafe(), or an explicit one at
    // the call site otherwise -- see e.g. libraryPatcher_linux.cpp's
    // init_tls_and_register()). So no signal handler can run -- and
    // therefore none can observe or act on the primed slot -- between the
    // claim above and the release below.
    ProfiledThread* primed = _current_thread.get();
    if (primed != nullptr) {
      ThreadLocalDataPool::release(primed);
    }
    _current_thread.set(tls);
    ThreadExitRegistry::clearCurrent();
  }
  return tls;
}

ProfiledThread* ProfiledThread::initCurrentThreadSignalSafe() {
  if (!isThreadKeyValid()) {
    return nullptr;
  }

  ProfiledThread* cur = current();
  if (cur == nullptr) {
    SignalBlocker blocker;
    return initCurrentThread();
  } else {
    return cur;
  }
}

#ifdef UNIT_TEST
void (*ProfiledThread::beforeFreeValueForTest)() = nullptr;
#endif

void ProfiledThread::freeValue(void* value) {
  // Block before the fallback exit mark (mirrors Profiler::onThreadEnd) so no
  // sampler can fault on the marked identity; it also keeps a signal from
  // re-allocating a ProfiledThread that could never be released.
  blockProfilingForExit();
#ifdef UNIT_TEST
  if (beforeFreeValueForTest != nullptr) beforeFreeValueForTest();
#endif
  ThreadExitRegistry::markCurrent();

  // otel_thread_ctx_v1 (a genuine thread_local, not the custom ThreadLocal
  // above) is nulled by ThreadLocalDataPool::release() below -- via
  // unclaimAndReset() on the pool-reuse path, or via ~ProfiledThread() on the
  // delete path it falls back to -- rather than here, so the invariant holds
  // for every teardown route (including deleteForTest()) and not just this
  // call site.
  ProfiledThread* pt = reinterpret_cast<ProfiledThread*>(value);
  // ThreadEnd is disabled between recordings; retire identity before pool reuse.
  // Tail flushes try the writer stripe without waiting; failed writes retain
  // the registry slot until a locked drain can finish teardown.
  Profiler::instance()->threadFilter()->retireThreadByTid(pt->tid());
  if (!ThreadLocalDataPool::release(pt)) {
    // Sole deletion site for a ProfiledThread (invoked by the ThreadLocal
    // destructor callback), so the THREAD_LOCAL decrement belongs here. Record
    // after the delete, consistent with the other decrement sites.
    delete pt;
    NativeMem::record(NM_THREAD_LOCAL, -(long long)sizeof(ProfiledThread));
  }
}

void ProfiledThread::release() {
  _current_thread.clear();
}

#ifdef UNIT_TEST
ProfiledThread* ProfiledThread::clearCurrentThreadTLS() {
    assert(isThreadKeyValid() && "Should not reach here - profiling should have been disabled");
    ProfiledThread* pt = _current_thread.get();
    _current_thread.set(nullptr);
    return pt;
}

void ProfiledThread::deleteForTest(ProfiledThread* pt) {
  if (!ThreadLocalDataPool::release(pt)) {
    delete pt;
    NativeMem::record(NM_THREAD_LOCAL, -(long long)sizeof(ProfiledThread));
  }
}
#endif

int ProfiledThread::currentTid() {
  ProfiledThread *tls = current();
  if (tls != NULL) {
    return tls->tid();
  }
  return OS::threadId();
}

Context ProfiledThread::snapshotContext(size_t numAttrs) {
  Context ctx = {};
  u64 span_id = 0, root_span_id = 0;
  if (ContextApi::get(span_id, root_span_id)) {
    ctx.spanId = span_id;
    ctx.rootSpanId = root_span_id;
    size_t count = numAttrs < DD_TAGS_CAPACITY ? numAttrs : DD_TAGS_CAPACITY;
    for (size_t i = 0; i < count; i++) {
      ctx.setTag(i, _otel_tag_encodings[i]);
    }
  }
  return ctx;
}

void ProfiledThread::unclaimAndReset() {
  _unwinding_Java = false;
  _jmp_buf = nullptr;
  _pc = 0;
  _sp = 0;
  _span_id = 0;
  _wall_task_id = 0;
  _crash_depth = 0;
  _tid = 0;
  _cpu_epoch = 0;
  _wall_epoch = 0;
  _call_trace_id = 0;
  _recording_epoch = 0;
  _block_slots.reset();
  _block_recording_epoch = 0;
#if defined(DEBUG) || defined(UNIT_TEST)
  _task_block_diagnostic_origin = {};
#endif
  _filter_slot_id = -1;
  _logical_context_window_state.store(0, std::memory_order_release);
  _init_window = 0;
  _signal_depth = 0;
  _in_critical_section = false;
  _in_cpa_wait_admission = false;

  _otel_ctx_initialized = false;
  _otel_ctx_record = {};
  _otel_local_root_span_id = 0;
  for (int index = 0; index < DD_TAGS_CAPACITY; index++) {
    _otel_tag_encodings[index] = 0;
  }
  // The slot is decremented here, not left for a later chunk-epoch sweep: a pooled
  // instance is reused by another thread, which must start uncounted and outside any wait.
  ActiveRootTable::reset(_active_root);
  setCpaTaskId(0);

  // otel_thread_ctx_v1 is a genuine thread_local pointer (not the custom
  // ThreadLocal in this file) that external OTel profilers dereference
  // directly via its exported address (see otel_context.h). It points into
  // this instance's _otel_ctx_record, which the FLAG_CLAIMED release store
  // below makes eligible for another thread to claim and overwrite. Null it
  // first -- while still running on this (dying) thread -- so a racing
  // external reader observes "no context" instead of dereferencing memory
  // that now belongs to a different thread. This is always the current
  // thread's own ProfiledThread: unclaimAndReset() is only reached via
  // ThreadLocalDataPool::unclaim(), called from freeValue() (the pthread-key
  // destructor, run on the dying thread) or deleteForTest() (which mirrors
  // that same call).
  __atomic_store_n(&otel_thread_ctx_v1, nullptr, __ATOMIC_SEQ_CST);

  DEBUG_ONLY(_unwind_failures.reset();)
  FAULT_INJECTION_ONLY(_fi_rng = 0;)

  __atomic_store_n(&_misc_flags, 0, __ATOMIC_RELEASE);
}
