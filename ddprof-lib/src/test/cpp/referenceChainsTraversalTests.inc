/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

TEST_F(ReferenceChainsBfsTest, RollingResumePopsProcessedEntriesOnTruncatedBatch) {
    Arguments args;
    // budget=4: small enough that expand truncates mid-batch after admitting a few children.
    ASSERT_FALSE(args.parse(
        "referencechains=true:hops=5000:budget=4:firstpassbudget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    // A static-field root: classNode -> listNode (the leaking collection).
    int classNode = addNode();
    int listNode = addNode();

    // A chain of 20 children hanging off listNode. With budget=4, the callback admits 4 children
    // then returns JVMTI_VISIT_ABORT (BUDGET_EXHAUSTED), truncating mid-batch.
    constexpr int kChainLen = 20;
    std::vector<int> chainNodes(kChainLen);
    for (int i = 0; i < kChainLen; i++) {
        chainNodes[i] = addNode();
    }

    // Distractor roots: 20 independent JNI-global roots, each with one child.
    constexpr int kDistractors = 20;
    std::vector<int> distractorRoots(kDistractors);
    std::vector<int> distractorChildren(kDistractors);
    for (int i = 0; i < kDistractors; i++) {
        distractorRoots[i] = addNode();
        distractorChildren[i] = addNode();
    }

    // addClass() must come after all addNode() calls.
    addClass((void *)&node_tags[classNode], "Lcom/rc/SmokeTestHolder;");

    script = {
        {JVMTI_HEAP_REFERENCE_STATIC_FIELD, classNode, listNode, -1},
        {JVMTI_HEAP_REFERENCE_FIELD, listNode, chainNodes[0], -1},
    };
    for (int i = 0; i + 1 < kChainLen; i++) {
        script.push_back({JVMTI_HEAP_REFERENCE_FIELD, chainNodes[i], chainNodes[i + 1], -1});
    }
    for (int i = 0; i < kDistractors; i++) {
        script.push_back({JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, distractorRoots[i], -1});
        script.push_back({JVMTI_HEAP_REFERENCE_FIELD, distractorRoots[i], distractorChildren[i], -1});
    }

    // Phase 1: run passes until listNode is admitted via the static-field sweep.
    bool truncated = true;
    jlong listTag = 0;
    for (int i = 0; i < 200 && listTag == 0; i++) {
        ASSERT_EQ((u8)SearchState::RUNNING, tracker->searchState());
        ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
        listTag = tags_ever_assigned[listNode];
    }
    ASSERT_NE(0, listTag) << "listNode was never admitted to the frontier";

    // Phase 2: run passes until listNode is expanded (rolling resume pops it).
    for (int i = 0; i < 200; i++) {
        ASSERT_EQ((u8)SearchState::RUNNING, tracker->searchState());
        ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
        FrontierEntry entry{};
        if (frontier->lookup(listTag, &entry) &&
            entry.state == FrontierEntryState::EXPANDED) {
            break;
        }
    }
    FrontierEntry listEntry{};
    ASSERT_TRUE(frontier->lookup(listTag, &listEntry));
    EXPECT_EQ(FrontierEntryState::EXPANDED, listEntry.state)
        << "listNode should be EXPANDED after rolling resume popped it";

    // Verify some chain children were admitted.
    int admittedChildren = 0;
    for (int i = 0; i < kChainLen; i++) {
        if (tags_ever_assigned[chainNodes[i]] != 0) admittedChildren++;
    }
    EXPECT_GT(admittedChildren, 0)
        << "No chain children were admitted — expand never ran";

    // Phase 3: run more passes until all chain children are admitted.
    for (int i = 0; i < 500 && admittedChildren < kChainLen; i++) {
        ASSERT_EQ((u8)SearchState::RUNNING, tracker->searchState());
        ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
        admittedChildren = 0;
        for (int j = 0; j < kChainLen; j++) {
            if (tags_ever_assigned[chainNodes[j]] != 0) admittedChildren++;
        }
    }
    EXPECT_EQ(kChainLen, admittedChildren)
        << "Not all chain children were admitted within bounded passes";

    tracker->stop();
}

// Truncated-batch completion must follow the REFERRER of admitted child edges, not the order in
// which top-level batch entries are visited: FollowReferences over the holder array reports every
// batch entry (holder -> element) before any entry's own children (mirrored by
// mock_FollowReferences()), so a batch entry visited early may still have children the truncation
// cut off. Marking it EXPANDED would drop those children from the search for good.
TEST_F(ReferenceChainsBfsTest, TruncatedBatchKeepsEntryWhoseChildrenWereCutOff) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::setPassDeadlineNs(0);
    FrontierTable *frontier = tracker->frontierTable();

    // Three boundary entries, two children each.
    int e[3];
    int c[3][2];
    for (int i = 0; i < 3; i++) {
        e[i] = addNode();
        c[i][0] = addNode();
        c[i][1] = addNode();
    }
    jlong etag[3];
    for (int i = 0; i < 3; i++) {
        // tagObject() draws from the tracker's own tag counter, so the children admitted below
        // can never collide with these seed tags.
        etag[i] = tracker->tagObject(&mock_jvmti, (jobject)&node_tags[e[i]]);
        ASSERT_NE(0, etag[i]);
        ASSERT_TRUE(frontier->insert(etag[i], 0, 1, 0, FrontierEntryState::EDGE));
        ReferenceChainsTestAccessor::pushPendingExpandForTest(etag[i]);
        script.push_back({JVMTI_HEAP_REFERENCE_FIELD, e[i], c[i][0], -1});
        script.push_back({JVMTI_HEAP_REFERENCE_FIELD, e[i], c[i][1], -1});
    }

    // Budget 3: admits c[0][0], c[0][1], c[1][0], then aborts on c[1][1]. Only e[0] has had all of
    // its children reported.
    int edges = 0;
    bool truncated = false;
    ReferenceChainsTestAccessor::expandFrontierWithBudgetForTest(
        &mock_jvmti, &mock_jni, 3, &edges, &truncated);
    ASSERT_TRUE(truncated);
    EXPECT_EQ(3, edges);
    EXPECT_EQ(0, tags_ever_assigned[c[1][1]]);

    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(etag[0], &entry));
    EXPECT_EQ(FrontierEntryState::EXPANDED, entry.state)
        << "e[0] had all its children reported and should be EXPANDED";
    ASSERT_TRUE(frontier->lookup(etag[1], &entry));
    EXPECT_NE(FrontierEntryState::EXPANDED, entry.state)
        << "e[1]'s second child was cut off by the truncation - it must stay unexpanded";
    // The admitted children are appended behind them.
    std::vector<jlong> pending = ReferenceChainsTestAccessor::pendingExpandContents();
    ASSERT_GE(pending.size(), 2u);
    EXPECT_EQ((std::vector<jlong>{etag[1], etag[2]}),
              std::vector<jlong>(pending.begin(), pending.begin() + 2))
        << "e[1] and e[2] must be re-queued at the front for the next pass";

    // The next drive with room to spare admits the children the truncation cut off.
    ReferenceChainsTestAccessor::expandFrontierWithBudgetForTest(
        &mock_jvmti, &mock_jni, 1000, &edges, &truncated);
    EXPECT_FALSE(truncated);
    EXPECT_NE(0, tags_ever_assigned[c[1][1]]);
    EXPECT_NE(0, tags_ever_assigned[c[2][0]]);
    EXPECT_NE(0, tags_ever_assigned[c[2][1]]);

    tracker->stop();
}

// Leak-tag interception respects the pass budget like any other admission (the leak-tagged object
// keeps its leak tag and is intercepted on a later pass), and an intercepted object is queued for
// expansion, so a walk that stops right after it still admits its subtree on the next pass.
TEST_F(ReferenceChainsBfsTest, LeakTagInterceptionRespectsBudgetAndQueuesExpansion) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::setPassDeadlineNs(0);
    FrontierTable *frontier = tracker->frontierTable();

    int entry = addNode();
    int other = addNode();
    int leak = addNode();
    int child = addNode();
    const jlong leak_tag = ReferenceChainsTestAccessor::leakTagBase();
    node_tags[leak] = leak_tag;

    jlong etag = tracker->tagObject(&mock_jvmti, (jobject)&node_tags[entry]);
    ASSERT_NE(0, etag);
    ASSERT_TRUE(frontier->insert(etag, 0, 1, 0, FrontierEntryState::EDGE));
    ReferenceChainsTestAccessor::pushPendingExpandForTest(etag);
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, entry, other, -1},
        {JVMTI_HEAP_REFERENCE_FIELD, entry, leak, -1},
        {JVMTI_HEAP_REFERENCE_FIELD, leak, child, -1},
    };

    // Budget 1: `other` takes the only admission; the leak-tagged object must not overshoot it.
    int edges = 0;
    bool truncated = false;
    ReferenceChainsTestAccessor::expandFrontierWithBudgetForTest(
        &mock_jvmti, &mock_jni, 1, &edges, &truncated);
    ASSERT_TRUE(truncated);
    EXPECT_EQ(1, edges);
    EXPECT_NE(0, tags_ever_assigned[other]);
    EXPECT_EQ(leak_tag, node_tags[leak])
        << "leak-tagged object was intercepted past the exhausted budget";

    // Next pass, budget 1 again: the leak-tagged object takes the only admission and the walk
    // stops before its child. It must stay queued for expansion.
    edges = 0;
    ReferenceChainsTestAccessor::expandFrontierWithBudgetForTest(
        &mock_jvmti, &mock_jni, 1, &edges, &truncated);
    EXPECT_TRUE(truncated);
    EXPECT_EQ(1, edges);
    jlong leak_ftag = node_tags[leak];
    ASSERT_NE(leak_tag, leak_ftag) << "leak-tagged object was never intercepted";
    EXPECT_EQ(leak_tag, ReferenceChainsTestAccessor::frontierLeakTag(leak_ftag));
    std::vector<jlong> pending = ReferenceChainsTestAccessor::pendingExpandContents();
    EXPECT_NE(std::find(pending.begin(), pending.end(), leak_ftag), pending.end())
        << "intercepted leak-tagged object was not queued for expansion";
    EXPECT_EQ(0, tags_ever_assigned[child]);

    // The pass after that expands it and admits the child under it.
    edges = 0;
    ReferenceChainsTestAccessor::expandFrontierWithBudgetForTest(
        &mock_jvmti, &mock_jni, 1000, &edges, &truncated);
    jlong child_ftag = tags_ever_assigned[child];
    ASSERT_NE(0, child_ftag) << "leak-tagged object's subtree was never expanded";
    FrontierEntry child_entry{};
    ASSERT_TRUE(frontier->lookup(child_ftag, &child_entry));
    EXPECT_EQ(leak_ftag, child_entry.parent_tag);

    tracker->stop();
}

// Verify the AIMD adaptive batch_size: with the per-call EMA over the CPU budget, expandFrontier
// should multiplicatively decrease the batch; under the budget it should additively increase toward
// the cap.
TEST_F(ReferenceChainsBfsTest, AdaptiveBatchSizeProportionalToWindow) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    // Adaptive-batch state is zeroed by reset() (SetUp) but zeroed here too for the same reason as
    // before: exact per-phase arithmetic below.
    ReferenceChainsTestAccessor::setGotwEmaCallNs(0);
    ReferenceChainsTestAccessor::setGotwBatchSize(0);
    ReferenceChainsTestAccessor::setPassDeadlineNs(0);

    // Seed a frontier root manually (mirrors PollWatchedTargetsTest's seeding style): node carries
    // frontier tag 1, pending expansion has exactly that tag.
    int rootNode = addNode();
    int childNode = addNode();
    node_tags[rootNode] = 1;
    ASSERT_TRUE(tracker->frontierTable()->insert(
        1, 0, 1, 0, FrontierEntryState::EDGE));
    ReferenceChainsTestAccessor::pushPendingExpandForTest(1);
    int edges = 0;
    const u64 budget = ReferenceChainsTestAccessor::gotwCpuBudgetNs();

    // --- Populate phase: first GetObjectsWithTags call. The EMA should be non-zero afterwards, and
    // the near-zero mock call time means the window (nominal budget, no deadline) fits ~unbounded
    // many calls - the proportion scales the batch all the way to the cap.
    ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti,
                                                       &mock_jni, &edges);
    EXPECT_NE(0u, ReferenceChainsTestAccessor::gotwEmaCallNs())
        << "per-call EMA should be populated after first GetObjectsWithTags";
    EXPECT_EQ(ReferenceChainsTestAccessor::gotwMaxBatch(),
              ReferenceChainsTestAccessor::gotwBatchSize())
        << "near-free call should scale the batch to the cap";

    // --- Shrink phase: EMA at 2x the window with no deadline -> batch halves (512 x 1 / 1.6 after
    // the EMA update).
    ReferenceChainsTestAccessor::setGotwEmaCallNs(budget * 2);
    ReferenceChainsTestAccessor::setGotwBatchSize(512);
    ReferenceChainsTestAccessor::pushPendingExpandForTest(1);
    ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti,
                                                       &mock_jni, &edges);
    // EMA after the call: 2x window x 0.8 + mock elapsed/5 - slightly above 1.6x window, so the
    // exact expectation is computed from the actual EMA the same way the control law does (window =
    // nominal budget, no deadline): next = 512 x window / ema.
    EXPECT_EQ((size_t)(512ULL * budget /
                       std::max(ReferenceChainsTestAccessor::gotwEmaCallNs(),
                                1ULL)),
              ReferenceChainsTestAccessor::gotwBatchSize())
        << "EMA at ~1.6x the window should scale the batch to 512/1.6";

    // --- Grow phase: EMA at half the window -> batch scales up 2.5x, i.e. the floor-dominated
    // regime GROWS the batch (the whole point of the proportional law - the old AIMD could not grow
    // past a fixed budget even when bigger batches were nearly free).
    ReferenceChainsTestAccessor::setGotwBatchSize(64);
    ReferenceChainsTestAccessor::setGotwEmaCallNs(budget / 2);
    ReferenceChainsTestAccessor::pushPendingExpandForTest(1);
    ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti,
                                                       &mock_jni, &edges);
    // Same computation from the actual post-call EMA (~0.4x window): next = 64 x window / ema.
    EXPECT_EQ((size_t)(64ULL * budget /
                       std::max(ReferenceChainsTestAccessor::gotwEmaCallNs(),
                                1ULL)),
              ReferenceChainsTestAccessor::gotwBatchSize())
        << "EMA under the window should scale the batch up proportionally";

    // --- Deadline-window phase: with a live pass deadline the window is the REMAINING time, not
    // the nominal budget.
    ReferenceChainsTestAccessor::setPassDeadlineNs(
        OS::nanotime() + budget * 10);
    ReferenceChainsTestAccessor::setGotwBatchSize(64);
    ReferenceChainsTestAccessor::setGotwEmaCallNs(budget);
    ReferenceChainsTestAccessor::pushPendingExpandForTest(1);
    ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti,
                                                       &mock_jni, &edges);
    EXPECT_EQ(ReferenceChainsTestAccessor::gotwMaxBatch(),
              ReferenceChainsTestAccessor::gotwBatchSize())
        << "a wide remaining deadline should grow the batch to the cap";
    ReferenceChainsTestAccessor::setPassDeadlineNs(0);

    // --- Admission sanity: expansion still walks the graph. Root -> child edge, one more drive,
    // child must be admitted.
    script.push_back({JVMTI_HEAP_REFERENCE_FIELD, rootNode, childNode, -1});
    ReferenceChainsTestAccessor::pushPendingExpandForTest(1);
    ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti,
                                                       &mock_jni, &edges);
    EXPECT_NE(0, tags_ever_assigned[childNode])
        << "expandFrontier failed to admit childNode with adaptive batch_size";

    tracker->stop();
}

// gotwWindowNs() backlog-pressure widening, unit level: the pod regime is a remaining pass window
// (~10ms) smaller than the measured per-call floor (~22-40ms at a 242k-entry tag map), against a
// lane 127k deep.
TEST_F(ReferenceChainsBfsTest, GotwWindowWidensOnlyUnderBacklogPressure) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const u64 budget = ReferenceChainsTestAccessor::gotwCpuBudgetNs();
    const size_t depth = ReferenceChainsTestAccessor::gotwBacklogMinDepth();
    const u64 mult = ReferenceChainsTestAccessor::gotwBacklogWindowMult();
    const u64 floor = budget * 2; // any floor above the nominal window

    // No deadline and no EMA yet: the nominal budget window.
    ReferenceChainsTestAccessor::setGotwEmaCallNs(0);
    EXPECT_EQ(budget, ReferenceChainsTestAccessor::gotwWindowNs(0, depth));

    ReferenceChainsTestAccessor::setGotwEmaCallNs(floor);

    // Floor above the remaining window but a SHALLOW lane: no widening - the remaining window
    // stands (rotation fast-lane stays cheap).
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::gotwWindowNs(1, 1));

    // Floor above the remaining window and a DEEP lane: widened to EMA x mult, never below the
    // remaining window itself.
    EXPECT_EQ(floor * mult,
              ReferenceChainsTestAccessor::gotwWindowNs(1, depth));

    // Floor BELOW the remaining window: no widening even at depth - the ordinary proportional law
    // already fits the call in the window.
    ReferenceChainsTestAccessor::setGotwEmaCallNs(budget / 2);
    EXPECT_EQ(budget,
              ReferenceChainsTestAccessor::gotwWindowNs(budget, depth));
    ReferenceChainsTestAccessor::setGotwEmaCallNs(floor);

    // Floor above the NOMINAL window (deadline already passed, the exact pod's post-call state) at
    // depth: still widened - the floor is paid by the next call regardless, so the batch must
    // amortize it.
    EXPECT_EQ(floor * mult,
              ReferenceChainsTestAccessor::gotwWindowNs(0, depth));

    tracker->stop();
}

