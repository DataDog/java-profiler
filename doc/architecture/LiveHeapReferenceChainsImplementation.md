<!-- Copyright 2026, Datadog, Inc. -->

# Live-heap reference chains: implementation reference

**Status:** Implemented and disabled by default

## Scope

This document describes the current reference-chain implementation. It focuses on data flow, traversal, lifecycle, limits, and output.

Related documents:

- [Reference-chain design](../ReferenceChainsDesign.md) records the design decision and trade-offs.
- [Reference-chain collection summary](../ReferenceChainsCollectionSummary.md) gives a short overview.
- [Reference-chain scheduling and cost control](ReferenceChainsSignalsExplained.md) explains scheduling.

## Main components

`LivenessTracker` uses distinct GC ages and allocating-thread evidence to select candidates. Each
class keeps 16 retained thread cohorts and four challenger slots; these add 143,360 bytes across
256 classes. When all incumbents meet the count bar, a challenger must outscore the weakest.

`ReferenceChainTracker` maintains a root-based frontier and searches for those instances. It runs on one agent-owned background thread. `_engine_lock` serializes engine state across lifecycle and test paths.

`FrontierTable` stores one record for each admitted object. Important fields include:

| Field | Purpose |
|---|---|
| `parent_tag` | Identifies the entry that admitted this object. Zero means that the entry is root-attached. |
| `referrer_klass` | Identifies the object's class in the profiler class dictionary. |
| `referrer_class_tag` | Class tag of the referrer when the referrer is a class object (a root-attached static-field admission, where there is no parent entry). Zero otherwise. |
| `referrer_field_index` | Field index of the admitting edge (-1 when the edge is not a field or static-field edge). Used to label each hop in the emitted chain. |
| `edge_kind` | JVMTI reference kind of the admitting edge for an interior hop (`parent_tag != 0`). |
| `depth` | Records the number of edges from the root. |
| `state` | Records `FRONTIER`, `EXPANDED`, or `ABANDONED` in the production walk. `EDGE` is used only by fixtures and `markEdge()`. |
| `root_kind` | Records the JVMTI root or edge kind for a root-attached entry. |
| `class_tag` | The entry's own object class tag. It provides class identity across class-dictionary regeneration. |
| `leak_tag` and incarnation | Correlate the entry with the current owner of a sampled leak tag. |

## Search lifecycle

A search starts only when the safepoint-cost gate and root-enumeration interval permit it,
and the enabled leak signal supplies a candidate. Urgency does not replace that candidate.

The first pass starts the search timestamp and enumerates roots. Later passes resume the same frontier. A running search does not restart itself.

A terminal search releases its search-owned tags. A later search must wait for release,
cleared safepoint-cost debt, the root-enumeration interval, and a current leak candidate.

`restartSearch()` resets the frontier state and the frontier-tag sequence. Stable class tags and valid resolved-chain entries have separate lifecycles.

## Pass structure

`runPass()` resolves loaded classes and calls `runPassManualWalk()`. The pass can contain these phases:

1. Root and stack-reference enumeration.
2. Candidate thread-object traversal.
3. Static-field scanning.
4. Ordinary frontier expansion.
5. Rotation and anchor walks.

Candidate thread traversal, ordinary frontier expansion, and rotation each receive a fresh
callback deadline. Static-field scanning does not receive a fresh deadline. It shares the
candidate-thread deadline when that phase runs. Otherwise, it uses the deadline set before root
enumeration. Earlier work can therefore reduce or consume the time available for static-field
scanning.

The tracker times `runPassManualWalk()` and the heap-walk calls within it. Their elapsed-time
difference supplies the CPU-cost budget; it is not measured CPU consumption. Class resolution,
candidate polling, and search-tag release are outside that timed region.

For a running search, the phase order and root-enumeration early exit are:

