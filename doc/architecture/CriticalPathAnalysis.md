<!-- Copyright 2026, Datadog, Inc. -->

# Critical Path Analysis (CPA) Support

## Overview

The profiler records two kinds of data for critical-path and causal analysis of
traced requests. Both are off unless the profiler starts with `cpa=true`.

1. **Layer 1, per sample.** `datadog.ExecutionSample` and `datadog.MethodSample`
   carry `activeCount`: the number of threads whose current trace context has the
   same local root span ID as the sampled thread, minus those the tracer reported
   as blocked in a wait ([Waits](#waits)). A consumer weights a sample by
   `1 / max(1, activeCount)`.
2. **Layer 2, per logical task.** A tracer reports logical tasks and the edges
   between them as stackless `datadog.LogicalTask` and `datadog.LogicalEdge`
   events. Samples carry `taskId`, so a consumer joins them to a task through
   `(localRootSpanId, taskId)`.

The profiler does not decide which traces get Layer 2 events. The tracer samples
traces, enforces event budgets and assigns task IDs.

## Enable Flag

`cpa[=BOOL]` (`Arguments::_cpa`) sets `ActiveRootTable::setEnabled()` at the end of
a successful `Profiler::start()`. `Profiler::stop()` clears it. While it is false:

- `ActiveRootTable::transition()` makes no new increments. It still releases a slot
  that a thread already holds, so counts stay exact across stop and restart.
- `recordLogicalTask0`, `recordLogicalEdge0`, `recordLogicalEdgeAt0` and `recordLogicalEdgeByCompleter0` return without writing.
- Sample writers write 0 for `activeCount` and `taskId`.

## ActiveRootTable

`ActiveRootTable` (`activeRootTable.h`) holds 8,192 slots in static storage. Each
slot is one 64-byte `ActiveRootSlot`, so unrelated roots never share a cache line.
The table allocates nothing.

The table is 4-way set-associative. The slots form 2,048 groups of 4. A root can
only use a slot of group `mix(root) % 2048`, and it holds at most one slot there.
Threads on one root therefore always share one count.

Each slot has two atomic 64-bit words:

| Word | Bits | Field | Meaning |
|------|------|-------|---------|
| `word` | 0-15 | owners | Threads counted on the slot's root |
| `word` | 32-63 | fingerprint | High bits of the root's hash; the word is 0 when the slot is free |
| `meta` | 0-15 | aliens | Threads of the group that have no slot (first slot of a group only) |
| `meta` | 63 | lock | Claim lock of the group (first slot of a group only) |

### Transitions

`ProfiledThread` holds an `ActiveRootRef`: the slot it is counted in, its root,
whether it is an alien, and its wait state ([Waits](#waits)). Only the owning thread
changes it, outside signal context.

`ActiveRootTable::transition(ref, newRoot)`:

1. Returns when `newRoot` equals the current root and the thread is counted, as an
   owner or as an alien. It also returns when `newRoot` is 0 or CPA is disabled.
   Child-span activations inside one request therefore cost one compare.
2. Releases the thread's membership. The last owner out writes the slot word 0.
3. Records `newRoot` and, if it is not 0 and CPA is enabled, acquires a slot:
   - The thread joins the group slot that has the root's fingerprint, with one CAS
     and no lock.
   - If no slot has the fingerprint, the thread takes the group lock, joins again,
     and else claims a free slot. Claims run only under the lock, so a root never
     gets two slots.
   - If all 4 slots belong to other roots, or the root's owners are at 65,535, the
     thread becomes an alien of the group (`cpa_root_slot_contended`).
   - If the group alien count is at 65,535, the thread stays uncounted
     (`cpa_root_untracked`). It tries again on its next activation, so the counter
     counts attempts, not threads.

Joins and releases never take the lock. The lock holder runs a few atomic
operations, and no signal handler takes the lock.

`clear(ref)` is `transition(ref, 0)`.

### Waits

A thread that blocks in `Future.get()` or `CompletableFuture.join()` keeps its
context, so `transition()` alone would keep counting it. The tracer brackets such a
wait with `suspend(ref)` and `resume(ref)`:

- `suspend()` increments `wait_depth`. If the thread is counted, as an owner or an
  alien, it releases the membership but keeps `root`, and sets the bit of that depth
  in `wait_uncounted`.
- `resume()` decrements `wait_depth`. If the bit of the new depth is set, it clears it
  and acquires `root` again, unless the thread is already counted, `root` is 0 or
  CPA is disabled. A `resume()` at depth 0 does nothing.
- A nested wait therefore finds the thread uncounted and changes no count. Only the
  matching outer `resume()` counts it again.
- A `transition()` inside a wait counts the thread as usual. It covers a thread that
  helps run another task while it waits, for example a `ForkJoinPool` worker in
  `join()`. A nested wait of that task uncounts the thread until its own `resume()`.
  When the task ends and the waiting context is set again, the thread counts on its
  root until the outer wait returns.
- A `clear()` inside a wait sets `root` to 0, so the `resume()` counts nothing and
  no count is released twice. `reset(ref)` (`ProfiledThread::unclaimAndReset()`)
  also zeroes the wait state, because the pool hands the instance to another thread.
- Waits deeper than 64 (`WAIT_DEPTH_TRACKED`) have no bit: they neither uncount nor
  recount the thread.

### Reading the count

`ActiveRootTable::activeCount()` loads the cached slot pointer, the slot word and
the group `meta` word, all relaxed. It is async-signal-safe. It returns 0 when the
thread is not counted, and 0 while the group has any alien. A group with an alien
therefore reports "unknown", never an undercount. An undercount of 1 would claim
that a parallel request is serial.

An owner that `suspend()` uncounted keeps the slot it left in `watched`, with the
slot's fingerprint. Its own samples report the count of that slot, which no longer
includes the thread: the other threads of its root. They report 0 once the slot no
longer carries the fingerprint, because its last owner freed it or another root
claimed it. Any transition and the matching `resume()` stop the watch.

An alien is not promoted when a slot frees. The group reports 0 until every alien
has left. A group gets an alien only when 5 roots meet in it, or when one root has
more than 65,535 threads.

A consumer must treat `activeCount` 0 on a sample with a non-zero
`localRootSpanId` as unknown. If it weights that sample as 1, it counts the sample
as serial.

### Writers

| Path | Call |
|------|------|
| `setTraceContext0` | `transition(thread, localRootSpanId)`, inside the detached window |
| `clearTraceContext0` | `ProfiledThread::clearCpaState()`, inside the detached window: `clear()` and task ID 0 |
| `suspendActiveRoot0`, `resumeActiveRoot0` | `suspend()`, `resume()` on `ProfiledThread::current()`; a thread without one is not counted |
| `ProfiledThread::unclaimAndReset()` | `reset()`: an exiting thread leaves its root and any wait |
| `~ProfiledThread()` | `clear()`: an exiting thread leaves its root |

The transition runs while the OTEP record is detached. A sample that sees a valid
record always sees the count of that record's root.

The only other writers of the sidecar local root span ID do not need a transition.
`ProfiledThread::lookupWallclockCallTraceId()` stores the value it has just read
from the sidecar. `unclaimAndReset()` clears it during teardown, where the slot is
released.

The table has no chunk-epoch sweep. Teardown releases the slots of exiting threads,
and the last member frees a slot at once. The only slots that stay held belong to
live threads that still have a context set. A sweep cannot tell those from leaked
ones, so it would corrupt live counts.

## Sample Fields

`Recording::writeCurrentContext(buf, true)` writes two varints after
`localRootSpanId` and before the custom context attributes:

| Field | Type | Value |
|-------|------|-------|
| `activeCount` | `int` | `ActiveRootTable::activeCount()`, or 0 |
| `taskId` | `int` | The value of the last `setCurrentTaskId()` on the thread, or 0 |

Both are 0 when CPA is disabled or the thread has no valid context. They follow the
same thread as `spanId`: the thread that writes the event. The OpenJ9 JVMTI
wall-clock sampler writes from its own thread, so its samples carry 0. Wall-clock
collapsing keys on `taskId` too, so a collapsed sample never reuses the stack of
another task that ran on the same thread.

## LogicalTask and LogicalEdge Events

`datadog.LogicalTask` (`T_LOGICAL_TASK`, 134), written on the calling thread:

| Field | Type | Value |
|-------|------|-------|
| `startTime` | `long`, ticks | `startTicks` |
| `duration` | `long`, ticks | `endTicks - startTicks` |
| `eventThread` | thread | Calling thread |
| `localRootSpanId` | `long` | |
| `spanId` | `long` | |
| `taskId` | `int` | Per-trace ID; 1 is the local root span's task |
| `taskType` | `profiler.types.AttributeValue` | Task kind name, `""` when absent |
| `poolId` | `profiler.types.AttributeValue` | Executor or pool name, `""` when absent |
| `readyTime` | `long`, ticks | When the task became runnable; valid only with `READY_KNOWN` |
| `flags` | `byte` | Bit 0 `ANCHOR` (1), bit 1 `READY_KNOWN` (2), bit 2 `BUDGET_EXHAUSTED` (4), bit 3 `ROOT_FALLBACK` (8), bit 4 `OUTSTANDING_WINDOW` (16); other bits are 0 |

One logical task can produce several events with the same
`(localRootSpanId, taskId)`, one per active segment. Segments can overlap.

An event with `ANCHOR` set is not an active segment. It spans the root task's
lifetime, from root start to root end. The tracer writes exactly one anchor for
each trace that has Layer 2 events, with `taskId` 1. Active segments of the root
task are ordinary events with `taskId` 1 and no `ANCHOR` bit.

`BUDGET_EXHAUSTED` is set by the tracer on an anchor when its event budget
refused events of the trace. The trace's task graph is then incomplete, so a
consumer should report it apart from complete traces. The profiler stores the
bit as given.

`ROOT_FALLBACK` is set by the tracer on a segment of the root task (`taskId` 1) that
ran in a context naming no task of the trace, on a thread other than the one that
started the root span: the tracer credited that time to the root by fallback. The
profiler stores the bit as given.

`OUTSTANDING_WINDOW` is set by the tracer on an event of a summary task of remote calls
whose `[startTime, startTime + duration]` is a window in which a remote call was
outstanding, not busy time. The profiler stores the bit as given.

When `READY_KNOWN` is unset, a consumer must ignore `readyTime`. JFR parsers
convert `readyTime` like any tick timestamp, so a raw value of 0 does not read
back as 0 and cannot mark "unknown".

`datadog.LogicalEdge` (`T_LOGICAL_EDGE`, 135):

| Field | Type | Value |
|-------|------|-------|
| `startTime` | `long`, ticks | `TSC::ticks()` at the native call, or the caller's `ticks` with `recordLogicalEdgeAt0` |
| `localRootSpanId` | `long` | |
| `fromTaskId` | `int` | 0 means an external, unsampled or completed input |
| `toTaskId` | `int` | |
| `kind` | `byte` | 1 `FORK`, 2 `COMPLETE`, 3 `JOIN_AND`, 4 `JOIN_OR` |
| `completerThread` | thread | The thread that ran the completion callback of the input, normally its completer, set only by `recordLogicalEdgeByCompleter0`; null otherwise |

`completerThread` is the calling thread of `recordLogicalEdgeByCompleter0`; a virtual thread is
reported as its carrier. A reader must treat null as "unknown", not as "no completer": an edge
recorded at registration names no completer. When a thread other than the completer runs the
completion callback, the edge names that thread. When the stripe's thread table is full the edge is still written with a null completer and counted in
`cpa_logical_edge_completer_dropped`. Recordings of a profiler without the field lack it.

Type ID 136 is reserved for a future `datadog.LogicalWait`.

### Traced TaskBlock waits

The owned TaskBlock producers never record a thread that has a span: its wait is
already sampled, and they reject the interval with `task_block_skipped_trace_context`.
A task of a sampled trace parks, sleeps and blocks inside a span, so CPA gets its waits
from `recordTracedTaskBlock0`, which writes a `datadog.TaskBlock` for exactly those
threads. The event adds two fields, written for every TaskBlock and 0 when absent:

| Field | Type | Value |
|-------|------|-------|
| `blockedTaskId` | `int` | logical task the waiting thread ran |
| `unblockingTaskId` | `int` | task of the same trace that ended the wait, 0 when none is known |

`unblockingSpanId`, `blocker`, `observedBlockingState` (`PARKED`, `SLEEPING`, `CONTENDED`,
`WAITING`, `IO_WAIT`) and the span and local root of the event keep their TaskBlock meaning.
The tracer measures the wait with `System.nanoTime()` and passes its length, so the same
call serves a platform thread and a remounted virtual thread, which the event names as its
thread. The call records nothing unless the profiler runs with `cpa=true`, the thread has a
span, the wait lasts at least 1 ms, the wait started after the recording did and the state is
one of the five above. It does not touch the block tracker, so sampling of the wait is
unchanged, and an untraced wait is left to the owned producers, never reported twice.

Monitor contention and `Object.wait` cannot be bracketed in Java, so the JVMTI monitor callbacks
time them. Once the tracer installs an admission (`setCpaWaitAdmission`), a `cpa=true` recording
enables those callbacks, with or without wall precheck and thread filtering. A wait of a thread
with a span and a task id (`setCurrentTaskId`) is a CPA wait, on a platform or (HotSpot) virtual
thread; the owned producer skips it. A CPA wait of at least 1 ms calls `JavaProfiler.admitCpaWait`
on the waiting thread, and the admission checks that the task still runs there and takes a slot of
its trace budget. An admitted wait becomes a `TaskBlock` with `blockedTaskId` = the task,
`unblockingTaskId` 0, state `CONTENDED` or `WAITING` and the monitor's identity hash as `blocker`.
A refused wait counts in `task_block_cpa_wait_refused`. A `setCurrentTaskId` call during the wait,
such as the tracer's on a virtual-thread remount, drops it and counts in
`task_block_cpa_wait_dropped`. Re-entering the monitor after `Object.wait` stays part of the wait.

### Delivery during a chunk rotation

`dump()` and `stop()` hold every stripe lock and `_rec_lock` while they write the
chunk. `start()` holds `_rec_lock`. A `datadog.TraceRoot` or `datadog.QueueTime`
event that meets these locks is dropped. A logical event is not, because one lost
edge or segment breaks the task graph of its trace.

`Profiler::recordLogicalTask()` and `recordLogicalEdge()` run only from JNI on Java
threads. When the locks are held, they release the stripe and retry with an
exponential backoff from 10 µs to 1 ms. They wait at most 1 s
(`Profiler::LOGICAL_EVENT_WAIT_NS`). This cannot deadlock. The waiter holds no
stripe and no dictionary guard while it sleeps. It is in native code, so it does
not hold up a safepoint that the dump needs. A `recordLogicalTask0` waiter holds
the intern lock, but `stop()` takes that lock only after `_jfr.stop()`. The waiter
then finds no recording and returns. The thread-table recovery below takes
`_rec_lock` only with `tryLock()` and outside the stripe, so it never waits for a lock.

A `datadog.LogicalTask` must register its thread in the stripe's thread table
before it is written, so that `eventThread` resolves. A full table does not cause
a wait. The writer releases the stripe and calls
`FlightRecorder::tryRecoverThreadTableCapacity()` once, then it retries at once. If
the table is still full, the event is dropped and counted. A wait could only end
at the next rotation, and the caller is an application thread. When another thread
holds `_rec_lock`, the recovery does not run. The writer then waits with the same
backoff and 1 s budget as for a held lock.

These counters report the result:

| Counter | Meaning |
|---------|---------|
| `cpa_logical_events_delayed` | Events that found the locks held and retried |
| `cpa_logical_events_dropped` | Events not written: the 1 s budget ran out, no recording was open, or the thread table was still full after one recovery |
| `cpa_logical_events_thread_table_full` | The events of `cpa_logical_events_dropped` that the thread table rejected after one recovery |
| `cpa_thread_table_recoveries` | Recoveries by logical-event writers that archived and cleared full thread tables |
| `cpa_logical_task_clamped` | LogicalTask events with `endTicks < startTicks`, written with end = start |
| `cpa_unpark_states_refused` | Unpark targets the tracer's bounded unpark-state map refused, added by the tracer per refusal; the target's park is then not linked to its unparker |

An event that a `stop()` rejects earlier, at the session or intern-lock check in
`recordLogicalTask0`, is not counted.

`taskType` and `poolId` go through `Profiler::contextValueMap()`, the dictionary
behind `profiler.types.AttributeValue`. `recordLogicalTask0` interns them under the
same `internOpen()`, recording-session and `internLock()` checks as
`recordQueueEnd0`. `internCpaName()` (`cpaNames.h`) inserts a new name only while
the dictionary holds fewer than `CPA_NAME_DICT_LIMIT` (16,384) entries. Custom
context attributes insert up to 65,536 entries, so CPA names cannot use up their
room. Past the limit a new name gets encoding 0, a null reference. Tracers must
send normalized, bounded names.

## Java API

The hooks on `JavaProfiler` are package-private. A tracer reaches them through a
bridge class in `com.datadoghq.profiler`:

| Method | JNI |
|--------|-----|
| `setCurrentTaskId(int)` | `setCurrentTaskId0` |
| `suspendActiveRoot()` | `suspendActiveRoot0`; called right before the thread may block on other threads of its request |
| `resumeActiveRoot()` | `resumeActiveRoot0`; called once per `suspendActiveRoot()`, on every exit of the wait |
| `recordLogicalTask(long, long, int, String, String, long, long, long, byte)` | `recordLogicalTask0`; a null name becomes `""`; throws `IllegalArgumentException` when `flags` has a bit other than `FLAG_ANCHOR`, `FLAG_READY_KNOWN`, `FLAG_BUDGET_EXHAUSTED`, `FLAG_ROOT_FALLBACK` or `FLAG_OUTSTANDING_WINDOW`; an `endTicks < startTicks` is written with end = start and counted in `cpa_logical_task_clamped` |
| `recordLogicalEdge(long, int, int, byte)` | `recordLogicalEdge0`; throws `IllegalArgumentException` for a kind outside 1..4 |
| `recordLogicalEdgeByCompleter(long, int, int, byte)` | `recordLogicalEdgeByCompleter0`; as `recordLogicalEdge(long, int, int, byte)`, and the event names the calling thread as `completerThread`; the caller must be the thread that ran the completion callback of the input, normally its completer |
| `recordLogicalEdge(long, int, int, byte, long)` | `recordLogicalEdgeAt0`; the last argument is the edge's time in ticks, kept as given, for an edge that is reported after the moment it happened (a FORK held back until its call closes); throws `IllegalArgumentException` for a kind outside 1..4 or ticks that are not positive |
| `recordTracedTaskBlock(int, long, long, long, int, int)` | `recordTracedTaskBlock0`; state, elapsed nanoseconds, blocker, unblocking span, blocked task, unblocking task; returns whether an event was written |
| `setCpaWaitAdmission(IntPredicate)` | `setCpaWaitAdmission0`; installs or (null) removes the admission of CPA monitor waits; returns false when the native callback could not be resolved |

Tick values come from `getCurrentTicks()`. The clock behind them is resolved when the
library loads (`VM::initLibrary`), so ticks read before the first recording starts are on
the same timeline as the ticks read after it. The bridge must catch the
`IllegalArgumentException` so that it never reaches application code.

## Limitations

- A platform thread blocked in a wait that the tracer does not bracket with
  `suspendActiveRoot()`, for example `Thread.join()`, a lock or socket I/O, keeps its
  context, so it stays counted in `activeCount`. Non-blocking servers and virtual
  threads, which clear the context on unmount, are not affected.
- A thread that helped run a task inside a wait counts on its root again from the
  end of that task until the wait returns.
- `taskId` is stored as set. `clearTraceContext0` resets it to 0. Inside one trace,
  the tracer must reset it when a task ends.