// The widened window in action through the real control loop: one GetObjectsWithTags call whose
// floor (simulated by the mock's busy-wait) exceeds both the remaining pass deadline and the
// nominal window, with a backlog deeper than GOTW_BACKLOG_MIN_DEPTH, must GROW the calibrated batch
// (calib x mult, exactly - the window scales with the measured EMA) instead of collapsing it to
// GOTW_MIN_BATCH.
TEST_F(ReferenceChainsBfsTest, AdaptiveBatchGrowsWhenFloorExceedsWindowUnderDeepBacklog) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    // A pass deadline a fraction of the simulated per-call floor: the call overruns it (exactly the
    // pod's 10ms window vs 22-40ms floor), so after the call the loop's deadline check stops the
    // invocation with ONE control update - deterministic arithmetic for the assertion below.
    gotw_delay_ns = ReferenceChainsTestAccessor::gotwCpuBudgetNs(); // 25ms floor
    ReferenceChainsTestAccessor::setPassDeadlineNs(OS::nanotime() + 5000000ULL);
    ReferenceChainsTestAccessor::setGotwBatchSize(ReferenceChainsTestAccessor::gotwMinBatch());
    ReferenceChainsTestAccessor::setGotwEmaCallNs(0); // seeded by the call below

    // A pending lane deep enough to cross GOTW_BACKLOG_MIN_DEPTH.
    const size_t depth = ReferenceChainsTestAccessor::gotwBacklogMinDepth() + 1;
    for (size_t i = 0; i < depth; i++) {
        ReferenceChainsTestAccessor::pushPendingExpandForTest(
            (jlong)(1000000 + i));
    }

    int edges = 0;
    ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti,
                                                       &mock_jni, &edges);

    // EMA after the call = the busy-wait floor (~25ms). The pass deadline is long past, so the
    // window is widened to EMA x GOTW_BACKLOG_WINDOW_MULT, and the control law computes calib x
    // window / ema = calib x mult - exactly, because the window is a whole multiple of the same EMA
    // it divides by.
    EXPECT_EQ(ReferenceChainsTestAccessor::gotwMinBatch() *
                  ReferenceChainsTestAccessor::gotwBacklogWindowMult(),
              ReferenceChainsTestAccessor::gotwBatchSize())
        << "the floor-dominated deep-backlog regime must GROW the batch, "
           "not clamp it to GOTW_MIN_BATCH";

    ReferenceChainsTestAccessor::setPassDeadlineNs(0);
    gotw_delay_ns = 0;
    tracker->stop();
}

// FAIR-SHARE DRAIN persistence: the lane toggle must survive across expandFrontier() invocations.
TEST_F(ReferenceChainsBfsTest, FairShareLaneAlternationPersistsAcrossInvocations) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    int rootNode = addNode();
    int otherRoot = addNode();
    // Two live boundary objects: tag 1 in pending, tag 2 in priority.
    node_tags[rootNode] = 1;
    node_tags[otherRoot] = 2;
    ASSERT_TRUE(tracker->frontierTable()->insert(
        1, 0, 1, 0, FrontierEntryState::EDGE));
    ASSERT_TRUE(tracker->frontierTable()->insert(
        2, 0, 1, 0, FrontierEntryState::EDGE));
    ReferenceChainsTestAccessor::pushPendingExpandForTest(1);
    ReferenceChainsTestAccessor::pushPriorityExpand(2);
    int edges = 0;

    // Mock GetObjectsWithTags calls are ~free, so without a deadline a single expandFrontier()
    // invocation would drain BOTH lanes in one loop.
    gotw_delay_ns = 1 * 1000 * 1000; // 1ms
    ReferenceChainsTestAccessor::setPassDeadlineNs(OS::nanotime() + 200 * 1000);

    // Invocation 1: priority first (the standing preference).
    ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti,
                                                       &mock_jni, &edges);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::priorityExpandSize())
        << "first invocation should drain the priority lane";
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::pendingExpandSize())
        << "first invocation must leave the pending lane for the next one";
    EXPECT_FALSE(ReferenceChainsTestAccessor::expandLanePreferPriority());

    // Rotation refills the priority lane; invocation 2 must STILL prefer the pending lane - the
    // toggle persists, it is not reset per call.
    ReferenceChainsTestAccessor::pushPriorityExpand(2);
    ReferenceChainsTestAccessor::setPassDeadlineNs(OS::nanotime() + 200 * 1000);
    ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti,
                                                       &mock_jni, &edges);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::pendingExpandSize())
        << "second invocation should drain the pending lane";
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::priorityExpandSize())
        << "second invocation must leave the refilled priority lane alone";
    EXPECT_TRUE(ReferenceChainsTestAccessor::expandLanePreferPriority());

    tracker->stop();
}
// FANOUT HYGIENE: a _leak_parent_fanout entry whose parent no longer resolves in the frontier
// (pruned: dead object, or a search-restart wipe) can never be re-walked, so
// collectStaleExpandedEntriesForRotation() must erase it during selection rather than skip it
// forever - without the erase, the fanout grows monotonically with corpses (observed live at ~11k
// entries of overwhelmingly-dead old backing arrays), which both bloats the selection scan and
// turns the fanout cursor's lap arithmetic into mostly wasted skips.
TEST_F(ReferenceChainsBfsTest, StaleRotationEvictsDeadFanoutParents) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    constexpr u32 kLeafKlass = 987;
    ReferenceChainsTestAccessor::setWatchedLeakKlassIdsForTest({kLeafKlass});
    FrontierTable *frontier = tracker->frontierTable();

    // Live fanout parent 1 and dead fanout parent 5 (frontier entry pruned).
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 1, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0,
        /*class_tag=*/42));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 5, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, /*referrer_klass=*/0,
        /*class_tag=*/43));
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, 1, 10);
    ReferenceChainsTestAccessor::trackLeakAccumulation(frontier, kLeafKlass, 5, 20);
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(1));
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(5));

    frontier->clear(5); // parent 5's object died / search restart pruned it

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaleExpandedEntriesForRotation(4);
    ASSERT_EQ(1u, selected.size());
    EXPECT_EQ((jlong)1, selected[0]);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::leakParentFanout(5))
        << "dead fanout parent must be erased during selection";
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::leakParentFanout(1))
        << "live fanout parent must survive";

    tracker->stop();
}


// Leak-tag interception (design A + C): an object pre-tagged with a leak tag (as
// LivenessTracker::tagLeakInstances() would have set on a tracked leaking instance) must be
// admitted by converting the leak tag to a frontier tag, with the leak tag preserved in the
// frontier entry so buildChainEvent() emits it as target_tag - the ReferenceChain <->
// HeapLiveObject correlation key.
TEST_F(ReferenceChainsBfsTest, LeakTagInterceptionConvertsToFrontierTagAndCorrelates) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const jlong leak_tag = ReferenceChainsTestAccessor::leakTagBase();

    int rootNode = addNode();
    int leakChild = addNode();
    int plainChild = addNode();
    // Simulate tagLeakInstances(): the tracked leaking instance already carries a leak tag; the
    // sibling does not.
    node_tags[leakChild] = leak_tag;
    script = {
        {JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, rootNode, -1},
        {JVMTI_HEAP_REFERENCE_FIELD, rootNode, leakChild, -1},
        {JVMTI_HEAP_REFERENCE_FIELD, rootNode, plainChild, -1},
    };

    // A single pass drains this tiny graph to completion, and a completed search releases all JVMTI
    // tags (releaseSearchTags(), "tagsReleased" in runPass's own log) - so read the tags from
    // tags_ever_assigned, which records each tag at assignment time and is never reset (see its own
    // comment), not from node_tags (which reads 0 after release).
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));

    // The leak-tagged child's tag was REPLACED by a frontier tag (small positive, outside the leak
    // range).
    jlong leak_ftag = tags_ever_assigned[leakChild];
    ASSERT_NE(leak_tag, leak_ftag)
        << "leak tag was never intercepted - BFS did not reach the object";
    ASSERT_GT(leak_ftag, 0);
    EXPECT_LT(leak_ftag, leak_tag) << "frontier tag must be outside leak range";

    // The frontier entry preserves the leak tag for correlation.
    EXPECT_EQ(leak_tag, ReferenceChainsTestAccessor::frontierLeakTag(leak_ftag));

    // The untagged sibling got an ordinary admit: frontier tag assigned, but no leak tag stored.
    jlong plain_ftag = tags_ever_assigned[plainChild];
    ASSERT_GT(plain_ftag, 0);
    EXPECT_EQ(0, ReferenceChainsTestAccessor::frontierLeakTag(plain_ftag));

    // Design C: buildChainEvent() reports the leak tag as target_tag for the leak-tagged instance,
    // and the plain frontier tag for the sibling.
    ReferenceChainEvent event;
    ASSERT_TRUE(ReferenceChainsTestAccessor::buildChainEventForTest(
        &mock_jvmti, &mock_jni, leak_ftag, &event));
    EXPECT_EQ((u64)leak_tag, event._target_tag)
        << "chain target tag must be the leak tag (correlation key)";
    EXPECT_GE(event._depth, 1u) << "leak child sits behind the root, not at it";

    ReferenceChainEvent plain_event;
    ASSERT_TRUE(ReferenceChainsTestAccessor::buildChainEventForTest(
        &mock_jvmti, &mock_jni, plain_ftag, &plain_event));
    EXPECT_EQ((u64)plain_ftag, plain_event._target_tag)
        << "untagged instance must keep the frontier tag as target tag";

    tracker->stop();
}

// Candidate-scoped reach, prong 1 (walkCandidateThreadLocals()): a leak held through the leaking
// thread's ThreadLocalMap must be intercepted with its full chain by ONE bounded walk from the
// Thread object, no matter what the ordinary BFS backlog state is - and the walk's gates must keep
// it off the Thread's non-thread-local fields entirely.
TEST_F(ReferenceChainsBfsTest, ThreadWalkDescendsOnlyThreadLocalMapAndInterceptsLeak) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    // The classes descendFromAnchor()'s resolutions look up by FindClass name (see
    // registerClassForFindClass' own comment) + the scripted graph's own classes.
    void *threadCls = (void *)0x3001, *tlmapCls = (void *)0x3002,
         *loaderCls = (void *)0x3003, *holderCls = (void *)0x3004,
         *chunkCls = (void *)0x3005;
    int tlmapIdx =
        registerClassForFindClass(tlmapCls,
                                  "java/lang/ThreadLocal$ThreadLocalMap",
                                  "Ljava/lang/ThreadLocal$ThreadLocalMap;");
    int loaderIdx =
        registerClassForFindClass(loaderCls, "java/lang/ClassLoader",
                                  "Ljava/lang/ClassLoader;");
    registerClassForFindClass(threadCls, "java/lang/Thread",
                               "Ljava/lang/Thread;");
    int holder = addClass(holderCls, "Lcom/rc/descendwalk/Holder;");
    int chunk = addClass(chunkCls, "Lcom/rc/descendwalk/LeakChunk;");
    thread_class = threadCls;
    ReferenceChainsTestAccessor::resolveLoadedClasses(&mock_jvmti, &mock_jni);

    int threadNode = addNode();
    int threadNode2 = addNode(); // second candidate thread: fresh-admission path
    int tlmapNode = addNode();
    int loaderNode = addNode();   // Thread's contextClassLoader: anchor gate
    int loaderNode2 = addNode();  // a ClassLoader below the gate: no-descend
    int holderNode = addNode();
    int leakChunk = addNode();

    const jlong leak_tag = ReferenceChainsTestAccessor::leakTagBase();
    node_tags[leakChunk] = leak_tag;

    // Topological order (mock_FollowReferences replays edges in script order, expanding only refs
    // the production callback said to descend into).
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, threadNode, tlmapNode,
         /*class_idx=*/-1},
        {JVMTI_HEAP_REFERENCE_FIELD, threadNode, loaderNode,
         /*class_idx=*/-1},
        {JVMTI_HEAP_REFERENCE_FIELD, tlmapNode, holderNode, holder},
        {JVMTI_HEAP_REFERENCE_FIELD, tlmapNode, loaderNode2,
         /*class_idx=*/-1},
        {JVMTI_HEAP_REFERENCE_FIELD, holderNode, leakChunk, chunk},
    };
    // The anchor gate compares the REFEREE's class tag, so the thread edges' class_idx values
    // matter: the tlmap edge carries ThreadLocalMap's tag, and the loader edges ClassLoader's.
    script[0].class_idx = tlmapIdx;
    script[1].class_idx = loaderIdx;
    script[3].class_idx = loaderIdx;

    // The first thread walks the REUSE path: its Thread object is already admitted (root-attached
    // THREAD entry + JVMTI tag) exactly as it is in production after the first walk pass or root
    // enumeration.
    FrontierTable *frontier = tracker->frontierTable();
    jlong anchor_tag =
        tracker->tagObject(&mock_jvmti,
                           reinterpret_cast<jobject>(&node_tags[threadNode]));
    ASSERT_GT(anchor_tag, 0);
    node_tags[threadNode] = anchor_tag;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, anchor_tag, 0, 0, FrontierEntryState::FRONTIER,
        (u8)JVMTI_HEAP_REFERENCE_THREAD));

    // Two candidate slots, two qualifying tids: tid 777's thread is pre-anchored (reuse path), tid
    // 778's is untagged (fresh-admission path - GetObjectClass + tagObject + insert, the path a
    // never-walked thread takes in production).
    jint tids0[] = {777};
    jint tids1[] = {778};
    ReferenceChainsTestAccessor::seedCandidateSlotForTest(
        /*slot=*/0, /*klass_id=*/6, tids0, 1);
    ReferenceChainsTestAccessor::seedCandidateSlotForTest(
        /*slot=*/1, /*klass_id=*/6, tids1, 1);
    tracker->registerThreadObject(
        &mock_jni, 777, reinterpret_cast<jthread>(&node_tags[threadNode]));
    tracker->registerThreadObject(
        &mock_jni, 778, reinterpret_cast<jthread>(&node_tags[threadNode2]));

    int edges = 0;
    ReferenceChainsTestAccessor::walkCandidateThreadLocalsForTest(
        &mock_jvmti, &mock_jni, 1000, &edges);

    // The ThreadLocalMap-held chain was admitted end-to-end and the leak-tagged chunk was
    // intercepted (tag replaced by a frontier tag, leak tag preserved for correlation).
    jlong thread_ftag = anchor_tag;
    jlong tlmap_ftag = tags_ever_assigned[tlmapNode];
    ASSERT_GT(tlmap_ftag, 0) << "anchor gate did not descend into ThreadLocalMap";
    jlong holder_ftag = tags_ever_assigned[holderNode];
    ASSERT_GT(holder_ftag, 0) << "walk did not descend below ThreadLocalMap";
    jlong chunk_ftag = tags_ever_assigned[leakChunk];
    ASSERT_NE(chunk_ftag, leak_tag)
        << "leak-tagged chunk under the ThreadLocalMap was never intercepted";
    ASSERT_GT(chunk_ftag, 0);
    EXPECT_EQ(leak_tag, ReferenceChainsTestAccessor::frontierLeakTag(chunk_ftag));

    // Chain shape: Thread (root-attached, THREAD root kind) -> ThreadLocalMap -> holder -> chunk.
    FrontierEntry thread_entry{};
    ASSERT_TRUE(frontier->lookup(thread_ftag, &thread_entry));
    EXPECT_EQ(0, thread_entry.parent_tag);
    EXPECT_EQ((u8)JVMTI_HEAP_REFERENCE_THREAD, thread_entry.root_kind);
    FrontierEntry chunk_entry{};
    ASSERT_TRUE(frontier->lookup(chunk_ftag, &chunk_entry));
    EXPECT_EQ(holder_ftag, chunk_entry.parent_tag);
    EXPECT_EQ(3u, chunk_entry.depth);

    // The gates kept the walk off the metadata branches: neither the Thread's own
    // contextClassLoader edge (anchor gate) nor a ClassLoader below ThreadLocalMap (no-descend
    // gate) was admitted.
    EXPECT_EQ(0, tags_ever_assigned[loaderNode])
        << "anchor gate must not admit the Thread's non-ThreadLocalMap fields";
    EXPECT_EQ(0, tags_ever_assigned[loaderNode2])
        << "no-descend gate must not admit fat-metadata classes below the anchor";

    // The second thread took the fresh-admission path (no prior tag/entry): its Thread object was
    // admitted root-attached with the THREAD root kind.
    jlong thread2_ftag = ReferenceChainsTestAccessor::getTagForTest(
        &mock_jvmti, reinterpret_cast<jobject>(&node_tags[threadNode2]));
    ASSERT_GT(thread2_ftag, 0) << "fresh thread anchor was never admitted";
    FrontierEntry thread2_entry{};
    ASSERT_TRUE(frontier->lookup(thread2_ftag, &thread2_entry));
    EXPECT_EQ(0, thread2_entry.parent_tag);
    EXPECT_EQ((u8)JVMTI_HEAP_REFERENCE_THREAD, thread2_entry.root_kind);

    tracker->stop();
}

// unregisterThreadObject() must defer the global-ref deletion to releaseEndedThreadRefs():
// walkCandidateThreadLocals() copies the jobject out of _thread_objects under _thread_objects_lock,
// releases the lock, and can still be using it as a FollowReferences anchor when a concurrent
// ThreadEnd erases the entry - deleting there would be JNI use-after-free (see
// _thread_refs_pending_delete's comment).
TEST_F(ReferenceChainsBfsTest, ThreadRefUnregisterDefersGlobalRefDeletion) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    int threadNode = addNode();
    tracker->registerThreadObject(
            &mock_jni, 555, reinterpret_cast<jthread>(&node_tags[threadNode]));
    tracker->unregisterThreadObject(&mock_jni, 555);
    // The erasing side only enqueues - no DeleteGlobalRef yet.
    EXPECT_EQ(0, global_refs_deleted_);

    // The drain deletes exactly the queued ref, and draining an empty list is a no-op.
    tracker->releaseEndedThreadRefs(&mock_jni);
    EXPECT_EQ(1, global_refs_deleted_);
    tracker->releaseEndedThreadRefs(&mock_jni);
    EXPECT_EQ(1, global_refs_deleted_);

    tracker->stop();
}