```mermaid
flowchart TB
    saved["Existing frontier and queued work"] --> classes["Resolve class identities"]
    classes --> due{"Root enumeration due?"}
    due -->|"Yes"| roots["Enumerate root and stack references"]
    due -->|"No"| threads["Candidate-thread walks, if any"]
    roots --> complete{"Completed without<br/>truncation or error?"}
    complete -->|"Yes"| threads
    complete -->|"No: end traversal phases"| finish["Finish pass<br/>Cost accounting and terminal checks"]
    threads --> statics["Static-field sweep, if pending"]
    statics --> expand["Expand frontier batches<br/>Ordinary and priority queues"]
    expand --> rotate["Revisit mutable holders<br/>Reserved rotation budget"]
    rotate --> finish
    finish --> state{"Search state?"}
    state -->|"RUNNING"| retain["Keep frontier and queues<br/>for the next pass"]
    state -->|"TERMINAL"| release["Release search tags;<br/>evaluate restart gates in a later iteration"]
```

Frontier-cap failures in earlier phases can also skip later work. Ordinary expansion
truncation does not by itself skip reserved rotation work. A finished pass need not mean
a completed search.

## Root discovery

### Root and stack references

`IterateOverReachableObjects()` calls `heapRootCallback()` and `stackRefCallback()`. These callbacks admit root-attached objects. They do not traverse all children of each root.

The first pass always enumerates roots. Later attempts wait after the previous attempt ends:
`max(2 s, min(last attempt duration in ms × 20 ms, 30 s))`. This interval applies to
truncated and errored attempts and also gates restarted searches.

A truncated or errored enumeration ends the traversal phases of that pass. Later passes
can expand already-admitted roots while waiting for the next enumeration attempt.

Root enumeration uses `firstpassbudget`, including attempts after the first pass.

Root enumeration has no JVMTI cursor. It skips compatible indexed anchors and stamps accepted
durable reports by tag, source, kind, and attempt. A retry suppresses only reports accepted by its
preceding incomplete attempt; static-field chunks keep separate stamps across index eviction.
A weaker `JNI_GLOBAL` report does not replace `STATIC_FIELD` attribution but can re-enlist an evicted
anchor when no index or accepted report covers it. Suppression of the weaker report is bound to the
live index or an accepted retry stamp only: a stale static-sweep stamp alone never suppresses, so a
holder whose static edge disappeared but which a JNI global still retains can always re-enlist after
eviction. Stronger upgrades and rejected transitions remain eligible; chain-attached entries cannot
be upgraded by roots.

Repeated attempts can examine already-admitted roots without charging admission budget. Direct-root
leak-tag conversion also bypasses the ordinary admission-budget check; elapsed time is not bounded.
For this release, a root-enumeration pause is acceptable when it stays under three seconds.

Root enumeration also carries a pause-cap ladder (`ROOT_ENUM_PAUSE_CAP_INIT_NS`). The armed cap
aborts the walk through the root callbacks when the attempt's elapsed time passes it, and the
attempt ends truncated. A truncated attempt re-walks the JVM's whole root prefix on the next
attempt - the report stamps skip only the callback work, not the JVM's root collection - so a
fixed cap tighter than the time to reach fresh roots would truncate at the same point forever.
The ladder therefore escalates: each cap-truncated attempt doubles the cap, and past the maximum
rung the cap disables so a root-heavy process still completes enumeration. A completed attempt
keeps the rung it completed at, disabled included, so an enumeration longer than the top rung
does not re-pay every truncated rung each cycle. It steps down one rung only when it finished
within half of the lower rung; a new search starts again from `ROOT_ENUM_PAUSE_CAP_INIT_NS`.
Every attempt's measured in-safepoint time is also recorded per walk-op class (`_vm_op_stats`,
search-cumulative), which attributes pause time to the op class that caused it; the level-1
`vm_ops` diagnostic line reports a per-pass copy that each pass zeroes before its walk.

### Static fields

Root callbacks do not provide the static-field edges needed by this implementation. `admitStaticFieldRoots()` therefore scans loaded classes with `FollowReferences()`.

The scan:

- Partitions each `GetLoadedClasses()` result so application classes come first.
- Processes at most 512 classes in one chunk.
- Saves a cursor and retries a truncated chunk.
- Admits static-field edges.
- Admits at most 32 other class edges per class.
- Starts a new completed sweep when the loaded-class count changes.

Before applying the cursor, the code sorts each application/bootstrap partition by stable
class tag. The cursor therefore does not depend on the API returning classes in the same order.

### Candidate thread objects

Candidate selection records qualifying native thread identifiers. The tracker maps them to Java `Thread` objects and walks a rotating set of at most four thread objects per pass.

