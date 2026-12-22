/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "referenceChainsBatchTestSupport.h"

TEST_F(ReferenceChainsBfsTest, StaleRootAttributionUpgradesOnRediscovery) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    // Synthetic stack-local root: admitted, root-attached (parent_tag == 0), its owning frame has
    // since "gone away" from the design doc's scenario (nothing further to model here - the entry
    // simply stays as-is until a more durable root is discovered).
    jlong tag = 1;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, tag, /*parent_tag=*/0, /*depth=*/0,
        FrontierEntryState::EXPANDED, JVMTI_HEAP_REFERENCE_STACK_LOCAL));

    // A second, equally-or-less durable root discovery does not overwrite the recorded root_kind.
    EXPECT_FALSE(ReferenceChainsTestAccessor::maybeUpgradeRootAttachedRootKind(
        frontier, tag, JVMTI_HEAP_REFERENCE_JNI_LOCAL));
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(tag, &entry));
    EXPECT_EQ(JVMTI_HEAP_REFERENCE_STACK_LOCAL, entry.root_kind);

    // A durable root (JNI global) attaching to the same object upgrades it.
    EXPECT_TRUE(ReferenceChainsTestAccessor::maybeUpgradeRootAttachedRootKind(
        frontier, tag, JVMTI_HEAP_REFERENCE_JNI_GLOBAL));
    ASSERT_TRUE(frontier->lookup(tag, &entry));
    EXPECT_EQ(JVMTI_HEAP_REFERENCE_JNI_GLOBAL, entry.root_kind);
    EXPECT_EQ(0, entry.parent_tag); // still root-attached, unchanged

    // An even less durable root discovered afterwards cannot downgrade it.
    EXPECT_FALSE(ReferenceChainsTestAccessor::maybeUpgradeRootAttachedRootKind(
        frontier, tag, JVMTI_HEAP_REFERENCE_MONITOR));
    ASSERT_TRUE(frontier->lookup(tag, &entry));
    EXPECT_EQ(JVMTI_HEAP_REFERENCE_JNI_GLOBAL, entry.root_kind);

    tracker->stop();
}

// Exercises the invariant conflict that durability re-verification exists to catch: a non-root
// entry (parent_tag != 0) rediscovered as if via a root context must never have its root_kind
// overwritten - doing so would leave a non-zero root_kind on an entry nothing else treats as
// root-attached (referenceChains.h's FrontierEntry::root_kind comment), since this mutator never
// touches parent_tag.
TEST_F(ReferenceChainsBfsTest, NonRootAttachedEntryNeverUpgraded) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    // Parent Y (root-attached) and child X, admitted the way frontier re-expansion admits a
    // non-root child: non-root (parent_tag == Y's tag), root_kind == 0.
    jlong yTag = 1;
    jlong xTag = 2;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, yTag, /*parent_tag=*/0, /*depth=*/0,
        FrontierEntryState::EXPANDED, JVMTI_HEAP_REFERENCE_JNI_GLOBAL));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, xTag, /*parent_tag=*/yTag, /*depth=*/1,
        FrontierEntryState::EXPANDED, /*root_kind=*/0));

    // Re-expanding Y rediscovers an edge to X (already tracked) - even if this rediscovery is
    // (incorrectly) attempted with a durable root_kind, it must be rejected because X is not
    // root-attached.
    EXPECT_FALSE(ReferenceChainsTestAccessor::maybeUpgradeRootAttachedRootKind(
        frontier, xTag, JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(xTag, &entry));
    EXPECT_EQ(0, entry.root_kind);
    EXPECT_EQ(yTag, entry.parent_tag);

    tracker->stop();
}

TEST_F(ReferenceChainsBfsTest, RotationSelectsOnlyTransientExpandedRootAttachedEntries) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    // Eligible: root-attached, EXPANDED, transient root_kind.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 1, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    // Not eligible: durable root_kind.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 2, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_JNI_GLOBAL));
    // Not eligible: transient but still FRONTIER, not yet EXPANDED.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 3, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_JNI_LOCAL));
    // Not eligible: transient root_kind but not root-attached.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 4, /*parent_tag=*/1, 1, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_JNI_LOCAL));
    // Eligible: root-attached, EXPANDED, transient (JNI local this time).
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 5, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_JNI_LOCAL));

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaleRootKindEntriesForRotation(10);
    std::sort(selected.begin(), selected.end());
    EXPECT_EQ((std::vector<jlong>{1, 5}), selected);

    // Selected tags are queued for re-expansion, exactly like an ordinary admission would queue a
    // newly-discovered tag.
    EXPECT_EQ(2u, ReferenceChainsTestAccessor::priorityExpandSize());

    tracker->stop();
}

// N transient-root_kind entries, rotation size R: every entry must be selected at least once within
// ceil(N/R) calls, regardless of where the cursor happened to start.
TEST_F(ReferenceChainsBfsTest, RotationCoversAllEntriesWithinCeilNOverR) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const int N = 10;
    const int R = 3;
    for (jlong tag = 1; tag <= N; tag++) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::EXPANDED,
            JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    }

    std::unordered_set<jlong> covered;
    int calls = (N + R - 1) / R;
    for (int i = 0; i < calls; i++) {
        std::vector<jlong> selected =
            ReferenceChainsTestAccessor::collectStaleRootKindEntriesForRotation(R);
        for (jlong tag : selected) {
            covered.insert(tag);
        }
    }
    EXPECT_EQ((size_t)N, covered.size());

    tracker->stop();
}

// collectStaleExpandedEntriesForRotation()'s own EXPANDED-only criterion is a strict superset of
// collectStaleRootKindEntriesForRotation()'s (which also requires parent_tag == 0 and a transient
// root_kind), and runPassManualWalk() calls the root-kind collector first, into the very same
// _priority_expand deque.
TEST_F(ReferenceChainsBfsTest, StaleExpandedRotationDoesNotDuplicateRootKindSelection) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    // Eligible for both collectors: EXPANDED, root-attached, transient root_kind - exactly the
    // overlap collectStaleRootKindEntriesForRotation() will pick up first.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 1, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    // Eligible only for the EXPANDED-only sweep: EXPANDED but not root-attached.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 2, /*parent_tag=*/1, 1, FrontierEntryState::EXPANDED,
        /*root_kind=*/0));

    std::vector<jlong> root_kind_selected =
        ReferenceChainsTestAccessor::collectStaleRootKindEntriesForRotation(
            ReferenceChainsTestAccessor::rootKindRotationBudget());
    EXPECT_EQ((std::vector<jlong>{1}), root_kind_selected);

    std::vector<jlong> stale_expanded_selected =
        ReferenceChainsTestAccessor::collectStaleExpandedEntriesForRotation(
            ReferenceChainsTestAccessor::staleExpandedRotationBudget());
    // Tag 1 is already queued from the root-kind collector above and must not be selected again;
    // tag 2 is newly discovered by this sweep.
    EXPECT_EQ((std::vector<jlong>{2}), stale_expanded_selected);

    std::vector<jlong> queued = ReferenceChainsTestAccessor::priorityExpandContents();
    EXPECT_EQ((std::vector<jlong>{1, 2}), queued);
    std::unordered_set<jlong> unique_queued(queued.begin(), queued.end());
    EXPECT_EQ(queued.size(), unique_queued.size());

    tracker->stop();
}

// A tag left over in _priority_expand from a prior pass's truncated expandFrontier() batch (see
// expandFrontier()'s own "leave the batch at the front of the source queue for a later pass to
// retry" comment) must also be skipped by collectStaleExpandedEntriesForRotation() - not just tags
// queued by collectStaleRootKindEntriesForRotation() earlier in the same call.
TEST_F(ReferenceChainsBfsTest, StaleExpandedRotationSkipsPreexistingQueueEntries) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 1, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));

    // Simulate a truncated batch from a prior pass still sitting at the front of _priority_expand,
    // without going through the root-kind collector at all - the leftover entry alone must still be
    // enough to suppress a duplicate.
    ReferenceChainsTestAccessor::pushPriorityExpand(1);

    std::vector<jlong> stale_expanded_selected =
        ReferenceChainsTestAccessor::collectStaleExpandedEntriesForRotation(
            ReferenceChainsTestAccessor::staleExpandedRotationBudget());
    EXPECT_TRUE(stale_expanded_selected.empty());

    std::vector<jlong> queued = ReferenceChainsTestAccessor::priorityExpandContents();
    EXPECT_EQ((std::vector<jlong>{1}), queued);

    tracker->stop();
}

