---
id: hyp-ringbuffer-rewrites
title: Contiguous RingFifo beats std::deque for the reference-chain hot queues on allocations, not CPU; measure container A/Bs with the truncation source pinned
kind: finding
tags: [reference-chains, allocation, harness, measurement]
applies_to: [ddprof-lib/src/main/cpp/referenceChains.h]
source: refchain-selfopt/hyp-ringbuffer-rewrites
status: active
recorded: 2026-12-18
valid_at: 2026-12-18
---


The reference-chain tracker's hot queues (`_pending_expand`, `_priority_expand`,
`_static_anchor_fresh_queue`) originally used `std::deque`, whose chunk nodes allocated on
every growth burst of the admission/drain paths. Replacing them with a contiguous-array FIFO
(one vector + head/size cursors, live range always contiguous, relocated or grown on edge
contact) removed the chunk-node allocation churn: 148 -> 79 allocations per full pass in the
root-enumeration scenario, and it enables O(1) batch copies out of the live range.

CPU is neutral: a same-workload A/B (identical full pass, stable runs) measured deque 103.0M ns
vs RingFifo 104.6M ns. An earlier -44% cpu claim for the same change was an artifact: the two
measurements were taken with the pass truncating at different points because the perf harness's
untuned pause-target default lands mid-expansion and truncates at a load-dependent point. Any
container or pacing A/B on this harness must pin the truncation source (`pausetarget=0` in the
scenario args) or it compares different amounts of work.

Corollary: the deque it replaced handled an empty container correctly; the replacement must
guard the zero-capacity edge (`push_front` on a never-pushed queue underflowed the head index
and wrote out of bounds - caught by review, fixed with an initial-capacity floor in the growth
helper).
