<!-- Copyright 2026, Datadog, Inc. -->

# Profiling Engines

## Overview

An *engine* turns some source of events (a CPU timer, a wall-clock tick, a
JVMTI allocation callback, an intercepted `malloc`) into calls to the
`Profiler::record*()` family, which walk or look up the stack and write JFR.
Engines live in `ddprof-lib/src/main/cpp/` and, with two exceptions noted
below, derive from `Engine` (`engine.{h,cpp}`).

This document covers the CPU engines, the wall-clock engines, allocation
sampling (`ObjectSampler`), native `malloc` sampling (`MallocTracer`), the
live-heap tracker (`LivenessTracker`), and the profiler's own memory
accounting (`NativeMem`). `NativeSocketSampler` is also started by
`Profiler::start()`, but it is out of scope here.

File references use `file:line` against the tree this document was written
from. Line numbers drift over time; the function names are the stable anchor.

## The `Engine` Interface

`Engine` (`engine.h:22`) is a plain virtual base with no-op defaults
(`engine.cpp`):

| Method | Default | Purpose |
|--------|---------|---------|
| `name()` | `"None"` | CPU and wall engine names are written to JFR (`flightRecorder.cpp:1065`, `1536-1538`) |
| `check(args)` | `Error::OK` | Probe whether the engine can run, without starting it |
| `start(args)` / `stop()` | no-op | Arm / disarm the event source |
| `interval()` | `0` | Sampling period reported to JFR |
| `registerThread(tid)` / `unregisterThread(tid)` | `-1` / no-op | Per-thread setup for engines that need it |
| `enableEvents(bool)` | no-op | Flip the engine's `_enabled` gate that signal handlers check |

`Engine::updateCounter()` (`engine.h:24`) is a protected CAS helper. Nothing in `src/main/cpp` calls it.

### `cpuEngine.h` is dead code

`cpuEngine.h` declares a `CpuEngine : Engine` base "for CPU sampling engines:
PerfEvents, CTimer, ITimer" (`cpuEngine.h:14`). No translation unit includes
the header and no `CpuEngine::` member is defined anywhere. `PerfEvents`,
`CTimer`, `ITimer`, and `ITimerJvmti` derive **directly** from `Engine`
(`perfEvents.h:32`, `ctimer.h:27`, `itimer.h:23`, `itimer.h:54`).
`CTimerJvmti` derives from `CTimer` (`ctimer.h:72`).

### Engine slots in `Profiler`

The top of `profiler.cpp` declares each engine as a file-static singleton:
`noop_engine` (a bare `Engine`, used when a mode is off), `malloc_tracer`,
`perf_events`, `wall_asgct_engine`, `wall_jvmti_engine`, `j9_engine`,
`itimer`, `itimer_jvmti`, `ctimer`, and `ctimer_jvmti`. `ObjectSampler` is a
separate singleton (`ObjectSampler::instance()`,
`objectSampler.cpp:22`). The profiler holds three engine slots:

| Slot | Chosen by | Notes |
|------|-----------|-------|
| `_cpu_engine` | `selectCpuEngine()` | Receives `registerThread`/`unregisterThread` and `enableEvents` |
| `_wall_engine` | `selectWallEngine()` | Receives `unregisterThread` and `enableEvents`, not `registerThread`: the registration gate admits only the CPU engine (see Thread registration) |
| `_alloc_engine` | `selectAllocEngine()` | `ObjectSampler` if `VM::canSampleObjects()`, else `noop_engine` |

`MallocTracer` has no slot. `Profiler::start()`/`stop()` call `malloc_tracer`
directly. `LivenessTracker` and `NativeMem` are not `Engine`s.

## Lifecycle

```
Profiler::start()
  _engines_ready cleared                       registration closed until the CPU engine
                                               starts; unregistration stays open
  selectCpuEngine / selectWallEngine           engine pointers stored with release
  replaceCpuEngine()                           on an engine change, the previous engine
                                               releases its threads under
                                               ThreadTablesFreeze; timeout -> retryable error
  _jfr.start()
  SamplerPerf::primeClock()                    before any handler can fire
  Profiler::startCpuEngine()    (EM_CPU)       failure -> warning, continue
    _cpu_engine->start()
      CTimer:            ThreadTablesFreeze whenever stop() kept a table;
                         on a wait timeout (1 s) it fails and keeps its
                         table (a stuck registration call: see `stop()`)
      PerfEvents:        replaces its table without the freeze (PROF-16359);
                         allocation failure -> error, engine stays off
      CTimer/PerfEvents: openThreadRegistration() after sizing, before listing threads
    on failure: closeThreadRegistration(); timeout -> ERROR only if the engine
                keeps its table across stop() (PerfEvents), and start() undoes
                its setup and fails
    on success: openThreadRegistration()       no-op for CTimer/PerfEvents
  _wall_engine->enableEvents(true)             BEFORE start(): see below
  _wall_engine->start()         (EM_WALL)
  _alloc_engine = selectAllocEngine(); start() (EM_ALLOC)
  malloc_tracer.start()         (EM_NATIVEMEM) fatal only if nativemem is the sole mode
  NativeSocketSampler::start()  (EM_NATIVESOCKET)
  if anything activated:
    switchThreadEvents(JVMTI_ENABLE)
    Profiler::enableCpuEngine()                LAST, only if EM_CPU activated
```

- The wall engine is enabled before its thread starts because
  `timerLoopCommon()` checks `_enabled` once on entry and returns if it is
  false (the EM_WALL branch of `Profiler::start()`).
- The CPU engine is enabled last (`Profiler::enableCpuEngine()`). CPU handlers check
  `_enabled` on every signal, so nothing is lost by enabling late. It is not
  enabled when its own `start()` failed, even if another mode activated, so fds
  or timers left armed by an earlier recording cannot emit CPU samples.
- A failing CPU, wall, or alloc `start()` is logged and the remaining modes
  still start. Start fails only if no mode activated.

`Profiler::stop()` runs in reverse:

1. `disableEngines()` calls `enableEvents(false)` on the CPU and wall engines
   only.
2. `SignalInflight::drain()` waits until every handler that already passed its
   `_enabled` check has left. If the drain times out, `stop()` returns an error
   and tears nothing down.
3. `closeThreadRegistration()` clears `_engines_ready` and waits until no
   registration call that passed the check is still inside an engine.
   No `registerThread()` call (pthread hook or JVMTI `ThreadStart`) can then arm
   a timer or open an fd after the engines stop, or still be using a table when
   the next `start()` resizes it. The wait is bounded (1 s). On timeout `stop()`
   logs an error, still completes every step below, and returns an error. The
   state is `IDLE`, unless the CPU engine keeps its table across `stop()`
   (`Engine::keepsThreadStateAcrossStop()`, PerfEvents): then it is `ERROR`,
   because a later `start()` would replace that table, and `ERROR` rejects it.
   For CTimer the next table replacement freezes and waits for the stuck call,
   so it fails retryably while the call is in flight. The cost: if the stuck
   call is inside `CTimer::registerThread()` and finishes after `CTimer::stop()`,
   its timer stays armed until the process exits; its `SIGPROF` is dropped by
   the disabled handler.
   Unregistration is not closed here: JVMTI `ThreadEnd` and native thread exits
   may still reach `unregisterThread()` while the engines stop. `CTimer::stop()`
   and `CTimer::unregisterThread()` each release a slot with a per-slot CAS and
   neither frees the table; `PerfEvents::stop()` is a no-op and keeps its fds,
   which only `unregisterThread()` closes; the wall engines and `ITimer` have
   no `unregisterThread()`. Only a CPU engine's `start()` replaces its table:
   `CTimer` under `ThreadTablesFreeze`, `PerfEvents` without it (PROF-16359).
4. Then, in order: allocation, reference-chain teardown, native malloc, the
   socket sampler, wall-clock and CPU teardown. Engine stops use `_activated_mask`,
   not the requested mask: a mixed-success start must not stop an engine that failed.