// No pass runs while the tracker is idle, so threadLoop()'s per-iteration tail must drain the refs
// of threads that ended in the meantime - otherwise thread churn keeps queueing refs that are never
// deleted.
TEST_F(ReferenceChainsBfsTest, LoopIterationDrainsEndedThreadRefsWithoutPass) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    int threadNode1 = addNode();
    int threadNode2 = addNode();
    tracker->registerThreadObject(
            &mock_jni, 556, reinterpret_cast<jthread>(&node_tags[threadNode1]));
    tracker->registerThreadObject(
            &mock_jni, 557, reinterpret_cast<jthread>(&node_tags[threadNode2]));
    tracker->unregisterThreadObject(&mock_jni, 556);
    tracker->unregisterThreadObject(&mock_jni, 557);
    ASSERT_EQ(2u, ReferenceChainsTestAccessor::pendingThreadRefDeletesForTest());

    tracker->finishLoopIterationSerialized(&mock_jvmti, &mock_jni);
    EXPECT_EQ(2, global_refs_deleted_);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::pendingThreadRefDeletesForTest());

    tracker->stop();
}

// An onThreadStart() that read Profiler::_reference_chains_active before Profiler::stop() cleared it
// can call registerThreadObject() after releaseAllThreadObjects(); the registry is closed by then,
// so the new global ref is deleted instead of surviving into a later recording.
TEST_F(ReferenceChainsBfsTest, ThreadRefRegistrationAfterReleaseAllIsDropped) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    tracker->releaseAllThreadObjects(&mock_jni);

    int threadNode = addNode();
    int deleted_before = global_refs_deleted_;
    tracker->registerThreadObject(
            &mock_jni, 556, reinterpret_cast<jthread>(&node_tags[threadNode]));
    EXPECT_EQ(nullptr, ReferenceChainsTestAccessor::threadObjectForTest(556))
        << "registerThreadObject() registered into a released registry";
    EXPECT_EQ(deleted_before + 1, global_refs_deleted_)
        << "the rejected registration's global ref was not deleted";

    // The next recording's start() reopens the registry.
    ASSERT_FALSE(tracker->start(args));
    tracker->registerThreadObject(
            &mock_jni, 556, reinterpret_cast<jthread>(&node_tags[threadNode]));
    EXPECT_NE(nullptr, ReferenceChainsTestAccessor::threadObjectForTest(556));

    tracker->releaseAllThreadObjects(&mock_jni);
    tracker->stop();
}

// ProfilerTestAccessor - friend of Profiler (profiler.h), defined per translation unit like the
// identically-named classes in faultInjection_ut.cpp and referenceChainJfrRoundtrip_ut.cpp. Drives
// the private JVMTI thread-lifecycle handlers with no-op engines (both engines are NULL until
// Profiler::start(), which needs a live JVM).
class ProfilerTestAccessor {
public:
    static void setCpuEngine(Profiler *p, Engine *e) { p->_cpu_engine = e; }
    static void setWallEngine(Profiler *p, Engine *e) { p->_wall_engine = e; }
    static void setReferenceChainsActive(Profiler *p, bool v) { p->_reference_chains_active = v; }
    static Engine *cpuEngine(Profiler *p) { return p->_cpu_engine; }
    static Engine *wallEngine(Profiler *p) { return p->_wall_engine; }
    static void setEngines(Profiler *p, Engine *cpu, Engine *wall) {
        p->_cpu_engine = cpu;
        p->_wall_engine = wall;
    }
    static State state(Profiler *p) { return p->_state.load(std::memory_order_acquire); }
    static void setState(Profiler *p, State s) { p->_state.store(s, std::memory_order_release); }
    static int eventMask(Profiler *p) { return p->_event_mask; }
    static void setEventMask(Profiler *p, int mask) { p->_event_mask = mask; }
    static bool referenceChainsActive(Profiler *p) {
        return p->_reference_chains_active.load(std::memory_order_acquire);
    }
    static jvmtiEventMode threadEventsState(Profiler *p) { return p->_thread_events_state; }
    static void setThreadEventsState(Profiler *p, jvmtiEventMode m) { p->_thread_events_state = m; }
    static void onThreadStart(Profiler *p, jvmtiEnv *jvmti, JNIEnv *jni, jthread thread) {
        p->onThreadStart(jvmti, jni, thread);
    }
    static void onThreadEnd(Profiler *p, jvmtiEnv *jvmti, JNIEnv *jni, jthread thread) {
        p->onThreadEnd(jvmti, jni, thread);
    }
};

// updateThreadName(self=true) in onThreadStart() queries GetThreadInfo(); failing it skips the
// name bookkeeping, which this test does not exercise.
static jvmtiError JNICALL mock_GetThreadInfoUnavailable(jvmtiEnv *, jthread, jvmtiThreadInfo *) {
    return JVMTI_ERROR_THREAD_NOT_ALIVE;
}

// A thread started after recording start must reach the tid -> Thread registry through
// Profiler::onThreadStart() (registerExistingThreads() only snapshots threads alive at start),
// otherwise walkCandidateThreadLocals() never walks its thread-locals; onThreadEnd() must hand the
// ref to deferred deletion so a dead thread is not pinned or anchored under a reused tid.
TEST_F(ReferenceChainsBfsTest, ProfilerThreadLifecycleRegistersLateThreadObject) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    // Earlier tests leave thread refs registered (the tracker singleton outlives them); start from
    // an empty registry so the counts below are exact. start() reopens it.
    tracker->releaseAllThreadObjects(&mock_jni);
    ASSERT_FALSE(tracker->start(args));
    jvmti_tbl.GetThreadInfo = &mock_GetThreadInfoUnavailable;

    Profiler *profiler = Profiler::instance();
    Engine noop_engine;
    Engine *orig_cpu_engine = profiler->cpuEngine();
    Engine *orig_wall_engine = profiler->wallEngine();
    ProfilerTestAccessor::setCpuEngine(profiler, &noop_engine);
    ProfilerTestAccessor::setWallEngine(profiler, &noop_engine);
    ProfilerTestAccessor::setReferenceChainsActive(profiler, true);

    int threadNode = addNode();
    jthread thread_obj = reinterpret_cast<jthread>(&node_tags[threadNode]);
    int tid = -1;
    jobject registered = nullptr;
    jobject after_end = nullptr;
    size_t pending_after_end = 0;
    // A fresh native thread: onThreadEnd() releases the calling thread's ProfiledThread.
    std::thread late([&]() {
        ProfilerTestAccessor::onThreadStart(profiler, &mock_jvmti, &mock_jni, thread_obj);
        tid = ProfiledThread::currentTid();
        registered = ReferenceChainsTestAccessor::threadObjectForTest(tid);
        ProfilerTestAccessor::onThreadEnd(profiler, &mock_jvmti, &mock_jni, thread_obj);
        after_end = ReferenceChainsTestAccessor::threadObjectForTest(tid);
        pending_after_end = ReferenceChainsTestAccessor::pendingThreadRefDeletesForTest();
    });
    late.join();

    ProfilerTestAccessor::setReferenceChainsActive(profiler, false);
    ProfilerTestAccessor::setCpuEngine(profiler, orig_cpu_engine);
    ProfilerTestAccessor::setWallEngine(profiler, orig_wall_engine);

    ASSERT_GE(tid, 0);
    EXPECT_EQ(reinterpret_cast<jobject>(thread_obj), registered)
        << "onThreadStart() did not register the late thread's Thread object";
    EXPECT_EQ(nullptr, after_end)
        << "onThreadEnd() left the dead thread's Thread object registered";
    EXPECT_EQ(1u, pending_after_end)
        << "onThreadEnd() must queue exactly one ref for deferred deletion";

    // releaseAllThreadObjects() (Profiler::stop()'s teardown) deletes every queued ref.
    int deleted_before = global_refs_deleted_;
    tracker->releaseAllThreadObjects(&mock_jni);
    EXPECT_EQ(deleted_before + 1, global_refs_deleted_);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::pendingThreadRefDeletesForTest());

    tracker->stop();
}

// Candidate-scoped reach, prong 2 (collectStaticFieldAnchorsForRotation()/
// walkStaticFieldAnchors()): the collector selects exactly the root-attached static-holder entries
// with a wrapping cursor, and the walk reaches a leak held 3-4 hops inside a static collection in
// one bounded call - the shape the one-hop Tier-2 rotation demonstrably cannot reach from an
// un-expanded FRONTIER holder on a rising heap (pod rounds 5-6).

// ---------------------------------------------------------------------------------------------
// Production-caller-path tests for the anchor-observation journal. Each drives a real traversal
// caller (runPass(), expandFrontier(), walkCandidateThreadLocals()); the scope those callers own
// applies the callbacks' records at the return boundary, and a full journal aborts the report
// before its destructive transition so the same object is reported again by a later traversal.
// ---------------------------------------------------------------------------------------------

namespace {

using T8Acc = ReferenceChainsTestAccessor;

// Fills the live caller scope at a JVMTI return boundary so the next real callback reaches overflow.
struct T8JournalFill {
    static inline bool fill_on_ior = false;
    static inline int fill_on_follow_call = -1; // 0-based FollowReferences call to fill before
    static inline int follow_calls = 0;
    static inline jlong holder_tag = 0;
    static inline jlong holder_class_tag = -9101;
    static inline u32 count_after_fill = 0;

    // The fill saturates the journal by staging LOCAL reports production would bound to what
    // replay can absorb; the unbounded override is active from seedHolder() until reset().
    static void reset(ReferenceChainTracker *tracker = nullptr) {
        fill_on_ior = false;
        fill_on_follow_call = -1;
        follow_calls = 0;
        holder_tag = 0;
        count_after_fill = 0;
        if (tracker != nullptr) {
            T8Acc::setLocalStagingBudgetOverrideForTest(0);
        }
    }

    // Keeps one fixture frontier entry for tests that assert the count after a rejected report.
    static void seedHolder(ReferenceChainTracker *tracker) {
        T8Acc::setLocalStagingBudgetOverrideForTest(0xFFFFFFFFu);
        holder_tag = tracker->nextTag();
        T8Acc::primeClassShapeForTest(holder_class_tag, false);
        ASSERT_TRUE(T8Acc::insertFrontierEntry(
            tracker->frontierTable(), holder_tag, /*parent_tag=*/1, /*depth=*/1,
            FrontierEntryState::FRONTIER, JVMTI_HEAP_REFERENCE_STACK_LOCAL, 0,
            holder_class_tag));
    }

    static void fill(const void *user_data) {
        auto *ctx = const_cast<ReferenceChainPassContext *>(
            static_cast<const ReferenceChainPassContext *>(user_data));
        count_after_fill = static_cast<u32>(T8Acc::fillAnchorJournalForTest(
            *ctx, AnchorObservationBuffer::CAPACITY));
    }
};

jvmtiError JNICALL t8FillingIterate(jvmtiEnv *env, jvmtiHeapRootCallback root_cb,
                                    jvmtiStackReferenceCallback stack_cb,
                                    jvmtiObjectReferenceCallback object_cb,
                                    const void *user_data) {
    if (T8JournalFill::fill_on_ior) {
        T8JournalFill::fill(user_data);
    }
    return ReferenceChainsMockHeap::mock_IterateOverReachableObjects(
        env, root_cb, stack_cb, object_cb, user_data);
}

jvmtiError JNICALL t8FillingFollow(jvmtiEnv *env, jint heap_filter, jclass klass,
                                   jobject initial_object,
                                   const jvmtiHeapCallbacks *callbacks, const void *user_data) {
    if (T8JournalFill::follow_calls++ == T8JournalFill::fill_on_follow_call) {
        T8JournalFill::fill(user_data);
    }
    return ReferenceChainsMockHeap::mock_FollowReferences(
        env, heap_filter, klass, initial_object, callbacks, user_data);
}

// A scripted-root pass must enumerate roots, whatever an earlier pass of the singleton left.
void t8AllowRootEnumeration() {
    T8Acc::setRootEnumRawStateForTest(0, 0);
}

} // namespace

// Root enumeration: the prefix accepted before a JVMTI error is applied before the error handling
// returns, and the enumeration the error cut short is retried by the next pass.
TEST_F(ReferenceChainsBfsTest, RootEnumerationAppliesAcceptedPrefixBeforeJvmtiError) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const jlong leak_base = T8Acc::leakTagBase();
    int n[3] = {addNode(), addNode(), addNode()};
    for (int i = 0; i < 3; i++) {
        node_tags[n[i]] = leak_base + i;
        script.push_back({JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, n[i], -1});
    }
    active_fixture->ior_error_after_prefix = JVMTI_ERROR_OUT_OF_MEMORY;
    active_fixture->ior_prefix_count = 2;
    t8AllowRootEnumeration();

    bool truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    // Two reports crossed the callback; the error then cut the walk before the third.
    EXPECT_EQ((int)JVMTI_ITERATION_CONTINUE, active_fixture->last_ior_control);
    jlong f0 = tags_ever_assigned[n[0]];
    jlong f1 = tags_ever_assigned[n[1]];
    ASSERT_NE(leak_base + 0, f0);
    ASSERT_GT(f0, 0);
    ASSERT_GT(f1, 0);
    EXPECT_EQ(0, tags_ever_assigned[n[2]]) << "the third root was never reported";
    EXPECT_EQ(leak_base + 2, node_tags[n[2]]);
    // The accepted prefix was flushed before the error return: both durable roots are indexed and
    // nothing is left in the journal.
    EXPECT_TRUE(T8Acc::anchorIndexContainsForTest(f0));
    EXPECT_TRUE(T8Acc::anchorIndexContainsForTest(f1));
    EXPECT_EQ(2u, T8Acc::anchorIndexSizeForTest());
    EXPECT_EQ(0u, T8Acc::journalCountForTest());

    // Retry: the third root is reported and indexed by the next enumeration.
    active_fixture->ior_error_after_prefix = JVMTI_ERROR_NONE;
    t8AllowRootEnumeration();
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    jlong f2 = tags_ever_assigned[n[2]];
    ASSERT_GT(f2, 0);
    EXPECT_NE(leak_base + 2, f2);
    EXPECT_TRUE(T8Acc::anchorIndexContainsForTest(f2));
    EXPECT_EQ(3u, T8Acc::anchorIndexSizeForTest());

    tracker->stop();
}

// Root enumeration with a full journal: the rejected leak conversion is not performed (the object
// keeps its leak tag, no frontier entry appears), the accepted prefix is still applied, and the
// retry converts it.
TEST_F(ReferenceChainsBfsTest, RootEnumerationOverflowLeavesLeakTagForRetry) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    int leak_node = addNode();
    const jlong leak_tag = T8Acc::leakTagBase() + 7;
    node_tags[leak_node] = leak_tag;
    script = {{JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, leak_node, -1}};

    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_ior = true;
    jvmti_tbl.IterateOverReachableObjects = &t8FillingIterate;
    t8AllowRootEnumeration();

    bool truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    ASSERT_EQ(AnchorObservationBuffer::CAPACITY, T8JournalFill::count_after_fill)
        << "the journal must be full when the rejected report arrives";
    EXPECT_TRUE(truncated);
    EXPECT_EQ((int)JVMTI_ITERATION_ABORT, active_fixture->last_ior_control);
    EXPECT_EQ(leak_tag, node_tags[leak_node]) << "overflow must leave the leak tag installed";
    EXPECT_EQ(1u, tracker->frontierTable()->size())
        << "no frontier entry may exist for the rejected conversion (only the fill holder)";
    EXPECT_EQ(0u, T8Acc::anchorIndexSizeForTest());
    EXPECT_EQ(0u, T8Acc::journalCountForTest()) << "the full prefix is replayed and cleared";

    jvmti_tbl.IterateOverReachableObjects = &mock_IterateOverReachableObjects;
    T8JournalFill::reset(tracker);
    t8AllowRootEnumeration();
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    jlong converted = tags_ever_assigned[leak_node];
    ASSERT_GT(converted, 0) << "the retry never converted the leak-tagged root";
    EXPECT_NE(leak_tag, converted);
    EXPECT_TRUE(T8Acc::anchorIndexContainsForTest(converted));

    tracker->stop();
}

// Root upgrade of an already-admitted transient root to a durable one is a destructive transition:
// with a full journal the entry stays as it was and the next enumeration upgrades it.
TEST_F(ReferenceChainsBfsTest, RootEnumerationOverflowLeavesRootKindUnchangedForRetry) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    int node = addNode();
    jlong tag = tracker->nextTag();
    node_tags[node] = tag;
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
                                           JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    script = {{JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, node, -1}};

    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_ior = true;
    jvmti_tbl.IterateOverReachableObjects = &t8FillingIterate;
    t8AllowRootEnumeration();

    bool truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    ASSERT_EQ(AnchorObservationBuffer::CAPACITY, T8JournalFill::count_after_fill);
    EXPECT_TRUE(truncated);
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(tag, &entry));
    EXPECT_EQ((u8)JVMTI_HEAP_REFERENCE_STACK_LOCAL, entry.root_kind)
        << "the rejected upgrade must not be performed";
    EXPECT_EQ(0, entry.parent_tag);
    EXPECT_EQ(tag, node_tags[node]);
    EXPECT_FALSE(T8Acc::anchorIndexContainsForTest(tag));

    jvmti_tbl.IterateOverReachableObjects = &mock_IterateOverReachableObjects;
    T8JournalFill::reset(tracker);
    t8AllowRootEnumeration();
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    ASSERT_TRUE(frontier->lookup(tag, &entry));
    EXPECT_EQ((u8)JVMTI_HEAP_REFERENCE_JNI_GLOBAL, entry.root_kind);
    EXPECT_TRUE(T8Acc::anchorIndexContainsForTest(tag));

    tracker->stop();
}

namespace {

// Seeds the demotion shape: `parent` is a queued, root-attached stack-local entry whose expansion
// delivers an edge onto `holder`, a root-attached STATIC_FIELD entry (deeper path => demotion).
struct T8DemotionSeed {
    static constexpr jlong kParentTag = 104;
    static constexpr jlong kHolderTag = 105;
};

} // namespace