// End-to-end proof of the prof-analyzer-hotdog-jb pod's actual leak shape: a static-field-rooted
// collection (like ProfileAnalyzer.LEAK_BUFFER) whose owning node is admitted and fully EXPANDED
// once, then has a *new* element appended to it afterward - mirroring a Java List field being
// mutated in place, never reassigned, well after admitStaticFieldRoots()'s one-time sweep.
TEST_F(ReferenceChainsBfsTest, RotationDiscoversLateElementOfExpandedStaticFieldCollectionWithoutSearchCompleting) {
    Arguments args;
    // budget=8 -> rotation_reserved_budget = min(8/2, 272) = 4, ordinary = 4: both slices non-zero,
    // unlike a budget=1 pattern which would zero out rotation's reserved slice entirely (min(0,
    // 272) == 0).
    ASSERT_FALSE(args.parse("referencechains=true:hops=5000:budget=8:firstpassbudget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    int classNode = addNode();
    int listNode = addNode();
    int seedChildNode = addNode();
    int lateChildNode = addNode();

    // Distractor chain: a long, independently root-seeded chain that never fully drains within this
    // test's bounded pass loops below, so the overall search always has forward progress available
    // and never reaches SearchState::COMPLETED (nor NO_PROGRESS_PASS_LIMIT-triggered ABANDONED)
    // purely as a side effect of this test's own loop bounds.
    const int kDistractorNodes = 500;
    std::vector<int> distractor(kDistractorNodes);
    for (int i = 0; i < kDistractorNodes; i++) {
        distractor[i] = addNode();
    }

    // addClass() captures classNode's address in node_tags' backing storage - must come after every
    // addNode() call above (including the distractor loop), or a later push_back reallocating
    // node_tags would silently leave this pointer dangling (indexOfNode() would then never match
    // it).
    addClass((void *)&node_tags[classNode], "Lcom/rc/statics/GrowingListHolder;");

    script = {
        // listNode is retained only via classNode's static field - the same shape as
        // DiscoversObjectRetainedOnlyByStaticField above.
        {JVMTI_HEAP_REFERENCE_STATIC_FIELD, classNode, listNode, -1},
        // listNode's one pre-existing element, discovered the first time listNode itself is
        // expanded.
        {JVMTI_HEAP_REFERENCE_FIELD, listNode, seedChildNode, -1},
        {JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, distractor[0], -1},
    };
    for (int i = 0; i + 1 < kDistractorNodes; i++) {
        script.push_back({JVMTI_HEAP_REFERENCE_FIELD, distractor[i], distractor[i + 1], -1});
    }

    // Phase 1: run passes until listNode has been fully expanded (its one pre-existing child
    // discovered), without ever letting the search complete.
    bool truncated = true;
    FrontierEntry listEntry{};
    bool listExpanded = false;
    for (int i = 0; i < 200 && !listExpanded; i++) {
        ASSERT_EQ(SearchState::RUNNING, tracker->searchState());
        ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
        jlong listTag = tags_ever_assigned[listNode];
        if (listTag != 0 && tracker->frontierTable()->lookup(listTag, &listEntry)
                && listEntry.state == FrontierEntryState::EXPANDED) {
            listExpanded = true;
        }
    }
    ASSERT_TRUE(listExpanded);
    ASSERT_NE(0, tags_ever_assigned[seedChildNode]);
    ASSERT_EQ(SearchState::RUNNING, tracker->searchState());

    // Phase 2: simulate a new element appended to the leaking static field's list *after*
    // listNode's one-time expansion - the exact "growing collection" shape found in the real pod's
    // leak generator.
    script.push_back({JVMTI_HEAP_REFERENCE_FIELD, listNode, lateChildNode, -1});

    for (int i = 0; i < 200 && tags_ever_assigned[lateChildNode] == 0; i++) {
        ASSERT_EQ(SearchState::RUNNING, tracker->searchState());
        ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    }

    // The late element was discovered purely via rotation re-expanding listNode - and, critically,
    // without the search ever completing (no dependency on a full heap walk finishing).
    ASSERT_NE(0, tags_ever_assigned[lateChildNode]);
    EXPECT_EQ(SearchState::RUNNING, tracker->searchState());

    std::vector<u32> chain;
    ASSERT_TRUE(tracker->frontierTable()->reconstructChain(
            tags_ever_assigned[lateChildNode], &chain));
    FrontierEntry lateEntry{};
    ASSERT_TRUE(tracker->frontierTable()->lookup(
            tags_ever_assigned[lateChildNode], &lateEntry));
    EXPECT_EQ(tags_ever_assigned[listNode], lateEntry.parent_tag);

    tracker->stop();
}

// Proof of the fix for the actual prof-analyzer-hotdog-jb stall:
// collectStaleExpandedEntriesForRotation() (referenceChains.cpp) used to always rescan
// FrontierTable slots starting from tag 1, unlike its sibling
// collectStaleRootKindEntriesForRotation() which already carried its own persistent cursor.
TEST_F(ReferenceChainsBfsTest, StaleExpandedRotationCoversHighTagEntryBehindLowTagPopulationWithinBoundedPasses) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const int lowTagBudget = ReferenceChainsTestAccessor::staleExpandedRotationBudget();
    // Comfortably above the 256-entry cap, so the low-tag population alone would fill every sweep
    // before an always-from-1 scan could ever reach the high-tag entry below - mirrors a real
    // multi-GiB heap's frontier table, which accumulates far more than 256 long-lived, perpetually-
    // EXPANDED entries (bootstrap classes, caches, etc.) well before any one leak-candidate class
    // even loads.
    const int lowTagPopulation = lowTagBudget + 50;
    for (jlong tag = 1; tag <= lowTagPopulation; tag++) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::EXPANDED,
            JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    }

    // The leak candidate's own owning node - e.g. LEAK_BUFFER's list, admitted via a static field
    // only once its class loads, well after the JVM's own bootstrap population already occupies
    // every low tag number.
    const jlong highTag = lowTagPopulation + 1;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, highTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));

    // Several simulated passes: each iteration mirrors one real pass -
    // collectStaleExpandedEntriesForRotation() runs once, then clearPriorityExpand() mirrors
    // expandFrontier() having drained whatever it selected before the next pass's sweep resumes
    // from the cursor.
    const int table_size = lowTagPopulation + 1;
    const int calls = (table_size + lowTagBudget - 1) / lowTagBudget;
    bool highTagSelected = false;
    std::unordered_set<jlong> covered;
    for (int pass = 0; pass < calls && !highTagSelected; pass++) {
        std::vector<jlong> selected =
            ReferenceChainsTestAccessor::collectStaleExpandedEntriesForRotation(
                lowTagBudget);
        for (jlong tag : selected) {
            covered.insert(tag);
            if (tag == highTag) {
                highTagSelected = true;
            }
        }
        ReferenceChainsTestAccessor::clearPriorityExpand();
    }

    EXPECT_TRUE(highTagSelected)
        << "highTag was never selected within ceil(table_size / max_count) "
           "passes - the fix's coverage guarantee does not hold";
    EXPECT_EQ((size_t)table_size, covered.size());

    tracker->stop();
}

// trackLeakAccumulation() - the admission-time hook (called from

TEST_F(ReferenceChainsBfsTest, TrackLeakAccumulationAggregatesBySignatureAndFanout) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987;
    constexpr u32 kParent1Klass = 100, kParent2Klass = 200;
    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});

    jlong parent1Tag = 1, parent2Tag = 2;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parent1Tag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kParent1Klass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parent2Tag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kParent2Klass));

    // 3 children of the watched leaf klass under parent1, 1 under parent2 - each call simulates one
    // admission (the childTag argument is only used by production code for logging/future use, not
    // read by this method).
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parent1Tag, 10);
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parent1Tag, 11);
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parent1Tag, 12);
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parent2Tag, 20);

    EXPECT_EQ(3u, ReferenceChainsTestAccessor::leakSignatureTotal(kLeafKlass, kParent1Klass));
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakSignatureTotal(kLeafKlass, kParent2Klass));
    EXPECT_EQ(3u, ReferenceChainsTestAccessor::leakParentFanout(parent1Tag));
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(parent2Tag));

    tracker->stop();
}

TEST_F(ReferenceChainsBfsTest, TrackLeakAccumulationSkipsUnwatchedKlass) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({987});
    jlong parentTag = 1;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parentTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, /*class_tag=*/100));

    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, /*class_tag=*/555,
                                                        parentTag, 10);

    EXPECT_EQ(0u, ReferenceChainsTestAccessor::leakSignatureCount());
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::leakParentFanout(parentTag));

    tracker->stop();
}

TEST_F(ReferenceChainsBfsTest, TrackLeakAccumulationSkipsRootAttachedChild) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({987});

    // parent_tag == 0 - a root-attached leaf itself, nothing to attribute a container to.
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, 987, /*parent_tag=*/0, 10);

    EXPECT_EQ(0u, ReferenceChainsTestAccessor::leakSignatureCount());

    tracker->stop();
}

TEST_F(ReferenceChainsBfsTest, TrackLeakAccumulationSkipsWhenParentNotFound) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({987});

    // parent_tag=99 was never inserted - graceful no-op, not a crash.
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, 987, /*parent_tag=*/99, 10);

    EXPECT_EQ(0u, ReferenceChainsTestAccessor::leakSignatureCount());

    tracker->stop();
}

// Proof of the actual bug this design was found fixing: the classMap dictionary id (referrer_klass)
// for the exact same class can differ depending on which subsystem/generation resolved it (see
// class_tag's own comment, referenceChains.h, for the real-world case - "[B" resolving to two
// different classMap ids for LivenessTracker vs.
TEST_F(ReferenceChainsBfsTest, TrackLeakAccumulationMatchesByClassTagEvenWhenReferrerKlassDiffers) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafClassTag = 987;
    constexpr u32 kParentClassTag = 100;
    // Deliberately different, "wrong" classMap ids - simulating exactly the compaction/regeneration
    // scenario that broke referrer_klass-based matching.
    constexpr u32 kParentStaleReferrerKlass = 555555;
    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafClassTag});

    jlong parentTag = 1;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parentTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, kParentStaleReferrerKlass,
        kParentClassTag));

    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafClassTag,
                                                        parentTag, 10);

    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakSignatureTotal(kLeafClassTag,
                                                                   kParentClassTag));
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(parentTag));

    tracker->stop();
}