The descend walk admits at most 16 hops below an anchor and still obeys the global hop cap. This path improves coverage for `ThreadLocal` retention. It does not assume that every candidate is thread-local.

## Frontier expansion

`expandFrontier()` takes a batch of pending frontier tags and calls `GetObjectsWithTags()`. Dead objects do not resolve and leave no object to expand.

The tracker places resolved objects in one JNI object array and calls `FollowReferences()`
with that array as its initial object. Callback filtering normally admits one hop from
selected boundary objects. Priority and ordinary queues alternate batches when both have work.

Take JVMTI heap-walk semantics from the JVMTI spec and HotSpot `jvmtiTagMap.cpp`, never from
observed callback order. `FollowReferences()` reports all element references of an array before
it descends into any of them, so a referrer counts as completed only after its own child edges
were reported. The base of `jvmtiHeapReferenceInfoField.index` counts the fields of every
interface the class implements, including interfaces declared on its superclasses and their
superinterfaces, each interface counted once.

The adaptive resolution-batch target is between 8 and 512, using proportional feedback
from measured call time. Queue length and remaining budget can make an actual batch smaller.

If JNI setup fails or leaves an exception, the tracker marks the operation as truncated. It does not mark the affected entries as expanded. A later pass can retry them.

Ordinary admission gates count new objects, not every callback. Reference callbacks check
the deadline at a self-calibrated interval (see [the scheduling reference](ReferenceChainsSignalsExplained.md#callback-deadlines)),
and expansion also checks its outer loop. The hop cap
prunes deeper branches; budget, deadline, capacity, and abort checks do not bound call duration.

## Candidate tags and correlation

The engine polls targets after every loop iteration, including iterations without a pass.
`pollWatchedTargets()` selects at most five candidate classes and calls `tagLeakInstances()`
for tracked instances from their qualifying allocating threads.

The pool holds 256 positive leak tags. Each reuse has an incarnation value, so a chain
bound to an earlier owner can be rejected after the tag is released or reused.

Leak tags are recording-scoped, like the rest of the `LivenessTracker` state. When a
recording stops, `LivenessTracker::release()` first clears the pool tags on objects with one
`GetObjectsWithTags` call. It skips this step when no pool tag is out and no earlier clear
failed. Then it frees the tracking table and the per-klass population. It also resets the
pool to all free. Each slot that had an owner gets a new incarnation. Leak-candidate
selection starts over in the next recording. `ReferenceChainTracker::releaseSearchTags()`
clears only frontier tags, not pool tags.

If the clear fails, a later `start()` or `release()` tries it again. `start()` tries before
it rebuilds the pool. If that try also fails, the pool hands out no tags for that recording,
so no new instance gets a leak tag. Objects can still carry pool tags from an earlier
recording. The walk treats such a tag as a leak tag, so the recording can emit chains keyed
by it.

Candidate representatives are weak references, not artificial traversal seeds. Tagging
correlates an existing frontier entry instead of overwriting its tag. A retained path must
already be discovered before it can be reconstructed.

For each watched class, the tracker keeps at most eight discovered frontier entries. A leak-correlated entry can replace an uncorrelated entry when those slots are full.

Candidate completion requires a cached leak-correlated chain for each occupied candidate
slot and a completed root enumeration. See the termination order below.

## Mutable references and rotation

An object can change after its first expansion. For example, a long-lived collection can receive a new backing array or new elements. The tracker uses bounded rotation to revisit selected entries.

| Rotation source | Per-pass selection limit | Purpose |
|---|---:|---|
| Leak accumulation | 16 | Select parents that accumulate instances of watched classes. |
| Stale expanded entries | 256 | Provide eventual low-priority rechecks across the frontier table. |
| Transient root kinds | 16 | Improve root attribution when later observations provide a more durable root kind. |
| Anchors | 32 selected, plus 16 FIFO entries | Descend from indexed anchors: objects held by static fields or JNI globals, and confirmed collection/map holders first seen as stack or JNI locals. See [Anchor index](#anchor-index). |

### Anchor index

`collectStaticFieldAnchorsForRotation()` selects descend-walk anchors from an index
(`_static_anchor_index`), not from the full frontier table. The index has two shares:

- **Durable share.** Root-attached `STATIC_FIELD` and `JNI_GLOBAL` entries, added by
  `addToStaticAnchorIndex()`. Such an entry is selectable while it stays root-attached with a
  durable root kind. Once it is classified as a collection or map, it stays selectable after
  reparenting. A reparented holder of any other class gets one walk from the at-risk FIFO
  (`pushAtRiskStaticAnchor()`).
- **Local share.** Holders that root enumeration reports as `STACK_LOCAL` or `JNI_LOCAL` roots.
  `heapRootCallback()` passes them to `noteLocalRootHolder()`. A holder is indexed only after
  `reconcileAnchorClassShapes()` classifies its class as implementing `java.util.Collection` or
  `java.util.Map`. A confirmed collection remains selectable after expansion reparents it into a
  deeper chain, so the tracker still observes replacement backing storage such as a resized
  `HashMap.table`. Local holders of any other class are never indexed.

Classification needs JNI, which the heap-root callback cannot use. A holder whose class is not
yet classified waits in `_pending_local_anchors`, capped at 1024 entries.
`resolvePendingLocalAnchors()` runs after each `reconcileAnchorClassShapes()`. It indexes the
confirmed collections and drops everything else, including holders whose class is still
unclassified. The next root enumeration reports a dropped holder again. Reconciliation
classifies pending holder classes before unclassified durable-anchor classes, within the
128-classes-per-pass budget. When the pending buffer is full, a holder already confirmed as a
collection (met while the local share is at its cap) evicts the oldest entry not confirmed as a
collection. An unclassified holder that meets a full buffer is dropped, and so is a confirmed
collection when the buffer holds only confirmed collections. Either way the next root enumeration
reports it again.

The index carries two tag-keyed parallel views: `_static_anchor_index` maps each holder's tag
to its sidecar entry position, and `_static_anchor_own_class_tags` holds the holder's runtime
class tag at that position. A root first reported before its class was tagged stores 0 there;
the later edge that delivers the resolved tag upgrades it in place, or a reparented holder could
never re-enter the container-shape fallback. The sidecar itself (`_static_anchor_sidecar`) is
a tag-indexed paged table of per-holder entries stamped with the search epoch: pages of 1024
slots are allocated lazily per admitted tag (a sparse anchor whose tag sits far past the anchor
caps costs one 16 KB page plus the 8-byte directory entry per 1024-tag range, not a dense
vector over the whole tag span), and entries left over from an earlier search are invalidated
by the epoch on restart and dropped when the next walk compacts, so a stale tag can never
alias a current holder's record.

`classImplementsContainerOrMap()` classifies with two JNI `IsAssignableFrom` calls against the
cached `java/util/Collection` and `java/util/Map` global refs. The JVM answers from its
precomputed transitive supertype metadata (the secondary-super list carries the transitive
interface closure), so the classification is conclusive with no hierarchy traversal and no
truncation. `resolveContainerInterfaces()` resolves each interface independently; an unresolved
interface defers all classification to the next pass. The shape cache uses process-lifetime
class tags and survives search restarts.

Anchor selection skips entries whose frontier lookup fails or whose state is `ABANDONED`; the
index itself is compacted only by local-share compaction and durable-cap eviction, not per
selection.

The local share is capped at 4096 entries (`LOCAL_ANCHOR_INDEX_CAP`), bounding its scan contribution.
At the cap, `compactLocalAnchors()` scans only the local share but its erasure runs
`eraseAnchorEntries()`'s stable compaction of the full index, O(durable share + local cap) - so an
at-cap compaction touches up to 12288 entries. Yields of 512 or more can run each pass; smaller
yields skip 8 attempts, and a compaction that reclaims less than `LOCAL_ANCHOR_COMPACT_MIN_RECLAIM`
backs the next attempts off entirely, so a pinned-at-cap index pays the full-index compaction at
most once per pass and never on every low-yield pass. When no slot is available, new local holders
are re-reported by the next root enumeration. A low-yield compaction can leave newly dead entries
holding slots during its 8 skipped at-cap attempts.

The durable share (static fields and JNI globals) is capped at 8192 entries
(`DURABLE_ANCHOR_INDEX_CAP`). The admission that pushes it past the cap FIFO-evicts the oldest
1024 durable entries (`DURABLE_ANCHOR_EVICT_BATCH`) from the index and dedup set, so the per-pass
selection scan stays bounded by the sum of the two caps. Eviction also invalidates the static sweep
memo, forcing one sweep lap, because a re-discovered durable edge is
the only path that re-enlists an evicted anchor: an unchanged durable root kind never upgrades,
an already-admitted entry takes no fresh admission path, and static-only holders never appear in
root enumeration at all. A live evicted anchor can be re-enlisted when its durable edge is traversed; a dead one is never
reported again.
Rotation eligibility is the shared admission contract
(`isSelectableAnchor()`): root-attached durable kinds, or CONTAINER-shaped holders - reparented
containers keep parent_tag set and a stale transient root_kind, so the re-enlist bypasses the
root-kind filter and re-indexes directly. Eviction bumps a resweep-request generation
unconditionally and never touches the sweep cursor; a sweep lap serves exactly the generations
requested before it started — it latches the generation at its start from class 0 and publishes
it only on completing, so a lap in flight when the eviction lands, or a truncated first chunk,
leave the generation unserved until a full lap actually re-traverses the whole class list. A
cursor restart on eviction would reset mid-lap progress under sustained above-cap churn and
starve later classes, so there is none. The forced-lap rate is self-limiting: one eviction batch
requests one generation, laps never run concurrently, and an eviction fires only after 1024 further
admissions past the cap - so forced laps are bounded by the above-cap admission rate, never by the
pass rate.

Pending first-look turns remain in a capped FIFO after index eviction. Queue items carry the
callback-time class-tag snapshot, so selection does not search the index per queued tag. Overflow
drops newest turns, which can rejoin when a later report finds a slot; served turns use fair rotation.

Eviction and re-enlistment run only in the replay step described in
[Deferred anchor-index updates](#deferred-anchor-index-updates), never in a JVMTI callback.
A local holder that a durable root later attaches moves to the durable share and stops
counting against the local cap. `restartSearch()` clears both shares and the pending buffer.

### Deferred anchor-index updates

Only the targeted anchor-index mutations are deferred: the local-holder note, the durable add,
the re-enlist and the at-risk push. A heap callback does not call them. It reserves one record in
a fixed journal (`AnchorObservationBuffer`) and commits the record when the report is admitted.
The traversal caller replays the records in arrival order after the synchronous JVMTI call
returns. Callbacks skip known no-op LOCAL and AT_RISK actions before reserving a record; the
scope-local indexes suppress duplicate actions across records in the same prefix.

Each scope reserves LOCAL capacity by shape: unclassified holders use pending slots only; confirmed
containers use index slots, then pending slots or displaceable entries. It reserves AT_RISK records
against remaining global FIFO room and per-class quotas. Excess local holders are re-reported by
root enumeration.

The journal holds 16,384 records of at most 24 bytes each, so the record array uses at most
384 KiB. Two scope-local indexes suppress duplicate LOCAL and AT_RISK actions. Each index has
32,768 16-bit slots and a 4 KiB occupancy bitmap; together they add 136 KiB. The record and index
arrays use 520 KiB per tracker, before other metadata. Per-scope quota accounting uses a fixed
16,640-byte stack table and allocates nothing in callbacks. A reservation fails when the journal is
full. The callback then aborts the traversal before the
frontier or tag transition that the report would cause. The caller flushes the accepted prefix.
The source traversal obligation stays unserved, so a later pass retries it:

- **Root enumeration.** The scope flushes right after `IterateOverReachableObjects()` returns.
  The rejected root is reported again by the next enumeration.
- **Expansion batch.** `expandFrontier()` flushes after each `FollowReferences()` batch. The
  referrer of the rejected edge stays queued.
- **Static-field chunk.** The sweep flushes right after its `FollowReferences()` call. The chunk
  cursor stays, the lap is marked truncated, and the replay adds one static-resweep request.
- **Descent group.** The selected-anchor walk flushes after the walk and the at-risk requeue. The
  candidate-thread walk flushes when its scope ends. Each group can hold several descents, and
  all of them share the journal capacity. The partially walked anchor stays unwalked, and the
  thread cursor stays on the thread whose descent overflowed.

Other allocations in the callbacks remain. This design makes no universal claim about coverage,
overhead or pause time. Resweep pacing is unchanged. It awaits a separate measurement.

`Profiler::stop()` joins the reference-chain thread before the rest of the teardown. If the join
fails, `stop()` returns an error and the state stays RUNNING, so a later `stop()` retries the join.
`disableEngines()` has already disabled sampling by then.

## Search termination

The implementation evaluates terminal conditions after each pass, in this priority order
(`runPass()`, `referenceChainTraversal.cpp`). A search can:

1. Abandon with `FRONTIER_CAP` when the frontier cannot admit another entry.
2. Complete when no truncation or incomplete root enumeration is pending and no class is watched.
3. Abandon with `TTL` when lifetime expires, unless root enumeration is incomplete.
4. Abandon with `ROOT_ENUM_ERROR` after three consecutive root-enumeration JVMTI errors.
5. Abandon with `TTL` after 30 prior no-frontier-progress passes, unless urgency is latched
   or root enumeration is incomplete.
6. Complete when all current candidates have been found and root enumeration is complete.
7. Abandon with `CANARY_STUCK` when both frontier and candidate progress meet their stall limits.

While enumeration is incomplete, expansion-only passes hold the frontier no-progress
counter; enumeration attempts can still advance it. The TTL clock continues, but its
abandonment check is deferred. TTL is therefore not a hard search-lifetime bound.

`CANARY_STUCK` is not restricted to urgent searches. Incomplete enumeration can also
suppress the earlier no-progress exit without suppressing this check.

`ReferenceChainTracker::stop()` forces a running search into a terminal state with the internal
reason `RECORDING_END`, so the next recording starts a fresh search. No abandonment event is
emitted for this reason.

The base candidate-stall limit is 30 passes. Consecutive `CANARY_STUCK` restarts can double this limit, up to eight doublings. Other terminal outcomes reset that escalation.

Abandonments use a separate queue of at most 16 events. Dump drains it once per occurrence;
queue overflow increments `REFERENCE_CHAIN_EVENTS_DROPPED`. The JFR event's `reason` field is
`root_enum_error` for `ROOT_ENUM_ERROR`.

## Cost control

The implementation controls different costs separately:

- Running-search spacing is normally `max(effective cadence, 100 ms)` after the prior pass ends.
  During the OOM ramp it uses the effective cadence without the 100-millisecond floor.
- A GC epoch does not independently authorize a pass.
- The root-enumeration interval uses the last attempt's measured call duration.
- `_effective_budget` controls ordinary admission, not total callbacks or elapsed time.
- `_pause_pid` uses elapsed time around heap-walk calls, not directly measured application pauses.
  Only passes without root enumeration update the controller.
- `_effective_cadence_ns` changes with PID limits and the OOM ramp; ramp exit restores one second.
- `_safepoint_pain_budget` delays a later search, not a running search's cumulative-cost cutoff.
- `_cpu_pain_budget` gates running-search passes using the timed manual-walk remainder.
- The frontier cap restricts metadata. The hop cap restricts admission depth.
- `_ttl_ms` supplies a lifetime check, subject to incomplete-enumeration deferral.

For resumable traversal phases, the pause target controls when a callback asks JVMTI to
stop. Callback granularity and JVM work can cause overshoot. Root enumeration does not
use this deadline. See [Reference-chain scheduling and cost control](ReferenceChainsSignalsExplained.md).

## Automatic defaults

`autoTuneDefaults()` changes only options that the user did not set.

- The edge budget scales with the square root of the maximum heap size.
- The first-pass budget defaults to 10 times the resulting edge budget, up to its cap. If the
  maximum heap size is unknown, auto-tuning is skipped, and an unset first-pass budget becomes
  `min(50 × budget, 200000)` instead.
- The TTL scales with heap size, up to 30 minutes.
- The frontier cap scales with the edge-budget ratio.
- The auto-tuned pause target is capped at 50 milliseconds.
- The auto-tuned cost-budget refill percentage is capped at 5 percent.

Base defaults are 200 hops, 1,000 ordinary admissions, a 60,000-millisecond TTL, 65,536
frontier entries, a 50-millisecond pause target, and a 1% cost refill. Explicit overrides
remain subject to parser clamps, not the auto-tuned defaults' ceilings.

These values are tuning inputs. They do not state guaranteed overhead.

## Configuration

Reference-chain collection requires the allocation engine and a leak-signal source. The signal
source is generations tracking OR liveheap tracking with reference chains enabled (the two drive
the same liveness mechanisms; liveheap additionally preserves stack traces for its samples). The
reference-chain collector is the signal's only consumer, so a plain liveheap session
(`memory=<interval>b:l` without `referencechains`) keeps the signal disarmed: the per-epoch
klass folding, the heap-floor ring and the forced sweeps stay off. With no signal source, the
leak-signal gate can never pass and the collector stays idle. Enable one of them in the same
command:

```text
generations=true,referencechains=true
```

An alternative with liveheap tracking is `memory=4m:l,referencechains=true`. Optional
reference-chain sub-options follow the boolean, for example `referencechains=true:hops=64`.

- `generations=true` activates the allocation engine and supplies leak candidates. Liveheap
  tracking (`memory=<interval>b:l|L`) is an equivalent signal source when combined with
  `referencechains=true`.
- `hops` limits chain depth.
- `budget` supplies the base edge-admission budget.
- `ttl` sets search lifetime in milliseconds. A value at or below zero disables this time check.
- `framecap` limits frontier entries.
- `pausetarget` supplies the controller target in milliseconds.
- `painbudget` supplies the cost-budget refill percentage.
- `firstpassbudget` supplies the root-enumeration edge budget.

The parser clamps values to implementation limits. Consult `arguments.h` for current defaults and maximum values.

## JFR output

`buildChainEvent()` reconstructs a chain by following `parent_tag` values in the frontier table. Static-field-rooted chains can add the declaring class as the root-side type.

`cacheResolvedChain()` stores at most 128 chains, keyed by source frontier tag rather than
class. It rejects a leak-tagged chain when its recorded incarnation no longer matches the
current ownership stamp.

At capacity, the cache first evicts entries from earlier searches. If no slot becomes
available, it drops the new chain and increments `REFERENCE_CHAIN_EVENTS_DROPPED`.

`drainPendingChainEvents()` snapshots eligible cached chains, keeps them for later dumps,
and re-stamps each copy. Leak-tag incarnation mismatches remove chains for former owners.
This does not guarantee a chain for every live sample in every chunk.

Chains and retention-edge labels are leaf-to-root. Shallow chains with depth below two
and a stack-local or JNI-local root are suppressed. Correlate leak-tagged targets with
live-object events using both tag and incarnation.

The serializer applies a separate buffer-safe hop cap. `totalHops` records the untruncated
length. Edge labels are emitted only when all emitted hops have labels.

Callbacks queue bounded, exact-source-tag invalidations under a pending spin lock, not a
lock-free protocol. Each invalidation is an EVICT (noise eviction) or a REBUILD (improved path,
root-kind change, or a just-correlated leak tag on a cached chain's frontier entry). Dump drains
apply only EVICT; the BFS-thread poll applies EVICT and rebuilds REBUILD entries from the intact
frontier, at most 8 rebuilds per poll, keeping the old chain when a rebuild fails. On overflow the
two kinds differ: a REBUILD is dropped (self-healing), while an EVICT fails closed - the next drain
clears the whole cache and increments `REFERENCE_CHAIN_EVENTS_DROPPED` for each removed chain,
including unaffected cached chains, because a dropped eviction would leave a live rejected source
re-emitting its rejected chain until the recording ends. Callbacks do not acquire the resolved-cache
lock.

Dump and stop write `datadog.ReferenceChain` events; the traversal thread does not write
JFR events directly. Stop joins that thread and emits pending output before clearing
recording caches. The cache and invalidation locks still couple traversal and dumping.

## Result semantics

A chain can combine observations from different passes. It is not a consistent heap snapshot.

The implementation does not guarantee:

- The shortest path.
- The only retaining path.
- A result for every candidate.
- Observation of every reference mutation.
- A hard real-time pause limit.

Consumers must use the chain as diagnostic evidence and must also inspect abandonment events and drop counters.