// Expansion with a full journal: the demotion that would drop a durable root is not performed
// (entry stays root-attached, no at-risk push), the batch stays queued, and the retry demotes it.
TEST_F(ReferenceChainsBfsTest, ExpansionOverflowKeepsDemotionAndBatchForRetry) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    int parent = addNode();
    int holder = addNode();
    script = {{JVMTI_HEAP_REFERENCE_FIELD, parent, holder, -1}};
    node_tags[parent] = T8DemotionSeed::kParentTag;
    node_tags[holder] = T8DemotionSeed::kHolderTag;
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, T8DemotionSeed::kHolderTag, 0, 0,
                                           FrontierEntryState::FRONTIER,
                                           JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, T8DemotionSeed::kParentTag, 0, 0,
                                           FrontierEntryState::FRONTIER,
                                           JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    T8Acc::pushPendingExpandForTest(T8DemotionSeed::kParentTag);

    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    jvmti_tbl.FollowReferences = &t8FillingFollow;

    int edges = 0;
    bool truncated = false;
    // The test-only journal fill has no FIFO effect; the rejected demotion must not push one.
    const size_t fifo_before = T8Acc::staticAnchorFifoSizeForTest();
    T8Acc::expandFrontierWithBudgetForTest(&mock_jvmti, &mock_jni, 1000, &edges, &truncated);
    ASSERT_EQ(AnchorObservationBuffer::CAPACITY, T8JournalFill::count_after_fill);
    EXPECT_TRUE(truncated);
    EXPECT_EQ((int)JVMTI_VISIT_ABORT, active_fixture->last_follow_control);
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(T8DemotionSeed::kHolderTag, &entry));
    EXPECT_EQ(0, entry.parent_tag) << "the rejected demotion must not be performed";
    EXPECT_EQ(0u, entry.depth);
    EXPECT_EQ(fifo_before, T8Acc::staticAnchorFifoSizeForTest());
    EXPECT_EQ(0u, T8Acc::journalCountForTest());
    // Incomplete batch: the source obligation stays queued and un-expanded.
    EXPECT_EQ(std::vector<jlong>{T8DemotionSeed::kParentTag}, T8Acc::pendingExpandContents());
    FrontierEntry parent_entry{};
    ASSERT_TRUE(frontier->lookup(T8DemotionSeed::kParentTag, &parent_entry));
    EXPECT_EQ(FrontierEntryState::FRONTIER, parent_entry.state);

    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);
    edges = 0;
    T8Acc::expandFrontierWithBudgetForTest(&mock_jvmti, &mock_jni, 1000, &edges, &truncated);
    EXPECT_FALSE(truncated);
    ASSERT_TRUE(frontier->lookup(T8DemotionSeed::kHolderTag, &entry));
    EXPECT_EQ(T8DemotionSeed::kParentTag, entry.parent_tag);
    EXPECT_EQ(1u, entry.depth);
    EXPECT_TRUE(T8Acc::staticAnchorFifoContainsForTest(T8DemotionSeed::kHolderTag));
    EXPECT_EQ(0u, T8Acc::pendingExpandSize());
    ASSERT_TRUE(frontier->lookup(T8DemotionSeed::kParentTag, &parent_entry));
    EXPECT_EQ(FrontierEntryState::EXPANDED, parent_entry.state);

    tracker->stop();
}

// Expansion: records accepted before a JVMTI error are flushed before the error handling, and the
// batch (no entry known complete) stays queued.
TEST_F(ReferenceChainsBfsTest, ExpansionAppliesAcceptedPrefixBeforeJvmtiError) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    int first = addNode();
    int second = addNode();
    int holder = addNode();
    int child = addNode();
    node_tags[first] = 104;
    node_tags[second] = 106;
    node_tags[holder] = 105;
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, first, holder, -1},
        {JVMTI_HEAP_REFERENCE_FIELD, second, child, -1},
    };
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, 105, 0, 0, FrontierEntryState::FRONTIER,
                                           JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    for (jlong tag : {104, 106}) {
        ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
                                               JVMTI_HEAP_REFERENCE_STACK_LOCAL));
        T8Acc::pushPendingExpandForTest(tag);
    }
    // Two holder->element reports, then the first->holder demotion edge, then the error.
    active_fixture->follow_error_after_prefix = JVMTI_ERROR_OUT_OF_MEMORY;
    active_fixture->follow_prefix_count = 3;

    int edges = 0;
    bool truncated = false;
    T8Acc::expandFrontierWithBudgetForTest(&mock_jvmti, &mock_jni, 1000, &edges, &truncated);
    EXPECT_TRUE(truncated);
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(105, &entry));
    EXPECT_EQ(104, entry.parent_tag) << "the demotion delivered before the error was kept";
    EXPECT_TRUE(T8Acc::staticAnchorFifoContainsForTest(105))
        << "its at-risk record was flushed before the error return";
    EXPECT_EQ(0u, T8Acc::journalCountForTest());
    EXPECT_EQ(0, tags_ever_assigned[child]) << "the error cut the walk before the second edge";
    EXPECT_EQ((std::vector<jlong>{104, 106}), T8Acc::pendingExpandContents());

    tracker->stop();
}

// Expansion: budget exhaustion keeps the accepted prefix, which includes the demotion delivered
// before the budget ran out.
TEST_F(ReferenceChainsBfsTest, ExpansionBudgetExhaustionKeepsAcceptedPrefix) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    int parent = addNode();
    int holder = addNode();
    int admitted = addNode();
    int refused = addNode();
    node_tags[parent] = 104;
    node_tags[holder] = 105;
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, parent, holder, -1},
        {JVMTI_HEAP_REFERENCE_FIELD, parent, admitted, -1},
        {JVMTI_HEAP_REFERENCE_FIELD, parent, refused, -1},
    };
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, 105, 0, 0, FrontierEntryState::FRONTIER,
                                           JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, 104, 0, 0, FrontierEntryState::FRONTIER,
                                           JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    T8Acc::pushPendingExpandForTest(104);

    int edges = 0;
    bool truncated = false;
    T8Acc::expandFrontierWithBudgetForTest(&mock_jvmti, &mock_jni, 1, &edges, &truncated);
    EXPECT_TRUE(truncated);
    EXPECT_EQ(1, edges);
    EXPECT_GT(tags_ever_assigned[admitted], 0);
    EXPECT_EQ(0, tags_ever_assigned[refused]);
    EXPECT_EQ((int)JVMTI_VISIT_ABORT, active_fixture->last_follow_control);
    EXPECT_TRUE(T8Acc::staticAnchorFifoContainsForTest(105))
        << "the demotion recorded before the budget abort must be applied";
    EXPECT_EQ(0u, T8Acc::journalCountForTest());

    tracker->stop();
}

// Root enumeration cut short by a full frontier: the rediscovery accepted before the cap-hitting
// root is flushed (indexed) on the abandoning exit, with nothing left in the journal.
TEST_F(ReferenceChainsBfsTest, RootEnumerationFrontierCapExitFlushesAcceptedAnchor) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000:framecap=1"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    int known = addNode();
    int fresh = addNode();
    const jlong known_tag = tracker->nextTag();
    node_tags[known] = known_tag;
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, known_tag, 0, 0, FrontierEntryState::FRONTIER,
                                           JVMTI_HEAP_REFERENCE_JNI_GLOBAL));
    ASSERT_EQ(1u, frontier->size());
    ASSERT_FALSE(T8Acc::anchorIndexContainsForTest(known_tag));
    script = {
        {JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, known, -1},
        {JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, fresh, -1},
    };
    t8AllowRootEnumeration();

    bool truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    EXPECT_EQ((int)JVMTI_ITERATION_ABORT, active_fixture->last_ior_control);
    EXPECT_EQ(0, tags_ever_assigned[fresh]) << "the second root must not be admitted";
    EXPECT_EQ(1u, frontier->size()) << "the cap must have been what refused the second root";
    EXPECT_EQ(SearchState::ABANDONED, tracker->searchState());
    EXPECT_EQ((u8)SearchAbandonReason::FRONTIER_CAP, T8Acc::searchAbandonReasonForTest());
    EXPECT_TRUE(T8Acc::anchorIndexContainsForTest(known_tag))
        << "the rediscovery accepted before the cap exit must be flushed";
    EXPECT_EQ(1u, T8Acc::anchorIndexSizeForTest());
    EXPECT_EQ(0u, T8Acc::journalCountForTest());

    tracker->stop();
}

// Static sweep with a full journal: the rejected static attachment is not admitted, the lap is not
// reported complete (the next pass sweeps again), exactly one resweep retry is requested, and the
// retry admits and indexes the holder.
TEST_F(ReferenceChainsBfsTest, StaticSweepOverflowRetriesChunkWithoutServing) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    int class_node = addNode();
    int holder = addNode();
    addClass((void *)&node_tags[class_node], "Lcom/rc/statics/OverflowHolder;");
    script = {{JVMTI_HEAP_REFERENCE_STATIC_FIELD, class_node, holder, -1}};

    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0; // no candidates: the sweep is the first Follow call
    jvmti_tbl.FollowReferences = &t8FillingFollow;
    t8AllowRootEnumeration();
    const u64 gen_before = T8Acc::durableAnchorResweepGenForTest();

    bool truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    ASSERT_EQ(AnchorObservationBuffer::CAPACITY, T8JournalFill::count_after_fill)
        << "the sweep's walk must be the one that met the full journal";
    EXPECT_TRUE(truncated);
    EXPECT_EQ(0, tags_ever_assigned[holder]) << "the rejected admission must not be performed";
    EXPECT_EQ(0, node_tags[holder]);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ(gen_before + 1, T8Acc::durableAnchorResweepGenForTest())
        << "a rejected static attachment requests exactly one resweep";
    EXPECT_TRUE(T8Acc::durableAnchorResweepUnservedForTest());
    EXPECT_EQ(0u, T8Acc::journalCountForTest());

    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);
    t8AllowRootEnumeration();
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    jlong admitted_tag = tags_ever_assigned[holder];
    ASSERT_GT(admitted_tag, 0) << "overflow was reported as a served chunk: no second sweep ran";
    EXPECT_TRUE(T8Acc::anchorIndexContainsForTest(admitted_tag));
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());

    tracker->stop();
}

namespace {

// kLapClasses loaded mock classes (> one 512-class sweep chunk), each a class object with one
// static field holding its own distinct holder. All nodes are created before any class captures a
// node address (addNode() may reallocate node_tags).
constexpr int kLapClasses = 600;
// Mirrors ReferenceChainTracker::STATIC_FIELD_SWEEP_CHUNK_CLASSES (private; the cursor assertions
// fail if the production value differs).
constexpr int kLapChunk = 512;

struct T8LapWorld {
    std::vector<int> class_nodes;
    std::vector<int> holders;
    std::vector<int> chunk0; // class indices in the first sweep chunk (ascending class tag)
    std::vector<int> chunk1;
};

void t8BuildLapWorld(ReferenceChainsMockHeap &heap, T8LapWorld *w) {
    static char sigs[kLapClasses][40];
    for (int i = 0; i < kLapClasses; i++) {
        w->class_nodes.push_back(heap.addNode());
        w->holders.push_back(heap.addNode());
    }
    for (int i = 0; i < kLapClasses; i++) {
        snprintf(sigs[i], sizeof(sigs[i]), "Lcom/rc/lap/C%d;", i);
        heap.addClass((void *)&heap.node_tags[w->class_nodes[i]], sigs[i]);
        heap.script.push_back(
            {JVMTI_HEAP_REFERENCE_STATIC_FIELD, w->class_nodes[i], w->holders[i], -1});
    }
}

// The sweep orders classes by their (negative) class tag, minted by resolveLoadedClasses() in the
// first pass; reads that order back so assertions name the real chunk membership.
void t8PartitionChunks(const ReferenceChainsMockHeap &heap, T8LapWorld *w) {
    std::vector<int> order(kLapClasses);
    for (int i = 0; i < kLapClasses; i++) {
        order[i] = i;
    }
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        return heap.node_tags[w->class_nodes[a]] < heap.node_tags[w->class_nodes[b]];
    });
    w->chunk0.assign(order.begin(), order.begin() + kLapChunk);
    w->chunk1.assign(order.begin() + kLapChunk, order.end());
}

size_t t8AdmittedHolders(const ReferenceChainsMockHeap &heap, const T8LapWorld &w,
                         const std::vector<int> &classes) {
    size_t n = 0;
    for (int c : classes) {
        n += heap.tags_ever_assigned[w.holders[c]] != 0;
    }
    return n;
}

// Fills the durable share to exactly the cap (distinct indexed anchors with EXPANDED frontier
// entries, so no pass re-expands them), without crossing it. Tags stay below the frontier cap.
void t8FillDurableShareToCap(ReferenceChainTracker *tracker, jlong first_tag) {
    const size_t cap = T8Acc::kDurableAnchorIndexCap;
    for (jlong tag = first_tag; T8Acc::durableAnchorCountForTest() < cap; tag++) {
        ASSERT_TRUE(T8Acc::insertFrontierEntry(tracker->frontierTable(), tag, 0, 0,
                                               FrontierEntryState::EXPANDED,
                                               JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        T8Acc::addToStaticAnchorIndexForTest(tag, -900, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    ASSERT_EQ(cap, T8Acc::durableAnchorCountForTest());
}

// Crosses the cap exactly once: one more distinct anchor evicts, requesting one resweep.
void t8CrossDurableCapOnce(ReferenceChainTracker *tracker, jlong tag) {
    const u64 gen = T8Acc::durableAnchorResweepGenForTest();
    ASSERT_TRUE(T8Acc::insertFrontierEntry(tracker->frontierTable(), tag, 0, 0,
                                           FrontierEntryState::EXPANDED,
                                           JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    T8Acc::addToStaticAnchorIndexForTest(tag, -900, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ASSERT_EQ(gen + 1, T8Acc::durableAnchorResweepGenForTest())
        << "the cap crossing must request exactly one resweep";
    ASSERT_GT(T8Acc::durableAnchorCountForTest(), 0u);
}

// Keeps the search RUNNING across passes that discover nothing new (a watched klass defers the
// natural-completion branch, which would release every tag and ignore later passes).
void t8KeepSearchRunning() {
    T8Acc::setWatchedLeakKlassIdsForTest({1});
}

} // namespace

// Real multi-chunk static sweep over > 512 loaded classes: chunk 0 completes and leaves the cursor
// at the chunk size; a cap crossing between passes requests a resweep WITHOUT resetting the
// cursor; the second chunk completes the lap latched at class 0 (old generation) and leaves the
// new generation unserved; the next full lap from class 0 serves it only after its final chunk.
TEST_F(ReferenceChainsBfsTest, StaticSweepMultiChunkLapServesOnlyItsStartLatchedGeneration) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);
    ASSERT_EQ(kLapClasses, (int)classes.size());
    ASSERT_GT(kLapClasses, kLapChunk);

    // Lap 1, chunk 0 (class-zero start latches the current, already-served generation).
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    ASSERT_EQ((u8)SearchState::RUNNING, tracker->searchState());
    t8PartitionChunks(*this, &w);
    EXPECT_EQ(kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)kLapChunk, t8AdmittedHolders(*this, w, w.chunk0));
    EXPECT_EQ(0u, t8AdmittedHolders(*this, w, w.chunk1)) << "chunk 1 must not be swept yet";
    EXPECT_FALSE(T8Acc::durableAnchorResweepUnservedForTest());

    // Cross the durable cap once while the lap is in flight.
    t8FillDurableShareToCap(tracker, 10000);
    t8CrossDurableCapOnce(tracker, 40000);
    EXPECT_TRUE(T8Acc::durableAnchorResweepUnservedForTest());
    EXPECT_EQ(kLapChunk, T8Acc::staticFieldSweepCursorForTest())
        << "the resweep request must not reset the in-flight cursor";

    // Chunk 1 completes the OLD lap: the cursor wraps, but the new generation stays unserved.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapClasses - kLapChunk, t8AdmittedHolders(*this, w, w.chunk1));
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest()) << "the lap must have completed";
    EXPECT_TRUE(T8Acc::durableAnchorResweepUnservedForTest())
        << "the lap latched before the eviction must not serve the later request";

    // The next lap starts at class 0, latches the new generation, and serves it only at its end.
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_EQ(kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_TRUE(T8Acc::durableAnchorResweepUnservedForTest())
        << "a lap's first chunk must not serve its generation";
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_FALSE(T8Acc::durableAnchorResweepUnservedForTest())
        << "the lap's final chunk must serve the generation it latched at class 0";

    tracker->stop();
}

// A truncated (journal-overflow) second chunk is not served: the cursor retries the chunk start,
// the lap is not reported complete, and the retry later completes the lap without serving the
// resweep the overflow requested.
TEST_F(ReferenceChainsBfsTest, StaticSweepMultiChunkTruncatedChunkRetriesWithoutServingLap) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);

    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    ASSERT_FALSE(truncated);
    ASSERT_EQ(kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    t8PartitionChunks(*this, &w);
    ASSERT_EQ((size_t)kLapChunk, t8AdmittedHolders(*this, w, w.chunk0));
    const int saved_cursor = T8Acc::staticFieldSweepCursorForTest();

    // Chunk 1 with a full journal: its new static attachments are rejected.
    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0; // the sweep is the first Follow call of the pass
    jvmti_tbl.FollowReferences = &t8FillingFollow;
    const u64 gen_before = T8Acc::durableAnchorResweepGenForTest();
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    ASSERT_EQ(AnchorObservationBuffer::CAPACITY, T8JournalFill::count_after_fill)
        << "the chunk-1 sweep must be the walk that met the full journal";
    EXPECT_TRUE(truncated);
    EXPECT_EQ(saved_cursor, T8Acc::staticFieldSweepCursorForTest())
        << "a truncated chunk must retry its own start, not advance or wrap";
    EXPECT_EQ(0u, t8AdmittedHolders(*this, w, w.chunk1)) << "rejected attachments must not be admitted";
    EXPECT_EQ(gen_before + 1, T8Acc::durableAnchorResweepGenForTest());
    EXPECT_TRUE(T8Acc::durableAnchorResweepUnservedForTest());

    // Retry: the chunk completes the lap; the overflow-requested generation stays unserved.
    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapClasses - kLapChunk, t8AdmittedHolders(*this, w, w.chunk1));
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_TRUE(T8Acc::durableAnchorResweepUnservedForTest())
        << "a lap whose chunk was truncated must not serve the request that truncation raised";

    // A full fresh lap from class 0 then serves it.
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(T8Acc::durableAnchorResweepUnservedForTest());
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(T8Acc::durableAnchorResweepUnservedForTest());

    tracker->stop();
}

// A chunk whose first attempt truncates on a full journal but whose retry completes must still
// let the lap publish completion: a resweep request raised before the lap is served by it, so the
// gate stops re-running the sweep on every pass once the request is answered.
TEST_F(ReferenceChainsBfsTest, StaticSweepRetriedTruncatedChunkStillCompletesLap) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);

    // A resweep request raised before the lap: the lap that completes must serve it.
    t8FillDurableShareToCap(tracker, 10000);
    t8CrossDurableCapOnce(tracker, 40000);
    const u64 pre_lap_gen = T8Acc::durableAnchorResweepGenForTest();
    ASSERT_TRUE(T8Acc::durableAnchorResweepUnservedForTest());

    // Attempt 1 of chunk 0 meets the full journal on its first Follow call and truncates without
    // admitting anything; the retry flags are set and the cursor stays at the chunk start.
    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    jvmti_tbl.FollowReferences = &t8FillingFollow;
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest())
        << "the truncated first chunk must retry its own start";
    // The class tags are minted by this pass's resolveLoadedClasses(); read the chunk order back.
    t8PartitionChunks(*this, &w);
    EXPECT_EQ(0u, t8AdmittedHolders(*this, w, w.chunk0));
    EXPECT_TRUE(T8Acc::durableAnchorResweepUnservedForTest());

    // The retry admits the whole chunk; the lap is still open (chunk 1 pending).
    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)kLapChunk, t8AdmittedHolders(*this, w, w.chunk0));
    // The retried chunk is whole again, so the lap is no longer marked truncated.
    EXPECT_FALSE(T8Acc::staticFieldLapTruncatedForTest());
    EXPECT_TRUE(T8Acc::durableAnchorResweepUnservedForTest())
        << "the lap must not serve the request before it completes";

    // Chunk 1 completes the lap: the retried chunk made it whole, so the pre-lap request is
    // served instead of the gate re-running full laps forever.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ(pre_lap_gen, T8Acc::staticFieldSweepServedGenForTest())
        << "a lap whose truncated chunk completed on retry must publish completion";

    tracker->stop();
}