// collectLeakAccumulationCandidatesForRotation() - the two-tier design

// The central discriminating test for the whole design (per the "ubiquitous common leaf class held
// by many small unrelated parents" concern this design exists to solve): a signature with a LARGE
// but FLAT total (many unrelated parents, e.g. a common leaf class scattered across a real
// classpath) must NOT outrank a signature with a SMALLER but GROWING total (the actual leak) once a
// growth history exists - retained-size-style ranking alone would pick the wrong one every time.
TEST_F(ReferenceChainsBfsTest, LeakAccumulationRotationPrioritizesGrowingSignatureOverLargeFlatOne) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987;
    constexpr u32 kGrowingParentKlass = 100;  // signature A: the real leak
    constexpr u32 kUbiquitousParentKlass = 999; // signature B: common, but flat
    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});

    // Signature A: one parent, growing.
    jlong growingParentTag = 1;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, growingParentTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kGrowingParentKlass));

    // Signature B: 20 distinct, unrelated parents, each holding just 1-2 instances of the same
    // common leaf klass - a much LARGER total than A, but it will not grow between passes.
    constexpr int kUbiquitousParentCount = 20;
    std::vector<jlong> ubiquitousParentTags;
    for (int i = 0; i < kUbiquitousParentCount; i++) {
        jlong tag = 100 + i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::EXPANDED,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kUbiquitousParentKlass));
        ubiquitousParentTags.push_back(tag);
        ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, tag, 1000 + i);
    }
    // Pass 1: A has fanout 5, B has total 20 (20 parents x 1 each) - B is larger.
    for (int i = 0; i < 5; i++) {
        ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass,
                                                            growingParentTag, 2000 + i);
    }
    ReferenceChainsTestAccessor::collectLeakAccumulationCandidatesForRotation(
        ReferenceChainsTestAccessor::leakAccumulationRotationBudget());

    // Pass 2: B stays exactly flat (no new admissions); A grows from 5 to 8.
    for (int i = 0; i < 3; i++) {
        ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass,
                                                            growingParentTag, 3000 + i);
    }
    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectLeakAccumulationCandidatesForRotation(
            ReferenceChainsTestAccessor::leakAccumulationRotationBudget());

    ASSERT_EQ(1u, selected.size());
    EXPECT_EQ(growingParentTag, selected[0])
        << "the growing signature's parent must be selected, even though "
           "the flat-but-larger signature has a much bigger absolute total";

    tracker->stop();
}

TEST_F(ReferenceChainsBfsTest, LeakAccumulationRotationRanksByFanoutWithinWinningSignature) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987, kParentKlass = 100;
    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});

    jlong lowFanoutTag = 1, highFanoutTag = 2;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, lowFanoutTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kParentKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, highFanoutTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kParentKlass));

    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, lowFanoutTag, 10);
    for (int i = 0; i < 5; i++) {
        ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass,
                                                            highFanoutTag, 20 + i);
    }

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectLeakAccumulationCandidatesForRotation(10);
    ASSERT_EQ(2u, selected.size());
    EXPECT_EQ(highFanoutTag, selected[0]) << "higher fanout ranks first";
    EXPECT_EQ(lowFanoutTag, selected[1]);

    tracker->stop();
}

TEST_F(ReferenceChainsBfsTest, LeakAccumulationRotationRespectsMaxCountAndDedup) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987, kParentKlass = 100;
    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});

    jlong tag1 = 1, tag2 = 2, tag3 = 3;
    for (jlong tag : {tag1, tag2, tag3}) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::EXPANDED,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kParentKlass));
        ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, tag, 10);
    }
    // tag2 already queued from an earlier collector this same pass - must be skipped even though it
    // qualifies structurally.
    ReferenceChainsTestAccessor::pushPriorityExpand(tag2);

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectLeakAccumulationCandidatesForRotation(
            /*max_count=*/1);
    EXPECT_EQ(1u, selected.size()) << "capped at max_count";
    EXPECT_NE(tag2, selected[0]) << "already-queued tag must not be re-selected";

    tracker->stop();
}

// Reversed on round-4 pod evidence (ev-leaktag-onpod-round4): the previous EXPANDED-only selection
// made the targeted tier select ZERO every pass on a live leak - the growing holders are
// un-expanded FRONTIER-state backlog entries that the starved pending lane never reaches (a 127k
// backlog at ~120-200 objects/min).
TEST_F(ReferenceChainsBfsTest, LeakAccumulationRotationSelectsUnexpandedFrontierParentAheadOfBacklog) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987, kParentKlass = 100;
    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});

    // Stale re-walks already sitting in the priority lane (push_back, as the other two collectors
    // do).
    ReferenceChainsTestAccessor::pushPriorityExpand(900);
    ReferenceChainsTestAccessor::pushPriorityExpand(901);

    jlong notYetExpandedTag = 1, expandedLowFanoutTag = 2;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, notYetExpandedTag, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kParentKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, expandedLowFanoutTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kParentKlass));
    for (int i = 0; i < 10; i++) {
        ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass,
                                                            notYetExpandedTag, 10 + i);
    }
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass,
                                                        expandedLowFanoutTag, 100);

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectLeakAccumulationCandidatesForRotation(10);
    ASSERT_EQ(2u, selected.size());
    EXPECT_EQ(notYetExpandedTag, selected[0])
        << "the FRONTIER-state parent qualifies and outranks the "
           "lower-fanout EXPANDED one";
    EXPECT_EQ(expandedLowFanoutTag, selected[1]);

    std::vector<jlong> queue = ReferenceChainsTestAccessor::priorityExpandContents();
    ASSERT_GE(queue.size(), 4u);
    EXPECT_EQ(notYetExpandedTag, queue[0])
        << "the targeted un-expanded holder must JUMP the backlog, not "
           "queue behind the stale re-walks";
    EXPECT_EQ(expandedLowFanoutTag, queue[1])
        << "selection order must be preserved at the head (fanout rank)";
    EXPECT_EQ(900, queue[2]);
    EXPECT_EQ(901, queue[3]);

    tracker->stop();
}

TEST_F(ReferenceChainsBfsTest, LeakAccumulationRotationReturnsEmptyWhenNothingHasGrownSincePreviousPass) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987, kParentKlass = 100;
    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});

    jlong parentTag = 1;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parentTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kParentKlass));
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parentTag, 10);

    // First call establishes the baseline (delta == total, since there is no prior snapshot) and
    // selects it.
    std::vector<jlong> firstPass =
        ReferenceChainsTestAccessor::collectLeakAccumulationCandidatesForRotation(10);
    ASSERT_EQ(1u, firstPass.size());
    ReferenceChainsTestAccessor::clearPriorityExpand();

    // Second call, nothing new admitted - delta is now 0 for every signature, so nothing should be
    // selected.
    std::vector<jlong> secondPass =
        ReferenceChainsTestAccessor::collectLeakAccumulationCandidatesForRotation(10);
    EXPECT_TRUE(secondPass.empty())
        << "no signature grew since the previous pass's snapshot";

    tracker->stop();
}

TEST_F(ReferenceChainsBfsTest, LeakAccumulationRotationReturnsEmptyWhenNoSignaturesTracked) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectLeakAccumulationCandidatesForRotation(10);
    EXPECT_TRUE(selected.empty());

    tracker->stop();
}

// seedLeakAccumulationForNewlyWatchedKlass() - the cold-start fix: retroactively

TEST_F(ReferenceChainsBfsTest, SeedLeakAccumulationPopulatesFromAlreadyAdmittedEntries) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987, kParentKlass = 100;
    // Entries inserted directly (as if admitted by an earlier pass), with no watched klass_id set
    // at all yet at insertion time - trackLeakAccumulation() was never called for any of these.
    jlong parentTag = 1;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parentTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kParentKlass));
    for (int i = 0; i < 4; i++) {
        jlong childTag = 10 + i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, childTag, parentTag, 1, FrontierEntryState::EXPANDED,
            /*root_kind=*/0, /*referrer_klass=*/0, kLeafKlass));
    }
    ASSERT_EQ(0u, ReferenceChainsTestAccessor::leakSignatureCount())
        << "nothing tracked yet - trackLeakAccumulation() was never called";

    ReferenceChainsTestAccessor::seedLeakAccumulationForNewlyWatchedKlass(kLeafKlass);

    EXPECT_EQ(4u, ReferenceChainsTestAccessor::leakSignatureTotal(kLeafKlass, kParentKlass));
    EXPECT_EQ(4u, ReferenceChainsTestAccessor::leakParentFanout(parentTag));

    tracker->stop();
}