Output quarantine does not skip engine teardown. After teardown, stop latches
`ERROR` and retains the recording, dictionary roots and uncommitted wall tails,
but closes the intern gate. A new start or resume cannot reuse this state. A failed
start whose rollback cannot deliver the recording ends the same way and returns that error.

Stop deactivates the thread-registry recording projection after engine teardown.
`rollBackStart()` also deactivates it on each post-JFR start failure, including a
CPU registration-drain failure; its existing signal-drain preconditions still apply.

`Profiler::check()` runs the same selection and calls each engine's `check()`
without starting anything. It runs only while the profiler is `IDLE`
(`checkState()` rejects a `RUNNING` profiler) and selects into locals, so it
never replaces the engine slots that thread exits still route to.

### Recording-scoped state

State that outlives `Profiler::stop()` (caches, frontier/tracking tables, cached
class-map ids, clocks and deadlines, JNI global refs) must either be cleared in
`stop()`/`start()` or be tagged with a generation and re-validated on use.

Recording-scoped memory is freed at the end of `stop()` by
`Profiler::releaseRecordingMemory()`:
- call-trace storage and the per-stripe frame buffers;
- the `_class_map` and `_string_label_map` storage (`StringDictionary::release()`,
  which keeps the id counter, so an old id cannot alias a new key);
- the `LivenessTracker` state (`LivenessTracker::release()`).

A stop whose JFR output failed or is quarantined skips this release: the retained
recording still owns these roots and uncommitted wall tails, and `start()` refuses to
run while it is owned. A failed start whose rollback leaves the recording owned also
keeps them.