// A retry whose chunk boundary shifted (a class unloaded between the truncation and the retry)
// must not publish lap completion: part of the old chunk moved below the retry's start and was
// not re-swept. The retry's first-class-tag guard leaves the lap incomplete; the next fresh lap
// covers the shifted class and publishes.
TEST_F(ReferenceChainsBfsTest, StaticSweepRetriedChunkShiftDoesNotPublishLap) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);

    // Lap pass 1: chunk 0 completes; class tags are minted; read the chunk order back.
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    t8PartitionChunks(*this, &w);

    // Chunk 1's first attempt truncates on a full journal before visiting any class.
    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    jvmti_tbl.FollowReferences = &t8FillingFollow;
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ(0u, t8AdmittedHolders(*this, w, w.chunk1));
    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);

    // A chunk-0 class unloads: every later class shifts down one index, moving chunk 1's first
    // class to index 511 - behind the retry's start.
    classes.erase(classes.begin() + w.chunk0[5]);

    // The retry sweeps the shifted chunk 1 and completes it, but the boundary moved: the lap
    // must stay incomplete (no class-count publication).
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)(kLapClasses - 1 - kLapChunk), t8AdmittedHolders(*this, w, w.chunk1))
        << "the retry must admit the shifted chunk's holders";
    EXPECT_EQ(-1, T8Acc::staticFieldSweptClassCountForTest())
        << "a shifted retry must not publish lap completion";

    // The next fresh lap covers the shifted class and publishes the new class count.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((int)classes.size(), T8Acc::staticFieldSweptClassCountForTest());

    tracker->stop();
}

// Same boundary guard as StaticSweepRetriedChunkShiftDoesNotPublishLap, but the chunk's first
// attempt fails on a FollowReferences error instead of truncating on a full journal: the error
// path must pin the boundary tag too, or the shift between the error and the retry is invisible
// and the lap publishes with the shifted class skipped.
TEST_F(ReferenceChainsBfsTest, StaticSweepErrorRetriedChunkShiftDoesNotPublishLap) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);

    // Lap pass 1: chunk 0 completes; class tags are minted; read the chunk order back.
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    t8PartitionChunks(*this, &w);

    // Chunk 1's first attempt fails on a FollowReferences error before any static-field edge.
    active_fixture->follow_error_after_prefix = JVMTI_ERROR_OUT_OF_MEMORY;
    active_fixture->follow_prefix_count = 4;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    active_fixture->follow_error_after_prefix = JVMTI_ERROR_NONE;
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest())
        << "the errored chunk must retry its own start";

    // A chunk-0 class unloads: every later class shifts down one index, moving chunk 1's first
    // class to index 511 - behind the retry's start.
    classes.erase(classes.begin() + w.chunk0[5]);

    // The retry sweeps the shifted chunk 1 and completes it, but the boundary moved: the lap
    // must stay incomplete (no class-count publication).
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)(kLapClasses - 1 - kLapChunk), t8AdmittedHolders(*this, w, w.chunk1))
        << "the retry must admit the shifted chunk's holders";
    EXPECT_EQ(-1, T8Acc::staticFieldSweptClassCountForTest())
        << "a shifted error retry must not publish lap completion";

    // The next fresh lap covers the shifted class and publishes the new class count.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((int)classes.size(), T8Acc::staticFieldSweptClassCountForTest());

    tracker->stop();
}

// A class unloading from an already-swept chunk BETWEEN chunks moves the next chunk's first class
// behind the cursor before that chunk ever starts. If the chunk then truncates, its two attempts
// see the same boundary tag, so the retry-completion guard alone would publish a lap that skipped
// the shifted class - only the expected boundary recorded at the previous chunk's advance can
// catch the shift. The lap must stay unpublished; a fresh lap from class 0 covers the shifted
// class and publishes.
TEST_F(ReferenceChainsBfsTest, StaticSweepShiftBetweenChunksDoesNotPublishRetriedLap) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);

    // Lap pass 1: chunk 0 completes; class tags are minted; read the chunk order back.
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    t8PartitionChunks(*this, &w);

    // A chunk-0 class unloads before chunk 1 starts: chunk 1's first class moves to index 511,
    // behind the cursor, and the class now at 512 is chunk 1's second class.
    classes.erase(classes.begin() + w.chunk0[5]);

    // Chunk 1's first attempt truncates on a full journal, recording the shifted boundary tag.
    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    jvmti_tbl.FollowReferences = &t8FillingFollow;
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ(0u, t8AdmittedHolders(*this, w, w.chunk1));
    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);

    // The retry sweeps the shifted chunk; both of its attempts see the same boundary tag, but the
    // shift happened before the chunk started - the lap must stay unpublished.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)(classes.size() - kLapChunk), t8AdmittedHolders(*this, w, w.chunk1))
        << "the retry must admit the shifted chunk's holders";
    EXPECT_EQ(-1, T8Acc::staticFieldSweptClassCountForTest())
        << "a boundary shifted between chunks must not publish lap completion";

    // The next fresh lap covers the shifted class and publishes the new class count.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((int)classes.size(), T8Acc::staticFieldSweptClassCountForTest());

    tracker->stop();
}

// The same between-chunks shift, but the second chunk completes without ever truncating: the
// plain completion path has no retry guard at all, so only the expected-boundary check catches
// the shift. The lap must stay unpublished; a fresh lap from class 0 covers the shifted class
// and publishes.
TEST_F(ReferenceChainsBfsTest, StaticSweepShiftBetweenChunksDoesNotPublishPlainLap) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);

    // Lap pass 1: chunk 0 completes; class tags are minted; read the chunk order back.
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    t8PartitionChunks(*this, &w);

    // A chunk-0 class unloads before chunk 1 starts: chunk 1's first class moves behind the
    // cursor and is never swept this lap.
    classes.erase(classes.begin() + w.chunk0[5]);

    // Chunk 1 completes the shifted lap without truncating - the lap must not publish.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)(classes.size() - kLapChunk), t8AdmittedHolders(*this, w, w.chunk1));
    EXPECT_EQ(-1, T8Acc::staticFieldSweptClassCountForTest())
        << "a boundary shifted between chunks must not publish lap completion";

    // The next fresh lap covers the shifted class and publishes the new class count.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((int)classes.size(), T8Acc::staticFieldSweptClassCountForTest());

    tracker->stop();
}

// A class unloading from the already-swept prefix while a newly loaded one sorts into it leaves
// the boundary class tag and the loaded-class count unchanged, so neither boundary check nor the
// class-count gate sees it - yet the new class was never visited this lap. The retry that
// completes the later chunk must not publish the lap; a fresh lap from class 0 visits the new
// class and publishes.
TEST_F(ReferenceChainsBfsTest, StaticSweepPrefixReplacementDoesNotPublishRetriedLap) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    // The not-yet-loaded replacement class and its holder; created before any class captures a
    // node address.
    const int spare_class = addNode();
    const int spare_holder = addNode();
    T8LapWorld w;
    t8BuildLapWorld(*this, &w);
    script.push_back({JVMTI_HEAP_REFERENCE_STATIC_FIELD, spare_class, spare_holder, -1});

    // Lap pass 1: chunk 0 completes; class tags are minted; read the chunk order back.
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    t8PartitionChunks(*this, &w);

    // Chunk 1's first attempt truncates on a full journal before visiting any class.
    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    jvmti_tbl.FollowReferences = &t8FillingFollow;
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);

    // A chunk-0 class unloads and the spare loads in its place: the count stays 600, chunk 1's
    // first class stays at index 512, and the newly tagged (most negative) spare sorts into the
    // swept prefix.
    classes[w.chunk0[5]] = {(void *)&node_tags[spare_class], "Lcom/rc/lap/Spare;"};

    // The retry completes chunk 1 whole, with the same boundary class - but the prefix changed:
    // the lap must stay unpublished.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)(kLapClasses - kLapChunk), t8AdmittedHolders(*this, w, w.chunk1))
        << "the retry must admit the unshifted chunk's holders";
    EXPECT_EQ(0u, tags_ever_assigned[spare_holder])
        << "the replacement class sits in the already-swept prefix";
    EXPECT_EQ(-1, T8Acc::staticFieldSweptClassCountForTest())
        << "a lap whose swept prefix changed must not publish completion";

    // The next fresh lap visits the replacement class and publishes the class count.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_NE(0u, tags_ever_assigned[spare_holder])
        << "the fresh lap's first chunk must reach the replacement class";
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((int)classes.size(), T8Acc::staticFieldSweptClassCountForTest());

    tracker->stop();
}

// The same same-count prefix replacement, but the second chunk completes without ever
// truncating: no retry guard is involved, only the prefix identity recorded at the first chunk's
// advance can catch it.
TEST_F(ReferenceChainsBfsTest, StaticSweepPrefixReplacementDoesNotPublishPlainLap) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    const int spare_class = addNode();
    const int spare_holder = addNode();
    T8LapWorld w;
    t8BuildLapWorld(*this, &w);
    script.push_back({JVMTI_HEAP_REFERENCE_STATIC_FIELD, spare_class, spare_holder, -1});

    // Lap pass 1: chunk 0 completes; class tags are minted; read the chunk order back.
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    t8PartitionChunks(*this, &w);

    // A chunk-0 class unloads and the spare loads in its place before chunk 1 starts.
    classes[w.chunk0[5]] = {(void *)&node_tags[spare_class], "Lcom/rc/lap/Spare;"};

    // Chunk 1 completes the lap without truncating - the lap must not publish.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)(kLapClasses - kLapChunk), t8AdmittedHolders(*this, w, w.chunk1));
    EXPECT_EQ(0u, tags_ever_assigned[spare_holder]);
    EXPECT_EQ(-1, T8Acc::staticFieldSweptClassCountForTest())
        << "a lap whose swept prefix changed must not publish completion";

    // The next fresh lap visits the replacement class and publishes the class count.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_NE(0u, tags_ever_assigned[spare_holder]);
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((int)classes.size(), T8Acc::staticFieldSweptClassCountForTest());

    tracker->stop();
}

// An attempt that returns early (chunk holder allocation failure) must not consume the expected
// boundary recorded at the previous chunk's advance: the failed attempt sees the boundary still
// matching, so only the next attempt - after the unload - can latch the shift, and only a
// retained expectation can catch it.
TEST_F(ReferenceChainsBfsTest, StaticSweepBoundaryExpectationSurvivesFailedChunkAttempt) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);

    // Lap pass 1: chunk 0 completes; class tags are minted; read the chunk order back.
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    t8PartitionChunks(*this, &w);

    // Fail chunk 1's holder allocation while its boundary still matches the saved tag: the
    // early return alone must leave the cursor, retry state and recorded expectation untouched.
    // The direct seam drive keeps the pass's expand phase and anchor rotation - which reach
    // FollowReferences on their own - out of the counter assertion.
    fail_new_object_array = true;
    const int follows_before = follow_references_calls_;
    int edges_admitted = 0;
    T8Acc::admitStaticFieldRootsForTest(&mock_jvmti, &mock_jni, 5000,
                                        &edges_admitted, &truncated);
    EXPECT_EQ(1, new_object_array_failures)
        << "the attempt must fail on the chunk holder allocation, not pass unexercised";
    EXPECT_EQ(follows_before, follow_references_calls_)
        << "the failed sweep must return before FollowReferences";
    EXPECT_EQ(0, edges_admitted);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ(0u, t8AdmittedHolders(*this, w, w.chunk1));
    fail_new_object_array = false;
    pending_exception = false; // the sweep's early return does not clear the pending exception

    // Unload after the failed attempt: the shift must be caught by the expectation the failed
    // attempt had to retain, not by a latch the failed attempt itself recorded.
    classes.erase(classes.begin() + w.chunk0[5]);

    // The next attempt completes the shifted chunk; the retained expectation catches the shift
    // and the lap stays unpublished.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)(classes.size() - kLapChunk), t8AdmittedHolders(*this, w, w.chunk1));
    EXPECT_EQ(-1, T8Acc::staticFieldSweptClassCountForTest())
        << "the shift must be caught across the failed attempt";

    // The next fresh lap covers the shifted class and publishes the new class count.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((int)classes.size(), T8Acc::staticFieldSweptClassCountForTest());

    tracker->stop();
}

// The shifted retry itself truncates again: the re-truncation must keep the ORIGINAL boundary
// tag, not replace it with the shifted chunk's first class - otherwise the next completing retry
// matches the replacement and publishes a lap whose shifted prefix was never re-swept.
TEST_F(ReferenceChainsBfsTest, StaticSweepReTruncatedShiftedRetryKeepsOriginalBoundary) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);

    // Lap pass 1: chunk 0 completes; class tags are minted; read the chunk order back.
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    t8PartitionChunks(*this, &w);

    // Chunk 1's first attempt truncates on a full journal before visiting any class.
    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    jvmti_tbl.FollowReferences = &t8FillingFollow;
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());

    // A chunk-0 class unloads: every later class shifts down one index, moving chunk 1's first
    // class behind the retry's start.
    classes.erase(classes.begin() + w.chunk0[5]);

    // The shifted retry truncates AGAIN. The recorded boundary must survive this re-truncation:
    // the shifted boundary would otherwise become the retry-completion guard's reference.
    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);

    // The second retry completes the shifted chunk. Its boundary equals the re-truncation's
    // shifted boundary, so only the preserved original tag keeps the lap incomplete.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)(kLapClasses - 1 - kLapChunk), t8AdmittedHolders(*this, w, w.chunk1))
        << "the second retry must admit the shifted chunk's holders";
    EXPECT_EQ(-1, T8Acc::staticFieldSweptClassCountForTest())
        << "a lap whose boundary shifted must not publish completion";

    // The next fresh lap covers the class the shift stranded behind the cursor and publishes
    // the new class count.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)kLapClasses - kLapChunk, t8AdmittedHolders(*this, w, w.chunk1))
        << "the fresh lap's first chunk must reach the stranded class";
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((int)classes.size(), T8Acc::staticFieldSweptClassCountForTest());

    tracker->stop();
}

// A later chunk's truncation-and-retry must not clear a lap-incomplete state an earlier retry's
// shift detection left behind: the boundary stays unset while the lap flag is set, so the later
// chunk's completion cannot publish before a fresh lap from class 0 covers the skipped class.
TEST_F(ReferenceChainsBfsTest, StaticSweepLaterChunkCannotClearShiftDetectedByEarlierRetry) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);

    // Lap pass 1: chunk 0's first attempt truncates on a full journal before visiting any class;
    // the pass still mints the class tags, so the chunk order can be read back afterwards.
    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    jvmti_tbl.FollowReferences = &t8FillingFollow;
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    t8PartitionChunks(*this, &w);
    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);

    // The chunk-0 class with the LOWEST tag unloads: the chunk's boundary class changes, so the
    // retry completes with a shifted boundary and the shift is latched for the rest of the lap.
    // Chunk 1's former first class moves behind the cursor, back into the retry's own chunk -
    // so no holder is stranded here; what must hold is that the detection alone keeps the lap
    // incomplete until a fresh lap from class 0 re-sweeps everything.
    classes.erase(classes.begin() + w.chunk0[0]);

    // The retry completes the shifted chunk 0: the boundary mismatch is detected, the lap stays
    // incomplete, and the cursor advances into chunk 1. The shifted class sits inside the
    // retried chunk, so the retry itself re-admits its holder.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_TRUE(T8Acc::staticFieldLapTruncatedForTest())
        << "the shifted chunk-0 boundary must keep the lap incomplete";
    EXPECT_EQ(1u, t8AdmittedHolders(*this, w, w.chunk1))
        << "the retried chunk 0 must cover the class the shift moved behind the cursor";

    // Chunk 1 truncates and retries to completion. The lap flag is still set from the detected
    // shift, so the truncation must leave the boundary unset: the retry's completion must not
    // publish the lap before a fresh lap from class 0 re-sweeps it.
    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    jvmti_tbl.FollowReferences = &t8FillingFollow;
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)kLapClasses - kLapChunk, t8AdmittedHolders(*this, w, w.chunk1))
        << "the chunk-1 retry must admit the rest of the chunk's holders";
    EXPECT_EQ(-1, T8Acc::staticFieldSweptClassCountForTest())
        << "a later chunk's retry must not publish a lap an earlier shift left incomplete";

    // The next fresh lap re-sweeps from class 0 and publishes the new class count.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((int)classes.size(), T8Acc::staticFieldSweptClassCountForTest());

    tracker->stop();
}