TEST_F(ReferenceChainsBfsTest, SeedLeakAccumulationSkipsNonMatchingAndNonExpandedEntries) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987, kOtherKlass = 555, kParentKlass = 100;
    jlong parentTag = 1;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parentTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kParentKlass));
    // Wrong class - must not be counted.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 10, parentTag, 1, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kOtherKlass));
    // Right class, but still FRONTIER (not yet EXPANDED) - must not be counted.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 11, parentTag, 1, FrontierEntryState::FRONTIER,
        /*root_kind=*/0, /*referrer_klass=*/0, kLeafKlass));
    // Right class, root-attached (no real parent) - must not be counted.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 12, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kLeafKlass));

    ReferenceChainsTestAccessor::seedLeakAccumulationForNewlyWatchedKlass(kLeafKlass);

    EXPECT_EQ(0u, ReferenceChainsTestAccessor::leakSignatureCount());

    tracker->stop();
}

// trackLeakAccumulation()'s ancestor walk stops at the first ancestor whose ancestors were already
// recorded. A seeded entry has not had its ancestors recorded, so the walk must continue past it.
TEST_F(ReferenceChainsBfsTest, TrackLeakAccumulationWalksPastSeededAncestor) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987, kParentKlass = 100, kMidKlass = 200, kRootKlass = 300;
    // root(1) <- mid(2) <- parent(3); leaf(4) hangs directly off mid.
    jlong rootTag = 1, midTag = 2, parentTag = 3, leafUnderMidTag = 4;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, rootTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kRootKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, midTag, rootTag, 1, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kMidKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parentTag, midTag, 2, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kParentKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, leafUnderMidTag, midTag, 2, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kLeafKlass));

    // Seed adds mid as a direct parent without walking its ancestors.
    ReferenceChainsTestAccessor::seedLeakAccumulationForNewlyWatchedKlass(kLeafKlass);
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(midTag));
    ASSERT_EQ(0u, ReferenceChainsTestAccessor::leakParentFanout(rootTag));

    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parentTag, 10);

    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(parentTag));
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(midTag))
        << "the ancestor walk adds missing entries only, it does not bump existing ones";
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(rootTag))
        << "the walk must not stop at the seeded mid entry";

    tracker->stop();
}

// Once an ancestor walk has passed an entry, later walks through it stop there; the chain recorded
// for siblings is the same as with a full walk. Erasing root after the first walk makes the stop
// observable: a later walk that went past mid would add root back.
TEST_F(ReferenceChainsBfsTest, TrackLeakAccumulationSiblingsShareRecordedAncestors) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987, kParentKlass = 100, kMidKlass = 200, kRootKlass = 300;
    // root(1) <- mid(2) <- parent1(3), parent2(4)
    jlong rootTag = 1, midTag = 2, parent1Tag = 3, parent2Tag = 4;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, rootTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kRootKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, midTag, rootTag, 1, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kMidKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parent1Tag, midTag, 2, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kParentKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parent2Tag, midTag, 2, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kParentKlass));

    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parent1Tag, 10);
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parent1Tag, 11);
    ASSERT_EQ(2u, ReferenceChainsTestAccessor::leakParentFanout(parent1Tag));
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(midTag));
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(rootTag));

    ReferenceChainsTestAccessor::eraseLeakParentFanout(rootTag);
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parent2Tag, 20);

    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(parent2Tag));
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(midTag));
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::leakParentFanout(rootTag))
        << "the walk from parent2 must stop at mid, whose ancestors were already recorded";

    tracker->stop();
}

// AC1.3 at full entry granularity: the three ancestor-walk outcomes each fail at a named
// assertion if their branch is removed. The early stop keys on ancestors_recorded, never mere
// presence.
TEST_F(ReferenceChainsBfsTest, TrackLeakAccumulationAncestorOutcomesKeepFanoutAndSignature) {
    BatchTrackerGuard guard("referencechains=true:hops=64:budget=64");
    ReferenceChainTracker *tracker = guard.tracker();
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987, kParentKlass = 100, kMidKlass = 200, kRootKlass = 300;
    // root(1) <- mid(2) <- parent(3); leaf(4) hangs directly off mid.
    jlong rootTag = 1, midTag = 2, parentTag = 3, leafUnderMidTag = 4;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, rootTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kRootKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, midTag, rootTag, 1, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kMidKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parentTag, midTag, 2, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kParentKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, leafUnderMidTag, midTag, 2, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kLeafKlass));

    // Seed makes mid a fanout parent without recording its ancestors.
    ReferenceChainsTestAccessor::seedLeakAccumulationForNewlyWatchedKlass(kLeafKlass);
    u64 seededKey = 0;
    u32 seededFanout = 0;
    bool seededRecorded = true;
    ASSERT_TRUE(ReferenceChainsTestAccessor::leakParentFanoutEntry(
        midTag, &seededKey, &seededFanout, &seededRecorded));
    EXPECT_EQ(ReferenceChainsTestAccessor::leakSignatureKeyForTest(kLeafKlass, kMidKlass),
              seededKey);
    EXPECT_EQ(1u, seededFanout);
    EXPECT_FALSE(seededRecorded);

    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parentTag, 10);

    // (a) Missing ancestor root: inserted with the walked child's signature, fanout 1,
    // ancestors recorded.
    u64 rootKey = 0;
    u32 rootFanout = 0;
    bool rootRecorded = false;
    ASSERT_TRUE(ReferenceChainsTestAccessor::leakParentFanoutEntry(
        rootTag, &rootKey, &rootFanout, &rootRecorded))
        << "(b) the walk must continue past the seeded mid entry";
    EXPECT_EQ(ReferenceChainsTestAccessor::leakSignatureKeyForTest(kLeafKlass, kParentKlass),
              rootKey);
    EXPECT_EQ(1u, rootFanout);
    EXPECT_TRUE(rootRecorded);

    // (b) Existing unrecorded ancestor mid: only ancestors_recorded flips; its seeded fanout
    // and signature survive the walk.
    u64 midKey = 0;
    u32 midFanout = 0;
    bool midRecorded = false;
    ASSERT_TRUE(ReferenceChainsTestAccessor::leakParentFanoutEntry(
        midTag, &midKey, &midFanout, &midRecorded));
    EXPECT_EQ(ReferenceChainsTestAccessor::leakSignatureKeyForTest(kLeafKlass, kMidKlass),
              midKey) << "the ancestor walk must not overwrite an existing entry's signature_key";
    EXPECT_EQ(1u, midFanout) << "the ancestor walk must not bump an existing entry's fanout";
    EXPECT_TRUE(midRecorded);

    // (c) A later walk stops at the flagged mid entry: erased root stays absent and mid keeps
    // its fanout.
    ReferenceChainsTestAccessor::eraseLeakParentFanout(rootTag);
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parentTag, 11);
    u64 absentKey = 0;
    u32 absentFanout = 0;
    bool absentRecorded = false;
    EXPECT_FALSE(ReferenceChainsTestAccessor::leakParentFanoutEntry(
        rootTag, &absentKey, &absentFanout, &absentRecorded))
        << "the walk must stop at mid, whose ancestors were already recorded";
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(midTag));
}

TEST_F(ReferenceChainsBfsTest, SeedLeakAccumulationComposesWithOngoingIncrementalUpdates) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr u32 kLeafKlass = 987, kParentKlass = 100;
    jlong parentTag = 1;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, parentTag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0, kParentKlass));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 10, parentTag, 1, FrontierEntryState::EXPANDED,
        /*root_kind=*/0, /*referrer_klass=*/0, kLeafKlass));

    // Retroactive seed sees the one pre-existing child.
    ReferenceChainsTestAccessor::seedLeakAccumulationForNewlyWatchedKlass(kLeafKlass);
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(parentTag));

    // A genuinely new admission after watching starts must add on top of the retroactive baseline,
    // not reset or double it.
    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, parentTag, 11);

    EXPECT_EQ(2u, ReferenceChainsTestAccessor::leakParentFanout(parentTag));
    EXPECT_EQ(2u, ReferenceChainsTestAccessor::leakSignatureTotal(kLeafKlass, kParentKlass));

    tracker->stop();
}

// Smoke test simulating the hotdog pod conditions that starved BFS:


// ---------------------------------------------------------------------------------------------
// At-risk FIFO requeue under journal overflow. A selected-anchor walk that meets a full journal
// restores its resolved-but-unwalked drained entries to the FIFO front BEFORE the scope replays
// the accepted prefix's deferred at-risk pushes, so the older entries keep their turn and the
// deferred pushes can neither overshoot the FIFO cap nor a class quota.
// ---------------------------------------------------------------------------------------------

namespace {

using T9RAcc = ReferenceChainsTestAccessor;
using T9RAtRisk = ReferenceChainsTestAccessor::AtRiskAnchor;

// ReferenceChainTracker::STATIC_ANCHOR_FIFO_DRAIN / STATIC_ANCHOR_FIFO_CAP are private.
constexpr int kT9RDrain = 16;
constexpr size_t kT9RFifoCap = 1024;
// Anchors walked normally before the journal fills at the next walk.
constexpr int kT9RWalked = 2;

// Fills the live scope's journal from inside a FollowReferences call (the walk of the anchor that
// follows the kT9RWalked accepted ones) and records which object each call was seeded from.
struct T9RJournalFill {
    static inline int fill_on_follow_call = -1; // 0-based call to fill before
    static inline int follow_calls = 0;
    static inline jlong holder_tag = 0;
    static inline jlong holder_class_tag = -9201;
    static inline u32 count_after_fill = 0;
    static inline std::vector<jobject> follow_seeds;