Malloc hooks are restored as well. What an idle profiler holds afterwards is listed in
[ProfilerMemoryRequirements](../reference/ProfilerMemoryRequirements.md#idle-profiler-after-stop).

Late writers. Anything that can still reach the freed state after `stop()` (an
allocation callback, a malloc or socket hook already past its GOT load, a tracer
thread) must find it null or zero-capacity under the same lock it writes under. It must
decide ownership of what it inserted while holding that lock, never by re-reading
shared state after unlocking.

Dictionaries:
- `_context_value_map` is deliberately kept across `stop()`: threads cache its
  encodings in their `ProfiledThread` sidecar.
- `Profiler::start()` clears the dictionaries only on a reset start (`ACTION_START` or
  the first start). `ACTION_RESUME` keeps their ids.
- A released or cleared dictionary bumps its `generation()`, so state that caches ids
  must re-validate against it (`LivenessTracker`, `ReferenceChainTracker`).
- If the `RefCountGuard` drain times out, `clearAll()`/`release()` leave the dictionary
  unchanged; see [StringDictionary.md](StringDictionary.md#release-protocol).

Events queued since the last `dump()` must be written before `stop()` discards them.

### Thread registration

Per-thread engines (`CTimer`, `PerfEvents`) learn about threads in three ways:

1. **JVMTI** `ThreadStart`/`ThreadEnd` reach `Profiler::onThreadStart()`/
   `onThreadEnd()`, which call `Profiler::registerThread()`/
   `unregisterThread()`, so they share the gates described in item 2.
   `onThreadEnd()` blocks profiling signals (`blockProfilingForExit()`) before
   publishing the exit-registry mark, so the filter update, name update, engine
   unregistration and TLS release all run under that block.
2. **Native threads**: on Linux, `LibraryPatcher`'s `pthread_create` GOT hook
   wraps the start routine (`start_routine_wrapper()`) and calls
   `Profiler::registerThread()`. On exit, `unregister_and_release()` calls
   `Profiler::unregisterThread()`. The hook is **persistent**:
   `Profiler::init()` (or the first `start()`) calls
   `LibraryPatcher::initialize_persistent()`, which arms the patcher; the first
   `start()`'s `updateSymbols()` installs the hook, and it is never unpatched, so it
   also runs between recordings. A refresh re-checks
   already patched libraries (one reloaded at the same base needs its fresh GOT
   re-hooked) only when glibc's process-wide counters show one may have
   happened: an unload (`dlpi_subs`) since the last full pass, or a load
   (`dlpi_adds`) since then while any unload has ever happened (the unload of a
   reload can fall in an earlier pass than its load). Otherwise only unpatched
   libraries enter the identity-checking walk.
   - The first patch and a re-check hook a slot only if it holds one of the
     loader's bindings, captured by `initialize_persistent()`:
     `dlsym(RTLD_DEFAULT)` (a preloaded interposer included) or the library's
     own lazy-binding stub. Only when that address lies in the main executable (a
     non-PIE executable that takes `&pthread_create`) is a second binding
     accepted: the one that PLT calls bind to. It starts as `dlsym(RTLD_NEXT)`.
     That lookup skips a preloaded interposer, but PLT slots still bind to it.
     So the first pass that finds the profiler's own PLT slot bound takes that
     slot's value instead (`LibraryPatcher::capture_plt_binding()`). The patcher
     never hooks that slot. glibc binds it lazily, on the profiler's first
     `pthread_create()` call, which can follow the first pass. So `start()` runs
     one more pass after `startRefresher()` while the capture is still awaited.
     An executable that defines its own `pthread_create` is not told apart, and
     is not supported: a library bound past it (`RTLD_DEEPBIND`) would be hooked.
   - Any other value is left alone: another interposer's wrapper, whose threads
     are then not registered, an unresolved weak import, or a GOT the loader has
     not relocated yet.
   - An entry left with such a slot is pending and is visited on every pass until
     a visit hooks it, because the counters move when a library is mapped, not
     when its relocation finishes; a slot that never changes costs that one
     library's walk per pass. A library with no hooked slot is recorded the same
     way, up to `MAX_UNHOOKED_ENTRIES` entries never hooked, unloaded libraries
     included, so they cannot crowd out hooked libraries. Beyond that a library
     takes no entry and is treated as new on each pass.
   - The wrapper passes the routine's return value to `pthread_exit()`, so
     `pthread_join()` still sees it even though the hook outlives every
     recording.
   - The hook runs without `_state_lock`, so both calls are gated:
     - `registerThread()` needs `_engines_ready`, which `CTimer::start()` and
       `PerfEvents::start()` set via `Profiler::openThreadRegistration()` once
       their table is sized and before they list threads, and which
       `Profiler::startCpuEngine()` sets once any CPU engine (including the
       table-less `ITimer`, `ITimerJvmti` and J9 engines) has started. It is
       cleared by `start()`, by `stop()`, by a failed CPU engine start and by
       `ThreadTablesFreeze`, so the gate is open iff the CPU engine started.
       Wall-only, noop and failed-CPU recordings leave it closed. Because the
       gate tracks the CPU engine, it admits only that engine:
       `registerThread()` never calls the wall engine. No wall engine implements
       `registerThread()`; one that ever does needs a gate of its own, because
       opening this one would also admit a CPU engine that failed. Every
       `registerThread()` call raises the registration counter first, then reads
       the gate `seq_cst`; a closed gate makes it return without reaching the
       engine. The counter-before-gate order is what lets a closer tell a stale
       gate read from a call the drain covers, so it must not be reordered.
     - `PerfEvents::start()`'s stale-fd sweep may close the fd of a tid the hook
       registered after the thread list was taken, and such a thread is then not
       sampled for the recording (PROF-16359).
     - `unregisterThread()` needs `_thread_tables_stable`, which is cleared only
       while CTimer replaces or frees its timer table (`ThreadTablesFreeze`):
       `CTimer::sizeTimerTable()` in `start()` whenever `stop()` kept a table
       (to sweep it, and to replace it if `pid_max` changed),
       and `CTimer::releaseTimerTable()` at the end of `CTimer::stop()`. Since
       `stop()` frees the table, a `start()` normally allocates into none, which
       needs no freeze: hook calls see `_max_timers == 0` until the table is
       published, `_max_timers` last with release. So a start does not fail on
       thread churn the freeze could not drain. A table that `stop()` had to keep
       (hook calls did not drain) is swept under the freeze before it is reused
       at an unchanged `pid_max`.
       `PerfEvents::start()` replaces its table without clearing it
       (PROF-16359). An exit that arrives while the gate is closed is recorded
       by `Profiler::recordSkippedUnregistration()`. `CTimer::start()` replays
       the record after it lists threads, which removes the timer the listing
       armed for an exited thread. `PerfEvents::start()` does not replay it, so
       a thread listed after its exit keeps its fd (PROF-16359). The gate
       stays set while idle, because `PerfEvents::stop()` keeps per-thread fds
       open and this call closes the fd of a thread that exits after `stop()`.
       The call skips a `NULL` engine slot: the hook is normally installed by the
       first `start()`, but a refresh after `init()` may install it earlier.
     - `start()` replaces `_cpu_engine`/`_wall_engine` while unregistration is
       open, so it stores the pointers with release and the hook paths load them
       with acquire. An unregistration that reaches the previous engine only
       releases that thread's own slot. `check()` never writes the slots.
3. **`PerfEvents` only**: a `pthread_setspecific` GOT hook on the JVM library
   (`pthread_setspecific_hook()`), installed in `PerfEvents::start()`.

Every `Profiler::registerThread()`/`unregisterThread()` call counts itself in
flight (`HookCallScope`) for as long as it may be inside an engine, on its
gate's own counter (`_register_calls_inflight`, `_unregister_calls_inflight`).
`closeThreadRegistration()` waits, at most 1 s, only for registration calls, so
no `registerThread()` call is inside an engine once `stop()` tears it down.
Unregistration calls are not waited for there: they stay allowed during `stop()`,
and under thread churn their count may not reach zero within the budget although
none is stuck. `ThreadTablesFreeze` closes both gates and waits for both counts,
so no call at all is inside an engine while a table is replaced or a replaced
CPU engine releases its threads. On a freeze timeout the operation fails and
replaces nothing; on a `closeThreadRegistration()` timeout the profiler goes to
`ERROR` only for an engine that keeps its table across `stop()` (see `stop()`
above and `Profiler::startCpuEngine()`). The gate flags and
the counters use `seq_cst` on both sides: either a call sees the gate closed, or
the closer sees the call and waits.

Thread cancellation is disabled for the length of each call, because the engine
calls reach cancellation points (`close()`, `Log::warn()`). Acting on a
cancellation there would unwind through `~HookCallScope()`, which aborts with the
statically linked libgcc, or, on musl, skip it and leave the count raised. The
state is restored by a plain call made after every destructor-bearing scope of the
call, not by a guard. Current glibc acts on a pending asynchronous cancellation as
soon as it is re-enabled, and unwinding out of an implicitly `noexcept` destructor
terminates the process.

Each engine's `start()` also registers every thread that already exists.

### JVMTI callbacks

JVMTI callbacks run on whichever JVM thread triggers the event. That includes
compiler, VM and GC threads that never went through our `pthread_create` hook, so
such a thread has no `ProfiledThread` yet. A callback that touches per-thread state
calls `ProfiledThread::initCurrentThreadSignalSafe()` first (see "ProfiledThread
acquisition" in [ddprof-lib/src/main/cpp/AGENTS.md](../../ddprof-lib/src/main/cpp/AGENTS.md)).

`GarbageCollectionStart`/`GarbageCollectionFinish` run while the VM is stopped. The
JVMTI spec allows no JNI there, and no JVMTI beyond the raw-monitor,
memory-management and environment-local-storage functions. Keep them to lock-free
bookkeeping (epoch counters) and defer the real work to a profiler thread; see
`ReferenceChainTracker::onGCStart()` and
[ReferenceChainsSignalsExplained.md](ReferenceChainsSignalsExplained.md).

A profiler thread that needs JNI attaches with `VM::attachThread()` and calls
`VM::detachThread()` before it exits. Local references created on such a thread are
not freed until it detaches.

## Common Signal-Handler Contract

The CPU and wall-clock signal handlers share one skeleton. Each engine's
deviations are listed in its own section.

```
ErrnoPreserver                       restore errno on exit
origin check (if available)          foreign signal -> forward to the chained handler, return
SAMPLER_PERF_PROBE(SP_CPU|SP_WALL)   optional timing (samplerPerf.h)
SIGNAL_HANDLER_GUARD_OR_DROP()       no ProfiledThread -> SAMPLES_DROPPED_THREAD_LOCAL, return
InflightGuard                        participate in SignalInflight::drain()
CriticalSection cs(current)          re-entrant on this thread -> return
_enabled (acquire)                   disabled -> return
tickInitWindowIfNeeded()             skip samples in the thread-init window (not every engine)
Profiler::recordSample[Delegated]()
```

`SIGNAL_HANDLER_GUARD_OR_DROP` is defined at `guards.h:115`. Inside
`recordSample()`, the handler tries to take one of `CONCURRENCY_LEVEL` (16)
striped spin locks with `tryLock()`, three attempts at most. If all three fail,
the sample is dropped and counted as `ticks_skipped` (`Profiler::recordSample()` and the other
`record*()` methods).
No handler blocks.

The `*Jvmti` variants call `recordSampleDelegated()` instead, which asks
HotSpot's JFR `RequestStackTrace` JVMTI extension to walk the stack
(`ctimer.h:66-71`). These variants require `VM::canRequestStackTrace()`.

## CPU Engines

### Selection

`Profiler::selectCpuEngine()`:

```
cpu not requested and event is NULL/"noop"  -> noop_engine
cpu requested or event == "cpu":
    OpenJ9 without usable ASGCT             -> j9_engine (J9WallClock)
    jvmtistacks:  CTimerJvmti.check() ok    -> ctimer_jvmti
                  else ITimerJvmti.check()  -> itimer_jvmti
                  else warn, fall through
    CTimer.check() ok                       -> ctimer
    else PerfEvents.check() ok              -> perf_events
    else                                    -> itimer
event == "wall"                             -> noop_engine
event == "itimer"                           -> itimer
event == "ctimer"                           -> ctimer
any other event name                        -> perf_events
```

On OpenJ9, `Profiler::start()` warns when the selected engines use ASGCT on a
deadlock-prone J9 build. See the J9 sampler warnings in
[JvmSupportLayer.md](JvmSupportLayer.md#j9).

Because `CTimer` and `PerfEvents` are stubs outside Linux (`ctimer.h:86`,
`perfEvents.h:81`), their `check()` always fails there. With default
arguments, the result is:

| Platform | Default CPU engine | Signal | Timer |
|----------|--------------------|--------|-------|
| Linux | `CTimer` | `SIGPROF` | per-thread `timer_create` on the thread's CPU clock |
| Linux, `timer_create` unavailable | `PerfEvents` | `SIGPROF` | per-thread `perf_event_open` fd |
| macOS / other | `ITimer` | `SIGPROF` | process-wide `setitimer(ITIMER_PROF)` |

The default interval is `DEFAULT_CPU_INTERVAL` (10 ms, `arguments.h:28`),
resolved through `Arguments::cpuSamplerInterval()`.

### `CTimer` (`ctimer_linux.cpp`, Linux only)

- **Mechanism**: `registerThread(tid)` creates one POSIX timer per thread with
  the raw `__NR_timer_create` syscall. The clock is
  `((~tid) << 3) | 6`, the thread's per-thread scheduler CPU clock
  (`thread_cpu_clock()` in `ctimer_linux.cpp`). The raw syscall is used because the libc wrapper
  accepts only predefined clocks. The timer notifies
  with `SIGEV_THREAD_ID` targeting `tid`, carrying
  `sival_ptr = SignalCookie::cpu()` (`CTimer::registerThread()`). It is armed
  periodic with `timer_settime`.
- **Signal**: `SIGPROF` (set in `CTimer::startWithTableSize()`).
- **Origin check**: the handler accepts only `si_code == SI_TIMER` carrying
  the CPU cookie. Anything else is forwarded with `OS::forwardForeignSignal()`
  (`CTimer::signalHandler()`).
- **Per-thread table**: `_timers[tid]` holds `timer_id + 1` (0 means empty),
  sized from `OS::getMaxThreadId()`. Registration and unregistration claim
  slots with CAS, so concurrent register/unregister of one tid deletes the
  timer exactly once (`CTimer::registerThread()`, `unregisterThread()`). A tid
  at or above
  `_max_timers` logs a warning and is not profiled. The table is accounted
  under `NM_CTIMER` at its full allocated size (see Profiler Self-Accounting).
- **`stop()`** takes a `ThreadTablesFreeze` (`releaseTimerTable()`) and, once
  it drains, unregisters every slot and frees the table, so the idle profiler
  holds none of it. The sweep runs inside the freeze because a registration
  that outlived `stop()`'s registration drain may publish its timer late; a
  sweep before the freeze would miss it and the free would lose its id. If
  hook calls do not drain within the wait budget, it keeps the table (logged)
  and sweeps without the freeze; a timer published later stays in the kept
  table for the next `stop()`, and the next `start()` reuses the table. Exits
  recorded during the freeze need no replay, since their timers are gone.
- **`CTimerJvmti`**: runs `CTimer::start()` and then replaces the `SIGPROF`
  handler with one that calls `recordSampleDelegated(ucontext, ...)`
  (`CTimerJvmti::start()`, `CTimerJvmti::signalHandler()`). It has no ASGCT
  fallback.

### `PerfEvents` (`perfEvents_linux.cpp`, Linux only)

- **Mechanism**: one `perf_event_open(attr, tid, -1, -1, 0)` fd per thread.
  `attr.sample_period = _interval`; the event type comes from
  `PerfEventType::forName(args._event)` (`perfEvents_linux.cpp:592-712`).
  The fd is made signal-driven with `F_SETFL O_ASYNC`, `F_SETSIG SIGPROF`,
  and `F_SETOWN_EX` set to the thread (`perfEvents_linux.cpp:704-706`), then
  armed with `PERF_EVENT_IOC_REFRESH 1`.
- **Signal**: `SIGPROF`. There is no cookie check. The handler only ignores
  `si_code <= 0` as an external signal (`perfEvents_linux.cpp:790`).
- **Re-arming**: `REFRESH` is one-shot. `PerfFdRearmGuard`
  (`perfEvents_linux.cpp:770`) re-arms the fd and drains the kernel ring page
  (`resetBuffer()`) on **every** handler exit, including drop paths.
- **Counter**: the sample weight comes from `readCounter()`. That is either a
  `read()` of the fd or, for probes on known functions, a register argument
  (`perfEvents_linux.cpp:734-751`).
- **Thread hook**: `start()` patches the JVM library's `pthread_setspecific`
  import so that HotSpot setting or clearing its thread TLS key registers or
  unregisters the thread (`perfEvents_linux.cpp:171-204`).
- **`stop()` is a no-op**: fds stay open across
  stop/start, and `registerThread()` skips threads that already have an fd.
  After stop, the cleared `_enabled` flag keeps handlers from recording.
- **Memory**: the `_events` array and any 2-page mmap ring pages are accounted
  under `NM_PERF`. The array is counted at its full allocated size, which is
  mostly untouched address space (see Profiler Self-Accounting).
- **Table replacement**: when `pid_max` changed, `start()` releases the old
  table's fds and rings (`releaseThreads()`) and then frees and reallocates
  `_events`. It does not exclude thread unregistration or the signal-path
  readers (`walkKernel()`, `resetBuffer()`) while it does so: a handler that
  already holds a slot pointer can still use the freed table (PROF-16359).
- **Allocation failure**: if the table cannot be allocated, `start()` sets
  `_max_events` back to -1, logs an error and fails before it installs the
  signal handler, the hook or the registration gate, so the engine stays off
  for the recording. `walkKernel()` and `resetBuffer()` skip the missing table:
  fds left armed by an earlier recording keep delivering `SIGPROF`.
- **Engine change**: `releaseThreads()` closes every fd and unmaps every ring.
  `Profiler::replaceCpuEngine()` calls it when `start()` selects another CPU
  engine, because thread exits stop reaching PerfEvents once it leaves the
  slot.
- `CSTACK_LBR` and kernel stacks (`walkKernel`) are available only with this
  engine (`Profiler::start()`, `Profiler::getNativeTrace()`).

### `ITimer` / `ITimerJvmti` (`itimer.cpp`, all platforms)

- **Mechanism**: one process-wide `setitimer(ITIMER_PROF, interval)`, armed by
  both `ITimer::start` and `ITimerJvmti::start`. `registerThread` is not
  overridden, so the kernel chooses which thread receives each `SIGPROF`.
- **Origin check**: none. `setitimer` signals arrive with no `sival` payload,
  so a foreign `SIGPROF` cannot be told apart from the profiler's own. The
  code comments call out this exposure (the NOTE in `ITimer::signalHandler`).
- `ITimer` does **not** run `tickInitWindowIfNeeded()` (see
  `ITimer::signalHandler`). `ITimerJvmti` does.
- **`ITimerJvmti`** passes `nullptr` as the ucontext to
  `recordSampleDelegated()`, because the receiving thread is arbitrary (see
  `ITimerJvmti::signalHandler`). Its `stop()` also resets `SIGPROF` to
  `SIG_IGN` (`ITimerJvmti::stop()`). `ITimer::stop()` only disarms the timer.

### CPU engine comparison

| | CTimer | CTimerJvmti | PerfEvents | ITimer | ITimerJvmti |
|---|---|---|---|---|---|
| Platform | Linux | Linux | Linux | any | any |
| Per-thread timer | yes | yes | yes | no | no |
| Origin check | cookie + `SI_TIMER` | cookie + `SI_TIMER` | `si_code > 0` only | none | none |
| Init-window skip | yes | yes | no | no | yes |
| Stack walk | `recordSample` | JVMTI delegated | `recordSample` | `recordSample` | JVMTI delegated (`ucontext=nullptr`) |
| `stop()` | deletes timers | deletes timers | no-op | disarms timer | disarms timer, `SIG_IGN` |

## Wall-Clock Engines (`wallClock.{h,cpp}`)

Wall-clock sampling does **not** use `ctimer` or `itimer` on any platform. A
dedicated profiler pthread picks threads and signals each one directly.

### Selection

`Profiler::selectWallEngine()`: on OpenJ9, either
`J9WallClock` (JVMTI polling) or `WallClockASGCT`. On HotSpot with
`jvmtistacks` and `VM::canRequestStackTrace()`, `WallClockJvmti`. Otherwise,
`WallClockASGCT`; a requested `JVMTI` sampler that is not available falls back
to ASGCT with a warning.

### `BaseWallClock` timer loop

`BaseWallClock::start()` (`wallClock.cpp`) sets `_interval` (default
`DEFAULT_WALL_INTERVAL`, 50 ms) and `_reservoir_size` (default
`DEFAULT_WALL_THREADS_PER_TICK`, 16; see `arguments.h:29-31`). It then calls
the subclass `initialize()`, which installs the `SIGVTALRM` handler, and
creates the timer thread. `timerLoopCommon()` runs:

```
loop while _running:
  collectThreads(threads)       ThreadFilter::collect() if the filter is on,
                                else OS::listThreads() minus self and the
                                Libraries refresher thread
  account vector-capacity changes in NM_WALLCLOCK
  sample = ReservoirSampler(threads)   at most _reservoir_size threads
  for each: sampleThreads(t)    OS::sendSignalWithCookie(tid, SIGVTALRM,
                                SignalCookie::wallclock())
  update WallClockEpochEvent; emit it on a pool or outcome change, or every >= 1 s
  period = normal(interval, interval/10), clamped to [1, 2*interval-1] ns
  deadline = nextWallClockTick(deadline, period, now); sleep until deadline
```

The loop sleeps until an absolute deadline (`WallClockTimer`), so per-tick work
and wake lateness shorten the next wait instead of lengthening the period. A tick
less than one period late fires at once and keeps the schedule; a tick one full
period late waits one period from now, so at most one extra tick fires at once
and missed opportunities are never replayed in a catch-up burst. Optional fixed-size phase diagnostics are emitted after join; see
[SamplerPerfCounters](../reference/SamplerPerfCounters.md#wall-timer-cadence-and-phase-diagnostics).

Both context-filtered and unfiltered prechecks run **after** uniform reservoir
selection, so timer suppression and registry lookups visit at most the reservoir
size. Suppressed selections consume capacity and count in `numSuccessfulSamples`,
just like signals suppressed by the handler; failed sends do not count. This keeps
`samplePoolSize / numSuccessfulSamples` upscaling consistent with selection
probability. `samplePoolSize` includes all collected candidates, and
`numSuppressedOwnedBlock` reports owned suppression separately. It is the total for
all passes of the epoch. A suppression never closes an epoch. There is no backfill.
Retained blocked units keep each epoch window's start tick and serialize at that
tick. This requires consumers to scale by the sample timestamp's epoch, not flush
time. Mixed-window tails serialize separately; same-window periodic weights can
compact. Closed epoch metadata follows pending segments across dumps; see
[JfrIntegration](JfrIntegration.md#event-encoding).

Deferred publication and periodic matching read the epoch under their acquired
recording stripe. Contention records normally. A weight-1 observation keeps its
serialization timestamp; only a roll-up uses the matching pending window start.

The normal timer holds an epoch mutex during each pass, not during sleep.
After rotating the dictionaries, dump takes that mutex, then all stripes, and settles
the open window before sealing.
Timer exit settles the final window. Signals never access this mutex or timer state.

A changed population closes the preceding window before dispatch. Changed send
results close it with its prior statistics before installing the new counts.
The new counts open the next window. They do not close it in the same pass.
With unchanged population, failures discovered later in a pass can leave
pass-straddling units coalesced under the prior success ratio. For example,
16/16 to 16/14 gives the straddling units about 12.5% attribution error. The writer
cannot split those already-coalesced units retroactively. Stable-window compaction
is retained; epochs are not emitted unconditionally on every timer pass.
`wc_unowned_blocked_tail_recorded` counts successful deferred-segment writes,
not ordinary periodic samples or failed writes.

The timer's TID metadata lookup inspects at most 256 hash buckets per candidate,
including tombstones. Exhaustion increments `wc_precheck_registry_probe_exhausted`
and attempts the ordinary signal; handler-side suppression remains available.

Deep collisions can therefore cause extra signals, not dropped selections.
Identity registration, deduplication and teardown keep full-table lookup semantics.

Omitting `filter` defaults to context filtering (`filter=0`); an explicit empty
`filter=` disables it. With empty `filter=`, an activated, supported wall engine,
and `wallprecheck=true`, thread identities register lazily on their first context,
park, or block hook, not eagerly at ThreadStart. Java/JVMTI owned blocks suppress only after a successful sample; native owners
suppress immediately. Both must remain **outside** context windows.
Context-scoped profiling never suppresses owned blocks. Unfiltered recordings keep
ordinary sampling inside context windows. Stackful ASGCT uses weighted fallback
for other unowned blocked observations. Delegated and `lightweight=true` sampling
keep unit weight: neither publishes a reusable local trace ID for deferred tails.
This bypass affects only unowned fallback, not owned-block decisions.

Registry identity survives recording restarts until thread teardown. A new
unfiltered epoch invalidates suppression state, which the owner resets lazily
on its next hook; an open logical context survives that refresh, and matching
context exits still work while stopped or stale. Context-filtered starts instead
clear membership and eagerly reset all tracker slots. Same-recording context transitions retain unowned deferred tails with their
original fields; see [TLSContext](TLSContext.md#retained-unowned-wall-context).

Timer backing capacity is accounted with allocation deltas and retracted on exit,
not by replacing the shared `NM_WALLCLOCK` gauge. The tracker stores its per-slot
state and context sidecars in 256-slot chunks, indexed like the `ThreadFilter` chunks.
Registry registration allocates the registered slot's block chunk, and its context chunk
while unowned context retention is enabled, under the registry lock. A chunk is
release-published once and kept until tracker destruction. Signal-handler and timer
lookups acquire-load the chunk pointer; an unallocated chunk reads as no state.
Full resets and root walks visit only allocated chunks; each block chunk holds the root
bits of its own slots, so a root never names an unallocated chunk. In-flight owner hooks
can carry slot IDs across `stop()`, so this backing outlives the recording; it is charged
to its own `NM_WALL_BLOCK_TRACKER` category because `NM_WALLCLOCK` reads 0 when idle.
Block-chunk allocation failure leaves suppression inactive for that chunk; a later
registration of a slot in it, or a context-filtered start while it holds a live owner,
retries.
Context boundaries skip clean owned-run writes and retain unowned context and epoch segments
in both filtered and unfiltered stackful ASGCT recordings. Paired TaskBlock runs survive
context crossings so their exits can reject context-ineligible durations.

Thread teardown tries to emit each retained unowned segment before slot reuse.
A contended stripe or failed write keeps the slot retired with its original trace,
context, state and epoch weights. Registry drains retry these bounded retained slots.

Recording stop flushes live and retired tails after signal and TaskBlock drains,
before engine teardown. It holds the sampling-epoch mutex, so the wall timer cannot close
an epoch during the flush. It waits for each exact stripe instead of trying it once.
Full JFR thread tables recover capacity without discarding old thread references or
requiring a dump; retries are bounded by registry and table capacity. Other failures,
such as a retiring thread that has not yet published its TID, get three 1 ms backoffs.
After the retries, stop discards the remaining tails under every stripe, adds their
weight to `wc_unowned_tail_dropped_at_stop`, and continues teardown.

Quarantined output skips capacity recovery and the drop: stop completes producer teardown
and retains uncommitted segments in non-restartable `ERROR`. No stop path synthesizes an
owned TaskBlock duration.

`stop()` clears `_running`, wakes the thread with `pthread_kill(WAKEUP_SIGNAL)`
(`SIGIO`, `os.h`), and joins only a timer thread that was successfully created.

### Signal delivery per platform

| Platform | Sender | Origin check |
|----------|--------|--------------|
| Linux | `rt_tgsigqueueinfo` with `SI_QUEUE` and the cookie in `sival_ptr` (`OS::sendSignalWithCookie`, `os_linux.cpp`) | Accept only `SI_QUEUE` with the wallclock cookie (`wallClock.cpp`) |
| macOS | Raw per-thread signal syscall; no cookie (`os_macos.cpp:304-329`) | `shouldProcessSignal()` always returns true (`os_macos.cpp:339`) |

### Handler

`WallClockASGCT::sharedSignalHandler()` follows the
common skeleton and then:

- Applies the optional `wallprecheck` once-per-run suppression for threads
  with no active trace context (`prepareWallPrecheck()`,
  `wallClock.cpp`). This can suppress a sample, or weight an "unowned
  blocked" sample.
- With `_collapsing`, reuses a cached call-trace ID keyed on PC, SP, and span
  context, which skips the unwind and increments `SKIPPED_WALLCLOCK_UNWINDS`
  (`wallClock.cpp`).
- Sets the thread state from `getOSThreadState()`. When that state is
  `UNKNOWN`, it uses `inSyscall(ucontext)` to choose between `SYSCALL` and
  `RUNNABLE`.
- Calls `recordSample(..., BCI_WALL, ...)`.

`WallClockJvmti` passes the interrupted `ucontext` to `recordSampleDelegated()`.
HotSpot needs that context when the thread has no last-Java-frame anchor.
This engine has no collapsing or cached-stack replay; unowned samples keep unit weight.

### TaskBlock producer contract

`wallprecheck=true` with unfiltered wall tracking enables `datadog.TaskBlock`
events, written at exit and, for still-open intervals, at dumps (non-final dumps capture
at most 64, in rotation; stop captures all). Java park hooks own park intervals. Java generic
hooks own `SLEEPING` and `OBJECT_WAIT`; the public paired API owns `SLEEPING`.
Linux native I/O hooks own physical platform/carrier `IO_WAIT` intervals; see
[NativeIoHooks](NativeIoHooks.md). Native owners suppress wall signals immediately
because the completion hook captures their stack synchronously.

Native JVMTI callbacks own monitor contention. They also own `Object.wait`
unless the Java bridge delegates monitor wait events to Java instrumentation.
This process-wide setting does not disable native contention callbacks.

Each platform thread has one token-qualified blocked-run owner. Nested or
mismatched exits cannot consume it. Virtual-thread hooks and monitor callbacks
are excluded; they cannot clear a platform thread's owner on its carrier.

Entry requires no active span and no context window. Exit requires the same
recording slot and token, no context-window crossing, and at least 1 ms duration.
Rejected eligibility still clears the exiting owner's lifecycle.

Interval payloads live in per-owner block slots. The first enter that holds an
owner registry slot allocates them on the owner thread, outside signal handlers. A park
without an owner registry slot sets only the parked flag; its exit records nothing. If that allocation fails, the enter
is dropped like a rejected admission and increments `task_block_state_alloc_failed`.
See [ProfilerMemoryRequirements](../reference/ProfilerMemoryRequirements.md#9-native-owners-and-retained-context-storage).

The exit captures the workload stack synchronously and writes blocker,
unblocking span, entry context, duration and observed state. `OBJECT_WAIT`
serializes as `WAITING`; monitor contention serializes as `CONTENDED`.

If the thread's recording stripe and its two fallback stripes are all held, the
exit retries them with `spinPause()` for 100 microseconds before dropping the
event as `task_block_record_failed`. It holds no stripe while waiting, so lock
order is unchanged, and it is bounded far below the 200 ms rotation drain.
`task_block_stripe_waited` counts each exit that needed the retry, whether or not
it then recorded. The wait runs inside the exit's `CriticalSection`, so CPU and
wall-clock samples that hit the waiting thread are dropped for its duration.
Signal-handler recording paths still try once and drop.

Stop/start invalidates open owners instead of attributing them to a new recording.

#### Open-interval segments

Each open owned run has a segment in the tracker (`SegmentState`, beside
`BlockState` in the slot's chunk; dump and stop walk only allocated chunks). The
segment starts at the producer's entry tick. A dump reports the elapsed part of
the segment, so a long block contributes to every chunk it spans:

1. Before taking the stripes, `OpenTaskBlockSegments::collect()` selects segments
   of at least 1 ms on live registry slots. It captures their threads' stacks with
   one `GetThreadListStackTraces` call. The jthreads come from `GetAllThreads`,
   matched by native tid.
   A non-final dump captures at most 64 candidates (an unmeasured default; a thread list
   stops the VM once on HotSpot 17, 21 and 25, J9 and Zing unverified). It orders them by
   the later of their last capture and their segment start, oldest first, so a run that
   enters after a capture cannot overtake the captured run. The dump stamps each captured
   run with its ticks and run generation, so a new run reads as never captured. Others keep
   their segment, and `task_block_segments_deferred` adds each dump's deferrals. Stop
   captures all.
2. Under the stripes, `emit()` writes `[start, dump_ticks)` for each candidate
   whose segment is unchanged. The segment must also pass the exit's context-window
   check. JVMTI must report the state that matches the block state: SLEEPING,
   PARKED, IN_OBJECT_WAIT, BLOCKED_ON_MONITOR_ENTER or IN_NATIVE. An abandoned
   paired interval whose thread idles elsewhere is therefore not reported.
   The segment then restarts at `dump_ticks`. A segment under 1 ms is carried to the
   next dump.
3. The exit reports `[segment start, end)` with `continued=false`, the blocker and
   `unblockingSpanId`. The last segment can be under 1 ms; the 1 ms check applies to
   the whole interval. Dump segments carry no blocker, unblocking span or context
   attributes. The entry admits no span. Their stack is the blocked thread's from
   frame 0, while the exit's stack starts at its hook's caller.
4. Stop captures the stacks before disabling TaskBlock. Its final chunk reports
   the open parts up to the tick of that capture and closes every segment, so a later
   exit reports nothing. The cutoff keeps a thread that unblocked during teardown, after
   its exit callback was disabled, from being reported as blocked until the final emit.
   Time from the capture to the final chunk is not reported, also for threads still blocked.

The segment's `control` word packs the run generation, an ADVANCED bit and the
index of the live entry in `start[2]`. Generation 0 means closed. Only the dump or
stop thread advances segments; `_state_lock` serializes those threads. The advancer
writes the next start into the other `start[]` entry and then CASes `control`. A
run ends when its exit or another end path does a `fetch_and` on `control`, which
keeps only the index. The dump CAS and the exit `fetch_and` act on one word, so
each tick goes to exactly one side. The advancer never writes the entry that an
exit or a new run reads. Entry closes `control` before it writes `start[]`, so a
dump that read a stale run fails its CAS. Generations restart only after a
saturated slot's owner exits, so the CAS has no practical ABA. Signal handlers never
read segments.

Dumps observe the same boundary as the exit: a context-window transition, not a span.
Span JNI writes change no membership state, and only the owner thread writes its own
context, so a span activated inside a paired interval is invisible to both. Park, monitor
and native owners run no user code during the interval, so this arises only when a
caller wraps more than the blocking call. The dump segments and the exit then report the
whole interval span-free; `addThread()` inside the interval stops both.

Each tick is reported at most once. An exit that claims its segment and is then
dropped, for example during a dump or stop rotation, loses its remainder as before.
A `continued` chain can therefore lack its closing segment.
A deferred part is reported only if its run stays eligible until a later capture or its
exit. If the thread enters a context window or leaves the blocking call first, that part
is lost, although a dump without the cap would have reported it.

HotSpot sends `MonitorWaited` before monitor reacquisition completes. A native
wait event ends at that callback and excludes the subsequent reacquisition time.
A delegated Java wait ends at the instrumented return from `Object.wait`.

### `J9WallClock` (`j9/j9WallClock.cpp`)

This engine uses no signals. A thread attached to the JVM polls
`J9Support::GetAllStackTracesExtended()` every interval and calls
`recordExternalSample()`. It records `BCI_CPU` for RUNNABLE threads and, when
idle-thread sampling is on, `BCI_WALL` for all threads
(`j9WallClock.cpp:99-148`). The same `j9_engine` object can fill both the CPU
slot and the wall slot. `start()` returns early if the engine is already
running.

## Allocation Sampling (`ObjectSampler`, `objectSampler.{h,cpp}`)

The source tree has no TLAB-specific engine class. Heap allocation sampling is
JVMTI `SampledObjectAlloc`. `BCI_ALLOC_OUTSIDE_TLAB` exists in `vmEntry.h:27`
and is handled in `Profiler::getNativeTrace()` and `hotspot/hotspotSupport.cpp:123`, but no
engine produces it; `ObjectSampler` always records `BCI_ALLOC`.

- **Capability**: `VM::canSampleObjects()` requires
  `can_generate_sampled_object_alloc_events` and, on HotSpot, JDK 11 or later
  (`vmEntry.cpp:492-494`). The callback is registered at
  `vmEntry.cpp:532`.
- **`start()`** (`objectSampler.cpp:185`): `_interval = max(args._memory,
  256 KiB)` (`objectSampler.cpp:167-170`). It starts `LivenessTracker` first,
  then calls `SetHeapSamplingInterval(_interval)`, enables
  `JVMTI_EVENT_SAMPLED_OBJECT_ALLOC`, and sets `_active`.
- **Callback** `SampledObjectAlloc()` → `recordAllocation()`
  (`objectSampler.cpp:51-154`), on the allocating Java thread, outside any
  signal handler:
  1. Resolves the class with `GetClassSignature` and `lookupClass()` (through
     the profiler's intern gate). An unresolvable class drops the sample. At
     callback entry, before any JVMTI call, it reads `Profiler::recordingSession()` and
     `LivenessTracker::tableGeneration()`: disabling the JVMTI event does not
     wait for callbacks already running, so one can resume after a stop/start
     holding a class id from the previous recording.
  2. If allocations or liveness are being recorded, computes
     `weight = 1 / (1 - exp(-size / interval))` and calls
     `recordJVMTISample()`. When only liveness is recorded, the sample is
     deferred (`deferred = !_record_allocations`). Under its stripe lock,
     `recordJVMTISample()` drops the sample if the recording session moved;
     only `releaseRecordingMemory()` bumps it, under `lockAll()`, so the check
     and the emission cannot straddle a stop, and a `dump()` drops nothing.
     `recordJVMTISample()` captures the stack according to `allocstack`: by
     default (HotSpot with `cstack=vm`/`vmx`) with the VM stack walker,
     seeded from the thread's last Java frame
     (`HotspotSupport::walkCurrentJavaStack()`), otherwise, and for virtual
     threads, with JVMTI `GetStackTrace`, which also takes over when the VM
     walk faults, loses frames, or cannot resolve a Java method (counted as
     `alloc_stack_vm_fallback`). A fault returns failure even at the depth limit.
     JVMTI capture probes one extra frame to detect truncation without marking
     an exactly-full, complete stack truncated.
     Untagged raw `Method*` frames also trigger a retry: only jmethodIDs and
     lazy frames carrying class-load tags are safe to retain across chunks.
     Virtual-thread skips have a separate `alloc_stack_virtual_thread` counter;
     detection uses the runtime JNI table, including builds with pre-21 headers.
     Either way the stack is Java-only,
     also with `cstack=vmx`. `GetStackTrace` builds a vframe per
     frame in the calling thread's resource area, which deep stacks grow by
     malloc'd 32 KiB chunks on the allocating application threads; glibc
     keeps that memory resident in those threads' arenas. `allocstack=jvmti`
     forces `GetStackTrace`; `allocstack=verify` cross-checks every VM walk
     against it (`alloc_stack_verified` counts comparisons, including mismatches;
     `alloc_stack_mismatch` counts differing comparisons;
     `alloc_stack_verified_deopt` counts comparisons of walks that found a
     deoptimized frame's saved pc). When JVMTI fills the
     verification window, only that prefix is compared.
     Verification reserves up to 1024 JVMTI frames per stripe beyond its captured
     frames; other modes reserve no verification space. Changing modes resizes
     these buffers even when the configured stack depth stays the same.
  3. Rate control: every `_target_samples_per_window` (100) samples, if more
     than 1 s has passed, one thread wins a CAS and runs a `PidController`
     that adjusts `_interval` within `[configured, INT32_MAX]` and re-applies
     it (`objectSampler.cpp:122-147`, `227-261`). The environment variable
     `DDPROF_TEST_DISABLE_RATE_LIMIT=1` turns this off.
  4. Hands the object to `LivenessTracker::track()` when liveness or GC
     generations are enabled.
- **Thread safety**: `_active` is read relaxed. The rate-control counter and
  timestamp use atomics and CAS. Stack recording takes the same striped
  `tryLock` as the signal paths.
- **`stop()`**: clears `_active`, disables the JVMTI event, and calls
  `LivenessTracker::stop()`.

## Live Heap (`LivenessTracker`, `livenessTracker.{h,cpp}`)

`LivenessTracker` is **not** an `Engine`. It is
driven by `ObjectSampler` and by JVMTI `GarbageCollectionFinish`. This
section covers only its tracking core. Leak-candidate selection and reference
chains are described in
[LiveHeapReferenceChainsImplementation.md](LiveHeapReferenceChainsImplementation.md).

- **Enablement**: `_enabled = gc_generations || record_liveness`. The tracking
  state is **recording-scoped**: `initialize()` sets the table up on the first
  enabled `start()` after a release, reading that recording's interval and
  live-samples ratio, and `release()` frees it when the recording stops (see
  below). Objects allocated before a stop are not reported after the next start,
  and leak-candidate selection warms up again over a few GC cycles. Liveness
  tracking turns itself off (by setting `_table_max_cap = 0`) on HotSpot older
  than 11, when the max heap size is unknown, or when `Class.getName` cannot be
  resolved; that outcome stays cached (`_initialized`) across recordings. The
  table, `_table_size`, `_table_cap` and `_table_max_cap` are published together
  under the exclusive table lock, so a callback left over from the previous
  recording never sees a capacity without its table.
- **Table size**: `min(MAX_TRACKING_TABLE_SIZE (262144), max_heap /
  interval)`. It grows by doubling up to that cap, in the overflow path of `track()`.
  Memory is accounted under `NM_LIVENESS`.
- **`LivenessTracker::track()`** runs from the allocation
  callback:
  1. Admission subsampling (`admitForTracking()`). The weight of rejected
     allocations accumulates in a thread-local `skipped` value, tagged with the
     table generation the callback read. The next admitted object on the thread
     carries that weight only if its generation matches. Otherwise the weight
     is dropped.
  2. `NewWeakGlobalRef(object)`.
  3. `_table_lock.tryLockShared()`. If the lock is not available, the weak ref
     is deleted and the sample is dropped. Under the lock it compares the
     table generation the callback read before resolving the class id
     (`tableGeneration()`, passed by `ObjectSampler::recordAllocation()`)
     with the current one, which `stop()`, `release()` and `initialize()` bump
     under the exclusive lock. A mismatch means the callback straddled a stop: its
     `call_trace_id` may name a trace in call-trace storage that was released,
     so the sample is dropped.
  4. Reserves a slot by CASing `_table_size` against a `_table_cap` snapshot
     taken under the shared lock, fills it, and publishes it with a release
     store to `ready`. Whether the insert succeeded is decided there: once
     inserted, the weak ref belongs to the table (which `release()` may delete
     as soon as the lock is dropped), so it is never re-derived from
     `_table_cap` after unlocking.
  5. When the table is full, runs one forced reap-only `cleanup_table()`, may
     grow the table under the exclusive lock, and retries once.
- **GC hook**: `ForwardedGarbageCollectionFinish()` in `vmEntry.cpp` fans `GarbageCollectionFinish` out to
  `LivenessTracker` and `ReferenceChainTracker`. `onGC()` only bumps
  `_gc_epoch` and records heap-usage samples. The
  work happens later in `cleanup_table()`, which holds the exclusive lock,
  drops entries whose weak ref is cleared, compacts the table, and ages
  survivors. `cleanup_table()` runs from `flush()`, `stop()`, the overflow path
  in `track()`, and `maybeForceCleanup()` (called from the reference-chain
  thread).
- **Output**: `Profiler::dump()` calls `flush()`. The
  flush runs a cleanup and then, under the exclusive lock, emits one
  `BCI_LIVENESS` deferred sample per surviving entry through
  `recordDeferredSample()` in `flush_table()`. When heap-usage
  recording is enabled, it also writes a heap-usage event.
- **Trace retention**: when enabled, `start()` registers a liveness checker
  with `CallTraceStorage`. The checker returns the `call_trace_id` of every
  published entry, so the stacks of live objects survive trace-storage rotation
  within a recording (see [CallTraceStorage.md](CallTraceStorage.md)).
  `release()` clears the checkers, so each recording registers exactly one.
- **`stop()`** first bumps the table generation under the exclusive lock, so an
  allocation callback that straddles the stop is dropped. It then cleans up and
  flushes the table into the final chunk, but
  deliberately leaves GC notifications enabled (`onGC()` ignores them while the
  tracker is released).
- **`release()`** runs from `Profiler::releaseRecordingMemory()`, after the final
  chunk is written and the reference-chain BFS thread is joined. It first unregisters
  its own liveness checker, on every path. When a pool tag is out or an earlier
  clear failed, it then clears the JVMTI tag of every object still carrying a
  leak-pool tag (one
  `GetObjectsWithTags` over the pool; `releaseSearchTags()` clears only search
  tags), then under the exclusive lock deletes every entry's weak ref and the
  population representatives' weak refs, frees the table, and zeroes
  `_table_cap`/`_table_max_cap`/`_enabled`. It then resets the leak-tag pool to
  all free, and resets `_initialized` so the next
  `start()` initializes from scratch. If the clear fails here, a later `start()` or
  `release()` tries it again. If the retry at the next `start()` also fails, that
  recording hands out no leak tags. Allocation and liveness sampling continue.
  Objects can still carry pool tags from an earlier recording, and the
  reference-chain walk can emit chains keyed by those tags. An allocation callback still in flight
  finds no capacity and deletes only its own, never-inserted weak ref. Apart from unregistering
  the checker, it is a no-op when no table was allocated.

## Native Malloc Sampling (`MallocTracer`, `mallocTracer.{h,cpp}`)

The full design is in [NativeMemoryProfiling.md](NativeMemoryProfiling.md).
In summary:

- **Classes**: `MallocHooker` owns GOT patching (`_patched_libs`,
  `_initialized`, the `_entries` table of patched slots; `mallocTracer.h`). `MallocTracer :
  Engine` owns the sampling state (`mallocTracer.h:32`). There is no
  `free_hook` and no `calloc_hook_dummy`. The hooks are `malloc_hook`,
  `calloc_hook`, `realloc_hook`, `posix_memalign_hook`, and
  `aligned_alloc_hook` (`mallocTracer.cpp:38-83`). `free` is not intercepted.
- **Interception**: `MallocHooker::patchLibraries()` rewrites the
  `im_malloc`/`im_realloc`/`im_aligned_alloc` GOT entries of every native
  library. It also rewrites `im_calloc`/`im_posix_memalign` unless the libc
  implements them on top of `malloc`/`aligned_alloc`
  (`detectNestedMalloc()`). Every patched slot is recorded, and `stop()`
  restores them and resets `_patched_libs`, so hooks exist only while a
  recording runs, except in a library the restore walk could not verify. Libraries loaded later are patched by `Libraries::refresh()`
  (`libraries.cpp:90-91`).
- **Signals**: none. Hooks run synchronously on the allocating thread.
- **Sampling**: `maybeRecord()` first calls `shouldSample()`, so an unsampled
  allocation touches no TLS and makes no syscall. A sampled allocation is then
  dropped if the raw thread identity is exit-marked. Otherwise `maybeRecord()`
  acquires the thread's `ProfiledThread` (if there is none, it increments
  `SAMPLES_DROPPED_THREAD_LOCAL`) and enters a `CriticalSection` to block re-entry
  from the profiler's own allocations. Exit-marked and re-entrant samples increment
  `MALLOC_SAMPLES_DROPPED`. `shouldSample()` is a lock-free CAS on a shared
  `_bytes_until_sample`, with
  Poisson-distributed intervals from a shared xoroshiro128+ state.
  `recordMalloc()` records `BCI_NATIVE_MALLOC` through `recordSample(NULL,
  ...)`. A `PidController` retunes `_interval` about once per second.
- **Lifecycle**: `start()` sets `_running` **before** patching, so a
  concurrent `dlopen` also patches the new library (`mallocTracer.cpp:400`).
  `stop()` only clears `_running`; the GOT patches stay in place.
  `MallocTracer` does not override `check()`, so it inherits `Engine::check()`,
  which always returns OK.

## Profiler Self-Accounting (`NativeMem`, `nativeMem.{h,cpp}`)

`nativeMem.{h,cpp}` is **not** a profiling engine and does not observe
application allocations. It tracks the profiler's **own** native memory in 15
categories, defined in `nativeMem.h`: `NM_CALLTRACE`, `NM_DICTIONARY`, ...,
`NM_PERF`, `NM_LIVENESS`, `NM_WALLCLOCK`, `NM_WALL_BLOCK_TRACKER`, `NM_CTIMER`, `NM_MISC`.

- `record(cat, delta)` is a relaxed atomic add plus a lock-free CAS on the
  per-category peak. It is async-signal-safe, which matters because the
  call-trace arena calls it from inside sampling handlers.
- `recordAlloc()` and `recordFreeBefore()` also track allocator overhead and
  are not signal-safe on first use. `setLive()` sets a gauge to an absolute
  value and is not for signal context.
- `sample()` updates a 64-tick moving average and is single-threaded. It is
  called once per chunk: `Recording::finishChunk()` calls
  `updateNativeMemStats()`, which calls `sample()` (`flightRecorder.cpp:1082`,
  `2210`). The totals are
  exported as the `NATIVE_MEM_LIVE_BYTES`, `NATIVE_MEM_AVG_BYTES`, and
  `NATIVE_MEM_MAX_BYTES` counters (`flightRecorder.cpp:2201-2203`).

The engines above feed it: `PerfEvents` reports its tid-indexed event table
(up to `pid_max × sizeof(PerfEvent)` bytes, two cache lines per slot; address
space) and the per-thread ring pages (resident) as `NM_PERF`, `CTimer` reports
its tid-indexed timer table (up to `pid_max × 4` bytes, `pid_max × sizeof(int)`;
address space) as `NM_CTIMER`, `timerLoopCommon()` accounts its candidate-vector capacity under `NM_WALLCLOCK`,
`WallClockBlockTracker` reports its lazy slots and retained-context chunks as
`NM_WALL_BLOCK_TRACKER`, and `LivenessTracker` reports `NM_LIVENESS`; see
[ProfilerMemoryRequirements](../reference/ProfilerMemoryRequirements.md#9-native-owners-and-retained-context-storage).

Unlike the other categories, the two tid-indexed tables are allocated address
space, not resident memory: each is `calloc`ed at `pid_max` slots, but only the
pages holding live tids are ever touched. With a `pid_max` of 4194304 the
`ctimer` gauge reads about 16 MiB and the table part of the `perf` gauge about
512 MiB, while the resident share is usually far lower. Read both as upper
bounds. Only `NM_PERF`'s ring pages are resident. The `ctimer` table exists only
while a CTimer recording runs (`CTimer::stop()` frees it); the `perf` table
outlives `stop()`.

Each category is exported per chunk as
`native_mem_{live,avg,max,chunk_overhead,post_flush_live,post_flush_max}_bytes.<category>`
(`Recording::writeNativeMem()`), with names taken from
`DD_NATIVE_MEM_CATEGORY_TABLE`. The set grows when categories are added, so
consumers should match these counters by prefix rather than hard-code the
category list.

## Counters by Engine

| Engine | Counters incremented in the engine's own file | `SamplerPerf` slot |
|--------|-----------------------------------------------|--------------------|
| CTimer / CTimerJvmti | `CTIMER_SIGNAL_OWN`, `CTIMER_SIGNAL_FOREIGN` | `SP_CPU` |
| PerfEvents, ITimer, ITimerJvmti | none (the guard may increment `SAMPLES_DROPPED_THREAD_LOCAL`) | `SP_CPU` |
| WallClockASGCT / WallClockJvmti | `WALLCLOCK_SIGNAL_OWN`, `WALLCLOCK_SIGNAL_FOREIGN`, `WC_SIGNAL_QUEUE_FULL`, `WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED` (TID lookup helper), `WC_SIGNAL_SUPPRESSED_OWNED_BLOCK`, `WC_UNOWNED_BLOCKED_SUPPRESSED`, `WC_UNOWNED_BLOCKED_RECORDED`, `SKIPPED_WALLCLOCK_UNWINDS` (ASGCT only) | `SP_WALL` |
| J9WallClock | none | `SP_CPU` and `SP_WALL` |
| ObjectSampler | none | `SP_ALLOC` (includes `SP_LIVENESS`) |
| LivenessTracker | `LIVENESS_URGENT_BOOST_ADMITS`, `LIVENESS_URGENT_BOOST_BACKED_OFF` | `SP_LIVENESS` |
| MallocTracer | `SAMPLES_DROPPED_THREAD_LOCAL` | `SP_NATIVEMEM` |

Every engine that records through `Profiler::recordSample()` can also
increment `_failures[-ticks_skipped]` when all three lock attempts fail. The
`SamplerPerf` slots are described in
[SamplerPerfCounters.md](../reference/SamplerPerfCounters.md).