// Class churn can RESTORE the recorded boundary tag after a shift: the unloaded prefix class's
// slot is refilled by a newly loaded class (newest tag, sorts first), pushing the shifted
// boundary class back behind the cursor. The lap must still not publish: the shift was latched
// when the re-truncating retry observed the moved boundary, and the new prefix class is only
// covered by the fresh lap the withheld publication forces.
TEST_F(ReferenceChainsBfsTest, StaticSweepRestoredBoundaryCannotRepublishShiftedLap) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);

    // Lap pass 1: chunk 0 completes; class tags are minted; read the chunk order back.
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    t8PartitionChunks(*this, &w);

    // Chunk 1's first attempt truncates on a full journal before visiting any class.
    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    jvmti_tbl.FollowReferences = &t8FillingFollow;
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());

    // A chunk-0 class unloads, shifting chunk 1's first class behind the cursor.
    classes.erase(classes.begin() + w.chunk0[5]);

    // The shifted retry truncates AGAIN: the moved boundary is observed and latched for the lap.
    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);

    // A new app class loads before the completing retry: its newest (most negative) tag sorts
    // it to the front of the swept prefix, pushing the shifted boundary class back to the
    // cursor - the completing retry's boundary tag matches the originally recorded one again.
    int late_class = addNode();
    int late_holder = addNode();
    static const char kLateSig[] = "Lcom/rc/lap/LateComer;";
    addClass((void *)&node_tags[late_class], kLateSig);
    script.push_back(
        {JVMTI_HEAP_REFERENCE_STATIC_FIELD, late_class, late_holder, -1});

    // The completing retry sweeps the whole shifted chunk (its restored boundary class is the
    // chunk's original first class) - but the latched shift must withhold the publication.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((size_t)kLapClasses - kLapChunk, t8AdmittedHolders(*this, w, w.chunk1))
        << "the completing retry must admit the restored chunk's holders";
    EXPECT_EQ(-1, T8Acc::staticFieldSweptClassCountForTest())
        << "a restored boundary must not republish the shifted lap";

    // The fresh lap covers the new prefix class and publishes the unchanged class count.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_NE(0, tags_ever_assigned[late_holder])
        << "the fresh lap's first chunk must sweep the late-loaded prefix class";
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((int)classes.size(), T8Acc::staticFieldSweptClassCountForTest());

    tracker->stop();
}

// A search restart with an unfinished lap (nonzero cursor, latched boundary shift) must drop the
// shift latch and retry metadata but keep the cursor, and mark the resumed lap incomplete: the
// chunk order is stable across restarts, so the new search resumes the dead search's progress
// instead of re-sweeping its prefix forever, but it has not covered [0, cursor) in THIS search
// (the restart cleared the frontier and anchor state), so only a fresh full lap may publish.
TEST_F(ReferenceChainsBfsTest, StaticSweepRestartDropsLapStateAndKeepsCursor) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);

    // Chunk 0's first attempt truncates on a full journal; the pass still mints the class tags.
    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    jvmti_tbl.FollowReferences = &t8FillingFollow;
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    t8PartitionChunks(*this, &w);
    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);

    // A chunk-0 class unloads; the retry completes with a shifted boundary: the shift is
    // latched, the lap stays incomplete, and the cursor advances into chunk 1.
    classes.erase(classes.begin() + w.chunk0[0]);
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_TRUE(T8Acc::staticFieldLapBoundaryShiftedForTest());

    // The restart must drop the latched shift and the retry metadata, while the cursor survives
    // so the new search resumes the dead search's progress; the resumed lap is marked incomplete
    // because it has not covered the prefix in this search.
    ReferenceChainsTestAccessor::restartSearchForTest();
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_TRUE(T8Acc::staticFieldLapTruncatedForTest());
    EXPECT_FALSE(T8Acc::staticFieldLapBoundaryShiftedForTest());

    // The new search sweeps the remaining chunk and wraps without publishing; the fresh lap
    // from class 0 covers the prefix and publishes the class count.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ(-1, T8Acc::staticFieldSweptClassCountForTest())
        << "the resumed partial lap must not publish completion";
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_EQ((int)classes.size(), T8Acc::staticFieldSweptClassCountForTest());

    tracker->stop();
}

// A FollowReferences error after a prefix of the FIRST chunk keeps the lap's original latch across
// the chunk retry: a resweep request raised between the latch and the retry (stood in for here by
// an at-cap eviction after the failed attempt) stays unserved until a fresh lap from class 0
// completes. The retry stamps suppress re-reports of holders the failed attempt already accepted,
// so a retry that re-latched the newer generation would publish it as served while the evicted
// holder's class sits behind the retry stamps - leaving the holder out of the index with no
// pending request. The fresh lap's unsuppressed re-report must be what re-indexes it.
TEST_F(ReferenceChainsBfsTest, StaticSweepFirstChunkErrorRetryKeepsOriginalLatch) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=5000:firstpassbudget=5000:pausetarget=0"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    t8KeepSearchRunning();

    T8LapWorld w;
    t8BuildLapWorld(*this, &w);
    ASSERT_EQ(kLapClasses, (int)classes.size());
    ASSERT_GT(kLapClasses, kLapChunk);
    t8PartitionChunks(*this, &w);

    // Lap 1, chunk 0: a four-edge prefix of the chunk's static fields is accepted (stamped by
    // the failed attempt), then FollowReferences errors. The latch fired at the chunk-0 start;
    // the retry flags are set and the cursor stays at the chunk start. The mock delivers all 512
    // class seeds before the script's static-field edges, so the prefix budget covers both.
    active_fixture->follow_error_after_prefix = JVMTI_ERROR_OUT_OF_MEMORY;
    active_fixture->follow_prefix_count = kLapChunk + 4;
    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    active_fixture->follow_error_after_prefix = JVMTI_ERROR_NONE;
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest())
        << "the errored first chunk must retry its own start";
    std::vector<jlong> stamped_tags;
    for (int c : w.chunk0) {
        if (tags_ever_assigned[w.holders[c]] != 0) {
            stamped_tags.push_back(tags_ever_assigned[w.holders[c]]);
        }
    }
    ASSERT_EQ(4u, stamped_tags.size())
        << "only the static-field edges delivered before the error may be admitted";
    const jlong stamped_tag = stamped_tags[0];
    EXPECT_FALSE(T8Acc::durableAnchorResweepUnservedForTest());

    // One at-cap eviction raises a resweep request while the retry is pending.
    t8FillDurableShareToCap(tracker, 10000);
    t8CrossDurableCapOnce(tracker, 40000);
    EXPECT_TRUE(T8Acc::durableAnchorResweepUnservedForTest());

    // The retry re-sweeps chunk 0: the stamped prefix is suppressed, the rest is admitted.
    truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());

    // Chunk 1 completes the lap: it publishes the ORIGINAL latch, so the eviction's request
    // stays unserved - a re-latch at the retry's chunk-0 start would serve it here.
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_TRUE(T8Acc::durableAnchorResweepUnservedForTest())
        << "the retry lap must not serve the request raised after its lap latched";

    // The fresh lap from class 0 re-reports the suppressed prefix without retry stamps,
    // re-indexing the evicted holder, and its completion serves the request.
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_EQ((size_t)kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_TRUE(T8Acc::durableAnchorResweepUnservedForTest());
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(T8Acc::durableAnchorResweepUnservedForTest());
    EXPECT_TRUE(T8Acc::anchorIndexContainsForTest(stamped_tag))
        << "the fresh lap's unsuppressed re-report must re-index the evicted holder";

    tracker->stop();
}

// End-to-end admitStaticFieldRoots() test: a single chunk holding more than
// DURABLE_ANCHOR_INDEX_CAP + AnchorObservationBuffer::CAPACITY static-only holders overflows the
// journal and FIFO-evicts earlier anchors on replay, yet completes and advances to the next chunk.
TEST_F(ReferenceChainsBfsTest, StaticSweepEndToEndChunkExceedingCapPlusJournalCompletesAndAdvances) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr size_t kJournalCap = AnchorObservationBuffer::CAPACITY;
    constexpr size_t kChunkHolders = 2 * kJournalCap + 1; // 32,769 > 8,192 + 16,384
    constexpr int kClasses = kLapChunk + 1;               // 513 -> 2 chunks (512 + 1)

    // Pre-reserve node storage so addNode() never reallocates node_tags after addClass() captures
    // pointers into it.
    const size_t total_nodes = (size_t)kClasses + kChunkHolders + 1;
    node_tags.reserve(total_nodes);
    tags_ever_assigned.reserve(total_nodes);

    std::vector<int> class_nodes(kClasses);
    for (int i = 0; i < kClasses; i++) {
        class_nodes[i] = addNode();
    }
    std::vector<int> holder_nodes(kChunkHolders);
    for (size_t i = 0; i < kChunkHolders; i++) {
        holder_nodes[i] = addNode();
    }
    const int chunk1_holder = addNode();

    static char sigs[kClasses][40];
    for (int i = 0; i < kClasses; i++) {
        snprintf(sigs[i], sizeof(sigs[i]), "Lcom/rc/e2e/C%d;", i);
        // Tag classes in ascending negative order so class 0..511 form chunk 0 and class 512
        // forms chunk 1 without needing resolveLoadedClasses().
        node_tags[class_nodes[i]] = -(jlong)(kClasses - i + 100);
        addClass((void *)&node_tags[class_nodes[i]], sigs[i]);
    }

    // Pre-admit the chunk-0 holders as root-attached STATIC_FIELD entries so the sweep exercises
    // the REENLIST_ELIGIBLE staging + FIFO eviction path without hitting admission budget.
    // Allocate tags through nextTag() so chunk 1's fresh admission receives a distinct tag.
    for (size_t i = 0; i < kChunkHolders; i++) {
        const jlong tag = tracker->nextTag();
        ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, tag, 0, 0,
                                               FrontierEntryState::EXPANDED,
                                               JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        node_tags[holder_nodes[i]] = tag;
        script.push_back({JVMTI_HEAP_REFERENCE_STATIC_FIELD, class_nodes[0],
                          holder_nodes[i], -1});
    }
    const jlong first_tag = node_tags[holder_nodes.front()];
    const jlong last_tag = node_tags[holder_nodes.back()];
    // Chunk 1 has one fresh static-field holder to prove discovery reaches subsequent chunks.
    script.push_back({JVMTI_HEAP_REFERENCE_STATIC_FIELD,
                      class_nodes[kClasses - 1], chunk1_holder, -1});

    int edges = 0;
    bool truncated = false;

    // Attempt 1: overflows at record 16,384, keeps chunk_start=0, replay FIFO-evicts first_tag.
    T8Acc::admitStaticFieldRootsForTest(&mock_jvmti, &mock_jni, 1000, &edges,
                                        &truncated);
    EXPECT_TRUE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_FALSE(T8Acc::anchorIndexContainsForTest(first_tag))
        << "replay of the first 16,384 static anchors must FIFO-evict the earliest entries";

    // Attempt 2: suppresses the evicted first 16,384, stages the next 16,384, overflows again.
    T8Acc::admitStaticFieldRootsForTest(&mock_jvmti, &mock_jni, 1000, &edges,
                                        &truncated);
    EXPECT_TRUE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());

    // Attempt 3: suppresses all 32,768 previously accepted holders, stages the last one, completes
    // chunk 0, and advances the cursor to chunk 1.
    T8Acc::admitStaticFieldRootsForTest(&mock_jvmti, &mock_jni, 1000, &edges,
                                        &truncated);
    EXPECT_FALSE(truncated);
    EXPECT_EQ(kLapChunk, T8Acc::staticFieldSweepCursorForTest());
    EXPECT_TRUE(T8Acc::anchorIndexContainsForTest(last_tag));

    // Attempt 4: sweeps chunk 1 and discovers its fresh static holder under a distinct tag.
    T8Acc::admitStaticFieldRootsForTest(&mock_jvmti, &mock_jni, 1000, &edges,
                                        &truncated);
    EXPECT_FALSE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());
    ASSERT_GT(tags_ever_assigned[chunk1_holder], last_tag);
    EXPECT_TRUE(T8Acc::anchorIndexContainsForTest(
        tags_ever_assigned[chunk1_holder]));

    tracker->stop();
}

// End-to-end admitStaticFieldRoots() test for the static-sweep retry sequence window: if edge
// order reverses between attempt 1 and attempt 2 (so attempt 2 overflows before re-visiting
// attempt 1's prefix), attempt 3 still suppresses attempt 1's prefix via retry_base_id and
// completes instead of ping-ponging.
TEST_F(ReferenceChainsBfsTest, StaticSweepEndToEndReorderedRetriesAvoidPingPong) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr size_t kJournalCap = AnchorObservationBuffer::CAPACITY;
    constexpr size_t kChunkHolders = 2 * kJournalCap + 1;

    node_tags.reserve(kChunkHolders + 1);
    tags_ever_assigned.reserve(kChunkHolders + 1);
    const int class_node = addNode();
    node_tags[class_node] = -200;
    addClass((void *)&node_tags[class_node], "Lcom/rc/e2e/Reordered;");

    std::vector<int> holder_nodes(kChunkHolders);
    for (size_t i = 0; i < kChunkHolders; i++) {
        holder_nodes[i] = addNode();
        const jlong tag = tracker->nextTag();
        ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, tag, 0, 0,
                                               FrontierEntryState::EXPANDED,
                                               JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        node_tags[holder_nodes[i]] = tag;
        script.push_back({JVMTI_HEAP_REFERENCE_STATIC_FIELD, class_node,
                          holder_nodes[i], -1});
    }

    int edges = 0;
    bool truncated = false;

    // Attempt 1: visits [0 .. kJournalCap-1], overflows at kJournalCap.
    T8Acc::admitStaticFieldRootsForTest(&mock_jvmti, &mock_jni, 1000, &edges,
                                        &truncated);
    EXPECT_TRUE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());

    // Reverse edge order before attempt 2: visits [2*kJournalCap .. kJournalCap+1] and overflows
    // at kJournalCap without ever re-stamping [0 .. kJournalCap-1].
    std::reverse(script.begin(), script.end());
    T8Acc::admitStaticFieldRootsForTest(&mock_jvmti, &mock_jni, 1000, &edges,
                                        &truncated);
    EXPECT_TRUE(truncated);
    EXPECT_EQ(0, T8Acc::staticFieldSweepCursorForTest());

    // Restore original order before attempt 3: [0 .. kJournalCap-1] (attempt 1) AND
    // [kJournalCap+1 .. 2*kJournalCap] (attempt 2) must BOTH be suppressed via the sequence
    // window, leaving only holder kJournalCap to stage and complete the chunk.
    std::reverse(script.begin(), script.end());
    T8Acc::admitStaticFieldRootsForTest(&mock_jvmti, &mock_jni, 1000, &edges,
                                        &truncated);
    EXPECT_FALSE(truncated)
        << "attempt 3 must suppress both attempt 1 and attempt 2 stamps without ping-ponging";
    EXPECT_TRUE(T8Acc::anchorIndexContainsForTest(
        node_tags[holder_nodes[kJournalCap]]));

    tracker->stop();
}

// Selected-anchor walk with a full journal: the rejected demotion below the anchor's walk is not
// performed, the anchor returns to the front of the at-risk FIFO, and the next pass walks it again.
TEST_F(ReferenceChainsBfsTest, SelectedAnchorWalkOverflowRequeuesAnchorForRetry) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    int root = addNode();
    int anchor = addNode();
    int holder = addNode();
    node_tags[root] = 104;
    node_tags[anchor] = 105;
    node_tags[holder] = 107;
    script = {{JVMTI_HEAP_REFERENCE_FIELD, anchor, holder, -1}};
    // The anchor is chain-attached (the at-risk shape); the holder below it is a durable root that
    // the walk's edge would demote.
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, 104, 0, 0, FrontierEntryState::FRONTIER,
                                           JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, 105, 104, 1, FrontierEntryState::FRONTIER, 0));
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, 107, 0, 0, FrontierEntryState::FRONTIER,
                                           JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    T8Acc::pushStaticAnchorFifoForTest(105, 28366);

    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0; // the anchor walk is the pass's only Follow call
    jvmti_tbl.FollowReferences = &t8FillingFollow;
    t8AllowRootEnumeration();

    bool truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    ASSERT_EQ(AnchorObservationBuffer::CAPACITY, T8JournalFill::count_after_fill);
    EXPECT_TRUE(truncated);
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(107, &entry));
    EXPECT_EQ(0, entry.parent_tag) << "the rejected demotion must not be performed";
    EXPECT_FALSE(T8Acc::staticAnchorFifoContainsForTest(107));
    EXPECT_TRUE(T8Acc::staticAnchorFifoContainsForTest(105))
        << "the partially walked anchor must be restored to the FIFO";
    EXPECT_EQ(0u, T8Acc::journalCountForTest());

    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);
    t8AllowRootEnumeration();
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    ASSERT_TRUE(frontier->lookup(107, &entry));
    EXPECT_EQ(105, entry.parent_tag);
    EXPECT_TRUE(T8Acc::staticAnchorFifoContainsForTest(107))
        << "the retried walk's demotion is applied before the pass returns";
    EXPECT_FALSE(T8Acc::staticAnchorFifoContainsForTest(105));

    tracker->stop();
}