    static void reset(ReferenceChainTracker *tracker = nullptr) {
        fill_on_follow_call = -1;
        follow_calls = 0;
        holder_tag = 0;
        count_after_fill = 0;
        follow_seeds.clear();
        if (tracker != nullptr) {
            T9RAcc::setLocalStagingBudgetOverrideForTest(0);
        }
    }

    // Keep the fixture entry used by count assertions; LOCAL fill reports are intentionally
    // unbounded so tests can exercise the journal's overflow behavior.
    static void seedHolder(ReferenceChainTracker *tracker) {
        T9RAcc::setLocalStagingBudgetOverrideForTest(0xFFFFFFFFu);
        holder_tag = tracker->nextTag();
        T9RAcc::primeClassShapeForTest(holder_class_tag, false);
        ASSERT_TRUE(T9RAcc::insertFrontierEntry(
            tracker->frontierTable(), holder_tag, /*parent_tag=*/1, /*depth=*/1,
            FrontierEntryState::FRONTIER, JVMTI_HEAP_REFERENCE_STACK_LOCAL, 0,
            holder_class_tag));
    }

    static void fill(const void *user_data) {
        auto *ctx = const_cast<ReferenceChainPassContext *>(
            static_cast<const ReferenceChainPassContext *>(user_data));
        count_after_fill = static_cast<u32>(T9RAcc::fillAnchorJournalForTest(
            *ctx, AnchorObservationBuffer::CAPACITY));
    }
};

jvmtiError JNICALL t9RFollow(jvmtiEnv *env, jint heap_filter, jclass klass,
                             jobject initial_object, const jvmtiHeapCallbacks *callbacks,
                             const void *user_data) {
    T9RJournalFill::follow_seeds.push_back(initial_object);
    if (T9RJournalFill::follow_calls++ == T9RJournalFill::fill_on_follow_call) {
        T9RJournalFill::fill(user_data);
    }
    return ReferenceChainsMockHeap::mock_FollowReferences(env, heap_filter, klass, initial_object,
                                                          callbacks, user_data);
}

// Restores the shared mock/tracker state on every exit, including a failed ASSERT.
struct T9RTestGuard {
    ReferenceChainsMockHeap &fixture;
    explicit T9RTestGuard(ReferenceChainsMockHeap &f) : fixture(f) {}
    ~T9RTestGuard() {
        fixture.jvmti_tbl.FollowReferences = &ReferenceChainsMockHeap::mock_FollowReferences;
        ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
        T9RJournalFill::reset(tracker);
        tracker->releaseAllThreadObjects(&fixture.mock_jni);
        tracker->stop();
    }
};

// kT9RDrain chain-attached anchors, each with two durable-rooted holders it would demote (one
// FIELD edge per holder). The anchors are the oldest at-risk FIFO entries (class 0 = the class the
// walk's own pushes use for these classless edges).
struct T9RAtRiskScenario {
    jlong anchor[kT9RDrain];
    jlong holder[kT9RDrain][2];
};

void t9RBuildAtRiskScenario(ReferenceChainsMockHeap &f, ReferenceChainTracker *tracker,
                            T9RAtRiskScenario *s) {
    FrontierTable *frontier = tracker->frontierTable();
    ASSERT_EQ(0u, tracker->classTags()->resolve(0)) << "classless edges must push class 0";
    const jlong root_tag = 1000;
    ASSERT_TRUE(T9RAcc::insertFrontierEntry(frontier, root_tag, 0, 0, FrontierEntryState::FRONTIER,
                                            JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    std::vector<int> anchor_node;
    std::vector<int> holder_node;
    for (int i = 0; i < kT9RDrain; i++) {
        anchor_node.push_back(f.addNode());
        holder_node.push_back(f.addNode());
        holder_node.push_back(f.addNode());
    }
    for (int i = 0; i < kT9RDrain; i++) {
        s->anchor[i] = 1001 + i;
        f.node_tags[anchor_node[i]] = s->anchor[i];
        ASSERT_TRUE(T9RAcc::insertFrontierEntry(frontier, s->anchor[i], root_tag, 1,
                                                FrontierEntryState::FRONTIER, 0));
        for (int j = 0; j < 2; j++) {
            s->holder[i][j] = 2000 + 2 * i + j;
            f.node_tags[holder_node[2 * i + j]] = s->holder[i][j];
            ASSERT_TRUE(T9RAcc::insertFrontierEntry(
                frontier, s->holder[i][j], 0, 0, FrontierEntryState::FRONTIER,
                JVMTI_HEAP_REFERENCE_STATIC_FIELD));
            f.script.push_back(
                {JVMTI_HEAP_REFERENCE_FIELD, anchor_node[i], holder_node[2 * i + j], -1});
        }
        T9RAcc::pushStaticAnchorFifoForTest(s->anchor[i], 0);
    }
}

// Runs one pass whose selected-anchor walk meets a full journal at its kT9RWalked-th anchor.
void t9RRunOverflowPass(ReferenceChainsMockHeap &f, ReferenceChainTracker *tracker) {
    T9RJournalFill::reset(tracker);
    T9RJournalFill::seedHolder(tracker);
    ASSERT_FALSE(::testing::Test::HasFatalFailure());
    T9RJournalFill::fill_on_follow_call = kT9RWalked;
    f.jvmti_tbl.FollowReferences = &t9RFollow;
    T9RAcc::setRootEnumRawStateForTest(0, 0);
    bool truncated = false;
    ASSERT_TRUE(tracker->runPass(&f.mock_jvmti, &f.mock_jni, &truncated));
    ASSERT_EQ(AnchorObservationBuffer::CAPACITY, T9RJournalFill::count_after_fill)
        << "the anchor walk must have been the one that met the full journal";
    EXPECT_TRUE(truncated);
    EXPECT_EQ(0u, T9RAcc::journalCountForTest());
}

// Drains the whole FIFO and checks: unwalked anchors (original drained order, whatever order the
// resolution used) first, then the older entries behind them, then only as many of the walked
// anchors' deferred pushes as the cap/quota leave room for; no total or class overshoot. Restores
// the FIFO so the caller can run a retry pass.
void t9RCheckRequeueBeforePushes(const T9RAtRiskScenario &s, const std::vector<size_t> &walked_order,
                                 const std::vector<T9RAtRisk> &older, size_t free_slots) {
    std::vector<bool> walked(kT9RDrain, false);
    for (int w = 0; w < kT9RWalked; w++) {
        walked[walked_order[w]] = true;
    }
    std::vector<jlong> expected;
    for (int i = 0; i < kT9RDrain; i++) {
        if (!walked[i]) {
            expected.push_back(s.anchor[i]);
        }
    }
    for (const T9RAtRisk &entry : older) {
        expected.push_back(entry.tag);
    }
    std::vector<jlong> pushes;
    for (int w = 0; w < kT9RWalked; w++) {
        pushes.push_back(s.holder[walked_order[w]][0]);
        pushes.push_back(s.holder[walked_order[w]][1]);
    }
    ASSERT_GT(pushes.size(), free_slots) << "the scenario must offer more pushes than room";
    for (size_t i = 0; i < free_slots; i++) {
        expected.push_back(pushes[i]);
    }

    std::vector<T9RAtRisk> actual;
    T9RAcc::drainStaticAnchorFifoForTest(2 * (int)kT9RFifoCap, actual);
    EXPECT_LE(actual.size(), kT9RFifoCap) << "the FIFO cap was overshot";
    std::map<u32, u32> per_class;
    for (const T9RAtRisk &entry : actual) {
        per_class[entry.klass_id]++;
    }
    for (const auto &kv : per_class) {
        EXPECT_LE(kv.second, T9RAcc::kAtRiskPerKlassCap) << "class " << kv.first << " overshot";
    }
    ASSERT_EQ(expected.size(), actual.size());
    for (size_t i = 0; i < expected.size(); i++) {
        EXPECT_EQ(expected[i], actual[i].tag) << "FIFO position " << i;
    }
    T9RAcc::requeueStaticAnchorFifoFrontForTest(actual);
}

// After the overflow pass the rejected demotions were not performed; the retry pass walks the
// requeued anchors first and delivers them.
void t9RCheckRejectedDemotionsDeliveredOnRetry(ReferenceChainsMockHeap &f,
                                               ReferenceChainTracker *tracker,
                                               const T9RAtRiskScenario &s,
                                               const std::vector<size_t> &walked_order) {
    FrontierTable *frontier = tracker->frontierTable();
    std::vector<bool> walked(kT9RDrain, false);
    for (int w = 0; w < kT9RWalked; w++) {
        walked[walked_order[w]] = true;
    }
    FrontierEntry entry{};
    for (int i = 0; i < kT9RDrain; i++) {
        for (int j = 0; j < 2; j++) {
            ASSERT_TRUE(frontier->lookup(s.holder[i][j], &entry));
            EXPECT_EQ(walked[i] ? s.anchor[i] : 0, entry.parent_tag)
                << "anchor " << i << " holder " << j
                << (walked[i] ? ": accepted demotion applied" : ": rejected demotion performed");
        }
    }
    T9RJournalFill::reset(tracker);
    f.jvmti_tbl.FollowReferences = &ReferenceChainsMockHeap::mock_FollowReferences;
    f.gotw_resolution_order.clear();
    T9RAcc::setRootEnumRawStateForTest(0, 0);
    bool truncated = false;
    ASSERT_TRUE(tracker->runPass(&f.mock_jvmti, &f.mock_jni, &truncated));
    for (int i = 0; i < kT9RDrain; i++) {
        for (int j = 0; j < 2; j++) {
            ASSERT_TRUE(frontier->lookup(s.holder[i][j], &entry));
            EXPECT_EQ(s.anchor[i], entry.parent_tag)
                << "anchor " << i << " holder " << j << " not delivered by the retry";
        }
    }
}

std::vector<T9RAtRisk> t9RPushOlderEntries(const std::vector<std::pair<u32, u32>> &class_counts) {
    std::vector<T9RAtRisk> older;
    jlong tag = 5000;
    for (const auto &cc : class_counts) {
        for (u32 i = 0; i < cc.second; i++) {
            T9RAcc::pushStaticAnchorFifoForTest(tag, cc.first);
            older.push_back(T9RAtRisk{tag, cc.first});
            tag++;
        }
    }
    return older;
}

std::vector<size_t> t9RIdentityOrder() {
    std::vector<size_t> order;
    for (int i = 0; i < kT9RDrain; i++) {
        order.push_back((size_t)i);
    }
    return order;
}

} // namespace

// FIFO at its 1024 cap; the walk overflows after two anchors. The 14 unwalked anchors return to the
// front (freeing exactly the slots the drain took), so the walked anchors' four deferred pushes
// find room for only two; had they been replayed first, the requeue would overshoot the cap.
TEST_F(ReferenceChainsBfsTest, AtRiskFullFifoPartialOverflowRequeuesBeforeDeferredPushes) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    T9RTestGuard guard(*this);

    T9RAtRiskScenario s;
    t9RBuildAtRiskScenario(*this, tracker, &s);
    ASSERT_FALSE(HasFatalFailure());
    // 15 classes at their quota plus a 16th at 48 fill the cap exactly behind the 16 anchors.
    std::vector<std::pair<u32, u32>> classes;
    for (u32 klass = 1; klass <= 15; klass++) {
        classes.push_back({klass, T9RAcc::kAtRiskPerKlassCap});
    }
    classes.push_back({16, 48});
    std::vector<T9RAtRisk> older = t9RPushOlderEntries(classes);
    ASSERT_EQ(kT9RFifoCap, T9RAcc::staticAnchorFifoSizeForTest());

    t9RRunOverflowPass(*this, tracker);
    ASSERT_FALSE(HasFatalFailure());
    t9RCheckRequeueBeforePushes(s, t9RIdentityOrder(), older, /*free_slots=*/2);
    ASSERT_FALSE(HasFatalFailure());
    t9RCheckRejectedDemotionsDeliveredOnRetry(*this, tracker, s, t9RIdentityOrder());
}

// Class 0 (the class of the walk's own pushes) sits at its quota behind the anchors. The requeue
// restores the unwalked anchors' occupancy first, leaving two quota slots for four deferred pushes.
TEST_F(ReferenceChainsBfsTest, AtRiskPerClassSaturationRequeuesBeforeDeferredPushes) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    T9RTestGuard guard(*this);

