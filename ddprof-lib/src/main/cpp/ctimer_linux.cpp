/*
 * Copyright 2023 Andrei Pangin
 * Copyright 2025, 2026, Datadog, Inc.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifdef __linux__

#include "counters.h"
#include "guards.h"
#include "ctimer.h"
#include "signalInflight.h"
#include "signalSafety.h"
#include "debugSupport.h"
#include "libraries.h"
#include "log.h"
#include "nativeMem.h"
#include "profiler.h"
#include "samplerPerf.h"
#include "signalCookie.h"
#include "threadLocalData.inline.h"
#include "threadState.inline.h"
#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#ifndef SIGEV_THREAD_ID
#define SIGEV_THREAD_ID 4
#endif

static inline clockid_t thread_cpu_clock(unsigned int tid) {
  return ((~tid) << 3) | 6; // CPUCLOCK_SCHED | CPUCLOCK_PERTHREAD_MASK
}

long CTimer::_interval;
int CTimer::_max_timers = 0;
int *CTimer::_timers = NULL;
CStack CTimer::_cstack;
bool CTimer::_enabled = false;
int CTimer::_signal;

int CTimer::registerThread(int tid) {
  // Acquire: sizeTimerTable() may publish a table without a freeze.
  int max_timers = __atomic_load_n(&_max_timers, __ATOMIC_ACQUIRE);
  if (tid < 0 || tid >= max_timers) {
    Log::warn("tid[%d] > pid_max[%d]. Restart profiler after changing pid_max",
              tid, max_timers);
    return -1;
  }

  struct sigevent sev;
  // Zero the whole struct first so any padding / future fields the kernel
  // inspects (sigev_notify_function, sigev_notify_attributes on glibc) are
  // not populated from stack garbage.
  memset(&sev, 0, sizeof(sev));
  // Cookie identifying this timer as ddprof-owned. When the signal is delivered
  // the handler checks siginfo->si_value.sival_ptr against SignalCookie::cpu()
  // and drops/forwards any SIGPROF that does not carry it (e.g. from a Go
  // runtime's setitimer(ITIMER_PROF) or a foreign library's raise()).
  sev.sigev_value.sival_ptr = SignalCookie::cpu();
  sev.sigev_signo = _signal;
  sev.sigev_notify = SIGEV_THREAD_ID;
  // glibc/musl layout convention: sigev_notify_thread_id sits immediately
  // after sigev_notify inside the union — the tid is written as the *second*
  // int starting at &sev.sigev_notify, so bytes [sizeof(int), 2*sizeof(int))
  // of that int-pointer must be in-bounds of struct sigevent. Guard against
  // a future libc change by statically asserting that both ints fit.
  static_assert(offsetof(struct sigevent, sigev_notify) + 2 * sizeof(int)
                    <= sizeof(struct sigevent),
                "sigevent layout assumption broken: tid write would overflow");
  ((int *)&sev.sigev_notify)[1] = tid;

  // Use raw syscalls, since libc wrapper allows only predefined clocks
  clockid_t clock = thread_cpu_clock(tid);
  int timer;
  if (syscall(__NR_timer_create, clock, &sev, &timer) < 0) {
    return -1;
  }

  // Kernel timer ID may start with zero, but we use zero as an empty slot
  if (!__sync_bool_compare_and_swap(&_timers[tid], 0, timer + 1)) {
    // Lost race
    syscall(__NR_timer_delete, timer);
    return -1;
  }

  struct itimerspec ts;
  ts.it_interval.tv_sec = (time_t)(_interval / 1000000000);
  ts.it_interval.tv_nsec = _interval % 1000000000;
  ts.it_value = ts.it_interval;
  if (syscall(__NR_timer_settime, timer, 0, &ts, NULL) < 0) {
    // Arming failed after publishing the timer in _timers[tid]. Reclaim the
    // slot only if it still contains this timer; otherwise a concurrent
    // unregisterThread(tid) has already claimed responsibility for cleanup
    // (avoids a double timer_delete).
    int settime_errno = errno;
    char errbuf[64];
    strerror_r(settime_errno, errbuf, sizeof(errbuf));
    Log::warn("timer_settime failed for tid=%d: %s", tid, errbuf);
    errno = settime_errno;
    if (__sync_bool_compare_and_swap(&_timers[tid], timer + 1, 0)) {
      syscall(__NR_timer_delete, timer);
    }
    return -1;
  }
  return 0;
}

void CTimer::unregisterThread(int tid) { deleteTimer(tid); }

void CTimer::sweepTimers() {
  const int max_timers = __atomic_load_n(&_max_timers, __ATOMIC_ACQUIRE);
  for (int tid = 0; tid < max_timers; tid++) {
    deleteTimer(tid);
  }
}

void CTimer::deleteTimer(int tid) {
  if (tid < 0 || tid >= __atomic_load_n(&_max_timers, __ATOMIC_ACQUIRE)) {
    return;
  }
  // Atomic acquire to avoid possible leak when unregistering
  // This was raised by tsan, with registers and unregisters done in separate
  // threads.
  int timer = __atomic_load_n(&_timers[tid], __ATOMIC_ACQUIRE);
  if (timer != 0 && __sync_bool_compare_and_swap(&_timers[tid], timer--, 0)) {
    syscall(__NR_timer_delete, timer);
  }
}

// Sizes the tid-indexed timer table and accounts it under NM_CTIMER. Called
// from sizeTimerTable(), under a Profiler::ThreadTablesFreeze when it replaces
// a table. The size is stored last, with release, so a hook call that sees it
// also sees the table.
//
// On allocation failure the table is left empty (_max_timers == 0), so the tid
// bound checks reject every tid instead of indexing a NULL table, and the next
// start() retries. The table currently held always has _max_timers slots, so
// that is the size released from NM_CTIMER.
bool CTimer::resizeTimers(int max_timers) {
  if (max_timers == _max_timers) {
    return true;
  }
  free(_timers);
  NativeMem::record(NM_CTIMER, -(long long)((size_t)_max_timers * sizeof(int)));
  // Atomic: without a freeze (empty table), exiting threads load it.
  __atomic_store_n(&_max_timers, 0, __ATOMIC_RELEASE);
  _timers = (int *)calloc(max_timers, sizeof(int));
  if (_timers == NULL) {
    return false;
  }
  __atomic_store_n(&_max_timers, max_timers, __ATOMIC_RELEASE);
  NativeMem::record(NM_CTIMER, (long long)((size_t)max_timers * sizeof(int)));
  return true;
}

// A table is kept only when stop() could not drain hook calls, so a late
// registration may have published a timer after its sweep: sweep it again
// under a freeze before reuse. If a hook call is still inside the table after
// the wait budget, start() fails and keeps it (see Profiler::startCpuEngine()).
Error CTimer::sizeTimerTable(int max_timers) {
  if (_timers == NULL) {
    // stop() freed it: hook calls see _max_timers == 0 and touch nothing, so
    // allocating needs no freeze, which a thread-churning app could stall.
    if (!resizeTimers(max_timers)) {
      return Error("Failed to allocate CPU timer table");
    }
    return Error::OK;
  }
  Profiler::ThreadTablesFreeze freeze(Profiler::instance());
  if (!freeze.drained()) {
    return Error("thread hook calls did not drain");
  }
  sweepTimers();
  if (!resizeTimers(max_timers)) {
    return Error("Failed to allocate CPU timer table");
  }
  return Error::OK;
}

Error CTimer::check(Arguments &args) {
  timer_t timer;
  if (timer_create(CLOCK_THREAD_CPUTIME_ID, NULL, &timer) < 0) {
    return Error("Failed to create CPU timer");
  }
  timer_delete(timer);

  return Error::OK;
}

Error CTimer::start(Arguments &args) {
  return startWithTableSize(args, OS::getMaxThreadId());
}

Error CTimer::startWithTableSize(Arguments &args, int max_timers) {
  // Validate the value actually assigned: cpuSamplerInterval() resolves
  // _cpu over _interval over DEFAULT_CPU_INTERVAL, and returns 0 only for a
  // non-CPU event reaching a CPU engine.
  long interval = args.cpuSamplerInterval();
  if (interval <= 0) {
    return Error("interval must be positive");
  }

  _interval = interval;
  _cstack = args._cstack;
  _signal = SIGPROF;

  Error error = sizeTimerTable(max_timers);
  if (error) {
    return error;
  }

  // Prime the origin-check cache from this non-signal context before any
  // SIGPROF can fire — reading the env var lazily from the handler itself
  // would go through a C++ function-local-static guard, which is not
  // async-signal-safe.
  OS::primeSignalOriginCheck();

  OS::installSignalHandler(_signal, signalHandler);

  // The table is sized: open the hook gate before listing threads (see
  // Profiler::openThreadRegistration()).
  Profiler::instance()->openThreadRegistration();

  // Register all existing threads. Individual failures are benign — a thread
  // may exit between listThreads() and registerThread(), and new threads
  // will register themselves on creation. check() already validated that the
  // timer mechanism works on this system.
  ThreadList *thread_list = OS::listThreads();
  while (thread_list->hasNext()) {
    registerThread(thread_list->next());
  }
  delete thread_list;

  replaySkippedUnregistrations();
  return Error::OK;
}

void CTimer::replaySkippedUnregistrations() {
  int count = Profiler::skippedUnregistrationCount();
  for (int i = 0; i < count; i++) {
    deleteTimer(Profiler::skippedUnregistration(i));
  }
  // Recorded since this start() cleared the record: those exits' timers stay.
  int dropped = Profiler::droppedSkippedUnregistrations();
  if (dropped > 0) {
    Log::warn("CTimer: %d thread exit(s) during start() did not fit the "
              "record; their timers may stay until stop()", dropped);
  }
}

bool CTimer::releaseTimerTable() {
  if (_timers == NULL) {
    return false;
  }
  // Hook calls index the table without a lock; unregistration stays open while
  // idle. Only a drained freeze guarantees none is inside it.
  Profiler::ThreadTablesFreeze freeze(Profiler::instance());
  if (!freeze.drained()) {
    Log::warn("CTimer: thread hook calls did not drain; keeping the timer table");
    return false;
  }
  freeTimerTable();
  return true;
}

void CTimer::freeTimerTable() {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  if (_timers == NULL) {
    return;
  }
  // Sweep here, after the drain, not before the freeze: a registration that
  // outlived stop()'s registration drain may have published its timer after
  // an earlier sweep, and freeing the table would lose that timer's id.
  sweepTimers();
  const size_t bytes = static_cast<size_t>(_max_timers) * sizeof(int);
  // Unpublish the size before the free, as resizeTimers() does.
  __atomic_store_n(&_max_timers, 0, __ATOMIC_RELEASE);
  free(_timers);
  _timers = NULL;
  NativeMem::record(NM_CTIMER, -static_cast<long long>(bytes));
}

void CTimer::releaseThreads() {
  // A table here is one stop() kept; with another engine in the slot, no
  // start() sweeps it, so a late timer would stay armed.
  freeTimerTable();
}

void CTimer::stop() {
  // Deletes every timer and gives the table back. Exits recorded during its
  // freeze need no replay (their timers are gone), and the next start() clears
  // the record.
  if (!releaseTimerTable()) {
    // No table, or hook calls still inside it: keep it and delete the timers
    // without a freeze. A timer a stuck registration publishes later stays in
    // the kept table; the next start() sweeps it under a freeze.
    sweepTimers();
  }
  // Note: SignalInflight::drain() is called by Profiler::stop() after
  // disableEngines(); see signalInflight.h.
}

Error CTimerJvmti::check(Arguments &args) {
  if (!VM::canRequestStackTrace()) {
    return Error("HotSpot RequestStackTrace JVMTI extension not available");
  }
  return CTimer::check(args);
}

Error CTimerJvmti::start(Arguments &args) {
  if (!VM::canRequestStackTrace()) {
    return Error("HotSpot RequestStackTrace JVMTI extension not available");
  }
  Error result = CTimer::start(args);
  if (result) return result;
  // Override the signal handler installed by CTimer::start with our own,
  // which delegates stack walking to the HotSpot JFR extension.
  OS::installSignalHandler(_signal, CTimerJvmti::signalHandler);
  return Error::OK;
}

void CTimerJvmti::signalHandler(int signo, siginfo_t *siginfo, void *ucontext) {
  ErrnoPreserver errno_preserver;
  if (!OS::shouldProcessSignal(siginfo, SI_TIMER, SignalCookie::cpu())) {
    Counters::increment(CTIMER_SIGNAL_FOREIGN);
    OS::forwardForeignSignal(signo, siginfo, ucontext);
    return;
  }
  Counters::increment(CTIMER_SIGNAL_OWN);

  // See the note on probe placement in CTimer::signalHandler below.
  SAMPLER_PERF_PROBE(SP_CPU);

  SIGNAL_HANDLER_GUARD_OR_DROP();
  InflightGuard inflight;
  ProfiledThread *current = SIGNAL_HANDLER_CURRENT_THREAD();
  assert(current != nullptr);
  assert(!current->isDeepCrashHandler());

  CriticalSection cs(current);
  if (!cs.entered()) {
    return;
  }
  if (!__atomic_load_n(&_enabled, __ATOMIC_ACQUIRE)) {
    Counters::increment(DDIAG_DISABLED);
    return;
  }

  if (tickInitWindowIfNeeded(current)) {
    return;
  }

  current->noteCPUSample(Profiler::instance()->recordingEpoch());

  {
    int tid = current->tid();
    SighandlerTidScope sighandler_tid(tid);
    Counters::increment(DDIAG_H_START);
    ExecutionEvent event;
    event._execution_mode = getThreadExecutionMode();
    // Opted into JVMTI delegation; drop the sample if the JVM rejects the
    // request (WRONG_PHASE if JFR is not recording, NOT_AVAILABLE if
    // jdk.StackTraceRequest is disabled). recordSampleDelegated() bumps the
    // failure counters; there is no fallback to ASGCT in this engine.
    Profiler::instance()->recordSampleDelegated(ucontext, _interval, tid,
                                                 BCI_CPU, &event);
  }
}

void CTimer::signalHandler(int signo, siginfo_t *siginfo, void *ucontext) {
  ErrnoPreserver errno_preserver;

  // Reject signals that did not originate from our timer_create timers.
  // This guards against Go's process-wide setitimer(ITIMER_PROF) and other
  // foreign SIGPROF sources that would otherwise drive our handler onto
  // threads we never registered — see doc/plans/SignalOriginValidation.md.
  if (!OS::shouldProcessSignal(siginfo, SI_TIMER, SignalCookie::cpu())) {
    Counters::increment(CTIMER_SIGNAL_FOREIGN);
    OS::forwardForeignSignal(signo, siginfo, ucontext);
    return;
  }
  Counters::increment(CTIMER_SIGNAL_OWN);

  // Declared past the origin check so a foreign SIGPROF -- and the foreign
  // handler OS::forwardForeignSignal() runs for it above -- is never timed as
  // our work. Everything of ours below, including the bail-outs, is measured.
  SAMPLER_PERF_PROBE(SP_CPU);

  SIGNAL_HANDLER_GUARD_OR_DROP();
  InflightGuard inflight;
  ProfiledThread* current = SIGNAL_HANDLER_CURRENT_THREAD();
  assert(current != nullptr);

  // Atomically try to enter critical section - prevents all reentrancy races
  CriticalSection cs(current);
  if (!cs.entered()) {
    Counters::increment(DDIAG_CS_FAIL);
    return;  // Another critical section is active, defer profiling
  }
  // we want to ensure memory order because of the possibility the instance gets
  // cleared
  if (!__atomic_load_n(&_enabled, __ATOMIC_ACQUIRE)) {
    return;
  }
  assert(!current->isDeepCrashHandler());
  if (tickInitWindowIfNeeded(current)) {
    return;
  }
  current->noteCPUSample(Profiler::instance()->recordingEpoch());

  {
    int tid = current->tid();
    SighandlerTidScope sighandler_tid(tid);
    ExecutionEvent event;
    event._execution_mode = getThreadExecutionMode();
    Profiler::instance()->recordSample(ucontext, _interval, tid, BCI_CPU, 0,
                                       &event);
  }
}

#endif // __linux__