// Journal overflow mid-descent: the partially walked anchor stays unwalked and is re-walked
// later, but its partial descent's edges STAY counted - ctx.edges_admitted counts NEW frontier
// admissions, the accepted prefix stays applied (the scope flush replays it), and the re-walk
// re-charges only still-unadmitted edges (dedup by positive tag), so the segment is charged
// exactly once. Rolling the partial edges back out of the budget would let applied-to-frontier
// work escape the budget (fails-before: the pushed rollback under-counted by the partial edges).
TEST_F(ReferenceChainsBfsTest, AnchorWalkOverflowKeepsPartialEdgesCounted) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    int anchor = addNode();
    int child = addNode();
    int holder = addNode();
    node_tags[anchor] = 105;
    node_tags[holder] = 107;
    // The journal is filled to capacity before the walk: the plain child edge is admitted first
    // (edge admissions need no journal slot); the holder edge (a durable demotion, which needs
    // journal room) is where the descent overflows.
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, anchor, child, -1},
        {JVMTI_HEAP_REFERENCE_FIELD, anchor, holder, -1},
    };
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, 104, 0, 0, FrontierEntryState::FRONTIER,
                                           JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, 105, 104, 1, FrontierEntryState::FRONTIER, 0));
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, 107, 0, 0, FrontierEntryState::FRONTIER,
                                           JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    T8Acc::pushStaticAnchorFifoForTest(105, 28366);

    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> drained;
    ASSERT_EQ(1, T8Acc::drainStaticAnchorFifoForTest(16, drained));
    std::vector<jlong> drained_tags;
    for (const auto &at_risk : drained) {
        drained_tags.push_back(at_risk.tag);
    }

    int edges = 0;
    std::vector<jlong> unwalked;
    bool overflow = false;
    T8Acc::walkStaticFieldAnchorsWithPrefillForTest(
        &mock_jvmti, &mock_jni, AnchorObservationBuffer::CAPACITY,
        drained_tags, 1000, &edges, &unwalked, &overflow);
    EXPECT_TRUE(overflow);
    ASSERT_EQ(1u, unwalked.size());
    EXPECT_EQ(105, unwalked[0]);
    EXPECT_GT(tags_ever_assigned[child], 0)
        << "the plain child edge never ran - the overflow came too early to exercise the contract";
    EXPECT_EQ(1, edges)
        << "the partial descent's admitted edge must stay counted: it is applied to the frontier "
           "and the re-walk will not re-charge it";
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(107, &entry));
    EXPECT_EQ(0, entry.parent_tag) << "the rejected demotion must not be performed";

    // A retry on an empty journal walks the anchor fully: the demotion lands and the child is
    // re-admitted against a fresh budget.
    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    edges = 0;
    unwalked.clear();
    overflow = false;
    T8Acc::walkStaticFieldAnchorsWithPrefillForTest(
        &mock_jvmti, &mock_jni, 0, drained_tags, 1000, &edges, &unwalked,
        &overflow);
    EXPECT_FALSE(overflow);
    EXPECT_TRUE(unwalked.empty());
    // The retry legitimately charges no NEW edges: the partial walk's child admission survived
    // (frontier dedup) and was already counted above, so only the rejected demotion is left to
    // apply - total charge for the anchor's segment stays exact.
    ASSERT_TRUE(frontier->lookup(107, &entry));
    EXPECT_EQ(105, entry.parent_tag) << "the retried descent demotes the holder";

    tracker->stop();
}

// Candidate-thread descent with a full journal: the first thread's rejected demotion stops the
// group before the second thread is walked; the accepted prefix is flushed on the way out, and the
// retry walks both threads.
TEST_F(ReferenceChainsBfsTest, CandidateThreadWalkOverflowStopsGroupAndFlushesPrefix) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    void *threadCls = (void *)0x3101, *tlmapCls = (void *)0x3102, *loaderCls = (void *)0x3103;
    int tlmapIdx = registerClassForFindClass(
        tlmapCls, "java/lang/ThreadLocal$ThreadLocalMap", "Ljava/lang/ThreadLocal$ThreadLocalMap;");
    registerClassForFindClass(loaderCls, "java/lang/ClassLoader", "Ljava/lang/ClassLoader;");
    registerClassForFindClass(threadCls, "java/lang/Thread", "Ljava/lang/Thread;");
    thread_class = threadCls;
    T8Acc::resolveLoadedClasses(&mock_jvmti, &mock_jni);

    int thread1 = addNode();
    int thread2 = addNode();
    int tlmap = addNode();
    int holder = addNode();
    node_tags[holder] = 107;
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, thread1, tlmap, tlmapIdx},
        {JVMTI_HEAP_REFERENCE_FIELD, tlmap, holder, -1},
    };
    // The first thread is already admitted root-attached (reuse path); the second is minted on
    // its first walk. The durable holder under the ThreadLocalMap is what the walk demotes.
    jlong anchor_tag = tracker->tagObject(
        &mock_jvmti, reinterpret_cast<jobject>(&node_tags[thread1]));
    ASSERT_GT(anchor_tag, 0);
    node_tags[thread1] = anchor_tag;
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, anchor_tag, 0, 0, FrontierEntryState::FRONTIER,
                                           (u8)JVMTI_HEAP_REFERENCE_THREAD));
    ASSERT_TRUE(T8Acc::insertFrontierEntry(frontier, 107, 0, 0, FrontierEntryState::FRONTIER,
                                           JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    jint tids0[] = {777};
    jint tids1[] = {778};
    T8Acc::seedCandidateSlotForTest(0, 6, tids0, 1);
    T8Acc::seedCandidateSlotForTest(1, 6, tids1, 1);
    tracker->registerThreadObject(&mock_jni, 777, reinterpret_cast<jthread>(&node_tags[thread1]));
    tracker->registerThreadObject(&mock_jni, 778, reinterpret_cast<jthread>(&node_tags[thread2]));

    T8JournalFill::reset(tracker);
    T8JournalFill::seedHolder(tracker);
    T8JournalFill::fill_on_follow_call = 0;
    jvmti_tbl.FollowReferences = &t8FillingFollow;

    int edges = 0;
    T8Acc::walkCandidateThreadLocalsForTest(&mock_jvmti, &mock_jni, 1000, &edges);
    ASSERT_EQ(AnchorObservationBuffer::CAPACITY, T8JournalFill::count_after_fill);
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(107, &entry));
    EXPECT_EQ(0, entry.parent_tag) << "the rejected demotion must not be performed";
    EXPECT_EQ(0, T8Acc::getTagForTest(&mock_jvmti, reinterpret_cast<jobject>(&node_tags[thread2])))
        << "an overflowed descent must end the group before the next thread";
    EXPECT_EQ(0u, T8Acc::journalCountForTest()) << "the group's scope flushed on exit";

    jvmti_tbl.FollowReferences = &mock_FollowReferences;
    T8JournalFill::reset(tracker);
    edges = 0;
    T8Acc::walkCandidateThreadLocalsForTest(&mock_jvmti, &mock_jni, 1000, &edges);
    ASSERT_TRUE(frontier->lookup(107, &entry));
    EXPECT_EQ(tags_ever_assigned[tlmap], entry.parent_tag)
        << "the retried descent demotes the holder under the ThreadLocalMap";
    EXPECT_GT(T8Acc::getTagForTest(&mock_jvmti, reinterpret_cast<jobject>(&node_tags[thread2])), 0)
        << "the retry continues to the second thread";

    tracker->stop();
}

// ---------------------------------------------------------------------------------------------
// Profiler::stop() and the BFS worker join (ProfilerTestAccessor, defined above).
// ---------------------------------------------------------------------------------------------

namespace {

// Counts the teardown calls stop() makes on an engine.
class T8CountingEngine : public Engine {
public:
    int stops = 0;
    int enable_calls = 0;
    void stop() override { stops++; }
    void enableEvents(bool) override { enable_calls++; }
};

// Puts the Profiler singleton back exactly as found, whatever the test asserted or returned from.
class T8ProfilerStateGuard {
public:
    T8ProfilerStateGuard()
        : _profiler(Profiler::instance()),
          _state(ProfilerTestAccessor::state(_profiler)),
          _cpu(ProfilerTestAccessor::cpuEngine(_profiler)),
          _wall(ProfilerTestAccessor::wallEngine(_profiler)),
          _mask(ProfilerTestAccessor::eventMask(_profiler)),
          _active(ProfilerTestAccessor::referenceChainsActive(_profiler)),
          _thread_events(ProfilerTestAccessor::threadEventsState(_profiler)),
          _vm(VMTestAccessor::getVm()) {}
    ~T8ProfilerStateGuard() {
        ProfilerTestAccessor::setState(_profiler, _state);
        ProfilerTestAccessor::setEngines(_profiler, _cpu, _wall);
        ProfilerTestAccessor::setEventMask(_profiler, _mask);
        ProfilerTestAccessor::setReferenceChainsActive(_profiler, _active);
        ProfilerTestAccessor::setThreadEventsState(_profiler, _thread_events);
        VMTestAccessor::setVm(_vm);
    }

private:
    Profiler *_profiler;
    State _state;
    Engine *_cpu;
    Engine *_wall;
    int _mask;
    bool _active;
    jvmtiEventMode _thread_events;
    JavaVM *_vm;
};

jint JNICALL t8MockGetEnv(JavaVM *, void **penv, jint) {
    *penv = &ReferenceChainsMockHeap::active_fixture->mock_jni;
    return JNI_OK;
}

jvmtiError JNICALL t8MockGetAllThreads(jvmtiEnv *, jint *count, jthread **threads) {
    *count = 0;
    *threads = nullptr;
    return JVMTI_ERROR_NONE;
}

} // namespace

#ifdef DEBUG
// A failed BFS-worker join must stop Profiler::stop() before any teardown the worker can still
// reach: the call returns an Error, the state stays RUNNING with the tracker active, no engine is
// stopped and the tracker's journal epoch is unchanged. Once the join succeeds, a retried stop()
// runs the whole teardown.
TEST_F(ReferenceChainsBfsTest, ProfilerStopFailedJoinSkipsTeardownAndRetrySucceeds) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    T8ProfilerStateGuard restore;
    Profiler *profiler = Profiler::instance();
    T8CountingEngine cpu_engine;
    T8CountingEngine wall_engine;
    JNIInvokeInterface_ invoke_tbl{};
    invoke_tbl.GetEnv = &t8MockGetEnv;
    JavaVM_ mock_vm{};
    mock_vm.functions = &invoke_tbl;
    // stop()'s teardown tail talks to the JVM through these.
    jvmti_tbl.GetAllThreads = &t8MockGetAllThreads;
    VMTestAccessor::setVm(&mock_vm);
    ProfilerTestAccessor::setEngines(profiler, &cpu_engine, &wall_engine);
    ProfilerTestAccessor::setEventMask(profiler, EM_CPU | EM_WALL);
    ProfilerTestAccessor::setThreadEventsState(profiler, JVMTI_DISABLE);
    ProfilerTestAccessor::setReferenceChainsActive(profiler, true);
    ProfilerTestAccessor::setState(profiler, RUNNING);

    // A started-but-unjoined worker whose join the stub refuses. The stub records the
    // reference-chain gate state AT JOIN TIME: stop() must close the gate (heap callbacks and
    // thread-object registrations) before it joins, so nothing past the flip can enqueue for the
    // dying consumer.
    T8Acc::setThreadUnjoinedForTest();
    static int s_join_calls_observed = 0;
    static bool s_join_gate_open = false;
    s_join_calls_observed = 0;
    s_join_gate_open = false;
    T8Acc::setJoinHookForTest([](pthread_t, void **) {
        s_join_calls_observed++;
        s_join_gate_open = ProfilerTestAccessor::referenceChainsActive(
            Profiler::instance());
        return EBUSY;
    });
    const u64 epoch_before = T8Acc::journalEpochForTest();

    Error failed = profiler->stop();
    EXPECT_TRUE(failed) << "a failed join must make stop() report an error";
    EXPECT_EQ(1, s_join_calls_observed);
    EXPECT_FALSE(s_join_gate_open)
        << "the registration gate must be closed before the BFS join";
    EXPECT_FALSE(T8Acc::threadJoinedForTest());
    EXPECT_EQ(RUNNING, ProfilerTestAccessor::state(profiler));
    EXPECT_TRUE(ProfilerTestAccessor::referenceChainsActive(profiler))
        << "the failed join must reopen the gate: teardown was skipped";
    EXPECT_EQ(0, cpu_engine.stops);
    EXPECT_EQ(0, wall_engine.stops);
    EXPECT_EQ(epoch_before, T8Acc::journalEpochForTest()) << "tracker teardown must not have run";
    EXPECT_TRUE(tracker->enabled());

    // Retry with a successful join: the join is attempted again and the teardown completes.
    T8Acc::clearJoinResultForTest();
    T8Acc::setJoinResultForTest(0);
    Error retried = profiler->stop();
    EXPECT_FALSE(retried) << (retried.message() != nullptr ? retried.message() : "");
    EXPECT_EQ(1, T8Acc::joinCallCountForTest());
    EXPECT_TRUE(T8Acc::threadJoinedForTest());
    EXPECT_EQ(IDLE, ProfilerTestAccessor::state(profiler));
    EXPECT_FALSE(ProfilerTestAccessor::referenceChainsActive(profiler));
    EXPECT_EQ(1, cpu_engine.stops);
    EXPECT_EQ(1, wall_engine.stops);
    EXPECT_GT(T8Acc::journalEpochForTest(), epoch_before)
        << "the tracker's recording-boundary reset ran after the join";

    T8Acc::clearJoinResultForTest();
}
#endif

// The root-enumeration pause cap: a cap that is already past when the first root callback checks
// it must truncate the walk before any admission, escalate the ladder, and let the next
// (escalated) attempt complete - which keeps the escalation (one rung down at most), never a
// reset to INIT. Also asserts the per-op stats recorded around the two walk phases the passes
// exercise.
TEST_F(ReferenceChainsBfsTest, RootEnumPauseCapTruncatesThenEscalates) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    int n[3] = {addNode(), addNode(), addNode()};
    for (int i = 0; i < 3; i++) {
        script.push_back({JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, n[i], -1});
    }
    t8AllowRootEnumeration();

    // Pin the check interval to 1 so the armed cap is consulted on the very first root callback,
    // and cap the pause at 1ns: the deadline is already past when that check runs. The op stats
    // are cumulative on the process-wide singleton, so the assertions read deltas around each
    // pass.
    T8Acc::setDeadlineCheckIntervalForTest(1);
    T8Acc::setRootEnumPauseCapForTest(1);
    int root_op = T8Acc::vmOpKindRootEnumForTest();
    int expand_op = T8Acc::vmOpKindExpandForTest();
    u64 root_before = T8Acc::vmOpCountForTest(root_op);
    u64 expand_before = T8Acc::vmOpCountForTest(expand_op);
    bool truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_TRUE(truncated);
    // The cap ladder escalated once (1ns doubled); no root reached admission.
    EXPECT_EQ(2u, T8Acc::rootEnumPauseCapForTest());
    EXPECT_EQ(0, tags_ever_assigned[n[0]]);
    EXPECT_EQ(0, tags_ever_assigned[n[2]]);
    EXPECT_EQ(1u, T8Acc::vmOpCountForTest(root_op) - root_before);
    EXPECT_GT(T8Acc::vmOpTotalNsForTest(root_op), 0u);
    EXPECT_EQ(expand_before, T8Acc::vmOpCountForTest(expand_op))
        << "a cap-truncated root enum must end the pass before the expansion phases";

    // Retry with an escalated cap no callback can outlive: the enumeration completes far inside
    // it, so the ladder steps down exactly one rung - it must not forget the escalation.
    t8AllowRootEnumeration();
    const u64 escalated_cap = 4 * T8Acc::rootEnumPauseCapInitForTest();
    T8Acc::setRootEnumPauseCapForTest(escalated_cap);
    root_before = T8Acc::vmOpCountForTest(root_op);
    expand_before = T8Acc::vmOpCountForTest(expand_op);
    truncated = false;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
    EXPECT_FALSE(truncated);
    EXPECT_EQ(escalated_cap / 2, T8Acc::rootEnumPauseCapForTest());
    EXPECT_GT(tags_ever_assigned[n[2]], 0);
    // The completed pass walked both phases: the root enumeration again, and expansion over the
    // admitted roots.
    EXPECT_EQ(1u, T8Acc::vmOpCountForTest(root_op) - root_before);
    u64 expand_count = T8Acc::vmOpCountForTest(expand_op) - expand_before;
    u64 expand_total = T8Acc::vmOpTotalNsForTest(expand_op);
    u64 expand_max = T8Acc::vmOpMaxNsForTest(expand_op);
    EXPECT_GE(expand_count, 1u);
    EXPECT_GT(expand_total, 0u);
    EXPECT_GT(expand_max, 0u) << "recordVmOp() must track the longest call";
    EXPECT_LE(expand_max, expand_total);
    EXPECT_GT(T8Acc::vmOpMaxNsForTest(root_op), 0u);
    EXPECT_LE(T8Acc::vmOpMaxNsForTest(root_op), T8Acc::vmOpTotalNsForTest(root_op));
    // The per-pass view logged by runPass() covers this pass's walk only.
    EXPECT_EQ(1u, T8Acc::passVmOpCountForTest(root_op));
    EXPECT_EQ(expand_count, T8Acc::passVmOpCountForTest(expand_op));

    tracker->stop();
    T8Acc::setDeadlineCheckIntervalForTest(T8Acc::deadlineCheckIntervalInitForTest());
}

// The cap ladder itself: doubling rungs, disable at the top (a cap that still truncates at MAX
// stops capping instead of looping), idempotence while disabled, and what a completed attempt
// keeps (see RootEnumCapCompletionKeepsEscalatedRung).
TEST_F(ReferenceChainsBfsTest, RootEnumCapLadderEscalatesToDisable) {
    T8Acc::setRootEnumPauseCapForTest(T8Acc::rootEnumPauseCapInitForTest());
    T8Acc::escalateRootEnumCapForTest();
    EXPECT_EQ(T8Acc::rootEnumPauseCapInitForTest() * 2,
              T8Acc::rootEnumPauseCapForTest());

    T8Acc::setRootEnumPauseCapForTest(T8Acc::rootEnumPauseCapMaxForTest());
    T8Acc::escalateRootEnumCapForTest();
    EXPECT_EQ(0u, T8Acc::rootEnumPauseCapForTest())
        << "a MAX rung that still truncates must disable capping, not loop";
    T8Acc::escalateRootEnumCapForTest();
    EXPECT_EQ(0u, T8Acc::rootEnumPauseCapForTest()) << "stays disabled";

    // A completion that only the disabled cap allowed keeps capping disabled.
    T8Acc::completeRootEnumCapForTest(T8Acc::rootEnumPauseCapMaxForTest() + 1);
    EXPECT_EQ(0u, T8Acc::rootEnumPauseCapForTest());
}