    T9RAtRiskScenario s;
    t9RBuildAtRiskScenario(*this, tracker, &s);
    ASSERT_FALSE(HasFatalFailure());
    std::vector<T9RAtRisk> older = t9RPushOlderEntries({{0, T9RAcc::kAtRiskPerKlassCap - kT9RDrain}});
    ASSERT_EQ((size_t)T9RAcc::kAtRiskPerKlassCap, T9RAcc::staticAnchorFifoSizeForTest());

    t9RRunOverflowPass(*this, tracker);
    ASSERT_FALSE(HasFatalFailure());
    // Quota 64 - (14 requeued + 48 older) = 2 free slots, FIFO cap far from binding.
    t9RCheckRequeueBeforePushes(s, t9RIdentityOrder(), older, /*free_slots=*/2);
}

// GetObjectsWithTags reports the anchors in an order unrelated to the drain: the walk's cut-off
// point follows the resolution order, but the requeue must keep the drained order.
TEST_F(ReferenceChainsBfsTest, AtRiskRequeueKeepsDrainedOrderUnderShuffledResolution) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    T9RTestGuard guard(*this);

    T9RAtRiskScenario s;
    t9RBuildAtRiskScenario(*this, tracker, &s);
    ASSERT_FALSE(HasFatalFailure());
    std::vector<std::pair<u32, u32>> classes;
    for (u32 klass = 1; klass <= 15; klass++) {
        classes.push_back({klass, T9RAcc::kAtRiskPerKlassCap});
    }
    classes.push_back({16, 48});
    std::vector<T9RAtRisk> older = t9RPushOlderEntries(classes);

    const std::vector<size_t> shuffled = {9, 4, 14, 1, 12, 6, 0, 15, 3, 10, 7, 13, 2, 8, 5, 11};
    ASSERT_EQ((size_t)kT9RDrain, shuffled.size());
    gotw_resolution_order = shuffled;

    t9RRunOverflowPass(*this, tracker);
    ASSERT_FALSE(HasFatalFailure());
    // Walked anchors are the first two RESOLVED (9 and 4), not the first two drained.
    t9RCheckRequeueBeforePushes(s, shuffled, older, /*free_slots=*/2);
    ASSERT_FALSE(HasFatalFailure());
    t9RCheckRejectedDemotionsDeliveredOnRetry(*this, tracker, s, shuffled);
}

// Candidate-thread descent meeting a full journal on its second thread keeps the cursor on that
// thread: the retry starts there, not at the thread after it.
TEST_F(ReferenceChainsBfsTest, CandidateThreadWalkOverflowRetainsCursorOnCutShortThread) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    T9RTestGuard guard(*this);
    FrontierTable *frontier = tracker->frontierTable();

    void *threadCls = (void *)0x3201, *tlmapCls = (void *)0x3202, *loaderCls = (void *)0x3203;
    int tlmapIdx = registerClassForFindClass(
        tlmapCls, "java/lang/ThreadLocal$ThreadLocalMap", "Ljava/lang/ThreadLocal$ThreadLocalMap;");
    registerClassForFindClass(loaderCls, "java/lang/ClassLoader", "Ljava/lang/ClassLoader;");
    registerClassForFindClass(threadCls, "java/lang/Thread", "Ljava/lang/Thread;");
    thread_class = threadCls;
    T9RAcc::resolveLoadedClasses(&mock_jvmti, &mock_jni);

    int thread0 = addNode();
    int thread1 = addNode();
    int thread2 = addNode();
    int tlmap = addNode();
    int holder = addNode();
    node_tags[holder] = 107;
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, thread1, tlmap, tlmapIdx},
        {JVMTI_HEAP_REFERENCE_FIELD, tlmap, holder, -1},
    };
    // Thread 1 is admitted root-attached; threads 0 and 2 are minted on their walks. The durable
    // holder under thread 1's ThreadLocalMap is what its walk demotes.
    jlong anchor_tag = tracker->tagObject(
        &mock_jvmti, reinterpret_cast<jobject>(&node_tags[thread1]));
    ASSERT_GT(anchor_tag, 0);
    node_tags[thread1] = anchor_tag;
    ASSERT_TRUE(T9RAcc::insertFrontierEntry(frontier, anchor_tag, 0, 0, FrontierEntryState::FRONTIER,
                                            (u8)JVMTI_HEAP_REFERENCE_THREAD));
    ASSERT_TRUE(T9RAcc::insertFrontierEntry(frontier, 107, 0, 0, FrontierEntryState::FRONTIER,
                                            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    jint tids[] = {777, 778, 779};
    T9RAcc::seedCandidateSlotForTest(0, 6, tids, 3);
    jobject objs[] = {reinterpret_cast<jobject>(&node_tags[thread0]),
                      reinterpret_cast<jobject>(&node_tags[thread1]),
                      reinterpret_cast<jobject>(&node_tags[thread2])};
    for (int i = 0; i < 3; i++) {
        tracker->registerThreadObject(&mock_jni, tids[i], reinterpret_cast<jthread>(objs[i]));
    }

    // The walk starts at thread 0 (accepted), and the journal fills before thread 1's walk.
    T9RJournalFill::reset(tracker);
    T9RJournalFill::seedHolder(tracker);
    ASSERT_FALSE(HasFatalFailure());
    T9RJournalFill::fill_on_follow_call = 1;
    jvmti_tbl.FollowReferences = &t9RFollow;
    int edges = 0;
    T9RAcc::walkCandidateThreadLocalsForTest(&mock_jvmti, &mock_jni, 1000, &edges);
    ASSERT_EQ(AnchorObservationBuffer::CAPACITY, T9RJournalFill::count_after_fill);
    ASSERT_EQ(2u, T9RJournalFill::follow_seeds.size()) << "the group must stop at the cut-short thread";
    EXPECT_EQ(objs[0], T9RJournalFill::follow_seeds[0]);
    EXPECT_EQ(objs[1], T9RJournalFill::follow_seeds[1]);
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(107, &entry));
    EXPECT_EQ(0, entry.parent_tag) << "the rejected demotion must not be performed";
    EXPECT_EQ(0, T9RAcc::getTagForTest(&mock_jvmti, objs[2]));

    // The retry resumes at thread 1 (a cursor advanced past it would start at thread 2).
    jvmti_tbl.FollowReferences = &t9RFollow;
    T9RJournalFill::reset(tracker);
    edges = 0;
    T9RAcc::walkCandidateThreadLocalsForTest(&mock_jvmti, &mock_jni, 1000, &edges);
    ASSERT_GE(T9RJournalFill::follow_seeds.size(), 2u);
    EXPECT_EQ(objs[1], T9RJournalFill::follow_seeds[0]) << "cursor must stay on the cut-short thread";
    EXPECT_EQ(objs[2], T9RJournalFill::follow_seeds[1]);
    ASSERT_TRUE(frontier->lookup(107, &entry));
    EXPECT_EQ(tags_ever_assigned[tlmap], entry.parent_tag)
        << "the retried descent delivers the rejected demotion";
}

