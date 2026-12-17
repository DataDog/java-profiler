---
id: class-tag-mint-via-getormint
title: Class-tag minting must go through ClassTagAllocator::getOrMint() (GetTag/SetTag under one mutex)
kind: finding
tags: [jvmti, tags, concurrency, refchains, liveness]
applies_to: [ddprof-lib/src/main/cpp/classTagAllocator.h]
source: feedback-1/find-c9-classtag-race
check: grep -qF "MutexLocker locker(mint_lock)" ddprof-lib/src/main/cpp/classTagAllocator.h
status: active
recorded: 2026-12-11
valid_at: 2026-12-11
---


JVMTI has no compare-and-set for tags. Two subsystems tag class objects and can race on the same
class: the reference-chain tracker (`ReferenceChainTracker::resolveLoadedClasses()` in
`ddprof-lib/src/main/cpp/referenceChainWalk.cpp`) and
`LivenessTracker::mintStableClassTagIfNeeded()` in `ddprof-lib/src/main/cpp/livenessTracker.cpp`.
Both call `ClassTagAllocator::getOrMint()`. A bare GetTag -> mint -> SetTag sequence loses updates:
one caller keeps a tag the class object no longer carries, which silently breaks attribution for
that class for the rest of the session (no crash).

`ClassTagAllocator::getOrMint()` (`ddprof-lib/src/main/cpp/classTagAllocator.h`) runs the sequence
under a function-local `Mutex` (`mint_lock`). It is a blocking mutex, not a spinlock, because it is
held across JVMTI calls and application threads can be callers. New class-tag minting sites must
use it. Evidence: proven from source (`getOrMint()`, both call sites above).

`ClassTagGetOrMintRaceTest.ConcurrentCallersAgreeOnOneTag`
(`ddprof-lib/src/test/cpp/referenceChainsCoreTests.inc`) pins it: 8 threads race on one untagged
class through a mock GetTag that sleeps while the tag is 0, and every caller must return the tag
the class ends up carrying. That it fails without the lock is inferred from the test's design, not
re-run when this memory was written.