// A completed attempt must not reset the ladder to INIT: a process whose enumeration outlives
// MAX would otherwise re-pay every truncated rung (INIT..MAX) on each cycle. Completion keeps
// the rung it completed at, and steps down one rung only when the lower rung would still have
// completed it with 2x headroom.
TEST_F(ReferenceChainsBfsTest, RootEnumCapCompletionKeepsEscalatedRung) {
    const u64 init = T8Acc::rootEnumPauseCapInitForTest();
    const u64 max_cap = T8Acc::rootEnumPauseCapMaxForTest();

    // A >MAX enumeration: one ladder climb to disabled, then every later cycle completes
    // uncapped - no further truncation.
    T8Acc::setRootEnumPauseCapForTest(init);
    int truncations = 0;
    while (T8Acc::rootEnumPauseCapForTest() != 0) {
        T8Acc::escalateRootEnumCapForTest();
        ASSERT_LT(++truncations, 64);
    }
    for (int cycle = 0; cycle < 3; cycle++) {
        T8Acc::completeRootEnumCapForTest(max_cap + max_cap / 4);
        EXPECT_EQ(0u, T8Acc::rootEnumPauseCapForTest())
            << "cycle " << cycle << " re-armed a cap the enumeration cannot meet";
    }

    // Completed at an escalated rung without 2x headroom under the lower rung: the rung stays.
    T8Acc::setRootEnumPauseCapForTest(init * 8);
    T8Acc::completeRootEnumCapForTest(init * 3);
    EXPECT_EQ(init * 8, T8Acc::rootEnumPauseCapForTest());
    T8Acc::completeRootEnumCapForTest(init * 2);
    EXPECT_EQ(init * 8, T8Acc::rootEnumPauseCapForTest()) << "half the lower rung is not < it";

    // A fast completion steps down exactly one rung, never straight to INIT.
    T8Acc::completeRootEnumCapForTest(init * 2 - 1);
    EXPECT_EQ(init * 4, T8Acc::rootEnumPauseCapForTest());
    T8Acc::completeRootEnumCapForTest(0);
    EXPECT_EQ(init * 2, T8Acc::rootEnumPauseCapForTest());
    T8Acc::completeRootEnumCapForTest(0);
    EXPECT_EQ(init, T8Acc::rootEnumPauseCapForTest());
    T8Acc::completeRootEnumCapForTest(0);
    EXPECT_EQ(init, T8Acc::rootEnumPauseCapForTest()) << "INIT is the floor";

    // The disabled cap re-arms at MAX only when MAX would complete with 2x headroom.
    T8Acc::setRootEnumPauseCapForTest(0);
    T8Acc::completeRootEnumCapForTest(max_cap / 2);
    EXPECT_EQ(0u, T8Acc::rootEnumPauseCapForTest());
    T8Acc::completeRootEnumCapForTest(max_cap / 2 - 1);
    EXPECT_EQ(max_cap, T8Acc::rootEnumPauseCapForTest());

    T8Acc::setRootEnumPauseCapForTest(init);
}

// recordVmOp() accounting, driven with synthetic durations: count, total and max per kind, in
// both the search-cumulative stats and the per-pass view. vmOpDumpForTest() must reset every
// field, or the perf harness's next phase inherits a stale count and max.
TEST_F(ReferenceChainsBfsTest, RecordVmOpTracksCountTotalAndMax) {
    const int kind = T8Acc::vmOpKindExpandForTest();
    u64 dumped[8] = {0};
    ASSERT_LE(T8Acc::vmOpKindCountForTest(), 8);
    T8Acc::recordVmOpForTest(kind, 5);
    T8Acc::vmOpDumpForTest(dumped);
    EXPECT_EQ(0u, T8Acc::vmOpCountForTest(kind));
    EXPECT_EQ(0u, T8Acc::vmOpTotalNsForTest(kind));
    EXPECT_EQ(0u, T8Acc::vmOpMaxNsForTest(kind));

    const u64 pass_count = T8Acc::passVmOpCountForTest(kind);
    const u64 pass_total = T8Acc::passVmOpTotalNsForTest(kind);
    T8Acc::recordVmOpForTest(kind, 100);
    T8Acc::recordVmOpForTest(kind, 300);
    T8Acc::recordVmOpForTest(kind, 200);
    EXPECT_EQ(3u, T8Acc::vmOpCountForTest(kind));
    EXPECT_EQ(600u, T8Acc::vmOpTotalNsForTest(kind));
    EXPECT_EQ(300u, T8Acc::vmOpMaxNsForTest(kind)) << "max is the longest call, not the last";
    EXPECT_EQ(pass_count + 3, T8Acc::passVmOpCountForTest(kind));
    EXPECT_EQ(pass_total + 600, T8Acc::passVmOpTotalNsForTest(kind));
    EXPECT_GE(T8Acc::passVmOpMaxNsForTest(kind), 300u);

    T8Acc::vmOpDumpForTest(dumped);
    EXPECT_EQ(600u, dumped[kind]);
    EXPECT_EQ(0u, T8Acc::vmOpCountForTest(kind));
    EXPECT_EQ(0u, T8Acc::vmOpTotalNsForTest(kind));
    EXPECT_EQ(0u, T8Acc::vmOpMaxNsForTest(kind));
}

// restartSearch() starts the new search with zeroed op stats on every kind and field, and with a
// fresh pause-cap ladder (a new search re-measures from INIT).
TEST_F(ReferenceChainsBfsTest, RestartSearchZeroesVmOpStatsAndReseedsCap) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    ASSERT_FALSE(tracker->start(args));

    const int kinds = T8Acc::vmOpKindCountForTest();
    for (int k = 0; k < kinds; k++) {
        T8Acc::recordVmOpForTest(k, 1000 + (u64)k);
        T8Acc::recordVmOpForTest(k, 50);
        ASSERT_GE(T8Acc::vmOpCountForTest(k), 2u);
        ASSERT_GT(T8Acc::vmOpMaxNsForTest(k), 0u);
    }
    T8Acc::setRootEnumPauseCapForTest(0);

    ReferenceChainsTestAccessor::restartSearchForTest();
    for (int k = 0; k < kinds; k++) {
        EXPECT_EQ(0u, T8Acc::vmOpCountForTest(k)) << "kind " << k;
        EXPECT_EQ(0u, T8Acc::vmOpTotalNsForTest(k)) << "kind " << k;
        EXPECT_EQ(0u, T8Acc::vmOpMaxNsForTest(k)) << "kind " << k;
    }
    EXPECT_EQ(T8Acc::rootEnumPauseCapInitForTest(), T8Acc::rootEnumPauseCapForTest());
}

// The amortized deadline check's calibration contract: the interval is recomputed from the
// per-callback cost EMA so one interval of callbacks costs about the overshoot target, clamped
// to [MIN, MAX]; the mark advances to the check time so the next quotient starts from there.
TEST_F(ReferenceChainsBfsTest, DeadlineCheckIntervalCalibratesToCallbackCost) {
    // The singleton's EMA may carry state from an earlier test; derive every expectation from the
    // pre-call value so the assertions hold regardless of execution order.
    u64 ema0 = T8Acc::callbackCostEmaForTest();
    // Slow callbacks (100 calls over 1ms): the interval must shrink to ~target/per-callback.
    T8Acc::setDeadlineCheckMarkForTest(1000000);
    T8Acc::noteDeadlineCheckForTest(2000000, 100);
    u64 want_ema = ema0 == 0 ? 10000u : ema0 - ema0 / 4 + 10000u / 4;
    EXPECT_EQ(want_ema, T8Acc::callbackCostEmaForTest());
    u64 want_interval = T8Acc::deadlineOvershootTargetNsForTest() /
                        std::max<u64>(want_ema, 1);
    want_interval =
        std::min<u64>(T8Acc::deadlineCheckIntervalMaxForTest(),
                      std::max<u64>(T8Acc::deadlineCheckIntervalMinForTest(),
                                    want_interval));
    EXPECT_EQ((u32)want_interval, T8Acc::deadlineCheckIntervalForTest());
    EXPECT_EQ(2000000u, T8Acc::deadlineCheckMarkForTest());

    // A vanishing per-callback cost must not drive the interval past MAX, and an extreme cost
    // must not push it below MIN: the clamp bounds hold on every update.
    T8Acc::noteDeadlineCheckForTest(2000001, T8Acc::deadlineCheckIntervalForTest());
    EXPECT_LE(T8Acc::deadlineCheckIntervalForTest(),
              T8Acc::deadlineCheckIntervalMaxForTest());
    EXPECT_GE(T8Acc::deadlineCheckIntervalForTest(),
              T8Acc::deadlineCheckIntervalMinForTest());
    EXPECT_EQ(2000001u, T8Acc::deadlineCheckMarkForTest());
}

// The reference callback's own deadline: a pass deadline already past must abort the walk on the
// first checked callback (truncating, so the batch stays queued) rather than admit further edges.
TEST_F(ReferenceChainsBfsTest, ReferenceCallbackAbortsOnPastPassDeadline) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    ReferenceChainAnchorObservationScope scope(tracker);
    ReferenceChainPassContext ctx(scope);
    ctx.tracker = tracker;
    ctx.frontier = tracker->frontierTable();
    ctx.truncated = false;

    T8Acc::setDeadlineCheckIntervalForTest(1);
    T8Acc::setPassDeadlineForTest(OS::nanotime() - 1);
    jlong tag = 7;
    jint control = T8Acc::reportHeapReferenceForTest(
        JVMTI_HEAP_REFERENCE_FIELD, /*class_tag=*/0, &tag,
        /*referrer_tag=*/nullptr, &ctx);
    EXPECT_EQ((jint)JVMTI_VISIT_ABORT, control);
    EXPECT_TRUE(ctx.truncated);

    tracker->stop();
    T8Acc::setDeadlineCheckIntervalForTest(T8Acc::deadlineCheckIntervalInitForTest());
}

// The pass-deadline abort is a `>=`: ReferenceCallbackAbortsOnPastPassDeadline pins the abort
// side, this pins the other side - a deadline in the future must not truncate, the edge is
// delivered normally. (The exact equality tick cannot be forced through the callback's internal
// OS::nanotime() read; the two sides bound the comparison.)
TEST_F(ReferenceChainsBfsTest, ReferenceCallbackAdmitsBeforePassDeadline) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    ReferenceChainAnchorObservationScope scope(tracker);
    ReferenceChainPassContext ctx(scope);
    ctx.tracker = tracker;
    ctx.frontier = tracker->frontierTable();
    ctx.truncated = false;

    T8Acc::setDeadlineCheckIntervalForTest(1);
    T8Acc::setPassDeadlineForTest(OS::nanotime() + 1000000000ULL);
    // Walk limits the deadline branch leaves untouched: the future deadline lets the callback
    // proceed into admission, which reads hop_cap/budget/edges_admitted.
    ctx.hop_cap = 64;
    ctx.budget = 1000;
    ctx.edges_admitted = 0;
    ctx.truncated = false;
    // *tag_ptr == 0: an untagged object, so the callback takes the admission arm and installs a
    // fresh frontier tag (a positive input tag would take the already-tagged arm instead).
    jlong tag = 0;
    jint control = T8Acc::reportHeapReferenceForTest(
        JVMTI_HEAP_REFERENCE_FIELD, /*class_tag=*/0, &tag,
        /*referrer_tag=*/nullptr, &ctx);
    EXPECT_EQ((jint)JVMTI_VISIT_OBJECTS, control);
    EXPECT_GT(tag, 0) << "the edge must be admitted with a fresh frontier tag, not pruned";
    EXPECT_FALSE(ctx.truncated);

    tracker->stop();
    T8Acc::setDeadlineCheckIntervalForTest(T8Acc::deadlineCheckIntervalInitForTest());
}

// noteDeadlineCheck()'s guard boundaries: a check landing exactly ON the mark (zero elapsed) and
// a zero-calls count must leave the EMA and the calibrated interval untouched - the quotient is
// only meaningful for a strictly positive elapsed window and call count. Both still re-arm the
// mark, so the next window starts from the check time either way.
TEST_F(ReferenceChainsBfsTest, DeadlineCheckIgnoresZeroElapsedAndZeroCalls) {
    u64 ema0 = T8Acc::callbackCostEmaForTest();
    u32 interval0 = T8Acc::deadlineCheckIntervalForTest();
    T8Acc::setDeadlineCheckMarkForTest(5000000);

    // now == mark: zero elapsed - no EMA/interval update, mark re-armed to the same value.
    T8Acc::noteDeadlineCheckForTest(5000000, T8Acc::deadlineCheckIntervalForTest());
    EXPECT_EQ(ema0, T8Acc::callbackCostEmaForTest());
    EXPECT_EQ(interval0, T8Acc::deadlineCheckIntervalForTest());
    EXPECT_EQ(5000000u, T8Acc::deadlineCheckMarkForTest());

    // calls == 0: a non-zero elapsed with an empty call count must not divide by zero either.
    T8Acc::noteDeadlineCheckForTest(6000000, 0);
    EXPECT_EQ(ema0, T8Acc::callbackCostEmaForTest());
    EXPECT_EQ(interval0, T8Acc::deadlineCheckIntervalForTest());
    EXPECT_EQ(6000000u, T8Acc::deadlineCheckMarkForTest());

    // Guard the guard: a strictly positive window and call count does update - the no-ops above
    // are the boundary, not a broken update path.
    T8Acc::noteDeadlineCheckForTest(7000000, 1);
    u64 want_ema = ema0 == 0 ? 1000000u : ema0 - ema0 / 4 + 1000000u / 4;
    EXPECT_EQ(want_ema, T8Acc::callbackCostEmaForTest());
    u64 want_interval = T8Acc::deadlineOvershootTargetNsForTest() /
                        std::max<u64>(want_ema, 1);
    want_interval =
        std::min<u64>(T8Acc::deadlineCheckIntervalMaxForTest(),
                      std::max<u64>(T8Acc::deadlineCheckIntervalMinForTest(),
                                    want_interval));
    EXPECT_EQ((u32)want_interval, T8Acc::deadlineCheckIntervalForTest());
    EXPECT_EQ(7000000u, T8Acc::deadlineCheckMarkForTest());

    T8Acc::setDeadlineCheckIntervalForTest(interval0);
}

// runPass()'s per-pass vm_ops line is a release-build RC_DIAG_LOG, so its level gate must work in
// every build: silent at level 0, present at level 1 (the line is the correlation point for an
// external -Xlog:safepoint capture). The level guard restores the suite's pinned level.
TEST_F(ReferenceChainsBfsTest, RunPassVmOpsDiagFollowsLevelGate) {
    // The refresh's fixed override path is machine-global; skip rather than fight a developer
    // machine that happens to have the file (same guard as RefreshFollowsEnvWhenNoOverrideFile).
    if (access("/tmp/ddprof_root/refchains_debug_level", F_OK) == 0) {
        GTEST_SKIP() << "override file present on this machine";
    }
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    ASSERT_FALSE(tracker->start(args));
    int classNode = addNode();
    int listNode = addNode();
    std::vector<int> chainNodes(8);
    for (int i = 0; i < 8; i++) {
        chainNodes[i] = addNode();
    }
    addClass((void *)&node_tags[classNode], "Lcom/rc/VmOpsDiagHolder;");
    script = {
        {JVMTI_HEAP_REFERENCE_STATIC_FIELD, classNode, listNode, -1},
    };
    for (int i = 0; i + 1 < 8; i++) {
        script.push_back({JVMTI_HEAP_REFERENCE_FIELD, chainNodes[i], chainNodes[i + 1], -1});
    }

    struct LevelGuard {
        ~LevelGuard() {
            setenv("DD_PROFILING_REFERENCE_CHAINS_DEBUG", "2", 1);
            rcDebugLevelRefresh(true);
        }
    } level_guard;

    // Redirects stdout into a temp file; countAndRestore() counts "vm_ops us" lines and restores.
    // The destructor restores too, so an ASSERT early-return inside a capture scope cannot leave
    // stdout redirected for the rest of the binary. A failed redirect surfaces as the -1 sentinel
    // from countAndRestore(), never as a silent zero.
    struct VmOpsCapture {
        int saved_fd = -1;
        int tmp_fd = -1;
        bool redirected = false;
        char path[64] = {0};
        VmOpsCapture() {
            snprintf(path, sizeof(path), "/tmp/rc_vmops_XXXXXX");
            tmp_fd = mkstemp(path);
            if (tmp_fd < 0) {
                return;
            }
            fflush(stdout);
            saved_fd = dup(1);
            if (saved_fd < 0) {
                return;
            }
            if (dup2(tmp_fd, 1) < 0) {
                close(saved_fd);
                saved_fd = -1;
                return;
            }
            redirected = true;
        }
        // Restores exactly once; on a failed dup2-back the destructor retries.
        void restore() {
            if (!redirected) {
                return;
            }
            fflush(stdout);
            if (dup2(saved_fd, 1) < 0) {
                return;
            }
            close(saved_fd);
            saved_fd = -1;
            redirected = false;
        }
        int countAndRestore() {
            if (!redirected) {
                return -1; // setup failure sentinel: both assertions fail on it
            }
            restore();
            lseek(tmp_fd, 0, SEEK_SET);
            int count = 0;
            FILE *f = fdopen(tmp_fd, "r");
            if (f != nullptr) {
                char line[512];
                while (fgets(line, sizeof(line), f)) {
                    if (strstr(line, "vm_ops us") != nullptr) {
                        count++;
                    }
                }
                fclose(f); // closes tmp_fd
                tmp_fd = -1;
            }
            unlink(path);
            return count;
        }
        ~VmOpsCapture() {
            restore();
            if (tmp_fd >= 0) {
                close(tmp_fd);
            }
            if (path[0] != '\0') {
                unlink(path);
            }
        }
    };

    setenv("DD_PROFILING_REFERENCE_CHAINS_DEBUG", "0", 1);
    rcDebugLevelRefresh(true);
    bool truncated = true;
    {
        VmOpsCapture capture;
        ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
        EXPECT_EQ(0, capture.countAndRestore())
            << "level 0 must silence the vm_ops diagnostic";
    }

    // Pass 1 may complete the small graph; the terminal no-op path never reaches the walk or the
    // log, so restart the (tags-released) search to give the level-1 pass real walk work.
    ReferenceChainsTestAccessor::restartSearchForTest();

    setenv("DD_PROFILING_REFERENCE_CHAINS_DEBUG", "1", 1);
    rcDebugLevelRefresh(true);
    {
        VmOpsCapture capture;
        ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));
        EXPECT_GE(capture.countAndRestore(), 1)
            << "level 1 must print the vm_ops diagnostic";
    }
}