TEST_F(ReferenceChainsBfsTest, LocalAnchorTagsStayIndexedAcrossDurableEviction) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong local_class = -3101;
    const jlong local_tag = 20001;
    ReferenceChainsTestAccessor::primeClassShapeForTest(local_class, true);
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, local_tag, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(local_tag,
                                                             local_class);
    ASSERT_TRUE(ReferenceChainsTestAccessor::localAnchorTagsAreIndexedForTest());

    const size_t durable_cap =
        ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    const size_t evict_batch =
        ReferenceChainsTestAccessor::kDurableAnchorEvictBatch;
    for (size_t i = 0; i < durable_cap + evict_batch + 1; i++) {
        jlong tag = 30000 + (jlong)i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, -3200, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    EXPECT_TRUE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(
        local_tag));
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::localAnchorCountForTest());
    EXPECT_TRUE(ReferenceChainsTestAccessor::localAnchorTagsAreIndexedForTest());

    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        local_tag, local_class, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::localAnchorCountForTest());
    EXPECT_TRUE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(
        local_tag));
    EXPECT_TRUE(ReferenceChainsTestAccessor::localAnchorTagsAreIndexedForTest());

    tracker->stop();
}

TEST_F(ReferenceChainsBfsTest, StaticAnchorRotationUsesIndexCapacityAfterFreshQueueDrains) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong class_tag = -3301;
    constexpr int anchor_count = 20;
    ReferenceChainsTestAccessor::primeClassShapeForTest(class_tag, true);
    for (int i = 0; i < anchor_count; i++) {
        jlong tag = 40000 + i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, class_tag, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }

    for (int i = 0; i < anchor_count - 1; i++) {
        std::vector<jlong> first_look =
            ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
                1);
        ASSERT_EQ(1u, first_look.size());
    }
    ASSERT_EQ(1u,
              ReferenceChainsTestAccessor::freshAnchorQueueSizeForTest());
    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            16);
    EXPECT_EQ(16u, selected.size());

    tracker->stop();
}

// The fresh lane is capped at half the post-leak budget; with a positive budget the queue keeps
// its entries' FIFO turns across passes (nothing jumps the queue).
TEST_F(ReferenceChainsBfsTest, FreshBudgetExhaustionKeepsNextTurnForLater) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong class_tag = -3302;
    const jlong first = 41001;
    ReferenceChainsTestAccessor::primeClassShapeForTest(class_tag, true);
    for (jlong tag = first; tag < first + 3; tag++) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, class_tag, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }

    EXPECT_EQ((std::vector<jlong>{first}),
              ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
                  1));
    EXPECT_EQ((std::vector<jlong>{first + 1, first + 2}),
              ReferenceChainsTestAccessor::freshQueueTagsForTest());
    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            2);
    ASSERT_EQ(2u, selected.size());
    EXPECT_NE(std::find(selected.begin(), selected.end(), first + 1),
              selected.end());
    EXPECT_NE(std::find(selected.begin(), selected.end(), first),
              selected.end());
    EXPECT_EQ((std::vector<jlong>{first + 2}),
              ReferenceChainsTestAccessor::freshQueueTagsForTest());

    FrontierEntry picked{};
    ASSERT_TRUE(frontier->lookup(first + 1, &picked));
    // Selection no longer spends a picked anchor's first look: the walk does (post-descent).
    // first+1 was picked here but never walked (this test drives the collector alone), so its
    // pending turn is intact.
    EXPECT_NE(0, picked.anchor_rotation_flags &
                     FrontierAnchorRotation::FIRST_LOOK_PENDING);
    EXPECT_EQ(0, picked.anchor_rotation_flags &
                     FrontierAnchorRotation::FIRST_LOOK_SERVED);

    tracker->stop();
}

// When the leak tier saturates the whole selection budget, the fresh lane gets no budget: queued
// entries would never pop and never receive fair-tier budget, so they spend their first looks at
// that point (old queue.clear() semantics) and fall back to the fair tiers once the leak tier
// ebbs.
TEST_F(ReferenceChainsBfsTest, LeakSaturatedBudgetSpendsQueuedFirstLooks) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong class_tag = -3304;
    const jlong first = 43001;
    ReferenceChainsTestAccessor::primeClassShapeForTest(class_tag, true);
    // The fresh lane's queued containers.
    for (jlong tag = first; tag < first + 3; tag++) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, class_tag, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    // Leak-tagged anchors saturating the selection budget.
    for (jlong tag = first + 100; tag < first + 120; tag++) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, class_tag, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
        frontier->setLeakTag(tag, 777, /*leak_tag_incarnation=*/0);
    }

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            16);
    ASSERT_EQ(16u, selected.size());
    for (jlong tag : selected) {
        EXPECT_GE(tag, first + 100) << "only leak-tier picks fit the saturated budget";
    }
    // The queued containers spent their first looks at the saturated pass and left the queue.
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshQueueTagsForTest().empty());
    for (jlong tag = first; tag < first + 3; tag++) {
        FrontierEntry spent{};
        ASSERT_TRUE(frontier->lookup(tag, &spent));
        EXPECT_EQ(0, spent.anchor_rotation_flags &
                         FrontierAnchorRotation::FIRST_LOOK_PENDING);
        EXPECT_NE(0, spent.anchor_rotation_flags &
                         FrontierAnchorRotation::FIRST_LOOK_SERVED);
    }

    // Once the leak tier ebbs, the spent entries are selected through the fair tiers.
    for (jlong tag = first + 100; tag < first + 120; tag++) {
        frontier->setLeakTag(tag, 0, /*leak_tag_incarnation=*/0);
    }
    std::vector<jlong> after =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            16);
    for (jlong tag = first; tag < first + 3; tag++) {
        EXPECT_NE(std::find(after.begin(), after.end(), tag), after.end())
            << "the spent first look must fall back to the fair tiers";
    }

    tracker->stop();
}

// An entry evicted from the durable index has no fair-tier fallback: the saturated pass must keep
// its queued turn instead of spending it, so the fresh lane can still walk it once the leak tier
// ebbs.
TEST_F(ReferenceChainsBfsTest, LeakSaturatedBudgetKeepsEvictedQueuedTurns) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong class_tag = -3305;
    const jlong evicted = 43101;
    ReferenceChainsTestAccessor::primeClassShapeForTest(class_tag, true);
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, evicted, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        evicted, class_tag, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ReferenceChainsTestAccessor::evictStaticAnchorIndexEntryForTest(evicted);
    ASSERT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(evicted));

    // Leak-tagged anchors saturate the selection budget.
    for (jlong tag = evicted + 100; tag < evicted + 120; tag++) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, class_tag, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
        frontier->setLeakTag(tag, 777, /*leak_tag_incarnation=*/0);
    }

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            16);
    ASSERT_EQ(16u, selected.size());
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(evicted))
        << "the evicted entry keeps its queued turn through the saturated pass";

    // Once the leak tier ebbs, the fresh lane walks the evicted holder's queued turn.
    for (jlong tag = evicted + 100; tag < evicted + 120; tag++) {
        frontier->setLeakTag(tag, 0, /*leak_tag_incarnation=*/0);
    }
    std::vector<jlong> after =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            16);
    EXPECT_NE(std::find(after.begin(), after.end(), evicted), after.end())
        << "the kept turn is spent by the fresh lane, not lost";
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshQueueTagsForTest().empty());

    tracker->stop();
}

// A fair-tier pick whose holder still sits in the fresh queue must not strand the queued first
// look: the selection hands the queue entry to the caller's requeue path alongside the
// fresh-lane picks.
TEST_F(ReferenceChainsBfsTest, FairTierPickRestoresItsQueuedFirstLook) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong leak_class_tag = -3306;
    const jlong container_class_tag = -3307;
    const jlong fresh_pick = 43201;
    const jlong deep = 43202;
    ReferenceChainsTestAccessor::primeClassShapeForTest(leak_class_tag, true);
    ReferenceChainsTestAccessor::primeClassShapeForTest(container_class_tag, true);
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, fresh_pick, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        fresh_pick, container_class_tag, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    // Deeper in the fresh queue, selected by the container tier before the fresh lane reaches it.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, deep, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        deep, container_class_tag, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    const jlong leak_anchor = 43301;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, leak_anchor, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        leak_anchor, leak_class_tag, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    frontier->setLeakTag(leak_anchor, 778, /*leak_tag_incarnation=*/0);

    std::vector<ReferenceChainsTestAccessor::FreshAnchor> fresh_picked;
    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            3, &fresh_picked);
    ASSERT_EQ(3u, selected.size());
    // The fresh lane spent its whole room on the queue's head entry; the deep entry's selection
    // came from the container tier while it was still queued. Every selected tag's queue entry
    // is handed to the caller's requeue path - the leak pick's too - so an unwalked selection
    // keeps its queued turn for the next pass.
    ASSERT_EQ(3u, fresh_picked.size());
    EXPECT_EQ(fresh_pick, fresh_picked[0].tag);
    EXPECT_EQ(deep, fresh_picked[1].tag);
    EXPECT_EQ(container_class_tag, fresh_picked[1].own_class_tag);
    EXPECT_EQ(leak_anchor, fresh_picked[2].tag);
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshQueueTagsForTest().empty());

    tracker->stop();
}

// A fresh pick's first look is consumed by the WALK, not the selection: a pick the caller never
// walked (budget exhausted before its descent, or unwalked mid-batch) is requeued to the fresh
// queue's front with its pending turn intact.
TEST_F(ReferenceChainsBfsTest, UnwalkedFreshPicksKeepTheirQueuedTurn) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong class_tag = -3303;
    const jlong first = 42001;
    ReferenceChainsTestAccessor::primeClassShapeForTest(class_tag, true);
    for (jlong tag = first; tag < first + 6; tag++) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, class_tag, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }

    std::vector<ReferenceChainsTestAccessor::FreshAnchor> fresh_picked;
    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            4, &fresh_picked);
    // 2 fresh-lane picks (half the post-leak budget); the fair container tier fills the rest of
    // the selection from the index (it may pick a still-queued entry - the fresh queue is not
    // exclusive). The fair picks' queue entries are handed to the caller's requeue path with the
    // lane picks, so an unwalked fair pick keeps its queued turn.
    ASSERT_EQ(4u, selected.size());
    ASSERT_EQ(4u, fresh_picked.size());
    EXPECT_EQ(first, fresh_picked[0].tag);
    EXPECT_EQ(class_tag, fresh_picked[0].own_class_tag);
    EXPECT_EQ(first + 2, fresh_picked[2].tag);
    EXPECT_EQ(first + 3, fresh_picked[3].tag);
    // Selection alone must not spend the picks' first look.
    for (jlong tag : selected) {
        FrontierEntry entry{};
        ASSERT_TRUE(frontier->lookup(tag, &entry));
        EXPECT_NE(0, entry.anchor_rotation_flags &
                         FrontierAnchorRotation::FIRST_LOOK_PENDING);
        EXPECT_EQ(0, entry.anchor_rotation_flags &
                         FrontierAnchorRotation::FIRST_LOOK_SERVED);
    }
    // The fresh lane had budget, so the entries beyond the picks and the fair tier's share KEEP
    // their queued turns (no spending without a walk when the lane is not starved).
    EXPECT_EQ((std::vector<jlong>{first + 4, first + 5}),
              ReferenceChainsTestAccessor::freshQueueTagsForTest());
    FrontierEntry queued{};
    ASSERT_TRUE(frontier->lookup(first + 4, &queued));
    EXPECT_NE(0, queued.anchor_rotation_flags &
                     FrontierAnchorRotation::FIRST_LOOK_PENDING);

    // The caller requeues the pick whose walk never happened; the queue keeps its turn at the
    // front, ahead of the not-yet-popped entries, with its pending flag intact.
    ReferenceChainsTestAccessor::requeueStaticAnchorFreshFrontForTest(
        std::vector<ReferenceChainsTestAccessor::FreshAnchor>{fresh_picked[1]});
    EXPECT_EQ((std::vector<jlong>{fresh_picked[1].tag, first + 4, first + 5}),
              ReferenceChainsTestAccessor::freshQueueTagsForTest());

    tracker->stop();
}

// A queued first look carries the enqueue-time class tag; the index's stored tag is the
// authority at pop time. A holder indexed before its class resolved (stored 0, later upgraded)
// must not be rejected by the stale carried tag: after reparenting, isSelectableAnchor() judged
// on the stale tag spends the holder's only queued turn on an otherwise eligible container.
TEST_F(ReferenceChainsBfsTest, FreshLanePopUsesIndexClassTagForQueuedEntries) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong tag = 43501;
    const jlong resolved_class = -3310;
    // Reparented holder: parent_tag != 0, so isSelectableAnchor() needs the class shape.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, tag, 999, 1, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    ReferenceChainsTestAccessor::primeClassShapeForTest(resolved_class, true);
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        tag, 0, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
    ReferenceChainsTestAccessor::indexAnchorForRotationForTest(tag, resolved_class);
    ASSERT_EQ(resolved_class, ReferenceChainsTestAccessor::indexedAnchorClassTagForTest(tag));
    // The first index admission queued the holder with the admission-time tag 0; the stored
    // index tag has since been upgraded to the resolved class.

    std::vector<ReferenceChainsTestAccessor::FreshAnchor> fresh_picked;
    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            1, &fresh_picked);
    ASSERT_EQ(1u, selected.size());
    EXPECT_EQ(tag, selected[0]);
    ASSERT_EQ(1u, fresh_picked.size());
    EXPECT_EQ(tag, fresh_picked[0].tag);
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshQueueTagsForTest().empty());

    tracker->stop();
}

// Durable eviction must upgrade a queued first look that still carries the admission-time class
// tag 0 from the index's sidecar BEFORE erasing that sidecar: the preserved turn is the holder's
// only rotation walk (an evicted anchor has no fair-tier fallback), and a stale 0 would spend it
// on the unresolvable shape fallback (reparented holders are selectable only through their class
// shape). The stale state arises on the re-enlist path: the re-indexed tag's sidecar is created
// fresh with the resolved tag while the preserved queue entry is PENDING, so no new push and no
// indexAnchorForRotation() queue sync runs for it.
TEST_F(ReferenceChainsBfsTest, DurableEvictionUpgradesQueuedOwnClassTagFromSidecar) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=64"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const size_t durable_cap = ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    const size_t evict_batch = ReferenceChainsTestAccessor::kDurableAnchorEvictBatch;
    const jlong resolved_class = -3401;
    const jlong holder = 44001;
    ReferenceChainsTestAccessor::primeClassShapeForTest(resolved_class, true);
    // Reparented holder: the root-attached eligibility is gone, so selection goes through the
    // class shape - the exact holder shape a stale 0 would strand.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, holder, 999, 1, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        holder, 0, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ASSERT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(holder));
    ASSERT_EQ(0, ReferenceChainsTestAccessor::freshQueueEntryOwnClassTagForTest(holder));

    // Durable cap pressure evicts the oldest index entries first, and the holder is at the front.
    auto admitFiller = [&](jlong tag) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, -3402, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    };
    for (size_t i = 0; i < durable_cap; i++) {
        admitFiller(45000 + (jlong)i);
    }
    EXPECT_FALSE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(holder))
        << "cap pressure must evict the oldest indexed holder";
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(holder))
        << "durable eviction must preserve the queued first look";

    // Re-enlist with the resolved class: the sidecar is created fresh with the resolved tag while
    // the preserved queue entry is PENDING - no new push, no queue sync.
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        holder, resolved_class, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ASSERT_EQ(resolved_class,
              ReferenceChainsTestAccessor::indexedAnchorClassTagForTest(holder));
    ASSERT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(holder));
    ASSERT_EQ(0, ReferenceChainsTestAccessor::freshQueueEntryOwnClassTagForTest(holder))
        << "precondition: the queued turn still carries the admission-time 0";

    // More cap pressure: the fillers before the holder are evicted first, then the holder - this
    // eviction must upgrade the queued turn from the sidecar before erasing it.
    for (size_t i = 0;
         i < durable_cap + evict_batch &&
         ReferenceChainsTestAccessor::anchorIndexContainsForTest(holder);
         i++) {
        // The frontier table caps at 65536 slots (DEFAULT_REFERENCE_CHAINS_FRONTIER_CAP), so the
        // filler tags must stay below it - 53200 + 9215 < 65536, and clear of the f-fillers.
        admitFiller(53200 + (jlong)i);
    }
    ASSERT_FALSE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(holder))
        << "the second eviction round must reach the re-enlisted holder";
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(holder));
    EXPECT_EQ(resolved_class,
              ReferenceChainsTestAccessor::freshQueueEntryOwnClassTagForTest(holder))
        << "eviction must write the sidecar's resolved tag into the preserved turn";

    // The upgraded turn is spendable: the fresh lane selects the holder on the resolved shape
    // even though the index metadata (sidecar) is gone.
    std::vector<ReferenceChainsTestAccessor::FreshAnchor> fresh_picked;
    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            1, &fresh_picked);
    ASSERT_EQ(1u, selected.size());
    EXPECT_EQ(holder, selected[0]);
    ASSERT_EQ(1u, fresh_picked.size());
    EXPECT_EQ(holder, fresh_picked[0].tag);
    EXPECT_EQ(resolved_class, fresh_picked[0].own_class_tag);

    tracker->stop();
}
