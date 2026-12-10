/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

namespace {

using AnchorAcc = ReferenceChainsTestAccessor;

// A pass context bound to a caller-owned journal scope, as every production traversal caller
// builds it. Callbacks only record; the test plays the caller and flushes at the return boundary
// (scope.flush(), or scope destruction). Never replays from inside a callback.
struct AnchorScopedPass {
    ReferenceChainAnchorObservationScope scope;
    ReferenceChainPassContext ctx;

    AnchorScopedPass(ReferenceChainTracker *tracker, FrontierTable *frontier,
                     int budget = 100000)
        : scope(tracker), ctx(scope) {
        AnchorAcc::preparePendingLocalAnchorEvictionCursorForTest();
        ctx.tracker = tracker;
        ctx.frontier = frontier;
        ctx.hop_cap = 64;
        ctx.budget = budget;
        ctx.edges_admitted = 0;
        ctx.truncated = false;
        ctx.frontier_cap_hit = false;
    }

    jvmtiIterationControl root(jvmtiHeapRootKind kind, jlong class_tag, jlong *tag) {
        return AnchorAcc::reportHeapRootForTest(kind, class_tag, tag, &ctx);
    }

    // The static sweep's class -> field edge (negative class-object referrer, class tag 0).
    jint staticEdge(jlong *tag) {
        return AnchorAcc::reportStaticFieldEdgeForTest(-555, tag, &ctx);
    }
};

void insertAnchorEntry(FrontierTable *frontier, jlong tag, jlong parent_tag,
                       u8 root_kind, jlong class_tag = 0) {
    ASSERT_TRUE(AnchorAcc::insertFrontierEntry(
        frontier, tag, parent_tag, parent_tag == 0 ? 0 : 1,
        FrontierEntryState::FRONTIER, root_kind, /*referrer_klass=*/0, class_tag));
}

// Reports an already-admitted, root-attached JNI-global entry again: the callback records one
// REENLIST_ELIGIBLE observation for it (no frontier change, nothing indexed until the flush).
void reportRediscovery(AnchorScopedPass &pass, jlong tag, jlong class_tag = -3001) {
    jlong reported = tag;
    ASSERT_EQ(JVMTI_ITERATION_CONTINUE,
              pass.root(JVMTI_HEAP_ROOT_JNI_GLOBAL, class_tag, &reported));
    ASSERT_EQ(tag, reported);
}

// Reports a fresh local root (admits a new frontier tag and records one LOCAL observation).
jlong reportFreshLocal(AnchorScopedPass &pass, jlong class_tag) {
    jlong reported = 0;
    EXPECT_EQ(JVMTI_ITERATION_CONTINUE,
              pass.root(JVMTI_HEAP_ROOT_STACK_LOCAL, class_tag, &reported));
    return reported;
}

std::vector<jlong> insertRootAttachedDurableEntries(FrontierTable *frontier,
                                                    jlong first_tag, size_t count) {
    std::vector<jlong> tags;
    tags.reserve(count);
    for (size_t i = 0; i < count; i++) {
        insertAnchorEntry(frontier, first_tag + (jlong)i, 0,
                          JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
        tags.push_back(first_tag + (jlong)i);
    }
    return tags;
}

} // namespace

TEST_F(ReferenceChainsBfsTest, StaticAnchorRotationWalksRootAttachedStaticHolders) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    void *holderCls = (void *)0x4001, *chunkCls = (void *)0x4002;
    addClass(holderCls, "Lcom/rc/descendwalk/StaticHolder;");
    int chunk = addClass(chunkCls, "Lcom/rc/descendwalk/StaticChunk;");

    int holderNode = addNode();
    int tableNode = addNode();
    int entryNode = addNode();
    int leakChunk = addNode();
    const jlong leak_tag = ReferenceChainsTestAccessor::leakTagBase();
    node_tags[leakChunk] = leak_tag;

    // Static Map -> table -> Entry -> chunk: the collection-shaped static holder's internals,
    // deeper than one hop.
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, holderNode, tableNode, -1},
        {JVMTI_HEAP_REFERENCE_ARRAY_ELEMENT, tableNode, entryNode, -1},
        {JVMTI_HEAP_REFERENCE_FIELD, entryNode, leakChunk, chunk},
    };

    // Seed the frontier exactly as the static sweep admits a static field's value: root-attached,
    // STATIC_FIELD root kind, FRONTIER state.
    FrontierTable *frontier = tracker->frontierTable();
    node_tags[holderNode] = 101; // mock_GetObjectsWithTags' resolvable tag
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 101, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        101, 9001, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 102, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 103, 101, 1, FrontierEntryState::FRONTIER, 0));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 104, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_JNI_GLOBAL));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        104, 9004, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            4);
    // Both DURABLE root kinds are selected (STATIC_FIELD 101, JNI_GLOBAL 104, in cursor/tag order);
    // the transient-root decoy and the child are not.
    ASSERT_EQ(2u, selected.size());
    EXPECT_EQ(101, selected[0]);
    EXPECT_EQ(104, selected[1]);
    std::vector<jlong> walk_selected = {selected[0]};

    // The static anchor's whole internal structure is admitted by one bounded walk, intercepting
    // the leak tag at depth 3 below the holder.
    int edges = 0;
    ReferenceChainsTestAccessor::walkStaticFieldAnchorsForTest(
        &mock_jvmti, &mock_jni, walk_selected, 1000, &edges);
    jlong table_ftag = tags_ever_assigned[tableNode];
    jlong entry_ftag = tags_ever_assigned[entryNode];
    jlong chunk_ftag = tags_ever_assigned[leakChunk];
    ASSERT_GT(table_ftag, 0) << "table array was not reached by the anchor walk";
    ASSERT_GT(entry_ftag, 0) << "Entry was not reached one hop below table";
    ASSERT_NE(chunk_ftag, leak_tag)
        << "leak-tagged chunk inside the static holder was never intercepted";
    EXPECT_EQ(leak_tag, ReferenceChainsTestAccessor::frontierLeakTag(chunk_ftag));
    FrontierEntry chunk_entry{};
    ASSERT_TRUE(frontier->lookup(chunk_ftag, &chunk_entry));
    EXPECT_EQ(entry_ftag, chunk_entry.parent_tag);
    EXPECT_EQ(3u, chunk_entry.depth);

    tracker->stop();
}

// Tiered selection: a container-shaped anchor (its own class implements Collection/Map) admitted
// at a LATE index position must leap the queue of ~28k other-tier anchors - admission-order
// selection put the leak holder at position ~12-21k against ~4k walk coverage per search.
TEST_F(ReferenceChainsBfsTest, ContainerAnchorLeapsQueueAcrossLargeIndex) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    // Large-but-capped index (the durable share caps at 8192): containers only at positions
    // 5000..5003 - outside the fresh queue's last-1024-admissions window (tags 6076..7099) and
    // buried behind ~6k other-tier anchors under any admission-order cursor.
    constexpr int kAnchorCount = 7000;
    for (int i = 0; i < kAnchorCount; i++) {
        jlong tag = 100 + i;
        jlong class_tag = 500000 + i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, class_tag, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
        bool container = (i >= 5000 && i <= 5003);
        ReferenceChainsTestAccessor::primeClassShapeForTest(class_tag,
                                                             container);
    }
    // One leak-tagged anchor at the very tail - tier 0, must lead.
    jlong leak_anchor = 100 + kAnchorCount;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, leak_anchor, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    frontier->setLeakTag(leak_anchor, 777, /*leak_tag_incarnation=*/0);
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        leak_anchor, 599999, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ReferenceChainsTestAccessor::primeClassShapeForTest(
        599999, false /* its tier comes from leak_tag, not shape */);

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            16);
    ASSERT_EQ(16u, selected.size())
        << "7000+1 eligible anchors at a 16 budget must fill the selection";
    EXPECT_EQ(leak_anchor, selected[0])
        << "the leak-tagged anchor (tier 0) must lead the walk order";
    // The four container anchors are selected in this FIRST call despite positions 5000+ (tags
    // 5100-5103) - outside the fresh queue's window, so only the container tier can pick them.
    for (jlong t : {5100, 5101, 5102, 5103}) {
        EXPECT_NE(std::find(selected.begin(), selected.end(), t), selected.end())
            << "container anchor " << t
            << " did not leap the other-tier queue";
    }
    // Sanity: an early other-tier anchor also made the cut (cursor-fair fill from position 0).
    EXPECT_NE(std::find(selected.begin(), selected.end(), (jlong)100),
              selected.end());

    tracker->stop();
}

// Fresh-admission priority: a container admitted LATE in a search lands at the anchor-index TAIL,
// behind the whole fair container backlog (measured at 1633 entries against 44-75-pass search
// lifetimes - the fair cursor would reach it at pass ~102+, after the search is dead).
TEST_F(ReferenceChainsBfsTest, FreshContainerWalkedBeforeFairBacklog) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    // A fair container backlog, "admitted long ago": 200 containers at positions 0..199.
    constexpr int kBacklog = 200;
    for (int i = 0; i < kBacklog; i++) {
        jlong tag = 500 + i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, 700000 + i, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
        ReferenceChainsTestAccessor::primeClassShapeForTest(700000 + i, true);
    }
    // First collector call: all 200 anchors are fresh (nothing has had a first look yet); the
    // fresh lane serves the oldest 8 and the fair container tier the leftover 8 (the reserved
    // split); the remaining 184 stay queued for their FIFO turn.
    std::vector<jlong> first =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            16);
    ASSERT_EQ(16u, first.size()) << "200 eligible containers at a 16 budget";

    // The late admission wave: a wrapper-class container at the index tail, a fresh classified
    // NON-container (a fresh String static - it must NOT ride the fresh lane), and a fresh
    // unclassified anchor (a genuinely new class - it must ride the lane, so the classification lag
    // cannot lose the wrapper's fresh window).
    const jlong wrapper_tag = 500 + kBacklog;
    const jlong fresh_string_tag = 500 + kBacklog + 1;
    const jlong fresh_unknown_tag = 500 + kBacklog + 2;
    for (auto [tag, class_tag, container, prime] :
         {std::make_tuple(wrapper_tag, (jlong)799001, true, true),
          std::make_tuple(fresh_string_tag, (jlong)799002, false, true),
          std::make_tuple(fresh_unknown_tag, (jlong)799003, false,
                          false /* deliberately unclassified */)}) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, class_tag, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
        if (prime) {
            ReferenceChainsTestAccessor::primeClassShapeForTest(class_tag,
                                                                 container);
        }
    }

    std::vector<jlong> second =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            16);
    ASSERT_EQ(16u, second.size());
    // FIFO: wave 1's unserved entries kept their queue positions and lead, in admission order.
    EXPECT_EQ((jlong)516, second[0]);
    EXPECT_EQ((jlong)523, second[7]);
    // The fresh lane is the container lane: the classified NON-container was dropped from the
    // queue (it keeps the other-tier fallback), the wrapper and the unclassified anchor stay
    // queued behind wave 1.
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        wrapper_tag));
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        fresh_unknown_tag))
        << "an unclassified fresh anchor must ride the fresh lane (the "
           "wrapper admits a pass before reconcile classifies its class)";

    // The wrapper's wait is bounded by the queued backlog (FIFO turn), not by the fair cursor's
    // ~100-pass lap over the 1633-entry production backlog: it is served within roughly
    // kBacklog / (fresh budget per collect) collects. The classified NON-container is dropped
    // from the queue when its turn arrives (its look is spent on the other tier).
    int wrapper_turn = -1;
    for (int collect = 0; collect < 40 && wrapper_turn < 0; collect++) {
        std::vector<jlong> sel =
            ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
                16);
        if (std::find(sel.begin(), sel.end(), wrapper_tag) != sel.end()) {
            wrapper_turn = collect;
        }
    }
    ASSERT_GE(wrapper_turn, 0)
        << "the late container must get its first look within the queue's "
           "FIFO horizon";
    EXPECT_LE(wrapper_turn, 26);
    for (int collect = 0;
         collect < 40 &&
         ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
             fresh_string_tag);
         collect++) {
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            16);
    }
    EXPECT_FALSE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        fresh_string_tag))
        << "a fresh NON-container must be dropped from the queue at its FIFO "
           "turn - the fresh lane is the container lane, or fresh Strings "
           "would flood it";

    tracker->stop();
}

// Overflow must preserve the oldest unserved first looks and drop only newest admissions.
TEST_F(ReferenceChainsBfsTest, FreshQueueCapDropsNewestAnchors) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const size_t cap = ReferenceChainsTestAccessor::freshAnchorQueueCapForTest();
    const jlong first = 2000;
    const jlong klass = -799100;
    ReferenceChainsTestAccessor::primeClassShapeForTest(klass, true);
    long long dropped_before =
        Counters::getCounter(REFERENCE_CHAIN_STATIC_FRESH_DROPPED);
    for (size_t i = 0; i < cap + 2; i++) {
        const jlong tag = first + (jlong)i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, klass, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }

    std::vector<jlong> queued = ReferenceChainsTestAccessor::freshQueueTagsForTest();
    ASSERT_EQ(cap, queued.size());
    EXPECT_EQ(first, queued.front()) << "the oldest unserved first look must stay queued";
    EXPECT_EQ(first + (jlong)cap - 1, queued.back());
    EXPECT_FALSE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        first + (jlong)cap));
    EXPECT_FALSE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        first + (jlong)cap + 1));
    EXPECT_EQ(2, Counters::getCounter(REFERENCE_CHAIN_STATIC_FRESH_DROPPED) -
                     dropped_before)
        << "each cap-rejected admission must count its lost prioritized first look";

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(1);
    ASSERT_EQ(1u, selected.size());
    EXPECT_EQ(first, selected[0]) << "the retained FIFO head must receive the next first look";
    EXPECT_EQ(first + 1, ReferenceChainsTestAccessor::freshQueueTagsForTest().front());

    tracker->stop();
}

// A requeue past the queue cap spends the overflow entries' first looks instead of overfilling
// the deque: flush admissions between this pass's pops and the requeue can refill the freed
// slots, and an unbounded push_front would grow the queue past its fixed cap.
TEST_F(ReferenceChainsBfsTest, FreshRequeuePastCapSpendsOverflowFirstLooks) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const size_t cap = ReferenceChainsTestAccessor::freshAnchorQueueCapForTest();
    const jlong klass = -799200;
    ReferenceChainsTestAccessor::primeClassShapeForTest(klass, true);
    for (size_t i = 0; i < cap; i++) {
        const jlong tag = 3000 + (jlong)i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, klass, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    ASSERT_EQ(cap, ReferenceChainsTestAccessor::freshQueueTagsForTest().size());

    // Three popped turns (PENDING set, as the production requeue receives them) requeued against
    // a full queue: all three overflow.
    constexpr jlong overflow_base = 6000;
    for (int i = 0; i < 3; i++) {
        const jlong tag = overflow_base + i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, klass, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
        ASSERT_TRUE(frontier->tryMarkAnchorRotationPending(tag));
    }
    ReferenceChainsTestAccessor::requeueStaticAnchorFreshFrontForTest(
        std::vector<ReferenceChainsTestAccessor::FreshAnchor>{
            {overflow_base, klass},
            {overflow_base + 1, klass},
            {overflow_base + 2, klass}});

    EXPECT_EQ(cap, ReferenceChainsTestAccessor::freshQueueTagsForTest().size())
        << "the requeue must not grow the queue past its cap";
    for (int i = 0; i < 3; i++) {
        EXPECT_FALSE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
            overflow_base + i));
    }
    for (int i = 0; i < 3; i++) {
        FrontierEntry entry{};
        ASSERT_TRUE(frontier->lookup(overflow_base + i, &entry));
        EXPECT_TRUE(entry.anchor_rotation_flags &
                    FrontierAnchorRotation::FIRST_LOOK_SERVED)
            << "an overflowed turn is spent, never left PENDING outside the queue";
        EXPECT_FALSE(entry.anchor_rotation_flags &
                     FrontierAnchorRotation::FIRST_LOOK_PENDING);
    }

    tracker->stop();
}

// A queued anchor whose class tag is refreshed while it waits keeps the resolved tag across
// durable eviction: eviction preserves the pending first look but discards the index's class-tag
// metadata, and the fresh lane's fallback to the enqueue-time tag would spend the preserved look
// on a stale 0 - a reparented holder is selectable only through its class shape.
TEST_F(ReferenceChainsBfsTest, EvictedFreshAnchorKeepsRefreshedClassTag) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const size_t cap = ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    const jlong kContainer = -505;
    ReferenceChainsTestAccessor::primeClassShapeForTest(kContainer, true);
    const jlong target = 6101, parent = 6102;
    // Reparented (parent != 0): the root-attached eligibility is gone, so the fresh lane's
    // selectability check rides entirely on the holder's class tag.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, target, parent, 1, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    // Queued before its class was tagged: the entry carries the admission-time 0.
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        target, 0, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ASSERT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        target));

    // The resolved class tag arrives while the anchor waits: the index entry is upgraded.
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        target, kContainer, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    EXPECT_EQ(kContainer,
              ReferenceChainsTestAccessor::indexedAnchorClassTagForTest(target));

    // Cross the cap: `target` sits at the oldest position and is evicted with its fresh turn
    // preserved - but the refreshed index metadata is gone with the eviction.
    for (size_t i = 0; i <= cap; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            8000 + (jlong)i, -900, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    ASSERT_FALSE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(target));
    ASSERT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        target));

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            8);
    EXPECT_TRUE(std::find(selected.begin(), selected.end(), target) !=
                selected.end())
        << "the preserved first look must walk the holder, not be spent on "
           "the stale 0 class tag";

    tracker->stop();
}

// A tag admitted with class tag 0, evicted, re-enlisted with the resolved tag, and evicted again
// before selection keeps its resolved tag on the preserved queue entry: the eviction writes the
// index's resolved tag back into the queued turn, so the fresh lane never falls back to the
// admission-time 0 and rejects a chain-attached container whose first look it then spends.
TEST_F(ReferenceChainsBfsTest, DoubleEvictionPreservesResolvedFreshClassTag) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    FrontierTable *frontier = tracker->frontierTable();

    const size_t cap = ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    const jlong kContainer = -525;
    ReferenceChainsTestAccessor::primeClassShapeForTest(kContainer, true);
    const jlong target = 6401, parent = 6402;
    // Chain-attached: eligibility rides on the holder's class shape, so the queued entry's tag
    // must resolve for the fresh lane to keep the turn.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, target, parent, 1, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    // First admission with class tag 0: the queue entry carries the unresolvable 0.
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        target, 0, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ASSERT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        target));

    // First eviction: the pending turn survives outside the index with its 0 tag.
    for (size_t i = 0; i <= cap; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            8300 + (jlong)i, -905, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    ASSERT_FALSE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(target));
    ASSERT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        target));

    // Re-enlist with the resolved tag: the PENDING flag suppresses a fresh queue push, and the
    // upgrade path's queue refresh never runs (the class-tag map was erased by the eviction).
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        target, kContainer, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    // Second eviction drops the re-inserted metadata; the write-back keeps the resolved tag on
    // the preserved queued entry. The oversized wave leaves no doubt the re-inserted target
    // (admitted before the whole wave) falls outside the surviving window.
    for (size_t i = 0; i <= 2 * cap; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            9300 + (jlong)i, -906, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    ASSERT_FALSE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(target));
    ASSERT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        target));

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            8);
    EXPECT_TRUE(std::find(selected.begin(), selected.end(), target) !=
                selected.end())
        << "the preserved turn must carry the resolved tag and walk the container";

    tracker->stop();
}

// An evicted non-container holder's preserved fresh turn is its only rotation walk: the fair
// tiers scan only indexed holders, so spending the turn at the shape gate would strand the
// holder until re-enumeration. Root-attached: selectability rides on the root kind, not the
// (non-container) shape, and the shape only decides the lane.
TEST_F(ReferenceChainsBfsTest, EvictedNonContainerWalksPreservedFreshTurn) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    FrontierTable *frontier = tracker->frontierTable();

    const size_t cap = ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    const jlong kNonContainer = -511;
    ReferenceChainsTestAccessor::primeClassShapeForTest(kNonContainer, false);
    const jlong target = 6301;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, target, 0, 1, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        target, kNonContainer, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ASSERT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        target));

    // Cross the cap: `target` is evicted oldest, its fresh turn preserved outside the index.
    for (size_t i = 0; i <= cap; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            8200 + (jlong)i, -901, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    ASSERT_FALSE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(target));
    ASSERT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        target));

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(
            8);
    EXPECT_TRUE(std::find(selected.begin(), selected.end(), target) !=
                selected.end())
        << "the preserved turn must walk the evicted non-container holder - "
           "no indexed fallback exists to spend it against";

    tracker->stop();
}

// Tier fairness: the other tier (everything not leak-tagged, not container-shaped) still
// reaches full coverage across wraps - a 40-anchor tier at a 16 budget covers all 40 in exactly 3
// calls with no duplicates within a call.
TEST_F(ReferenceChainsBfsTest, AnchorOtherTierFairCoverageAcrossWraps) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr int kOtherCount = 40;
    for (int i = 0; i < kOtherCount; i++) {
        jlong tag = 200 + i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, 300000 + i, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
        ReferenceChainsTestAccessor::primeClassShapeForTest(300000 + i, false);
    }

    std::vector<jlong> all_selected;
    for (int call = 0; call < 3; call++) {
        std::vector<jlong> selected =
            ReferenceChainsTestAccessor::
                collectStaticFieldAnchorsForRotationForTest(16);
        int expected = (call == 2) ? 8 : 16;
        ASSERT_EQ(expected, (int)selected.size())
            << "call " << call << " should select " << expected;
        std::set<jlong> dedup(selected.begin(), selected.end());
        ASSERT_EQ(selected.size(), dedup.size())
            << "no anchor may be selected twice within a call";
        all_selected.insert(all_selected.end(), selected.begin(),
                            selected.end());
    }
    std::set<jlong> covered(all_selected.begin(), all_selected.end());
    ASSERT_EQ(40u, covered.size()) << "full other-tier coverage expected";
    for (int i = 0; i < kOtherCount; i++) {
        EXPECT_NE(covered.find(200 + i), covered.end())
            << "other-tier anchor " << 200 + i << " never selected";
    }

    tracker->stop();
}

// Restart hygiene: discovered-instance tags are FRONTIER tags; restartSearch() resets the frontier
// table and _next_tag=1, so a surviving discovered slot would fail reconstructChain() or resolve
// to whatever new entry reuses its tag.
TEST_F(ReferenceChainsBfsTest, RestartSearchClearsDiscoveredInstanceTags) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    // A watched candidate with one discovered instance recorded.
    ReferenceChainsTestAccessor::setCandidateCountForTest(1);
    ReferenceChainsTestAccessor::setCandidateKlassIdForTest(0, 7);
    ReferenceChainsTestAccessor::recordDiscoveredInstanceForTest(7, 4242,
                                                                 false);
    ASSERT_EQ(4242, ReferenceChainsTestAccessor::discoveredTagForTest(0, 0));
    ASSERT_EQ(1, ReferenceChainsTestAccessor::discoveredCountForTest(0));

    // An anchor index entry (tag + parallel class tag) to confirm the index reset covers the
    // parallel structures too.
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        4242, 555, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    (void)frontier;

    ReferenceChainsTestAccessor::restartSearchForTest();

    EXPECT_EQ(0, ReferenceChainsTestAccessor::discoveredTagForTest(0, 0))
        << "stale discovered frontier tag survived restartSearch()";
    EXPECT_EQ(0, ReferenceChainsTestAccessor::discoveredCountForTest(0));
    EXPECT_TRUE(ReferenceChainsTestAccessor::anchorIndexIsEmptyForTest())
        << "anchor index (or its parallel arrays) survived restartSearch()";

    tracker->stop();
}

// A chain whose target carries a leak tag must mark its canary candidate found - otherwise the
// search reports "0/1 candidates found" while leak-tagged instances ARE intercepted and chains
// re-emitted.
TEST_F(ReferenceChainsBfsTest, LeakTagChainMarksCanaryFound) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    // Slot 0: candidate klass 7 whose discovered instance carries a leak tag (entry.leak_tag set —
    // the shape a walk + tagLeakInstances correlation produces; target_tag becomes the leak tag).
    ReferenceChainsTestAccessor::setCandidateCountForTest(2);
    ReferenceChainsTestAccessor::setCandidateKlassIdForTest(0, 7);
    ReferenceChainsTestAccessor::setCandidateKlassIdForTest(1, 9);
    // depth=1 at a durable STATIC_FIELD root (root_kind 8) so the retention filter
    // (suppressChainEvent: depth==0, or depth==1 at a transient root) keeps both chains.
    ASSERT_TRUE(frontier->insert(4242, 0, 7, 1, FrontierEntryState::FRONTIER,
                                 8, /*class_tag=*/0, -1, /*kind=*/0));
    frontier->setLeakTag(4242, 1073742079,
                         LivenessTracker::instance()->leakTagIncarnation(1073742079));
    ReferenceChainsTestAccessor::recordDiscoveredInstanceForTest(7, 4242, true);
    ASSERT_EQ(4242, ReferenceChainsTestAccessor::candidateDiscoveredTagForTest(0, 0));
    ASSERT_TRUE(frontier->insert(5353, 0, 9, 1, FrontierEntryState::FRONTIER,
                                 8, 0, -1, 0));
    ReferenceChainsTestAccessor::recordDiscoveredInstanceForTest(9, 5353, false);
    ASSERT_EQ(5353, ReferenceChainsTestAccessor::candidateDiscoveredTagForTest(1, 0));

    ReferenceChainsTestAccessor::buildDiscoveredInstanceChainsForTest(7, 1);
    ReferenceChainsTestAccessor::buildDiscoveredInstanceChainsForTest(9, 1);

    // Slot 0 found via its leak-tag chain (bit 0 set, link recorded); slot 1's noise chain did not
    // mark anything found.
    EXPECT_EQ(1ULL, ReferenceChainsTestAccessor::candidateFoundBitsForTest());
    EXPECT_EQ(4242, ReferenceChainsTestAccessor::candidateFrontierTagForTest(0));
    EXPECT_EQ(0, ReferenceChainsTestAccessor::candidateFrontierTagForTest(1))
        << "noise-target chain must not mark the canary found";

    tracker->stop();
}

// At-risk FIFO (_static_anchor_fifo) push site 1 - DEMOTION TIME: when
// improveChain() replaces a root-attached durable (STATIC_FIELD/ JNI_GLOBAL) entry with a deeper
// chain-attached path, the entry is leaving the anchor tier's eligible population at exactly that
// moment - the push must fire right there.
TEST_F(ReferenceChainsBfsTest, DemotionPushFiresWhenImproveChainEvictsRootAttachedStatic) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    int parentNode = addNode();
    int holderNode = addNode();

    // The chain edge whose delivery demotes the holder.
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, parentNode, holderNode, -1},
    };

    // Seed exactly the pre-demotion shape: holder root-attached STATIC (anchor-eligible), parent a
    // root-attached frontier object whose expansion delivers the deeper chain edge.
    FrontierTable *frontier = tracker->frontierTable();
    node_tags[holderNode] = 105;
    node_tags[parentNode] = 104;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 105, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 104, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    ReferenceChainsTestAccessor::pushPendingExpandForTest(104);

    int edges = 0;
    ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti, &mock_jni,
                                                        &edges);
    // The chain edge was delivered: the holder's entry is now chain-attached (improveChain replaced
    // the depth-0 root-attached admission), and the demotion pushed its tag into the at-risk FIFO.
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(105, &entry));
    EXPECT_EQ(104, entry.parent_tag);
    EXPECT_EQ(1u, entry.depth);
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());
    EXPECT_TRUE(ReferenceChainsTestAccessor::staticAnchorFifoContainsForTest(105));

    // Re-walking the same edge must NOT push twice: improveChain refuses (new depth 1 is not >
    // current 1), and the set dedupes regardless.
    int edges2 = 0;
    ReferenceChainsTestAccessor::pushPendingExpandForTest(104);
    ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti, &mock_jni,
                                                        &edges2);
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());

    tracker->stop();
}

// At-risk FIFO push site 2 - SWEEP TIME: the static sweep's class->field edge onto an already-admitted
// CHAIN-ATTACHED entry (the admission-order eviction shape: born as a non-root child, never
// root-attached at all) must feed the FIFO.
TEST_F(ReferenceChainsBfsTest, SweepPushFiresOnStaticEdgeOntoChainAttachedHolder) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=100"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    int classNode = addNode();
    int holderNode = addNode();
    // A child reachable ONLY from the holder: nothing in the scripted graph walks holderNode except
    // the FIFO-drained anchor walk, so the child's admission after runPass is the end-to-end
    // evidence that the sweep pushed the holder, the rotation phase drained it, and
    // walkStaticFieldAnchors walked it.
    int holderChildNode = addNode();
    addClass((void *)&node_tags[classNode], "Lcom/rc/statics/ChainBornHolder;");

    script = {
        // Only the sweep's static edge onto the holder, plus the holder's own child edge for the
        // anchor walk to admit: nothing else reaches holderNode or holderChildNode, so the only
        // possible push is the static-edge-onto-chain-attached site.
        {JVMTI_HEAP_REFERENCE_STATIC_FIELD, classNode, holderNode, -1},
        {JVMTI_HEAP_REFERENCE_FIELD, holderNode, holderChildNode, -1},
    };

    // Seed the born-chain-attached shape the eviction leaves: holder already a non-root child
    // (parent 104, depth 1).
    FrontierTable *frontier = tracker->frontierTable();
    node_tags[holderNode] = 105;
    // The child is untagged (0): the anchor walk's admission assigns it a fresh frontier tag,
    // observable via node_tags after the pass.
    ASSERT_EQ(0, node_tags[holderChildNode]);
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 105, 104, 1, FrontierEntryState::FRONTIER, 0));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 104, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));

    bool truncated = true;
    ASSERT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni, &truncated));

    // The same pass's rotation phase drained the pushed tag into the anchor walk, which admitted
    // the holder's child; the FIFO is left empty.
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());
    jlong childTag = tags_ever_assigned[holderChildNode];
    ASSERT_GT(childTag, 0) << "the FIFO-drained anchor walk never admitted "
                             "the holder's child";
    FrontierEntry childEntry{};
    ASSERT_TRUE(frontier->lookup(childTag, &childEntry));
    EXPECT_EQ(105, childEntry.parent_tag);
    EXPECT_EQ(2u, childEntry.depth);
    // The push records the at-risk shape; it never re-attributes the holder's entry.
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(105, &entry));
    EXPECT_EQ(104, entry.parent_tag);
    EXPECT_EQ(1u, entry.depth);

    tracker->stop();
}

// At-risk FIFO mechanics: a chain-attached holder drained from the at-risk FIFO is descend-walked and
// intercepts a leak chunk 3 hops below it - the repair for the population the root-attached
// collector demonstrably cannot select (the negative control below).
TEST_F(ReferenceChainsBfsTest, AtRiskAnchorFifoDrainAndWalkIntercept) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    void *holderCls = (void *)0x6001, *chunkCls = (void *)0x6002;
    addClass(holderCls, "Lcom/rc/descendwalk/ChainAttachedHolder;");
    int chunk = addClass(chunkCls, "Lcom/rc/descendwalk/ChainChunk;");

    int parentNode = addNode();
    int holderNode = addNode();
    int tableNode = addNode();
    int entryNode = addNode();
    int leakChunk = addNode();
    const jlong leak_tag = ReferenceChainsTestAccessor::leakTagBase();
    node_tags[leakChunk] = leak_tag;

    // Chain: parent -> holder -> table -> entry -> leak chunk.
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, holderNode, tableNode, -1},
        {JVMTI_HEAP_REFERENCE_ARRAY_ELEMENT, tableNode, entryNode, -1},
        {JVMTI_HEAP_REFERENCE_FIELD, entryNode, leakChunk, chunk},
    };

    // Seed the holder exactly as the eviction leaves it: chain-attached (parent_tag = 104, depth 1,
    // no root_kind).
    FrontierTable *frontier = tracker->frontierTable();
    node_tags[holderNode] = 105;
    // root_kind = 0: the entry is chain-attached, and a non-root entry's edge kind is not recorded
    // (FrontierEntry::root_kind's own comment).
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 105, 104, 1, FrontierEntryState::FRONTIER, 0));
    // The chain's root: TRANSIENT (stack local), so the collector's durable root-kind filter skips
    // it too - the whole table is un-selectable.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 104, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));

    // Negative control: the root-attached collector selects NOTHING from a table holding only a
    // chain-attached holder and a transient root.
    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4);
    ASSERT_TRUE(selected.empty());

    // Push + drain + walk reaches what the collector cannot.
    ReferenceChainsTestAccessor::pushStaticAnchorFifoForTest(105, 28366);
    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> drained;
    // 16 = ReferenceChainTracker::STATIC_ANCHOR_FIFO_DRAIN (private), the same per-pass drain cap
    // runPassManualWalk() uses.
    ASSERT_EQ(1, ReferenceChainsTestAccessor::drainStaticAnchorFifoForTest(
                       16, drained));
    ASSERT_EQ(1u, drained.size());
    EXPECT_EQ(105, drained[0].tag);
    EXPECT_EQ(28366u, drained[0].klass_id);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());

    int edges = 0;
    std::vector<jlong> drained_tags;
    for (const auto &at_risk : drained) {
        drained_tags.push_back(at_risk.tag);
    }
    ReferenceChainsTestAccessor::walkStaticAnchorFifoForTest(
        &mock_jvmti, &mock_jni, drained_tags, 1000, &edges, nullptr);
    jlong table_ftag = tags_ever_assigned[tableNode];
    jlong entry_ftag = tags_ever_assigned[entryNode];
    jlong chunk_ftag = tags_ever_assigned[leakChunk];
    ASSERT_GT(table_ftag, 0) << "table array was not reached by the anchor walk";
    ASSERT_GT(entry_ftag, 0) << "Entry was not reached one hop below table";
    ASSERT_NE(chunk_ftag, leak_tag)
        << "leak-tagged chunk inside the chain-attached holder was never "
           "intercepted";
    EXPECT_EQ(leak_tag,
              ReferenceChainsTestAccessor::frontierLeakTag(chunk_ftag));
    FrontierEntry chunk_entry{};
    ASSERT_TRUE(frontier->lookup(chunk_ftag, &chunk_entry));
    EXPECT_EQ(entry_ftag, chunk_entry.parent_tag);
    EXPECT_EQ(4u, chunk_entry.depth);

    tracker->stop();
}

// At-risk FIFO requeue mechanics: a truncated anchor walk reports exactly the RESOLVED-but-unwalked tags, and
// requeueStaticAnchorFifoFront() restores them to the FIFO front in order with a consistent
// membership set - so an at-risk holder that lost its budget turn keeps it for the next pass
// instead of waiting for the next sweep lap.
TEST_F(ReferenceChainsBfsTest, TruncatedAnchorWalkRequeuesUnwalkedFifoTags) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    void *holderCls = (void *)0x7001;
    addClass(holderCls, "Lcom/rc/descendwalk/RequeueHolder;");

    int holderANode = addNode();
    int holderBNode = addNode();
    int tableNode = addNode();
    int entryNode = addNode();

    // Holder A's subtree is deep enough that a budget of 2 truncates the walk after A (two edges
    // admitted, budget exhausted on the descend); holder B then must come back unwalked.
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, holderANode, tableNode, -1},
        {JVMTI_HEAP_REFERENCE_ARRAY_ELEMENT, tableNode, entryNode, -1},
    };

    FrontierTable *frontier = tracker->frontierTable();
    node_tags[holderANode] = 105;
    node_tags[holderBNode] = 106;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 105, 104, 1, FrontierEntryState::FRONTIER, 0));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 106, 104, 1, FrontierEntryState::FRONTIER, 0));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 104, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));

    ReferenceChainsTestAccessor::pushStaticAnchorFifoForTest(105, 2001);
    ReferenceChainsTestAccessor::pushStaticAnchorFifoForTest(106, 2002);
    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> drained;
    // 16 = STATIC_ANCHOR_FIFO_DRAIN (private), the per-pass drain cap.
    ASSERT_EQ(2, ReferenceChainsTestAccessor::drainStaticAnchorFifoForTest(
                       16, drained));
    ASSERT_EQ(2u, drained.size());
    EXPECT_EQ(105, drained[0].tag);
    EXPECT_EQ(106, drained[1].tag);

    int edges = 0;
    std::vector<jlong> drained_tags;
    for (const auto &at_risk : drained) {
        drained_tags.push_back(at_risk.tag);
    }
    std::vector<jlong> unwalked;
    ReferenceChainsTestAccessor::walkStaticAnchorFifoForTest(
        &mock_jvmti, &mock_jni, drained_tags, 2, &edges, &unwalked);
    ASSERT_EQ(1u, unwalked.size());
    EXPECT_EQ(106, unwalked[0]);
    EXPECT_NE(0, tags_ever_assigned[tableNode])
        << "holder A's walk never ran - the truncation happened too early";

    // Requeue exactly what the caller-side filter in runPassManualWalk() would requeue (here:
    // everything unwalked, both FIFO-sourced), keeping the drained entries' klass so the per-class
    // occupancy is restored.
    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> requeue;
    for (jlong unwalked_tag : unwalked) {
        for (const auto &at_risk : drained) {
            if (unwalked_tag == at_risk.tag) {
                requeue.push_back(at_risk);
                break;
            }
        }
    }
    ReferenceChainsTestAccessor::requeueStaticAnchorFifoFrontForTest(requeue);
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());
    EXPECT_TRUE(ReferenceChainsTestAccessor::staticAnchorFifoContainsForTest(106));
    EXPECT_FALSE(ReferenceChainsTestAccessor::staticAnchorFifoContainsForTest(105));
    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> redrained;
    ASSERT_EQ(1, ReferenceChainsTestAccessor::drainStaticAnchorFifoForTest(
                       16, redrained));
    ASSERT_EQ(1u, redrained.size());
    EXPECT_EQ(106, redrained[0].tag);

    tracker->stop();
}

// A this-field self-edge is REAL in the heap - every java.util.Collections$Synchronized* holder
// carries mutex == this - so walking such a holder's own subtree (rotation anchor walk or BFS
// descent) re-reports the holder as its own child through that field.
TEST_F(ReferenceChainsBfsTest,
       SelfEdgeFieldDoesNotDemoteRootAttachedStaticHolder) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    void *holderCls = (void *)0x7101;
    int holderClsIdx =
        addClass(holderCls, "Ljava/util/Collections$SynchronizedRandomAccessList;");
    int holderNode = addNode();

    // The holder's own self-edge: referrer == referee == holder (the mutex == this field), exactly
    // as its rotation walk re-reports it.
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, holderNode, holderNode, holderClsIdx},
    };

    // Seed the pre-demotion shape: holder root-attached STATIC_FIELD (anchor-eligible), admitted at
    // depth 0.
    FrontierTable *frontier = tracker->frontierTable();
    node_tags[holderNode] = 105;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 105, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ReferenceChainsTestAccessor::pushPendingExpandForTest(105);

    // A delivered self-edge trips BOTH sibling guards: improveChain refuses, and the
    // already-admitted block's else-if then offers the same self-parent to reparentToDurableRoot,
    // which refuses too.
    int edges = 0;
    ReferenceChainsTestAccessor::expandFrontierForTest(&mock_jvmti, &mock_jni,
                                                        &edges);

    // The self-edge was delivered and refused: the entry keeps its root-attached shape (the
    // collector's parent_tag == 0 eligibility) and no demotion push fired.
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(105, &entry));
    EXPECT_EQ(0, entry.parent_tag);
    EXPECT_EQ((u8)JVMTI_HEAP_REFERENCE_STATIC_FIELD, entry.root_kind);
    EXPECT_EQ(0u, entry.depth);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());

    // The sibling guards and the direct table calls agree: a self-parent is refused by both
    // improvement paths, unconditionally.
    EXPECT_FALSE(frontier->improveChain(105, 105, 0, 5, 0, -1, 0, 0));
    EXPECT_FALSE(frontier->reparentToDurableRoot(105, 105, 0, -1, 0));

    tracker->stop();
}

// Per-class quota: without it the at-risk FIFO sat cap-pinned at 1024 because three classes
// flooded it, so a leak holder's pushes were dropped at the cap check and the lane never carried
// it.
TEST_F(ReferenceChainsBfsTest, AtRiskFifoPerClassQuotaKeepsFloodOut) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const u32 quota =
        ReferenceChainsTestAccessor::kAtRiskPerKlassCap;
    ASSERT_EQ(64u, quota);

    // The flood: only the first `quota` pushes of one class land.
    for (int i = 0; i < 70; i++) {
        ReferenceChainsTestAccessor::pushStaticAnchorFifoForTest(1000 + i,
                                                                 1733);
    }
    EXPECT_EQ(quota, ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());
    // The flood's first `quota` tags hold their slots and the excess is dropped at the quota check
    // - absent from the FIFO, not queued.
    EXPECT_TRUE(ReferenceChainsTestAccessor::staticAnchorFifoContainsForTest(
        1000 + (int)quota - 1));
    EXPECT_FALSE(ReferenceChainsTestAccessor::staticAnchorFifoContainsForTest(
        1000 + (int)quota));

    // A different class's push lands despite the flood.
    ReferenceChainsTestAccessor::pushStaticAnchorFifoForTest(2000, 28366);
    EXPECT_EQ(quota + 1,
              ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());
    EXPECT_TRUE(
        ReferenceChainsTestAccessor::staticAnchorFifoContainsForTest(2000));

    // Tag dedupe is unchanged: the same tag never enters twice.
    ReferenceChainsTestAccessor::pushStaticAnchorFifoForTest(2000, 28366);
    EXPECT_EQ(quota + 1,
              ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());

    // Full drain: order preserved (flood first, newcomer last), occupancy erased with the entries -
    // the next flood can land again (it never owns MORE than its quota, but it is not permanently
    // locked out either).
    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> drained;
    ASSERT_EQ((int)quota + 1,
              ReferenceChainsTestAccessor::drainStaticAnchorFifoForTest(
                  1024, drained));
    ASSERT_EQ(quota + 1, drained.size());
    EXPECT_EQ(1000, drained.front().tag);
    EXPECT_EQ(1733u, drained.front().klass_id);
    EXPECT_EQ(2000, drained.back().tag);
    EXPECT_EQ(28366u, drained.back().klass_id);
    for (int i = 0; i < 70; i++) {
        ReferenceChainsTestAccessor::pushStaticAnchorFifoForTest(1000 + i,
                                                                 1733);
    }
    EXPECT_EQ(quota, ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());

    // Partial drain at the real per-pass rate (16/pass): the flood's occupancy is 64 - 16 = 48
    // after the drain, so its next push lands (refilling its share as it drains - the flood
    // self-throttles, it never starves the lane).
    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> partial;
    ASSERT_EQ(16, ReferenceChainsTestAccessor::drainStaticAnchorFifoForTest(
                      16, partial));
    ReferenceChainsTestAccessor::pushStaticAnchorFifoForTest(3000, 1733);
    EXPECT_EQ(quota - 16 + 1,
              ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());
    EXPECT_TRUE(
        ReferenceChainsTestAccessor::staticAnchorFifoContainsForTest(3000));

    // Requeue restores occupancy exactly: the requeued entries occupy their slots again and drain
    // in FIFO order.
    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> requeue(partial.begin(),
                                                            partial.end());
    ReferenceChainsTestAccessor::requeueStaticAnchorFifoFrontForTest(requeue);
    EXPECT_EQ(quota + 1,
              ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());
    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> after_requeue;
    ASSERT_EQ(16,
              ReferenceChainsTestAccessor::drainStaticAnchorFifoForTest(
                  16, after_requeue));
    EXPECT_EQ(1000, after_requeue.front().tag);

    // Saturated-but-diverse: 16 distinct classes at exactly their quota fill the 1024 cap, and the
    // newcomer is dropped at the CAP (legitimate saturation - no eviction), not because of any
    // flood.
    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> rest;
    ASSERT_EQ((int)quota - 16 + 1,
              ReferenceChainsTestAccessor::drainStaticAnchorFifoForTest(
                  1024, rest));
    for (u32 klass = 1; klass <= 16; klass++) {
        for (u32 i = 0; i < quota; i++) {
            ReferenceChainsTestAccessor::pushStaticAnchorFifoForTest(
                10000 + klass * 100 + i, 4000 + klass);
        }
    }
    EXPECT_EQ(1024u,
              ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());
    // The 16 saturated classes sit exactly at their per-class quota (no quota drop is even possible
    // at exactly `quota` pushes), so the newcomer's absence below is the CAP's doing, not the
    // quota's.
    ReferenceChainsTestAccessor::pushStaticAnchorFifoForTest(20000, 28366);
    EXPECT_EQ(1024u,
              ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());
    EXPECT_FALSE(
        ReferenceChainsTestAccessor::staticAnchorFifoContainsForTest(20000));

    // Leave the saturated FIFO drained so later tests do not depend on the reset() seam alone.
    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> final_drain;
    ASSERT_EQ(1024,
              ReferenceChainsTestAccessor::drainStaticAnchorFifoForTest(
                  1024, final_drain));

    tracker->stop();
}

// Retention-edge labels (fillHopEdgeLabels()/hopLabelClassFor()): the emitted chain's per-hop
// labels must decode the JVMTI-SPECIFICATION field ordinal captured at admission - the interface
// offset, the superclass-chain order, the interface-referrer branch - and degrade to the edge KIND
// on any undecodable hop, never a fabricated name (the fail-safe contract: a wrong numbering on an
// unverified JVM degrades, it does not lie).

// Local-root holders enter the anchor index only once confirmed as containers: a classified
// non-container is ignored outright, and an unclassified holder waits in the pending buffer and is
// dropped by the resolve step if its class is still unknown or turns out to be a non-container.
TEST_F(ReferenceChainsBfsTest, LocalRootAnchorIndexHoldsOnlyConfirmedContainers) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const jlong kNonContainer = -201, kLater = -202, kNever = -203, kContainer = -204;
    ReferenceChainsTestAccessor::primeClassShapeForTest(kNonContainer, false);
    ReferenceChainsTestAccessor::primeClassShapeForTest(kContainer, true);

    // Classified non-container: neither indexed nor parked.
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(301, kNonContainer);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());

    // Classified container: indexed directly and counted against the local cap.
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(302, kContainer);
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::localAnchorCountForTest());

    // Unclassified holders are parked (deduplicated), not indexed.
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(303, kLater);
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(303, kLater);
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(304, kNever);
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    EXPECT_EQ(2u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());

    // kLater classifies as a non-container, kNever stays unknown: both are dropped, and the
    // pending buffer is emptied every resolve.
    ReferenceChainsTestAccessor::primeClassShapeForTest(kLater, false);
    ReferenceChainsTestAccessor::resolvePendingLocalAnchorsForTest();
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::localAnchorCountForTest());
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());

    tracker->stop();
}

// The local share of the anchor index is capped, and the pending buffer is capped too, so the
// per-pass anchor scan cannot grow with the number of application locals. At the cap, the resolve
// step compacts away local entries whose frontier entry is gone before admitting new ones.
TEST_F(ReferenceChainsBfsTest, LocalRootAnchorIndexIsCappedAndCompactsDeadEntries) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const size_t cap = ReferenceChainsTestAccessor::kLocalAnchorIndexCap;
    const size_t pending_cap = ReferenceChainsTestAccessor::kPendingLocalAnchorCap;
    const jlong kContainer = -301;
    ReferenceChainsTestAccessor::primeClassShapeForTest(kContainer, true);

    // A durable anchor is outside the local share and must survive compaction.
    const jlong durable = 50;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, durable, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        durable, -302, JVMTI_HEAP_REFERENCE_STATIC_FIELD);

    // Fill the local share with holders whose frontier entries are then released (dead objects:
    // the GC cleanup marks them ABANDONED).
    const jlong dead_base = 100;
    for (size_t i = 0; i < cap; i++) {
        jlong tag = dead_base + (jlong)i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::EXPANDED,
            JVMTI_HEAP_REFERENCE_STACK_LOCAL));
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(tag, kContainer);
        frontier->clear(tag);
    }
    ASSERT_EQ(cap, ReferenceChainsTestAccessor::localAnchorCountForTest());
    ASSERT_EQ(cap + 1, ReferenceChainsTestAccessor::anchorIndexSizeForTest());

    // Containers met at the cap are parked, and the pending buffer stops at its own cap.
    // Above every inserted tag, so un-inserted parked tags have no frontier entry at all.
    const jlong live_base = dead_base + (jlong)cap + 1000;
    for (size_t i = 0; i < pending_cap + 10; i++) {
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(live_base + (jlong)i,
                                                                kContainer);
    }
    EXPECT_EQ(cap, ReferenceChainsTestAccessor::localAnchorCountForTest());
    EXPECT_EQ(pending_cap, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());

    // Only one parked holder is live; the resolve step compacts the dead local entries and
    // admits it. Dead parked holders are indexed too (liveness is checked at selection), but
    // all of them fit once the dead share is gone.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, live_base, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    ReferenceChainsTestAccessor::resolvePendingLocalAnchorsForTest();
    EXPECT_EQ(pending_cap, ReferenceChainsTestAccessor::localAnchorCountForTest());
    EXPECT_EQ(pending_cap + 1, ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    // A productive compaction leaves the compaction backoff disarmed.
    EXPECT_EQ(0, ReferenceChainsTestAccessor::localCompactBackoffForTest());
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());
    EXPECT_LE(ReferenceChainsTestAccessor::freshAnchorQueueSizeForTest(),
              ReferenceChainsTestAccessor::anchorIndexSizeForTest());

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4);
    EXPECT_NE(std::find(selected.begin(), selected.end(), durable), selected.end())
        << "durable anchor lost by local-share compaction";
    EXPECT_NE(std::find(selected.begin(), selected.end(), live_base), selected.end())
        << "live local container not admitted after compaction";

    tracker->stop();
}

// When every local entry is live the cap holds: no compaction can free a slot, new holders are
// not indexed, and the pending buffer is still emptied.
TEST_F(ReferenceChainsBfsTest, LocalRootAnchorCapHoldsWhenAllEntriesLive) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const size_t cap = ReferenceChainsTestAccessor::kLocalAnchorIndexCap;
    const jlong kContainer = -401;
    ReferenceChainsTestAccessor::primeClassShapeForTest(kContainer, true);
    for (size_t i = 0; i < cap; i++) {
        jlong tag = 1000 + (jlong)i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STACK_LOCAL));
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(tag, kContainer);
    }
    const jlong extra = 1000 + (jlong)cap;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, extra, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(extra, kContainer);
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());

    ReferenceChainsTestAccessor::resolvePendingLocalAnchorsForTest();
    EXPECT_EQ(cap, ReferenceChainsTestAccessor::localAnchorCountForTest());
    EXPECT_EQ(cap, ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());

    tracker->stop();
}

// A local holder later attached by a durable root moves to the uncapped durable share, freeing its
// local-cap slot without duplicating the index entry.
TEST_F(ReferenceChainsBfsTest, DurableRootUpgradeReleasesLocalAnchorSlot) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const jlong kContainer = -501;
    ReferenceChainsTestAccessor::primeClassShapeForTest(kContainer, true);
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(777, kContainer);
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::localAnchorCountForTest());
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        777, kContainer, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::localAnchorCountForTest());
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::anchorIndexSizeForTest());

    // restartSearch() resets the local share and the pending buffer with the rest of the index.
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(778, -502);
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());
    ReferenceChainsTestAccessor::restartSearchForTest();
    EXPECT_TRUE(ReferenceChainsTestAccessor::anchorIndexIsEmptyForTest());

    tracker->stop();
}

// FIFO eviction walks index positions but never takes a local-share slot: the local cap and its
// compaction are owned by noteLocalRootHolder()/compactLocalAnchors(), so a local holder sitting at
// the oldest positions survives a durable-share eviction untouched.
TEST_F(ReferenceChainsBfsTest, DurableAnchorEvictionSparesLocalShare) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const size_t cap = ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    const jlong kContainer = -501;
    ReferenceChainsTestAccessor::primeClassShapeForTest(kContainer, true);
    const size_t kLocals = 4;
    // Admitted first, so they occupy the oldest index positions.
    for (size_t i = 0; i < kLocals; i++) {
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(500 + (jlong)i,
                                                                kContainer);
    }
    ASSERT_EQ(kLocals,
              ReferenceChainsTestAccessor::localAnchorCountForTest());
    const jlong first_durable = 2001;
    for (size_t i = 0; i <= cap; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            first_durable + (jlong)i, -900,
            JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
    }
    EXPECT_EQ(kLocals,
              ReferenceChainsTestAccessor::localAnchorCountForTest());
    for (size_t i = 0; i < kLocals; i++) {
        EXPECT_TRUE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(
            500 + (jlong)i))
            << "local holder " << i << " must survive durable eviction";
    }
    // The durable share alone sits at cap - batch after the eviction.
    EXPECT_EQ(cap - ReferenceChainsTestAccessor::kDurableAnchorEvictBatch,
              ReferenceChainsTestAccessor::durableAnchorCountForTest());

    tracker->stop();
}

// An evicted anchor that is still root-attached is re-reported by the next root enumeration and
// re-admitted (fresh lane); the readmission lands at the back of the index.
TEST_F(ReferenceChainsBfsTest, EvictedDurableAnchorIsReadmittedByRootEnumeration) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const size_t cap = ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    const size_t batch = ReferenceChainsTestAccessor::kDurableAnchorEvictBatch;
    const jlong first_tag = 3001;
    for (size_t i = 0; i <= cap; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            first_tag + (jlong)i, -900, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    const jlong evicted = first_tag; // oldest position, evicted by the crossing admission
    ASSERT_FALSE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(evicted));
    const size_t size_before = ReferenceChainsTestAccessor::anchorIndexSizeForTest();
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        evicted, -900, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    EXPECT_TRUE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(evicted));
    EXPECT_EQ(size_before + 1,
              ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    EXPECT_EQ(evicted,
              ReferenceChainsTestAccessor::anchorIndexTagForTest(
                  size_before)); // readmitted at the back

    tracker->stop();
}

// A local-to-durable upgrade grows the durable share without an index push (the dedup in
// indexAnchorForRotation() returns early), so only addToStaticAnchorIndex()'s own eviction call
// can reclaim the share when the upgrade itself crosses the cap.
TEST_F(ReferenceChainsBfsTest, DurableUpgradeAtCapTriggersEviction) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const size_t cap = ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    const size_t batch = ReferenceChainsTestAccessor::kDurableAnchorEvictBatch;
    const jlong first_tag = 4001;
    for (size_t i = 0; i < cap; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            first_tag + (jlong)i, -900, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    ASSERT_EQ(cap,
              ReferenceChainsTestAccessor::durableAnchorCountForTest());
    // Admit a local holder (newest index position), then upgrade it: the upgrade alone pushes the
    // durable share to cap + 1.
    const jlong kContainer = -501;
    ReferenceChainsTestAccessor::primeClassShapeForTest(kContainer, true);
    const jlong upgraded = first_tag + (jlong)cap;
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(upgraded, kContainer);
    ASSERT_EQ(1u,
              ReferenceChainsTestAccessor::localAnchorCountForTest());
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        upgraded, kContainer, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    EXPECT_EQ(0u,
              ReferenceChainsTestAccessor::localAnchorCountForTest());
    // The upgrade's eviction reclaimed the share to cap - batch, and the upgraded tag - the
    // newest entry, never among the FIFO-evicted oldest - is still indexed.
    EXPECT_EQ(cap - batch,
              ReferenceChainsTestAccessor::durableAnchorCountForTest());
    EXPECT_TRUE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(upgraded));

    tracker->stop();
}

// A live evicted anchor has no fresh-admission path (its frontier entry is already ADMITTED) and
// no upgrade path (an unchanged durable root kind never upgrades), so the traversal callbacks'
// re-enlistment staging is its only route back into the rotation index. Non-root-attached entries
// and unchanged transient root kinds are not staged.
TEST_F(ReferenceChainsBfsTest, EvictedDurableAnchorIsReenlistedByTraversalReport) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const size_t cap = ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    const jlong kClass = -601;
    AnchorAcc::primeClassShapeForTest(kClass, false);
    const jlong target = 7001;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, target, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        target, kClass, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    // Cross the cap: `target` sits at the oldest position and is evicted.
    for (size_t i = 0; i <= cap; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            8000 + (jlong)i, -900, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    ASSERT_FALSE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(target));

    // The next traversal report of the holder's durable edge stages a re-enlist; the flush
    // indexes it.
    {
        AnchorScopedPass pass(tracker, frontier);
        reportRediscovery(pass, target);
        ASSERT_EQ(1u, AnchorAcc::journalCountForTest());
        pass.scope.flush();
    }
    EXPECT_TRUE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(target));
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        target));

    // Negative controls: a non-root-attached entry is not staged for re-enlist (the static edge
    // stages an at-risk push instead), and an unchanged transient root kind of a classified
    // non-container stages nothing at all.
    const jlong child = 7100, transient = 7101;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, child, 42, 1, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, transient, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    {
        AnchorScopedPass pass(tracker, frontier);
        jlong child_tag = child;
        jint child_ctl = pass.staticEdge(&child_tag);
        EXPECT_EQ(0, child_ctl & JVMTI_VISIT_ABORT);
        jlong transient_tag = transient;
        EXPECT_EQ(JVMTI_ITERATION_CONTINUE,
                  pass.root(JVMTI_HEAP_ROOT_STACK_LOCAL, kClass,
                            &transient_tag));
        pass.scope.flush();
    }
    EXPECT_FALSE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(child));
    EXPECT_FALSE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(transient));

    tracker->stop();
}

// Eviction requests a full static sweep lap: static-only holders are invisible to root
// enumeration, and the sweep is otherwise skipped while the loaded-class count is unchanged - an
// evicted static-only anchor would never be re-reported. Every eviction bumps the request
// generation, and the request survives a lap-completion overwrite - a lap in flight when the
// eviction lands does not revisit the classes it already passed, so only a later lap starting
// from class 0 serves the request. Eviction never touches the sweep cursor: a restart under
// sustained above-cap churn would reset a mid-lap cursor every few runs and starve later classes.
TEST_F(ReferenceChainsBfsTest, EvictionForcesStaticFieldSweepRerun) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const size_t cap = ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    for (size_t i = 0; i < cap; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            9000 + (jlong)i, -900, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    ASSERT_EQ(cap,
              ReferenceChainsTestAccessor::durableAnchorCountForTest());
    // Simulate a mid-lap state: the sweep memo latched and the cursor part-way into a lap.
    ReferenceChainsTestAccessor::setStaticFieldSweepMemoForTest(12345);
    ReferenceChainsTestAccessor::setStaticFieldSweepCursorForTest(456);
    // The cap-crossing admission evicts - and must record the resweep request WITHOUT resetting
    // the in-flight cursor: a restart here would make laps over large class lists never complete
    // under sustained churn.
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        9000 + (jlong)cap, -900, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    EXPECT_TRUE(
        ReferenceChainsTestAccessor::durableAnchorResweepUnservedForTest());
    EXPECT_EQ(456,
              ReferenceChainsTestAccessor::staticFieldSweepCursorForTest());
    // The lap in flight completing (memo overwritten) must NOT consume the request: this lap's
    // behind-cursor classes were traversed before the eviction.
    ReferenceChainsTestAccessor::setStaticFieldSweepMemoForTest(12345);
    EXPECT_TRUE(
        ReferenceChainsTestAccessor::durableAnchorResweepUnservedForTest());

    // A second eviction under the same conditions still records the request and still preserves
    // the cursor. Refill the durable share first: eviction drains it to
    // cap - DURABLE_ANCHOR_EVICT_BATCH, so without the refill the next admission would not cross
    // the cap and this phase would assert on a no-op.
    const u64 gen_after_first =
        ReferenceChainsTestAccessor::durableAnchorResweepGenForTest();
    ASSERT_LT(ReferenceChainsTestAccessor::durableAnchorCountForTest(), cap);
    for (size_t i = 0;
         ReferenceChainsTestAccessor::durableAnchorCountForTest() < cap;
         i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            20000 + (jlong)i, -901, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    ASSERT_EQ(cap,
              ReferenceChainsTestAccessor::durableAnchorCountForTest());
    ReferenceChainsTestAccessor::setStaticFieldSweepCursorForTest(789);
    // A tag outside the refill range (20000..21023) - a colliding tag would dedup to a no-op
    // instead of crossing the cap.
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        30000, -901, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    EXPECT_GT(ReferenceChainsTestAccessor::durableAnchorResweepGenForTest(),
              gen_after_first);
    EXPECT_TRUE(
        ReferenceChainsTestAccessor::durableAnchorResweepUnservedForTest());
    EXPECT_EQ(789,
              ReferenceChainsTestAccessor::staticFieldSweepCursorForTest());

    tracker->stop();
}

// End-to-end wiring: the heap-root callback's re-enlist branch. An evicted JNI_GLOBAL root is
// re-reported every root enumeration; the already-admitted rediscovery takes the upgrade-refused
// path (an unchanged durable root kind never upgrades) and must restore the victim's index entry.
TEST_F(ReferenceChainsBfsTest, HeapRootCallbackReenlistsEvictedDurableAnchor) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const size_t cap = ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    const jlong victim = 15001;
    // The eviction removes only the index entry; the victim's frontier entry survives.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, victim, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_JNI_GLOBAL));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        victim, -700, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
    for (size_t i = 0; i < cap - 1; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            16000 + (jlong)i, -900, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
    }
    const jlong filler = 16000 + (jlong)cap;
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        filler, -900, JVMTI_HEAP_REFERENCE_JNI_GLOBAL); // crosses the cap
    ASSERT_FALSE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(victim));

    // The next root enumeration re-reports the victim: already admitted, unchanged durable kind,
    // so the upgrade refuses and the re-enlist branch fires.
    AnchorScopedPass pass(tracker, frontier, 1000);
    jlong reported = victim;
    pass.root(JVMTI_HEAP_ROOT_JNI_GLOBAL, -700, &reported);
    // The callback only records the rediscovery; the caller's flush applies it.
    EXPECT_FALSE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(victim));
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::journalCountForTest());
    pass.scope.flush();
    EXPECT_TRUE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(victim));
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        victim));

    tracker->stop();
}

// A reparented confirmed container stays rotation-eligible after eviction: reparentToDurableRoot()
// re-parents it under a durable root (parent_tag != 0) while leaving its stale transient root_kind,
// so the pre-fix gate (parent_tag != 0) and the root-kind filter in addToStaticAnchorIndex() both
// rejected every re-enlistment attempt - and a JNI-global-only holder has no static-edge FIFO
// fallback, so its rotation eligibility was lost for good. isSelectableAnchor() is the admission
// contract (root-attached durable kind OR CONTAINER shape) and must gate the re-index.
TEST_F(ReferenceChainsBfsTest, ReparentedContainerReenlistsAfterEviction) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const size_t cap = ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    const jlong victim = 17001;
    // Reparented holder: parent_tag points at a root-attached durable root, root_kind is the
    // stale transient kind reparenting leaves behind. Shape reconciliation classifies it as a
    // container (that is what made it an anchor in the first place).
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, victim, 17999, 1, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    ReferenceChainsTestAccessor::primeClassShapeForTest(-800, true);
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        victim, -800, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
    for (size_t i = 0; i < cap - 1; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            18000 + (jlong)i, -900, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
    }
    const jlong filler = 18000 + (jlong)cap;
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        filler, -900, JVMTI_HEAP_REFERENCE_JNI_GLOBAL); // crosses the cap
    ASSERT_FALSE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(victim));

    // The next traversal report re-discovers the victim through the heap-root callback; the
    // re-enlist branch must restore it despite parent_tag != 0 and the stale root kind.
    AnchorScopedPass pass(tracker, frontier, 1000);
    jlong reported = victim;
    pass.root(JVMTI_HEAP_ROOT_JNI_GLOBAL, -800, &reported);
    // The callback only records the rediscovery; the caller's flush applies it.
    EXPECT_FALSE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(victim));
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::journalCountForTest());
    pass.scope.flush();
    EXPECT_TRUE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(victim));
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        victim));

    tracker->stop();
}

// End-to-end wiring: heapReferenceCallback's already-admitted root-edge branch. The static sweep's
// class -> field edge is the only traversal that re-reports a static-only holder, whose re-enlist
// must not depend on the root enumeration (which never reports static-field holders).
TEST_F(ReferenceChainsBfsTest, HeapReferenceCallbackReenlistsEvictedDurableAnchor) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const size_t cap = ReferenceChainsTestAccessor::kDurableAnchorIndexCap;
    const jlong victim = 17001;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, victim, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        victim, -700, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    for (size_t i = 0; i < cap - 1; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            18000 + (jlong)i, -900, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    const jlong filler = 18000 + (jlong)cap;
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        filler, -900, JVMTI_HEAP_REFERENCE_STATIC_FIELD); // crosses the cap
    ASSERT_FALSE(
        ReferenceChainsTestAccessor::anchorIndexContainsForTest(victim));

    // The sweep re-reports the victim's class -> field edge: root-like negative class referrer,
    // unchanged durable kind - upgrade refused, re-enlist fires.
    AnchorScopedPass pass(tracker, frontier, 1000);
    jlong reported = victim;
    pass.staticEdge(&reported);
    EXPECT_FALSE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(victim));
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::journalCountForTest());
    pass.scope.flush();
    EXPECT_TRUE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(victim));
    EXPECT_TRUE(ReferenceChainsTestAccessor::freshAnchorQueueContainsForTest(
        victim));

    tracker->stop();
}

// No-progress and low-yield compactions arm a backoff; reclaiming at least the threshold leaves it
// disarmed. Under the cap the backoff is neither consulted nor changed.
TEST_F(ReferenceChainsBfsTest, LocalRootAnchorCompactBackoffSkipsLowYieldCompactions) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    EXPECT_EQ(0, ReferenceChainsTestAccessor::localCompactBackoffForTest());

    const size_t cap = ReferenceChainsTestAccessor::kLocalAnchorIndexCap;
    const int backoff = ReferenceChainsTestAccessor::kLocalCompactBackoff;
    ASSERT_GT(backoff, 1);
    const jlong kContainer = -451, kLater = -452;
    ReferenceChainsTestAccessor::primeClassShapeForTest(kContainer, true);

    const jlong local_base = 1000;
    for (size_t i = 0; i < cap; i++) {
        jlong tag = local_base + (jlong)i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STACK_LOCAL));
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(tag, kContainer);
    }
    ASSERT_EQ(cap, ReferenceChainsTestAccessor::localAnchorCountForTest());

    // Parked containers carry no frontier entry: they are only checked for admission.
    jlong next_parked = local_base + (jlong)cap + 10000;

    // No-progress compaction arms the backoff; the cap holds.
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(next_parked++, kContainer);
    ReferenceChainsTestAccessor::resolvePendingLocalAnchorsForTest();
    EXPECT_EQ(cap, ReferenceChainsTestAccessor::localAnchorCountForTest());
    EXPECT_EQ(cap, ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    EXPECT_EQ(backoff, ReferenceChainsTestAccessor::localCompactBackoffForTest());

    // A skipped at-cap attempt decrements once per resolve, however many containers were parked.
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(next_parked++, kContainer);
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(next_parked++, kContainer);
    ReferenceChainsTestAccessor::resolvePendingLocalAnchorsForTest();
    EXPECT_EQ(cap, ReferenceChainsTestAccessor::localAnchorCountForTest());
    EXPECT_EQ(cap, ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    EXPECT_EQ(backoff - 1, ReferenceChainsTestAccessor::localCompactBackoffForTest());

    // Under the cap the backoff is untouched: free one local slot via a durable-root upgrade, then
    // admit a holder that becomes a confirmed container while parked.
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        local_base, kContainer, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ASSERT_EQ(cap - 1, ReferenceChainsTestAccessor::localAnchorCountForTest());
    const jlong later = next_parked++;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, later, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(later, kLater);
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());
    ReferenceChainsTestAccessor::primeClassShapeForTest(kLater, true);
    ReferenceChainsTestAccessor::resolvePendingLocalAnchorsForTest();
    EXPECT_EQ(cap, ReferenceChainsTestAccessor::localAnchorCountForTest());
    const size_t index_size = cap + 1; // the upgraded durable entry stays indexed
    EXPECT_EQ(index_size, ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    EXPECT_EQ(backoff - 1, ReferenceChainsTestAccessor::localCompactBackoffForTest());

    // A low-yield compaction must re-arm the backoff after reclaiming fewer than the threshold.
    const size_t dead = ReferenceChainsTestAccessor::kLocalCompactMinReclaim - 1;
    ASSERT_GT(dead, 0u);
    for (size_t i = 1; i <= dead; i++) {
        frontier->clear(local_base + (jlong)i);
    }
    for (int k = backoff - 1; k > 0; k--) {
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(next_parked++, kContainer);
        ReferenceChainsTestAccessor::resolvePendingLocalAnchorsForTest();
        EXPECT_EQ(cap, ReferenceChainsTestAccessor::localAnchorCountForTest());
        EXPECT_EQ(index_size, ReferenceChainsTestAccessor::anchorIndexSizeForTest());
        EXPECT_EQ(k - 1, ReferenceChainsTestAccessor::localCompactBackoffForTest());
    }

    // Backoff exhausted: the next at-cap resolve reclaims the small dead share and admits the
    // parked container, then re-arms the backoff for that low-yield batch.
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(next_parked++, kContainer);
    ReferenceChainsTestAccessor::resolvePendingLocalAnchorsForTest();
    EXPECT_EQ(cap - dead + 1, ReferenceChainsTestAccessor::localAnchorCountForTest());
    EXPECT_EQ(index_size - dead + 1, ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    EXPECT_EQ(backoff, ReferenceChainsTestAccessor::localCompactBackoffForTest());
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());

    tracker->stop();
}

// A full pending buffer gives confirmed containers (met at the local cap) priority over entries not
// yet confirmed as containers: the oldest such entry is evicted through a forward-only cursor, dedup
// stays exact, and once only confirmed containers are parked a further container is dropped (to be
// re-reported by the next root enumeration).
TEST_F(ReferenceChainsBfsTest, LocalRootAnchorPendingBufferEvictsForConfirmedContainer) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const size_t cap = ReferenceChainsTestAccessor::kLocalAnchorIndexCap;
    const size_t pending_cap = ReferenceChainsTestAccessor::kPendingLocalAnchorCap;
    ASSERT_GT(pending_cap, 8u);
    const jlong kContainer = -601, kUnknown = -602;
    ReferenceChainsTestAccessor::primeClassShapeForTest(kContainer, true);

    // Fill the local cap so confirmed containers park instead of being indexed directly.
    for (size_t i = 0; i < cap; i++) {
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(10000 + (jlong)i, kContainer);
    }
    ASSERT_EQ(cap, ReferenceChainsTestAccessor::localAnchorCountForTest());

    // Fill the pending buffer with unclassified holders.
    const jlong unk_base = 20000;
    for (size_t i = 0; i < pending_cap; i++) {
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(unk_base + (jlong)i, kUnknown);
    }
    ASSERT_EQ(pending_cap, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());
    ASSERT_EQ(0u, ReferenceChainsTestAccessor::pendingLocalEvictCursorForTest());

    // The first container evicts the oldest unclassified entry, in place.
    const jlong c_base = 30000;
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(c_base, kContainer);
    EXPECT_EQ(pending_cap, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());
    EXPECT_TRUE(ReferenceChainsTestAccessor::pendingLocalAnchorContainsForTest(c_base));
    EXPECT_EQ(c_base, ReferenceChainsTestAccessor::pendingLocalAnchorTagForTest(0));
    EXPECT_FALSE(ReferenceChainsTestAccessor::pendingLocalAnchorContainsForTest(unk_base));
    EXPECT_TRUE(ReferenceChainsTestAccessor::pendingLocalAnchorContainsForTest(unk_base + 1));
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::pendingLocalEvictCursorForTest());

    // The second evicts the next-oldest; the parked container below the cursor is kept.
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(c_base + 1, kContainer);
    EXPECT_EQ(pending_cap, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());
    EXPECT_EQ(c_base, ReferenceChainsTestAccessor::pendingLocalAnchorTagForTest(0));
    EXPECT_EQ(c_base + 1, ReferenceChainsTestAccessor::pendingLocalAnchorTagForTest(1));
    EXPECT_FALSE(ReferenceChainsTestAccessor::pendingLocalAnchorContainsForTest(unk_base + 1));
    EXPECT_EQ(2u, ReferenceChainsTestAccessor::pendingLocalEvictCursorForTest());

    // Dedup: re-reporting a parked container or a parked unclassified holder changes nothing.
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(c_base, kContainer);
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(unk_base + 5, kUnknown);
    EXPECT_EQ(pending_cap, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());
    EXPECT_EQ(c_base, ReferenceChainsTestAccessor::pendingLocalAnchorTagForTest(0));
    EXPECT_EQ(c_base + 1, ReferenceChainsTestAccessor::pendingLocalAnchorTagForTest(1));
    EXPECT_EQ(unk_base + 2, ReferenceChainsTestAccessor::pendingLocalAnchorTagForTest(2));
    EXPECT_TRUE(ReferenceChainsTestAccessor::pendingLocalAnchorContainsForTest(unk_base + 2));
    EXPECT_EQ(2u, ReferenceChainsTestAccessor::pendingLocalEvictCursorForTest());

    // A new unclassified holder at a full buffer is dropped (no eviction).
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(40000, kUnknown);
    EXPECT_FALSE(ReferenceChainsTestAccessor::pendingLocalAnchorContainsForTest(40000));
    EXPECT_EQ(2u, ReferenceChainsTestAccessor::pendingLocalEvictCursorForTest());

    // Evict every remaining unclassified entry.
    for (size_t i = 2; i < pending_cap; i++) {
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(c_base + (jlong)i, kContainer);
    }
    EXPECT_EQ(pending_cap, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());
    EXPECT_EQ(pending_cap, ReferenceChainsTestAccessor::pendingLocalEvictCursorForTest());
    for (size_t i = 0; i < pending_cap; i++) {
        EXPECT_EQ(c_base + (jlong)i, ReferenceChainsTestAccessor::pendingLocalAnchorTagForTest(i));
        EXPECT_FALSE(
            ReferenceChainsTestAccessor::pendingLocalAnchorContainsForTest(unk_base + (jlong)i));
    }

    // Only confirmed containers are parked: a further container is dropped.
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(50000, kContainer);
    EXPECT_FALSE(ReferenceChainsTestAccessor::pendingLocalAnchorContainsForTest(50000));
    EXPECT_EQ(pending_cap, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());

    // Resolve empties the buffer and rewinds the cursor.
    ReferenceChainsTestAccessor::resolvePendingLocalAnchorsForTest();
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::pendingLocalEvictCursorForTest());

    tracker->stop();
}

// The per-pass classification request (the pure first step of reconcileAnchorClassShapes()) holds
// exactly ANCHOR_SHAPE_RECONCILE_BUDGET distinct class tags, in pending-buffer order; holders whose
// classes did not make the batch stay unclassified and are dropped by the resolve step.
TEST_F(ReferenceChainsBfsTest, AnchorShapeReconcileBudgetCapsRequestedClasses) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const int budget = ReferenceChainsTestAccessor::kAnchorShapeReconcileBudget;
    const int extra = 10;
    ASSERT_GT(ReferenceChainsTestAccessor::kPendingLocalAnchorCap, (size_t)(budget + extra + 1));
    ASSERT_GT(ReferenceChainsTestAccessor::kLocalAnchorIndexCap, (size_t)(budget + 1));

    // Holder 61000 shares the first holder's class: the request must list it once.
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(60000, -7000);
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(61000, -7000);
    for (int i = 1; i < budget + extra; i++) {
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(60000 + i, -(jlong)(7000 + i));
    }
    ASSERT_EQ((size_t)(budget + extra + 1),
              ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());

    std::vector<jlong> req = ReferenceChainsTestAccessor::unclassifiedAnchorClassTagsForTest();
    ASSERT_EQ((size_t)budget, req.size());
    for (int i = 0; i < budget; i++) {
        EXPECT_EQ(-(jlong)(7000 + i), req[i]);
    }

    // Classify the requested batch as containers; the remainder stays unclassified and is dropped.
    for (jlong class_tag : req) {
        ReferenceChainsTestAccessor::primeClassShapeForTest(class_tag, true);
    }
    ReferenceChainsTestAccessor::resolvePendingLocalAnchorsForTest();
    EXPECT_EQ((size_t)(budget + 1), ReferenceChainsTestAccessor::localAnchorCountForTest());
    EXPECT_EQ((size_t)(budget + 1), ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());
    EXPECT_TRUE(ReferenceChainsTestAccessor::unclassifiedAnchorClassTagsForTest().empty());

    tracker->stop();
}

// Pending holders' classes are requested before indexed anchors' classes (the pending ones are
// dropped if left unclassified; indexed anchors just wait), and the index scan stops once the
// budget is exhausted.
TEST_F(ReferenceChainsBfsTest, AnchorShapeReconcilePrefersPendingHolders) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    const int budget = ReferenceChainsTestAccessor::kAnchorShapeReconcileBudget;
    const int fresh_pending = 4;
    ASSERT_GT(ReferenceChainsTestAccessor::kPendingLocalAnchorCap, (size_t)(budget + fresh_pending));
    ASSERT_GT(ReferenceChainsTestAccessor::kLocalAnchorIndexCap, (size_t)(budget + 1));
    // Class-tag ranges below must stay disjoint.
    ASSERT_LT(budget + 20, 500);

    // Phase 1: durable anchors with unclassified classes, then a full budget of pending classes.
    const int durable_first = 20;
    for (int i = 0; i < durable_first; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            80000 + i, -(jlong)(9000 + i), JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    for (int i = 0; i < budget; i++) {
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(81000 + i, -(jlong)(9500 + i));
    }
    std::vector<jlong> req = ReferenceChainsTestAccessor::unclassifiedAnchorClassTagsForTest();
    ASSERT_EQ((size_t)budget, req.size());
    for (int i = 0; i < budget; i++) {
        EXPECT_EQ(-(jlong)(9500 + i), req[i]);
    }
    for (int i = 0; i < durable_first; i++) {
        EXPECT_EQ(std::find(req.begin(), req.end(), -(jlong)(9000 + i)), req.end())
            << "durable class requested ahead of pending classes";
    }

    // Phase 2: nothing classified, so the resolve drops every pending holder. A few new pending
    // classes come first, then durable classes fill the rest of the budget in index order.
    ReferenceChainsTestAccessor::resolvePendingLocalAnchorsForTest();
    ASSERT_EQ(0u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());
    for (int i = 0; i < fresh_pending; i++) {
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(82000 + i, -(jlong)(9800 + i));
    }
    for (int i = durable_first; i < budget + durable_first; i++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            80000 + i, -(jlong)(9000 + i), JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    }
    req = ReferenceChainsTestAccessor::unclassifiedAnchorClassTagsForTest();
    ASSERT_EQ((size_t)budget, req.size());
    for (int i = 0; i < fresh_pending; i++) {
        EXPECT_EQ(-(jlong)(9800 + i), req[i]);
    }
    for (int j = 0; j < budget - fresh_pending; j++) {
        EXPECT_EQ(-(jlong)(9000 + j), req[fresh_pending + j]);
    }

    tracker->stop();
}

// Under a stable anchor population above the durable cap, every pass re-enlists a wave of evicted
// anchors far larger than one collect's budget. The fresh queue is the fairness mechanism: it is a
// cross-pass FIFO (unserved entries keep their position), so the oldest re-enlisted anchors are
// served first and coverage rotates through the population. A force-drained window instead
// re-selected the same wave tail every pass and starved every other holder (8968 of 9000 got zero
// selections in 20 passes).
TEST_F(ReferenceChainsBfsTest, ReenlistedAnchorsGetFifoRotationTurns) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const int kHolders = 9000;
    for (int t = 1; t <= kHolders; t++) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, t, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_JNI_GLOBAL));
    }
    for (int t = 1; t <= kHolders; t++) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            t, -900, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
    }
    // FIFO service: the first collect serves the queue's oldest 32 entries, and a second collect
    // with no enumeration in between serves the NEXT 32 - unserved entries keep their position.
    std::vector<jlong> queue =
        ReferenceChainsTestAccessor::freshQueueTagsForTest();
    ASSERT_GE(queue.size(), 64u);
    // The reserved split serves 16 fresh (the queue's oldest) + 16 fair-tier per collect.
    std::vector<jlong> s1 =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(32);
    ASSERT_EQ(32u, s1.size());
    for (size_t i = 0; i < 16; i++) {
        EXPECT_EQ(queue[i], s1[i]);
    }
    std::vector<jlong> s2 =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(32);
    ASSERT_EQ(32u, s2.size());
    for (size_t i = 0; i < 16; i++) {
        EXPECT_EQ(queue[16 + i], s2[i]);
    }

    // Churn coverage: repeated enumerate+collect passes must spread selections across the
    // population instead of re-selecting one region (the pre-fix behavior selected the same 32
    // holders in every pass - 8968 of 9000 got zero selections). The 32-per-collect budget bounds
    // coverage at 32 holders per pass, so full population coverage needs ~282 passes under this
    // churn; 60 passes serve ~1984 selections and must reach well past the single fixed region.
    std::unordered_set<jlong> distinct(s1.begin(), s1.end());
    distinct.insert(s2.begin(), s2.end());
    for (int pass = 0; pass < 60; pass++) {
        for (int t = 1; t <= kHolders; t++) {
            if (!ReferenceChainsTestAccessor::anchorIndexContainsForTest(t)) {
                ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
                    t, -900, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
            }
        }
        std::vector<jlong> selected =
            ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(32);
        distinct.insert(selected.begin(), selected.end());
    }
    EXPECT_GT(distinct.size(), 400u);

    tracker->stop();
}

// A collected local container must free its anchor slot at the next walk: its frontier record
// stays selectable (EXPANDED - GC callbacks do not clear it), so compaction alone keeps the slot
// occupied and rejects replacement live containers until a search restart clears the frontier.
// The walk's GetObjectsWithTags() resolution is the liveness signal: absent tags are reclaimed
// immediately, and the freed slots admit new containers without any search reset.
TEST_F(ReferenceChainsBfsTest, WalkReclaimsCollectedLocalAnchors) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));

    ReferenceChainsTestAccessor::primeClassShapeForTest(-700, true);
    const size_t cap = ReferenceChainsTestAccessor::kLocalAnchorIndexCap;
    for (size_t i = 0; i < cap; i++) {
        jlong tag = 100 + (jlong)i;
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            tracker->frontierTable(), tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STACK_LOCAL));
        ReferenceChainsTestAccessor::noteLocalRootHolderForTest(tag, -700);
    }
    ASSERT_EQ(cap,
              ReferenceChainsTestAccessor::anchorIndexSizeForTest());

    // The first collect selects the fresh queue's head (the earliest-noted containers); mark them
    // collected and walk them - the mock GetObjectsWithTags skips dead tags.
    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(32);
    ASSERT_EQ(32u, selected.size());
    for (jlong tag : selected) {
        dead_tags.insert(tag);
    }
    int edges = 0;
    ReferenceChainsTestAccessor::walkStaticFieldAnchorsForTest(
        &mock_jvmti, &mock_jni, selected, 1000, &edges);
    for (jlong tag : selected) {
        EXPECT_FALSE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(tag));
    }

    // The reclaimed slots admit a replacement live container directly - no frontier->clear(), no
    // search restart, no pending-buffer detour.
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(5000, -700);
    EXPECT_TRUE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(5000));

    tracker->stop();
}

// ---------------------------------------------------------------------------------------------
// Anchor observation journal: callbacks record, the traversal caller replays at its return
// boundary. The tests below play the caller (a bound scope + flush) around the real callbacks.
// ---------------------------------------------------------------------------------------------

// Every effect kind a callback can produce stays out of the anchor index, FIFO and share maps until
// the caller flushes; the frontier-side transition (admission, root upgrade) still happens in the
// callback.
TEST_F(ReferenceChainsBfsTest, AnchorCallbacksDeferIndexMutationToCaller) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    const jlong kContainer = -3101;
    AnchorAcc::primeClassShapeForTest(kContainer, true);
    // The static edge driver reports class tag 0, so the chain-attached holder's rediscovery
    // eligibility rides on class 0's shape.
    AnchorAcc::primeClassShapeForTest(0, true);
    const jlong rediscovered = 20001; // root-attached JNI global, unindexed: REENLIST_ELIGIBLE
    const jlong upgraded = 20002;     // root-attached stack local, upgraded: DURABLE_ADD
    const jlong holder = 20003;       // chain-attached container, static edge: REENLIST + AT_RISK
    insertAnchorEntry(frontier, rediscovered, 0, JVMTI_HEAP_REFERENCE_JNI_GLOBAL, kContainer);
    insertAnchorEntry(frontier, upgraded, 0, JVMTI_HEAP_REFERENCE_STACK_LOCAL, kContainer);
    insertAnchorEntry(frontier, holder, rediscovered, 0, kContainer);

    AnchorScopedPass pass(tracker, frontier);
    jlong t_rediscovered = rediscovered, t_upgraded = upgraded, t_holder = holder;
    EXPECT_EQ(JVMTI_ITERATION_CONTINUE,
              pass.root(JVMTI_HEAP_ROOT_JNI_GLOBAL, kContainer, &t_rediscovered));
    EXPECT_EQ(JVMTI_ITERATION_CONTINUE,
              pass.root(JVMTI_HEAP_ROOT_JNI_GLOBAL, kContainer, &t_upgraded));
    EXPECT_EQ(JVMTI_VISIT_OBJECTS, pass.staticEdge(&t_holder));
    const jlong local = reportFreshLocal(pass, kContainer);
    ASSERT_GT(local, 0);

    // One record per reporting callback; none of the index state moved yet.
    EXPECT_EQ(4u, AnchorAcc::journalCountForTest());
    EXPECT_EQ(0u, AnchorAcc::anchorIndexSizeForTest());
    EXPECT_EQ(0u, AnchorAcc::anchorOwnClassTagsSizeForTest());
    EXPECT_EQ(0u, AnchorAcc::localAnchorCountForTest());
    EXPECT_EQ(0u, AnchorAcc::pendingLocalAnchorCountForTest());
    EXPECT_EQ(0u, AnchorAcc::freshAnchorQueueSizeForTest());
    EXPECT_EQ(0u, AnchorAcc::staticAnchorFifoSizeForTest());
    EXPECT_FALSE(AnchorAcc::durableAnchorResweepUnservedForTest());
    // The frontier transitions are not deferred: the root upgrade and the local admission landed.
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(upgraded, &entry));
    EXPECT_EQ((u8)JVMTI_HEAP_REFERENCE_JNI_GLOBAL, entry.root_kind);
    ASSERT_TRUE(frontier->lookup(local, &entry));
    EXPECT_EQ((u8)JVMTI_HEAP_REFERENCE_STACK_LOCAL, entry.root_kind);

    pass.scope.flush();
    EXPECT_EQ(0u, AnchorAcc::journalCountForTest());
    for (jlong tag : {rediscovered, upgraded, holder, local}) {
        EXPECT_TRUE(AnchorAcc::anchorIndexContainsForTest(tag)) << tag;
    }
    EXPECT_EQ(4u, AnchorAcc::anchorIndexSizeForTest());
    EXPECT_EQ(1u, AnchorAcc::localAnchorCountForTest());
    EXPECT_EQ(3u, AnchorAcc::durableAnchorCountForTest());
    EXPECT_TRUE(AnchorAcc::staticAnchorFifoContainsForTest(holder));
    EXPECT_EQ(1u, AnchorAcc::staticAnchorFifoSizeForTest());

    // A second flush of the now-empty prefix changes nothing.
    pass.scope.flush();
    EXPECT_EQ(4u, AnchorAcc::anchorIndexSizeForTest());
    EXPECT_EQ(1u, AnchorAcc::staticAnchorFifoSizeForTest());
    EXPECT_EQ(4u, AnchorAcc::freshAnchorQueueSizeForTest());

    tracker->stop();
}

#include "referenceChainsAnchorJournalTests.inc"

// A rejected non-static report (local root) leaves the static scan alone: no retry request.
TEST_F(ReferenceChainsBfsTest, AnchorOverflowOnLocalReportRequestsNoStaticRetry) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const u64 gen = AnchorAcc::durableAnchorResweepGenForTest();

    // Unbounded LOCAL staging: this test exercises the journal's own capacity mechanics, while
    // production bounds staging to what replay absorbs (localStagingAbsorbable()).
    ReferenceChainTracker::instance()->setLocalStagingBudgetOverrideForTest(0xFFFFFFFFu);
    AnchorScopedPass pass(tracker, frontier);
    fillJournalWithUnknownLocals(pass);
    jlong rejected = 0;
    EXPECT_EQ(JVMTI_ITERATION_ABORT,
              pass.root(JVMTI_HEAP_ROOT_STACK_LOCAL, -3999, &rejected));
    EXPECT_EQ(0, rejected);
    EXPECT_TRUE(pass.ctx.anchor_observation_overflow);
    pass.scope.flush();
    EXPECT_EQ(gen, AnchorAcc::durableAnchorResweepGenForTest());
    EXPECT_FALSE(AnchorAcc::durableAnchorResweepUnservedForTest());
    ReferenceChainTracker::instance()->setLocalStagingBudgetOverrideForTest(0);

    tracker->stop();
}

// A report that reserves a slot but produces no effect cancels the reservation: no slot is
// consumed (however many such reports arrive), and the slot stays usable by the next real record,
// including the very last one of the journal.
TEST_F(ReferenceChainsBfsTest, AnchorJournalCancelledReservationConsumesNoSlot) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    constexpr size_t kCapacity = AnchorObservationBuffer::CAPACITY;
    const jlong kNonContainer = -3102;
    AnchorAcc::primeClassShapeForTest(kNonContainer, false);
    // Chain-attached non-container: a JNI-global rediscovery reserves, finds no eligible effect
    // (non-container, not root-attached) and cancels.
    const jlong parent = 20001, ineligible = 20002;
    insertAnchorEntry(frontier, parent, 0, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
    insertAnchorEntry(frontier, ineligible, parent, 0, kNonContainer);
    const jlong eligible_first = 30000;
    insertRootAttachedDurableEntries(frontier, eligible_first, kCapacity);

    AnchorScopedPass pass(tracker, frontier);
    for (size_t i = 0; i < kCapacity - 1; i++) {
        reportRediscovery(pass, eligible_first + (jlong)i);
    }
    ASSERT_EQ(kCapacity - 1, (size_t)AnchorAcc::journalCountForTest());
    // More cancelled reservations than the journal has slots left: still no overflow.
    for (size_t i = 0; i < 8; i++) {
        jlong tag = ineligible;
        EXPECT_EQ(JVMTI_ITERATION_CONTINUE,
                  pass.root(JVMTI_HEAP_ROOT_JNI_GLOBAL, kNonContainer, &tag));
    }
    EXPECT_FALSE(pass.ctx.anchor_observation_overflow);
    EXPECT_FALSE(pass.scope.observeReturn());
    EXPECT_EQ(kCapacity - 1, (size_t)AnchorAcc::journalCountForTest());
    // The last slot is still free for a real record.
    reportRediscovery(pass, eligible_first + (jlong)(kCapacity - 1));
    EXPECT_EQ(kCapacity, (size_t)AnchorAcc::journalCountForTest());
    EXPECT_FALSE(pass.ctx.anchor_observation_overflow);
    pass.scope.flush();
    // The negative control: the non-container was never recorded, so it is never indexed.
    EXPECT_FALSE(AnchorAcc::anchorIndexContainsForTest(ineligible));

    tracker->stop();
}

// One callback can produce two effects (re-enlist of a reparented container plus an at-risk
// witness) in a single record: one slot, both effects applied.
TEST_F(ReferenceChainsBfsTest, AnchorJournalRecordCarriesReenlistAndAtRiskTogether) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    // The static edge driver reports class tag 0: the reparented holder is eligible through it.
    AnchorAcc::primeClassShapeForTest(0, true);
    const jlong parent = 20001, holder = 20002;
    insertAnchorEntry(frontier, parent, 0, JVMTI_HEAP_REFERENCE_STACK_LOCAL);
    insertAnchorEntry(frontier, holder, parent, 0);

    AnchorScopedPass pass(tracker, frontier);
    jlong tag = holder;
    EXPECT_EQ(JVMTI_VISIT_OBJECTS, pass.staticEdge(&tag));
    EXPECT_EQ(1u, AnchorAcc::journalCountForTest());
    EXPECT_FALSE(AnchorAcc::anchorIndexContainsForTest(holder));
    EXPECT_FALSE(AnchorAcc::staticAnchorFifoContainsForTest(holder));
    pass.scope.flush();
    EXPECT_TRUE(AnchorAcc::anchorIndexContainsForTest(holder));
    EXPECT_TRUE(AnchorAcc::freshAnchorQueueContainsForTest(holder));
    EXPECT_TRUE(AnchorAcc::staticAnchorFifoContainsForTest(holder));
    // The holder stays chain-attached: recording never re-attributes the entry.
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(holder, &entry));
    EXPECT_EQ(parent, entry.parent_tag);

    tracker->stop();
}

// Durable, then local, report of the same holder: the tag stays in the durable share (the local
// replay sees it already indexed) and is indexed once.
TEST_F(ReferenceChainsBfsTest, AnchorDurableThenLocalReportKeepsDurableShare) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong kContainer = -3101;
    AnchorAcc::primeClassShapeForTest(kContainer, true);
    const jlong holder = 20001;
    insertAnchorEntry(frontier, holder, 0, JVMTI_HEAP_REFERENCE_JNI_GLOBAL, kContainer);

    AnchorScopedPass pass(tracker, frontier);
    reportRediscovery(pass, holder, kContainer);
    jlong again = holder;
    // A stack-local report of an already-durable holder: no upgrade, a LOCAL record.
    ASSERT_EQ(JVMTI_ITERATION_CONTINUE,
              pass.root(JVMTI_HEAP_ROOT_STACK_LOCAL, kContainer, &again));
    EXPECT_EQ(2u, AnchorAcc::journalCountForTest());
    pass.scope.flush();

    EXPECT_EQ(1u, AnchorAcc::anchorIndexSizeForTest());
    EXPECT_EQ(0u, AnchorAcc::localAnchorCountForTest());
    EXPECT_EQ(1u, AnchorAcc::durableAnchorCountForTest());
    EXPECT_EQ(1u, AnchorAcc::freshAnchorQueueSizeForTest());

    tracker->stop();
}

// A deferred durable upgrade of a local holder frees its local slot at replay: the local share,
// full before, accepts the next local holder.
TEST_F(ReferenceChainsBfsTest, AnchorPromotionAtReplayFreesLocalSlot) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong kContainer = -3101;
    AnchorAcc::primeClassShapeForTest(kContainer, true);
    const size_t local_cap = AnchorAcc::kLocalAnchorIndexCap;
    const jlong promoted = 20001;
    insertAnchorEntry(frontier, promoted, 0, JVMTI_HEAP_REFERENCE_STACK_LOCAL, kContainer);
    AnchorAcc::noteLocalRootHolderForTest(promoted, kContainer);
    for (size_t i = 1; i < local_cap; i++) {
        AnchorAcc::noteLocalRootHolderForTest(30000 + (jlong)i, kContainer);
    }
    ASSERT_EQ(local_cap, AnchorAcc::localAnchorCountForTest());

    AnchorScopedPass pass(tracker, frontier);
    jlong tag = promoted;
    ASSERT_EQ(JVMTI_ITERATION_CONTINUE,
              pass.root(JVMTI_HEAP_ROOT_JNI_GLOBAL, kContainer, &tag));
    EXPECT_EQ(local_cap, AnchorAcc::localAnchorCountForTest()); // deferred: slot still held
    pass.scope.flush();
    EXPECT_EQ(local_cap - 1, AnchorAcc::localAnchorCountForTest());
    EXPECT_EQ(1u, AnchorAcc::durableAnchorCountForTest());
    EXPECT_TRUE(AnchorAcc::anchorIndexContainsForTest(promoted));

    // The freed slot admits a new local holder.
    const jlong fresh = reportFreshLocal(pass, kContainer);
    pass.scope.flush();
    EXPECT_EQ(local_cap, AnchorAcc::localAnchorCountForTest());
    EXPECT_TRUE(AnchorAcc::anchorIndexContainsForTest(fresh));

    tracker->stop();
}

// The recorded observation is a callback-time snapshot: later evidence changes before the flush
// (a demotion under a chain, a reparent under a durable root) neither undo the anchor effect nor
// make it re-validate against the final frontier state.
TEST_F(ReferenceChainsBfsTest, AnchorObservationIsCallbackTimeSnapshotAcrossDemotion) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong kContainer = -3101;
    AnchorAcc::primeClassShapeForTest(kContainer, true);
    const jlong durable = 20001, parent = 20002, local_parent = 20003;
    insertAnchorEntry(frontier, durable, 0, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
    insertAnchorEntry(frontier, parent, 0, JVMTI_HEAP_REFERENCE_STACK_LOCAL);
    insertAnchorEntry(frontier, local_parent, 0, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);

    AnchorScopedPass pass(tracker, frontier);
    // (1) A durable report of a holder whose class is not a container: eligible at callback time
    // only because it is root-attached.
    reportRediscovery(pass, durable, /*class_tag=*/-3102);
    // (2) A local report whose holder is later reparented under a durable root.
    const jlong local = reportFreshLocal(pass, kContainer);
    ASSERT_GT(local, 0);
    // Later callbacks of the same traversal: the durable holder is demoted under a chain, the local
    // holder is moved under a durable root.
    ASSERT_TRUE(frontier->improveChain(durable, parent, 0, 1, 0));
    ASSERT_TRUE(frontier->improveChain(local, local_parent, 0, 1, 0));
    FrontierEntry entry{};
    ASSERT_TRUE(frontier->lookup(durable, &entry));
    ASSERT_EQ(parent, entry.parent_tag);

    pass.scope.flush();
    // Both anchors are indexed from their callback-time evidence although the final frontier shape
    // no longer qualifies the durable holder (non-container, chain-attached).
    EXPECT_TRUE(AnchorAcc::anchorIndexContainsForTest(durable));
    EXPECT_TRUE(AnchorAcc::anchorIndexContainsForTest(local));
    EXPECT_EQ(1u, AnchorAcc::localAnchorCountForTest());
    ASSERT_TRUE(frontier->lookup(durable, &entry));
    EXPECT_EQ(parent, entry.parent_tag); // the demotion itself is not undone

    tracker->stop();
}

// Class-tag snapshot: a re-enlist is indexed under the CALLBACK's class tag (it decided
// eligibility), while a deferred root upgrade is indexed under the entry's stored class tag.
// Selectability of a chain-attached holder rides on that indexed class, so selection reads it back.
TEST_F(ReferenceChainsBfsTest, AnchorObservationClassTagFollowsCallbackSnapshot) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong kContainer = -3101, kOther = -3102, kUnclassified = -3103;
    AnchorAcc::primeClassShapeForTest(kContainer, true);
    AnchorAcc::primeClassShapeForTest(kOther, false);
    const jlong root = 20001;
    insertAnchorEntry(frontier, root, 0, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
    // Re-enlist: stored class is non-container, the callback reports the container class.
    const jlong reenlisted = 20002;
    insertAnchorEntry(frontier, reenlisted, root, 0, kOther);
    // Upgrade: stored class is the container, the callback reports an unclassified class.
    const jlong upgraded = 20003;
    insertAnchorEntry(frontier, upgraded, 0, JVMTI_HEAP_REFERENCE_STACK_LOCAL, kContainer);

    AnchorScopedPass pass(tracker, frontier);
    jlong t1 = reenlisted, t2 = upgraded;
    ASSERT_EQ(JVMTI_ITERATION_CONTINUE,
              pass.root(JVMTI_HEAP_ROOT_JNI_GLOBAL, kContainer, &t1));
    ASSERT_EQ(JVMTI_ITERATION_CONTINUE,
              pass.root(JVMTI_HEAP_ROOT_JNI_GLOBAL, kUnclassified, &t2));
    ASSERT_EQ(2u, AnchorAcc::journalCountForTest());
    // Before the flush the upgraded holder is demoted under the root: it is then selectable only
    // through the class it was indexed under.
    ASSERT_TRUE(frontier->improveChain(upgraded, root, 0, 1, 0));
    pass.scope.flush();
    ASSERT_TRUE(AnchorAcc::anchorIndexContainsForTest(reenlisted));
    ASSERT_TRUE(AnchorAcc::anchorIndexContainsForTest(upgraded));

    std::vector<jlong> selected = AnchorAcc::collectStaticFieldAnchorsForRotationForTest(8);
    EXPECT_NE(std::find(selected.begin(), selected.end(), reenlisted), selected.end())
        << "re-enlist must be indexed under the callback's class tag";
    EXPECT_NE(std::find(selected.begin(), selected.end(), upgraded), selected.end())
        << "upgrade must be indexed under the entry's stored class tag";

    tracker->stop();
}

// Replayed local reports honor the classification and capacity contracts end to end: a full local
// share parks further confirmed containers in the pending buffer, where they displace the oldest
// unclassified entry; unclassified reports beyond the pending cap are dropped.
TEST_F(ReferenceChainsBfsTest, AnchorReplayedLocalsHonorPendingCapAndConfirmedPriority) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong kContainer = -3101, kUnknown = -3104;
    AnchorAcc::primeClassShapeForTest(kContainer, true);
    const size_t local_cap = AnchorAcc::kLocalAnchorIndexCap;
    const size_t pending_cap = AnchorAcc::kPendingLocalAnchorCap;

    // This test exercises replay's pending-cap and displacement mechanics, so staging is unbounded.
    // Set the override before constructing the scope, which snapshots the production budget.
    ReferenceChainTracker::instance()->setLocalStagingBudgetOverrideForTest(0xFFFFFFFFu);
    AnchorScopedPass pass(tracker, frontier);
    for (size_t i = 0; i < local_cap; i++) {
        ASSERT_GT(reportFreshLocal(pass, kContainer), 0);
    }
    std::vector<jlong> unknown;
    for (size_t i = 0; i < pending_cap; i++) {
        unknown.push_back(reportFreshLocal(pass, kUnknown));
        ASSERT_GT(unknown.back(), 0);
    }
    const jlong confirmed = reportFreshLocal(pass, kContainer);
    const jlong dropped = reportFreshLocal(pass, kUnknown);
    ASSERT_GT(confirmed, 0);
    ASSERT_GT(dropped, 0);
    ReferenceChainTracker::instance()->setLocalStagingBudgetOverrideForTest(0);
    EXPECT_EQ(0u, AnchorAcc::localAnchorCountForTest()); // nothing applied before the flush
    pass.scope.flush();

    EXPECT_EQ(local_cap, AnchorAcc::localAnchorCountForTest());
    EXPECT_EQ(pending_cap, AnchorAcc::pendingLocalAnchorCountForTest());
    EXPECT_TRUE(AnchorAcc::pendingLocalAnchorContainsForTest(confirmed))
        << "a confirmed container outranks an unclassified pending entry";
    EXPECT_FALSE(AnchorAcc::pendingLocalAnchorContainsForTest(unknown.front()));
    EXPECT_TRUE(AnchorAcc::pendingLocalAnchorContainsForTest(unknown[1]));
    EXPECT_FALSE(AnchorAcc::pendingLocalAnchorContainsForTest(dropped))
        << "an unclassified report past the pending cap is dropped";
    EXPECT_FALSE(AnchorAcc::anchorIndexContainsForTest(confirmed)); // no free local slot yet

    // Classification happens outside the callbacks: the unclassified entries are dropped, and the
    // parked container waits for a slot (live local share, compaction backs off).
    AnchorAcc::resolvePendingLocalAnchorsForTest();
    EXPECT_EQ(0u, AnchorAcc::pendingLocalAnchorCountForTest());
    EXPECT_EQ(local_cap, AnchorAcc::localAnchorCountForTest());
    EXPECT_FALSE(AnchorAcc::anchorIndexContainsForTest(confirmed));

    tracker->stop();
}

// Locals of a class classified only after the report wait in the pending buffer and are indexed by
// the later resolution; locals of a classified non-container are never indexed or parked.
TEST_F(ReferenceChainsBfsTest, AnchorReplayedLocalsClassifiedLaterOrRejectedAsNonContainer) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();
    const jlong kLater = -3105, kNonContainer = -3102;
    AnchorAcc::primeClassShapeForTest(kNonContainer, false);

    AnchorScopedPass pass(tracker, frontier);
    std::vector<jlong> later;
    for (int i = 0; i < 3; i++) {
        later.push_back(reportFreshLocal(pass, kLater));
    }
    std::vector<jlong> rejected;
    for (int i = 0; i < 2; i++) {
        rejected.push_back(reportFreshLocal(pass, kNonContainer));
    }
    EXPECT_EQ(3u, AnchorAcc::journalCountForTest()); // unclassified holders stage; classified
                                                     // non-containers replay as a no-op and are
                                                     // skipped at staging time
    pass.scope.flush();
    EXPECT_EQ(3u, AnchorAcc::pendingLocalAnchorCountForTest());
    EXPECT_EQ(0u, AnchorAcc::anchorIndexSizeForTest());
    for (jlong tag : rejected) {
        EXPECT_FALSE(AnchorAcc::pendingLocalAnchorContainsForTest(tag));
        EXPECT_FALSE(AnchorAcc::anchorIndexContainsForTest(tag));
    }

    AnchorAcc::primeClassShapeForTest(kLater, true); // reconcile classified it meanwhile
    AnchorAcc::resolvePendingLocalAnchorsForTest();
    EXPECT_EQ(0u, AnchorAcc::pendingLocalAnchorCountForTest());
    EXPECT_EQ(3u, AnchorAcc::localAnchorCountForTest());
    for (jlong tag : later) {
        EXPECT_TRUE(AnchorAcc::anchorIndexContainsForTest(tag));
    }

    tracker->stop();
}

// === Tests integrated from the earlier reference-chain rework, adapted to this branch's
// journal and pending-buffer design ===

// Dead entries inside the fresh-queue window (the ABANDONED shape the production death path
// leaves): the selection must skip them, spend their first look, and drain the queue in
// admission order. The selection also reclaims the dead entries it skipped - the walk's
// missing-anchor path can never see them again - so the index sheds them in the same pass.
TEST_F(ReferenceChainsBfsTest, InWindowPruneKeepsFreshQueueSelections) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    FrontierTable *frontier = tracker->frontierTable();

    constexpr int kFresh = 6;
    for (int i = 0; i < kFresh; i++) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, 900 + i, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            900 + i, 910000 + i, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
        ReferenceChainsTestAccessor::primeClassShapeForTest(910000 + i, true);
    }
    ASSERT_EQ((size_t)kFresh,
              ReferenceChainsTestAccessor::staticAnchorFreshQueueSizeForTest());
    // Two dead entries inside the queue window (the ABANDONED shape the production death path
    // leaves): every later queue position now differs from its estimate.
    frontier->clear(901);
    frontier->clear(903);

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(16);
    EXPECT_EQ((std::vector<jlong>{900, 902, 904, 905}), selected);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::staticAnchorFreshQueueSizeForTest());
    EXPECT_EQ((std::vector<jlong>{900, 902, 904, 905}),
              ReferenceChainsTestAccessor::staticAnchorIndexTagsForTest());
}

// Cursors are clamped before the selection lap, and the dead entries the scan reclaims compact
// the index after the pass consumed its positions: the stale cursor clamps to 0 on the next lap,
// so survivors the dead entries shadowed are served immediately - none lost.
TEST_F(ReferenceChainsBfsTest, FairCursorAfterPruneServesSkippedSurvivorsNextLap) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    FrontierTable *frontier = tracker->frontierTable();

    for (int i = 0; i < 10; i++) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, 950 + i, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            950 + i, 920000 + i, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
        ReferenceChainsTestAccessor::primeClassShapeForTest(920000 + i, false);
    }
    ASSERT_EQ((std::vector<jlong>{950, 951, 952, 953}),
              ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4));
    frontier->clear(950);
    frontier->clear(951);
    // The cursor sat at position 4, so this lap continues at 954-957; the dead 950/951 are
    // reclaimed when the pass ends, compacting the survivors and resetting the stale cursor.
    EXPECT_EQ((std::vector<jlong>{954, 955, 956, 957}),
              ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4));
    EXPECT_EQ((std::vector<jlong>{952, 953, 954, 955}),
              ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4));
    EXPECT_EQ((std::vector<jlong>{956, 957, 958, 959}),
              ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4))
        << "the lap wrapped: every survivor keeps its fair turn, none lost";
}

// Dead durable entries the selection cannot pick (missing frontier lookup or the ABANDONED state
// the release machinery leaves) are reclaimed by the selection scan itself: below the durable cap
// nothing else reclaims them - the walk's missing-anchor path only sees tags the scan picked.
TEST_F(ReferenceChainsBfsTest, RotationScanReclaimsDeadEntriesBelowCap) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    FrontierTable *frontier = tracker->frontierTable();
    int holderA = addNode();
    int holderC = addNode();
    node_tags[holderA] = tracker->nextTag();
    // Beyond any slot the inserted holders can grow the table to: the released-tag shape.
    const jlong missing_tag = 5000;
    node_tags[holderC] = tracker->nextTag();
    const jlong unknown_class_tag = -106;
    // Durable admissions index every tag directly (root-attached JNI_GLOBAL holders stay
    // selectable without a classified shape); holderA and holderC get real frontier slots.
    for (jlong tag :
         {node_tags[holderA], missing_tag, node_tags[holderC]}) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, unknown_class_tag, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
    }
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, node_tags[holderA], 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_JNI_GLOBAL));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, node_tags[holderC], 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_JNI_GLOBAL));
    // holderC's object died: its frontier record moves to ABANDONED (the entry itself is kept
    // to block tag reuse).
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, node_tags[holderC], 0, 0, FrontierEntryState::ABANDONED,
        JVMTI_HEAP_REFERENCE_JNI_GLOBAL));
    ASSERT_EQ(3u, ReferenceChainsTestAccessor::staticAnchorIndexTagsForTest().size());

    const u64 resweep_before =
        ReferenceChainsTestAccessor::durableAnchorResweepGenForTest();
    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4);
    EXPECT_EQ((std::vector<jlong>{node_tags[holderA]}), selected)
        << "only the live holder is picked; dead entries are skipped, not selected";
    EXPECT_EQ((std::vector<jlong>{node_tags[holderA]}),
              ReferenceChainsTestAccessor::staticAnchorIndexTagsForTest())
        << "the scan reclaims both dead shapes below the durable cap";
    EXPECT_EQ(resweep_before,
              ReferenceChainsTestAccessor::durableAnchorResweepGenForTest())
        << "a dead-entry reclaim displaces nothing live, so no resweep is requested";
    // The compaction must leave the scan usable: the live holder is picked again.
    EXPECT_EQ((std::vector<jlong>{node_tags[holderA]}),
              ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4));
}

// A dead entry's queued fresh turn is dropped with its index entry: the tag can never be picked
// again, so retaining the turn would only spend a later pass on it. The no-budget drain pops
// still-indexed turns (spent via the served mark), so the turn must sit beyond the fresh-room
// cutoff when the reclaim runs to exercise the reclaim's own queue drop.
TEST_F(ReferenceChainsBfsTest, RotationScanPruneDropsDeadQueuedTurn) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    FrontierTable *frontier = tracker->frontierTable();

    // One leak-tagged anchor: it takes the whole 2-budget's leak half, leaving fresh_room 1.
    const jlong leak_anchor = 870;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, leak_anchor, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    frontier->setLeakTag(leak_anchor, 777, /*leak_tag_incarnation=*/0);
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        leak_anchor, 599999, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ReferenceChainsTestAccessor::primeClassShapeForTest(599999, false);
    // Three regular anchors, admitted in order - their fresh turns queue FIFO.
    for (jlong tag : {880, 881, 882}) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, 610000 + (tag - 880), JVMTI_HEAP_REFERENCE_STATIC_FIELD);
        ReferenceChainsTestAccessor::primeClassShapeForTest(
            610000 + (tag - 880), true);
    }
    ASSERT_EQ(4u, ReferenceChainsTestAccessor::staticAnchorFreshQueueSizeForTest());
    // 881 dies while its turn is still queued: the frontier record goes away (the missing-lookup
    // dead shape), but the index and the queued turn keep it for now.
    frontier->clear(881);

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(2);
    EXPECT_EQ((std::vector<jlong>{leak_anchor, 880}), selected)
        << "the leak tier leads; 880's queued turn becomes the one fresh pick";
    // fresh_room 1 popped 880's turn (fresh-kept); 881 (dead) and 882 sit beyond the cutoff -
    // the reclaim drops 881's queued turn with its index entry, keeping 882's.
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::staticAnchorFreshQueueSizeForTest());
    EXPECT_EQ((std::vector<jlong>{leak_anchor, 880, 882}),
              ReferenceChainsTestAccessor::staticAnchorIndexTagsForTest());
    // The live queued turn is still spendable: the next pass pops it as a fresh pick.
    selected = ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(2);
    EXPECT_EQ((std::vector<jlong>{leak_anchor, 882}), selected);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::staticAnchorFreshQueueSizeForTest());
}

// Alive-but-ineligible entries (a reparented holder with a classified non-container shape) are
// skipped by the selection without being reclaimed: the class-tag refresh or shape
// reconciliation can make them selectable again, so only provably dead entries leave the index.
TEST_F(ReferenceChainsBfsTest, RotationScanPruneKeepsLiveIneligibleEntries) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    FrontierTable *frontier = tracker->frontierTable();

    for (jlong tag : {890, 891}) {
        // parent_tag != 0: not root-attached, so eligibility falls to the classified shape -
        // NON_CONTAINER here, which isSelectableAnchor() refuses.
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, tag, 999, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, 620000 + (tag - 890), JVMTI_HEAP_REFERENCE_STATIC_FIELD);
        ReferenceChainsTestAccessor::primeClassShapeForTest(
            620000 + (tag - 890), false);
    }
    ASSERT_EQ(2u, ReferenceChainsTestAccessor::staticAnchorIndexTagsForTest().size());

    std::vector<jlong> selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4);
    EXPECT_TRUE(selected.empty());
    EXPECT_EQ((std::vector<jlong>{890, 891}),
              ReferenceChainsTestAccessor::staticAnchorIndexTagsForTest())
        << "live-but-ineligible entries stay indexed; only dead entries are reclaimed";
    EXPECT_FALSE(
        ReferenceChainsTestAccessor::durableAnchorResweepUnservedForTest());
}

TEST_F(ReferenceChainsBfsTest, ClassShapeWalkMarksBudgetExhaustionUnknown) {
    constexpr int kClassCount = 129;
    constexpr jlong kCollectionTag = -9000;
    constexpr jlong kMapTag = -9001;
    std::vector<void *> classes;
    classes.reserve(kClassCount);
    for (int i = 0; i < kClassCount; i++) {
        classes.push_back(reinterpret_cast<void *>(0xA000 + (i * 16)));
    }
    for (int i = 0; i < kClassCount; i++) {
        void *super = i + 1 < kClassCount ? classes[i + 1] : nullptr;
        field_decode_hierarchy[classes[i]] = {false, super, {}, {}};
        tags[classes[i]] = -1000 - i;
    }

    // 128 distinct classes fit within the budget and prove NON_CONTAINER.
    const u8 exact_shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &mock_jvmti, &mock_jni, reinterpret_cast<jclass>(classes[1]),
        kCollectionTag, kMapTag);
    EXPECT_TRUE(ReferenceChainsTestAccessor::isNonContainerClassShapeForTest(
        exact_shape));

    // 129 distinct classes exceed the 128-visit budget and return UNKNOWN_TRUNCATED.
    const u8 shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &mock_jvmti, &mock_jni, reinterpret_cast<jclass>(classes[0]),
        kCollectionTag, kMapTag);
    EXPECT_TRUE(ReferenceChainsTestAccessor::isUnknownTruncatedClassShapeForTest(
        shape));
}

namespace {
struct DuplicateExpandProbe {
    void *watched = nullptr;
    int local0 = 0;
    int deleted_at_first_expand = -1;
    int expand_calls = 0;
};
DuplicateExpandProbe *g_duplicate_expand_probe = nullptr;

jvmtiError JNICALL probeGetImplementedInterfaces(jvmtiEnv *env, jclass cls,
                                                 jint *count_ptr,
                                                 jclass **ifaces_ptr) {
    if (g_duplicate_expand_probe != nullptr &&
        cls == g_duplicate_expand_probe->watched) {
        if (g_duplicate_expand_probe->expand_calls == 0) {
            g_duplicate_expand_probe->deleted_at_first_expand =
                ReferenceChainsMockHeap::active_fixture->local_refs_deleted_ -
                g_duplicate_expand_probe->local0;
        }
        g_duplicate_expand_probe->expand_calls++;
    }
    return ReferenceChainsMockHeap::mock_GetImplementedInterfaces(
        env, cls, count_ptr, ifaces_ptr);
}

// Direct-interface-match superclass-skip probe (DirectInterfaceMatchSkipsSuperclassHop):
// counts GetSuperclass calls and delegates to the mock, so the `if (!found)` guard after
// the interface scan is asserted directly instead of through the walk's result.
int g_superclass_probe_calls = 0;

jclass JNICALL probeCountingGetSuperclass(JNIEnv *env, jclass cls) {
    g_superclass_probe_calls++;
    return ReferenceChainsMockHeap::mock_JniGetSuperclass(env, cls);
}
} // namespace

TEST_F(ReferenceChainsBfsTest, DuplicateHierarchyVisitsDoNotConsumeBudget) {
    constexpr jlong kCollectionTag = -9100;
    constexpr jlong kMapTag = -9101;
    void *root = reinterpret_cast<void *>(0xB000);
    void *carrier = reinterpret_cast<void *>(0xB010);
    void *target = reinterpret_cast<void *>(0xB020);
    void *repeated = reinterpret_cast<void *>(0xB030);
    // Keep target behind carrier so the 150 duplicates sit above carrier on the LIFO
    // worklist and would exhaust the 128-visit budget without enqueue-time deduplication.
    std::vector<void *> interfaces = {carrier};
    interfaces.insert(interfaces.end(), 150, repeated);
    field_decode_hierarchy[root] = {false, nullptr, interfaces, {}};
    field_decode_hierarchy[carrier] = {true, nullptr, {target}, {}};
    field_decode_hierarchy[target] = {true, nullptr, {}, {}};
    field_decode_hierarchy[repeated] = {true, nullptr, {}, {}};
    tags[root] = -1100;
    tags[carrier] = -1101;
    tags[target] = kCollectionTag;
    tags[repeated] = -1102;

    const int local0 = local_refs_deleted_;
    DuplicateExpandProbe probe{repeated, local0, -1, 0};
    g_duplicate_expand_probe = &probe;
    jvmtiInterface_1 probe_tbl = jvmti_tbl;
    probe_tbl.GetImplementedInterfaces = &probeGetImplementedInterfaces;
    _jvmtiEnv probe_jvmti{};
    probe_jvmti.functions = &probe_tbl;

    const u8 shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &probe_jvmti, &mock_jni, reinterpret_cast<jclass>(root),
        kCollectionTag, kMapTag);
    g_duplicate_expand_probe = nullptr;

    EXPECT_TRUE(ReferenceChainsTestAccessor::isContainerClassShapeForTest(shape))
        << "duplicate interfaces are deduplicated on enqueue and must not exhaust the budget";
    EXPECT_EQ(1, probe.expand_calls)
        << "repeated interface must be expanded only once";
    EXPECT_EQ(149, probe.deleted_at_first_expand)
        << "duplicate local refs must be released on enqueue before repeated is expanded";
    EXPECT_EQ(152, local_refs_deleted_ - local0)
        << "every minted local ref (carrier, 150 repeated, target) must be released";
}

// Diamond coverage the single-list test above cannot provide: `shared` is discovered through two
// distinct parents (p1 and p2), and p1 queues map_holder (the Map match's only route) before its
// duplicate copy of `shared`, so LIFO pops the duplicate first. Per-list deduplication would
// re-expand shared's 62-leaf subtree there and exhaust the 128-visit budget before map_holder is
// popped, classifying UNKNOWN_TRUNCATED; cross-list deduplication drops the duplicate on enqueue.
TEST_F(ReferenceChainsBfsTest, DiamondSharedInterfaceDeduplicatedAcrossParents) {
    constexpr jlong kCollectionTag = -9250;
    constexpr jlong kMapTag = -9251;
    void *root = reinterpret_cast<void *>(0xD000);
    void *p1 = reinterpret_cast<void *>(0xD010);
    void *p2 = reinterpret_cast<void *>(0xD020);
    void *shared = reinterpret_cast<void *>(0xD030);
    void *distractor = reinterpret_cast<void *>(0xD040);
    void *map_iface = reinterpret_cast<void *>(0xD050);
    void *map_holder = reinterpret_cast<void *>(0xD060);
    std::vector<void *> leaves;
    leaves.reserve(62);
    for (int i = 0; i < 62; i++) {
        leaves.push_back(reinterpret_cast<void *>(0xD100 + (i * 16)));
        field_decode_hierarchy[leaves.back()] = {true, nullptr, {}, {}};
        tags[leaves.back()] = -1300 - i;
    }
    field_decode_hierarchy[root] = {false, nullptr, {p1, p2}, {}};
    field_decode_hierarchy[p1] = {true, nullptr, {map_holder, shared}, {}};
    field_decode_hierarchy[p2] = {true, nullptr, {shared, distractor}, {}};
    field_decode_hierarchy[shared] = {true, nullptr, leaves, {}};
    field_decode_hierarchy[distractor] = {true, nullptr, {}, {}};
    field_decode_hierarchy[map_iface] = {true, nullptr, {}, {}};
    field_decode_hierarchy[map_holder] = {true, nullptr, {map_iface}, {}};
    tags[root] = -1250;
    tags[p1] = -1251;
    tags[p2] = -1252;
    tags[shared] = -1253;
    tags[distractor] = -1254;
    tags[map_iface] = kMapTag;
    tags[map_holder] = -1255;

    const int local0 = local_refs_deleted_;
    DuplicateExpandProbe probe{shared, local0, -1, 0};
    g_duplicate_expand_probe = &probe;
    jvmtiInterface_1 probe_tbl = jvmti_tbl;
    probe_tbl.GetImplementedInterfaces = &probeGetImplementedInterfaces;
    _jvmtiEnv probe_jvmti{};
    probe_jvmti.functions = &probe_tbl;

    const u8 shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &probe_jvmti, &mock_jni, reinterpret_cast<jclass>(root),
        kCollectionTag, kMapTag);
    g_duplicate_expand_probe = nullptr;

    EXPECT_TRUE(ReferenceChainsTestAccessor::isContainerClassShapeForTest(shape))
        << "cross-list deduplication must leave budget for the Map match behind the diamond";
    EXPECT_EQ(1, probe.expand_calls)
        << "the shared superinterface must be expanded once despite two parents discovering it";
    EXPECT_EQ(69, local_refs_deleted_ - local0)
        << "every minted local ref (p1, p2, distractor, shared, 62 leaves, map_holder, "
           "map_iface, plus p1's re-discovered shared ref) must be released";
}

// A wide direct-interface list must degrade safely: 300 non-matching interfaces queue past the
// 256-ref budget (301 lookups and one pop stay under the other caps), and the walk reports
// UNKNOWN_TRUNCATED - the safe cached shape - instead of claiming a conclusive NON_CONTAINER.
TEST_F(ReferenceChainsBfsTest, PendingRefBudgetTruncatesWideInterfaceFanout) {
    constexpr jlong kCollectionTag = -9400;
    constexpr jlong kMapTag = -9401;
    void *root = reinterpret_cast<void *>(0xE100);
    std::vector<void *> leaves;
    leaves.reserve(300);
    for (int i = 0; i < 300; i++) {
        leaves.push_back(reinterpret_cast<void *>(0xE200 + (i * 16)));
        field_decode_hierarchy[leaves.back()] = {true, nullptr, {}, {}};
        tags[leaves.back()] = -1600 - i;
    }
    field_decode_hierarchy[root] = {false, nullptr, leaves, {}};
    tags[root] = -1950;

    const u8 shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &mock_jvmti, &mock_jni, reinterpret_cast<jclass>(root),
        kCollectionTag, kMapTag);
    EXPECT_TRUE(ReferenceChainsTestAccessor::isUnknownTruncatedClassShapeForTest(shape))
        << "a fan-out past the pending-ref budget leaves interfaces unexamined";
}

// The `if (!found)` guard after the interface scan exists to skip the superclass hop once the
// shape is decided: removing it leaves every result unchanged but adds JNI work on the matched
// path. The counting GetSuperclass probe asserts the skip directly.
TEST_F(ReferenceChainsBfsTest, DirectInterfaceMatchSkipsSuperclassHop) {
    constexpr jlong kCollectionTag = -9300;
    constexpr jlong kMapTag = -9301;
    void *root = reinterpret_cast<void *>(0xE000);
    void *distractor = reinterpret_cast<void *>(0xE010);
    void *map_iface = reinterpret_cast<void *>(0xE020);
    field_decode_hierarchy[root] = {false, nullptr, {distractor, map_iface}, {}};
    field_decode_hierarchy[distractor] = {true, nullptr, {}, {}};
    field_decode_hierarchy[map_iface] = {true, nullptr, {}, {}};
    tags[root] = -1400;
    tags[distractor] = -1401;
    tags[map_iface] = kMapTag;

    g_superclass_probe_calls = 0;
    JNINativeInterface_ probe_tbl = jni_tbl;
    probe_tbl.GetSuperclass = &probeCountingGetSuperclass;
    JNIEnv_ probe_jni{};
    probe_jni.functions = &probe_tbl;

    const u8 shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &mock_jvmti, &probe_jni, reinterpret_cast<jclass>(root),
        kCollectionTag, kMapTag);

    EXPECT_TRUE(ReferenceChainsTestAccessor::isContainerClassShapeForTest(shape))
        << "the Map interface is a direct interface of the root";
    EXPECT_EQ(0, g_superclass_probe_calls)
        << "a direct-interface match must not spend a GetSuperclass call";
}

TEST_F(ReferenceChainsBfsTest, SuperclassChainWalkedBeforeInterfaces) {
    constexpr jlong kCollectionTag = -9150;
    constexpr jlong kMapTag = -9151;
    void *root = reinterpret_cast<void *>(0xB800);
    void *super_cls = reinterpret_cast<void *>(0xB810);
    void *map_iface = reinterpret_cast<void *>(0xB820);
    std::vector<void *> unrelated_ifaces;
    unrelated_ifaces.reserve(140);
    for (int i = 0; i < 140; i++) {
        void *iface = reinterpret_cast<void *>(0xB900 + (i * 16));
        unrelated_ifaces.push_back(iface);
        field_decode_hierarchy[iface] = {true, nullptr, {}, {}};
        tags[iface] = -1150 - i;
    }
    field_decode_hierarchy[root] = {false, super_cls, unrelated_ifaces, {}};
    field_decode_hierarchy[super_cls] = {false, nullptr, {map_iface}, {}};
    field_decode_hierarchy[map_iface] = {true, nullptr, {}, {}};
    tags[root] = -1140;
    tags[super_cls] = -1141;
    tags[map_iface] = kMapTag;

    const u8 shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &mock_jvmti, &mock_jni, reinterpret_cast<jclass>(root),
        kCollectionTag, kMapTag);
    EXPECT_TRUE(ReferenceChainsTestAccessor::isContainerClassShapeForTest(shape))
        << "superclass chain must be walked before wide interface lists";
}

TEST_F(ReferenceChainsBfsTest, ClassShapeWalkKeepsLookupFailuresUnknown) {
    constexpr jlong kCollectionTag = -9200;
    constexpr jlong kMapTag = -9201;
    void *missing_tag_root = reinterpret_cast<void *>(0xC000);
    void *untagged_interface = reinterpret_cast<void *>(0xC010);
    void *collection_interface = reinterpret_cast<void *>(0xC020);
    tags[missing_tag_root] = -1200;
    tags[collection_interface] = kCollectionTag;
    field_decode_hierarchy[missing_tag_root] =
        {false, nullptr, {untagged_interface}, {}};
    field_decode_hierarchy[untagged_interface] =
        {true, nullptr, {collection_interface}, {}};
    field_decode_hierarchy[collection_interface] = {true, nullptr, {}, {}};

    u8 shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &mock_jvmti, &mock_jni, reinterpret_cast<jclass>(missing_tag_root),
        kCollectionTag, kMapTag);
    EXPECT_TRUE(ReferenceChainsTestAccessor::isUnknownTruncatedClassShapeForTest(
        shape)) << "an untagged hierarchy node hides an unexamined interface";

    void *tag_error_root = reinterpret_cast<void *>(0xC030);
    tags[tag_error_root] = -1201;
    fail_get_tag.insert(tag_error_root);
    shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &mock_jvmti, &mock_jni, reinterpret_cast<jclass>(tag_error_root),
        kCollectionTag, kMapTag);
    EXPECT_TRUE(ReferenceChainsTestAccessor::isUnknownTruncatedClassShapeForTest(
        shape)) << "a failed GetTag cannot prove a completed non-match";
    fail_get_tag.clear();

    void *super_error_root = reinterpret_cast<void *>(0xC040);
    tags[super_error_root] = -1202;
    field_decode_hierarchy[super_error_root] = {false, nullptr, {}, {}};
    fail_get_superclass.insert(super_error_root);
    shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &mock_jvmti, &mock_jni, reinterpret_cast<jclass>(super_error_root),
        kCollectionTag, kMapTag);
    EXPECT_TRUE(ReferenceChainsTestAccessor::isUnknownTruncatedClassShapeForTest(
        shape)) << "a superclass exception cannot prove a completed non-match";
    EXPECT_FALSE(pending_exception);
    fail_get_superclass.clear();

    void *interface_error_root = reinterpret_cast<void *>(0xC050);
    tags[interface_error_root] = -1203;
    shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &mock_jvmti, &mock_jni, reinterpret_cast<jclass>(interface_error_root),
        kCollectionTag, kMapTag);
    EXPECT_TRUE(ReferenceChainsTestAccessor::isUnknownTruncatedClassShapeForTest(
        shape)) << "a JVMTI interface lookup error cannot prove a completed non-match";

    void *malformed_root = reinterpret_cast<void *>(0xC060);
    tags[malformed_root] = -1204;
    field_decode_hierarchy[malformed_root] = {false, nullptr, {}, {}};
    malformed_interfaces.insert(malformed_root);
    shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &mock_jvmti, &mock_jni, reinterpret_cast<jclass>(malformed_root),
        kCollectionTag, kMapTag);
    EXPECT_TRUE(ReferenceChainsTestAccessor::isUnknownTruncatedClassShapeForTest(
        shape)) << "a missing interface array cannot prove a completed non-match";

    void *null_iface_root = reinterpret_cast<void *>(0xC070);
    tags[null_iface_root] = -1205;
    field_decode_hierarchy[null_iface_root] = {false, nullptr, {nullptr}, {}};
    shape = ReferenceChainsTestAccessor::classifyAnchorClassForTest(
        &mock_jvmti, &mock_jni, reinterpret_cast<jclass>(null_iface_root),
        kCollectionTag, kMapTag);
    EXPECT_TRUE(ReferenceChainsTestAccessor::isUnknownTruncatedClassShapeForTest(
        shape)) << "a null interface element hides an unexamined interface";
}

// A pass that found no candidate leaves the loop-tail poll as the only registration path: a leak
// qualifying after the pass must be admitted by finishLoopIterationSerialized, once.
TEST_F(ReferenceChainsBfsTest, IdleLoopTailPollRegistersLaterCandidateOnce) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    LivenessTrackerTestResetGuard liveness_reset_guard;
    LivenessTracker *liveness = LivenessTracker::instance();
    liveness->klassPopulationResetForTest();
    liveness->setGcGenerationsForTest(true);
    liveness->classMapGenerationSetForTest(Profiler::instance()->classMap()->generation());
    int root = addNode();
    script = {{JVMTI_HEAP_REFERENCE_JNI_GLOBAL, -1, root, -1}};

    EXPECT_TRUE(tracker->runPass(&mock_jvmti, &mock_jni));
    tracker->finishLoopIterationSerialized(&mock_jvmti, &mock_jni);
    ASSERT_EQ(0, ReferenceChainsTestAccessor::candidateCountForTest())
        << "the idle iteration must not have a candidate";

    for (int epoch = 1; epoch <= 20; epoch++) {
        int slot;
        bool created;
        liveness->klassPopulationRecordForTest(1, epoch, epoch, &slot, &created);
        liveness->tidTrendRecordForTest(1, 4242, epoch, epoch);
    }
    liveness->klassPopulationSetStableClassTagForTest(1, -41);

    tracker->finishLoopIterationSerialized(&mock_jvmti, &mock_jni);
    EXPECT_EQ(1, ReferenceChainsTestAccessor::candidateCountForTest());
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::candidateKlassIdForTest(0));
    tracker->finishLoopIterationSerialized(&mock_jvmti, &mock_jni);
    EXPECT_EQ(1, ReferenceChainsTestAccessor::candidateCountForTest());
}

// The rotation selection is 32 persistent anchors plus at most 16 drained at-risk anchors; the
// drain stops at its per-pass cap and a drained duplicate of a persistent pick is not repeated.
TEST_F(ReferenceChainsBfsTest, RotationSelectionBoundaryIsPersistentPlusDrained) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    FrontierTable *frontier = tracker->frontierTable();

    for (int i = 0; i < 40; i++) {
        ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
            frontier, 1100 + i, 0, 0, FrontierEntryState::FRONTIER,
            JVMTI_HEAP_REFERENCE_STATIC_FIELD));
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            1100 + i, 930000 + i, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
        ReferenceChainsTestAccessor::primeClassShapeForTest(930000 + i, false);
    }
    std::vector<jlong> selection =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(32);
    ASSERT_EQ(32u, selection.size());
    // 17 at-risk entries: 16 distinct from the persistent picks, plus one repeating selection[0].
    for (int i = 0; i < 16; i++) {
        ReferenceChainsTestAccessor::pushStaticAnchorFifoForTest(2100 + i, 77);
    }
    ReferenceChainsTestAccessor::pushStaticAnchorFifoForTest(selection[0], 77);
    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> drained;
    ASSERT_EQ(16, ReferenceChainsTestAccessor::drainStaticAnchorFifoForTest(16, drained));
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest())
        << "the 17th at-risk entry waits for the next pass";
    for (const auto &at_risk : drained) {
      if (std::find(selection.begin(), selection.end(), at_risk.tag) ==
          selection.end()) {
        selection.push_back(at_risk.tag);
      }
    }
    EXPECT_EQ(48u, selection.size());
    EXPECT_EQ(2100, selection[32]);
    EXPECT_EQ(2115, selection.back());

    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> next;
    ASSERT_EQ(1, ReferenceChainsTestAccessor::drainStaticAnchorFifoForTest(16, next));
    std::vector<jlong> full = selection;
    for (const auto &at_risk : next) {
      if (std::find(full.begin(), full.end(), at_risk.tag) == full.end()) {
        full.push_back(at_risk.tag);
      }
    }
    EXPECT_EQ(selection, full) << "a drained duplicate of a persistent pick is not repeated";
}

TEST_F(ReferenceChainsBfsTest, StaticFieldCollectionRemainsIndexedAfterFirstLook) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    int parent = addNode();
    int holder = addNode();
    int table = addNode();
    int payload = addNode();
    node_tags[parent] = tracker->nextTag();
    node_tags[holder] = tracker->nextTag();
    FrontierTable *frontier = tracker->frontierTable();
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, node_tags[parent], 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    // The holder was first discovered through another object, before the
    // one-time static-field sweep reaches it. It has never been a root.
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, node_tags[holder], node_tags[parent], 1,
        FrontierEntryState::EXPANDED, 0));
    ReferenceChainAnchorObservationScope scope(tracker);
    ReferenceChainPassContext ctx{scope};
    ctx.tracker = tracker;
    ctx.frontier = frontier;
    ctx.hop_cap = 64;
    ctx.budget = 1000;
    ctx.edges_admitted = 0;
    ctx.truncated = false;
    ctx.frontier_cap_hit = false;
    const jlong holder_class_tag = -101;
    jlong owner_class_tag = -102;
    for (int repeat = 0; repeat < 2; repeat++) {
        ReferenceChainsTestAccessor::reportHeapReferenceForTest(
            JVMTI_HEAP_REFERENCE_STATIC_FIELD, holder_class_tag,
            &node_tags[holder], &owner_class_tag, &ctx);
    }
    scope.flush();
    EXPECT_TRUE(ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4).empty());
    std::vector<ReferenceChainsTestAccessor::AtRiskAnchor> drained;
    ASSERT_EQ(1, ReferenceChainsTestAccessor::drainStaticAnchorFifoForTest(16, drained));
    int edges = 0;
    ReferenceChainsTestAccessor::walkStaticAnchorFifoForTest(
        &mock_jvmti, &mock_jni, {drained[0].tag}, 1000, &edges, nullptr);
    ASSERT_EQ(0u, ReferenceChainsTestAccessor::staticAnchorFifoSizeForTest());

    // Classification is outside heap callbacks. Neither an unknown shape nor
    // a known non-collection may enter the persistent container tier: before classification the
    // witness only reached the at-risk FIFO (drained above), never the index.
    ReferenceChainsTestAccessor::primeClassShapeForTest(holder_class_tag, false);
    EXPECT_TRUE(ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4).empty());
    ReferenceChainsTestAccessor::primeClassShapeForTest(holder_class_tag, true);
    // The sweep repeats every pass: once the shape is confirmed, the same static edge onto the
    // chain-attached holder journals a re-enlist, and the flush applies it (the holder stays
    // indexed after its first look from here on).
    ReferenceChainsTestAccessor::reportHeapReferenceForTest(
        JVMTI_HEAP_REFERENCE_STATIC_FIELD, holder_class_tag,
        &node_tags[holder], &owner_class_tag, &ctx);
    scope.flush();
    auto selected = ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4);
    ASSERT_EQ(std::vector<jlong>{node_tags[holder]}, selected);
    ReferenceChainsTestAccessor::walkStaticFieldAnchorsForTest(
        &mock_jvmti, &mock_jni, selected, 1000, &edges);

    // Mutate after both the FIFO and fresh-lane first looks. No static-field
    // edge is delivered again, so discovery requires a persistent revisit.
    const jlong leak_tag = ReferenceChainsTestAccessor::leakTagBase();
    node_tags[payload] = leak_tag;
    script = {
        {JVMTI_HEAP_REFERENCE_FIELD, holder, table, -1},
        {JVMTI_HEAP_REFERENCE_ARRAY_ELEMENT, table, payload, -1},
    };
    selected = ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4);
    ASSERT_EQ(std::vector<jlong>{node_tags[holder]}, selected);
    ReferenceChainsTestAccessor::walkStaticFieldAnchorsForTest(
        &mock_jvmti, &mock_jni, selected, 1000, &edges);
    ASSERT_GT(tags_ever_assigned[payload], 0);
    EXPECT_NE(leak_tag, node_tags[payload]);
    EXPECT_EQ(leak_tag, ReferenceChainsTestAccessor::frontierLeakTag(node_tags[payload]));
    FrontierEntry holder_entry{};
    ASSERT_TRUE(frontier->lookup(node_tags[holder], &holder_entry));
    EXPECT_EQ(node_tags[parent], holder_entry.parent_tag);
    EXPECT_EQ(1u, holder_entry.depth);
}

TEST_F(ReferenceChainsBfsTest, GlobalRootsIndexNewAndPreviouslyDiscoveredCollections) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    int parent = addNode();
    int new_holder = addNode();
    int old_holder = addNode();
    node_tags[parent] = tracker->nextTag();
    node_tags[old_holder] = tracker->nextTag();
    FrontierTable *frontier = tracker->frontierTable();
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, node_tags[parent], 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, node_tags[old_holder], node_tags[parent], 1,
        FrontierEntryState::EXPANDED, 0));
    const jlong class_tag = -101;
    ReferenceChainsTestAccessor::primeClassShapeForTest(class_tag, true);
    ReferenceChainAnchorObservationScope scope(tracker);
    ReferenceChainPassContext ctx{scope};
    ctx.tracker = tracker;
    ctx.frontier = frontier;
    ctx.hop_cap = 64;
    ctx.budget = 1000;
    ctx.edges_admitted = 0;
    ctx.truncated = false;
    ctx.frontier_cap_hit = false;
    for (int repeat = 0; repeat < 2; repeat++) {
        for (int holder : {new_holder, old_holder}) {
            ReferenceChainsTestAccessor::reportHeapRootForTest(
                JVMTI_HEAP_ROOT_JNI_GLOBAL, class_tag, &node_tags[holder], &ctx);
        }
    }
    // The durable-root reports journal their index effect; the flush after the callback calls
    // applies it (the callbacks only record).
    scope.flush();
    auto selected = ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4);
    ASSERT_EQ(2u, selected.size());
    EXPECT_NE(selected.end(), std::find(selected.begin(), selected.end(), node_tags[new_holder]));
    EXPECT_NE(selected.end(), std::find(selected.begin(), selected.end(), node_tags[old_holder]));
    // Both the new root and the chain-attached collection must remain indexed
    // after their fresh-lane turn, without changing the old holder's parent.
    EXPECT_EQ(2u, ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4).size());
    FrontierEntry old_entry{};
    ASSERT_TRUE(frontier->lookup(node_tags[old_holder], &old_entry));
    EXPECT_EQ(node_tags[parent], old_entry.parent_tag);
}

// Indexed holders whose objects die stop resolving in GetObjectsWithTags(); the anchor walk
// drops them from the rotation index (removeMissingAnchors()) instead of accumulating them for
// the tracker's lifetime (released tags get re-minted, so the same holder would otherwise
// re-index under its fresh tag every pass). Adapted from the earlier rework's walk-path test: the
// prune covers tags the scan picked; the selection scan reclaims the tags it must skip
// (RotationScanReclaimsDeadEntriesBelowCap).
TEST_F(ReferenceChainsBfsTest, DeadAnchorIndexEntriesArePruned) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    FrontierTable *frontier = tracker->frontierTable();
    int holderA = addNode();
    int holderC = addNode();
    node_tags[holderA] = tracker->nextTag();
    // Beyond any slot the inserted holder can grow the table to: the released-tag shape.
    const jlong holderB_tag = 5000;
    node_tags[holderC] = tracker->nextTag();
    const jlong unknown_class_tag = -106;
    // Durable admissions index every tag directly (root-attached JNI_GLOBAL holders stay
    // selectable without a classified shape); holderA and holderC get real frontier slots.
    for (jlong tag : {node_tags[holderA], holderB_tag, node_tags[holderC]}) {
        ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
            tag, unknown_class_tag, JVMTI_HEAP_REFERENCE_JNI_GLOBAL);
    }
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, node_tags[holderA], 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_JNI_GLOBAL));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, node_tags[holderC], 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_JNI_GLOBAL));
    ASSERT_EQ(3u, ReferenceChainsTestAccessor::staticAnchorIndexTagsForTest().size());

    // HolderA's object died (the walk's tag resolution no longer reports it), holderB's tag was
    // never backed by a live object; holderC stays live. Both dead shapes must leave the index.
    dead_tags.insert(node_tags[holderA]);
    dead_tags.insert(holderB_tag);
    int edges = 0;
    ReferenceChainsTestAccessor::walkStaticAnchorFifoForTest(
        &mock_jvmti, &mock_jni,
        {node_tags[holderA], holderB_tag, node_tags[holderC]}, 1000, &edges,
        nullptr);
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::staticAnchorIndexTagsForTest().size());
    EXPECT_EQ(node_tags[holderC],
              ReferenceChainsTestAccessor::staticAnchorIndexTagsForTest()[0]);

    dead_tags.insert(node_tags[holderC]);
    ReferenceChainsTestAccessor::walkStaticAnchorFifoForTest(
        &mock_jvmti, &mock_jni, {node_tags[holderC]}, 1000, &edges, nullptr);
    ASSERT_TRUE(ReferenceChainsTestAccessor::staticAnchorIndexTagsForTest().empty());
}

// A durable root first reported before its class was tagged (class_tag == 0) stays indexed with a
// 0 own-class tag; the STATIC_FIELD edge that later delivers the resolved tag must upgrade the
// stored value, or the container-shape fallback can never select the reparented holder.
TEST_F(ReferenceChainsBfsTest, StaticEdgeRefreshesUnknownClassOfIndexedHolder) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    int parent = addNode();
    int holder = addNode();
    node_tags[parent] = tracker->nextTag();
    FrontierTable *frontier = tracker->frontierTable();
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, node_tags[parent], 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    // The holder starts ROOT-attached (transient attribution) and arrives as a JNI_GLOBAL root
    // with class_tag 0: the durable-root indexing path stores the untagged 0 own-class value.
    const jlong holder_tag = tracker->nextTag();
    node_tags[holder] = (int)holder_tag;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, holder_tag, 0, 0, FrontierEntryState::EXPANDED,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    const jlong resolved_class_tag = -103;
    ReferenceChainAnchorObservationScope scope(tracker);
    ReferenceChainPassContext ctx{scope};
    ctx.tracker = tracker;
    ctx.frontier = frontier;
    ctx.hop_cap = 64;
    ctx.budget = 1000;
    ctx.edges_admitted = 0;
    ctx.truncated = false;
    ctx.frontier_cap_hit = false;
    jlong zero_class_tag = 0;
    ASSERT_EQ(JVMTI_ITERATION_CONTINUE,
              ReferenceChainsTestAccessor::reportHeapRootForTest(
                  JVMTI_HEAP_ROOT_JNI_GLOBAL, zero_class_tag, &node_tags[holder], &ctx));
    scope.flush();
    ASSERT_EQ(1u, ReferenceChainsTestAccessor::staticAnchorIndexTagsForTest().size());

    // Reparented - the durable-root tier's parent_tag == 0 branch can never select it again.
    ASSERT_TRUE(tracker->frontierTable()->improveChain(
        holder_tag, node_tags[parent], 0, 1, 0));

    // Classification is outside heap callbacks: prime the resolved class as a container, then
    // deliver the STATIC_FIELD edge the static-field sweep reports (the class object as referrer
    // with its negative tag - a root-like edge). The index must upgrade 0 -> resolved tag.
    ReferenceChainsTestAccessor::primeClassShapeForTest(resolved_class_tag, true);
    jlong class_object_referrer = resolved_class_tag;
    ASSERT_EQ(JVMTI_VISIT_OBJECTS,
              ReferenceChainsTestAccessor::reportHeapReferenceForTest(
                  JVMTI_HEAP_REFERENCE_STATIC_FIELD, resolved_class_tag,
                  &node_tags[holder], &class_object_referrer, &ctx));
    scope.flush();
    ReferenceChainsTestAccessor::clearPriorityExpand();
    auto selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4);
    ASSERT_EQ(std::vector<jlong>{node_tags[holder]}, selected);
}


// A pending local holder whose bounded hierarchy walk ended truncated is indexed like a
// confirmed container: the walk could not prove a non-match, so the holder keeps its
// selection eligibility (isSelectableAnchor() accepts the same shapes).
TEST_F(ReferenceChainsBfsTest, TruncatedLocalShapeStaysSelectable) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    ReferenceChainsTestAccessor::TrackerStopGuard stop_guard;
    FrontierTable *frontier = tracker->frontierTable();
    const int holder = addNode();
    const jlong tag = tracker->nextTag();
    node_tags[holder] = (int)tag;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, tag, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STACK_LOCAL));
    const jlong truncated_class_tag = -701;
    ReferenceChainsTestAccessor::noteLocalRootHolderForTest(tag, truncated_class_tag);
    EXPECT_EQ(0u, ReferenceChainsTestAccessor::anchorIndexSizeForTest());
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::pendingLocalAnchorCountForTest());

    ReferenceChainsTestAccessor::primeTruncatedClassShapeForTest(truncated_class_tag);
    ReferenceChainsTestAccessor::resolvePendingLocalAnchorsForTest();
    EXPECT_EQ(1u, ReferenceChainsTestAccessor::localAnchorCountForTest());
    EXPECT_TRUE(ReferenceChainsTestAccessor::anchorIndexContainsForTest(tag));
    auto selected =
        ReferenceChainsTestAccessor::collectStaticFieldAnchorsForRotationForTest(4);
    EXPECT_NE(std::find(selected.begin(), selected.end(), tag), selected.end())
        << "a truncated classification must not cache a permanent non-match";
}

// A failed GetObjectsWithTags() walks nothing, so every selected anchor must come back unwalked:
// the caller requeues them instead of marking their first looks served without a walk. Without
// this, an evicted holder whose only queued visit was the failed selection loses it for good.
TEST_F(ReferenceChainsBfsTest, GetObjectsWithTagsFailureKeepsSelectedAnchorsUnwalked) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    void *holderCls = (void *)0x4101;
    addClass(holderCls, "Lcom/rc/walkfail/Holder;");
    int nodeA = addNode();
    int nodeB = addNode();
    node_tags[nodeA] = 4101;
    node_tags[nodeB] = 4102;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 4101, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 4102, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        4101, 9101, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        4102, 9102, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    std::vector<jlong> selected = {4101, 4102};

    fail_get_objects_with_tags = true;
    std::vector<jlong> unwalked;
    int edges = 0;
    ReferenceChainsTestAccessor::walkStaticAnchorFifoForTest(
        &mock_jvmti, &mock_jni, selected, 1000, &edges, &unwalked);
    fail_get_objects_with_tags = false;
    EXPECT_EQ(0, edges) << "no anchor was descended";
    EXPECT_EQ(selected, unwalked)
        << "every selected anchor must be reported unwalked on resolution failure";

    tracker->stop();
}

// A failed FollowReferences() descent was not walked: this anchor and everything after it stay
// unwalked, keeping their first-look turns for the retry pass. The resolved local ref pins the
// object, so a failure here is transient rather than a missing object.
TEST_F(ReferenceChainsBfsTest, FollowReferencesFailureKeepsAnchorsUnwalked) {
    Arguments args;
    ASSERT_FALSE(args.parse("referencechains=true:hops=64:budget=1000"));
    ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
    ASSERT_FALSE(tracker->start(args));
    FrontierTable *frontier = tracker->frontierTable();

    void *holderCls = (void *)0x4201;
    addClass(holderCls, "Lcom/rc/walkfail/FollowFail;");
    int nodeA = addNode();
    int nodeB = addNode();
    node_tags[nodeA] = 4201;
    node_tags[nodeB] = 4202;
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 4201, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ASSERT_TRUE(ReferenceChainsTestAccessor::insertFrontierEntry(
        frontier, 4202, 0, 0, FrontierEntryState::FRONTIER,
        JVMTI_HEAP_REFERENCE_STATIC_FIELD));
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        4201, 9201, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    ReferenceChainsTestAccessor::addToStaticAnchorIndexForTest(
        4202, 9202, JVMTI_HEAP_REFERENCE_STATIC_FIELD);
    std::vector<jlong> selected = {4201, 4202};

    follow_references_error = JVMTI_ERROR_OUT_OF_MEMORY;
    std::vector<jlong> unwalked;
    int edges = 0;
    ReferenceChainsTestAccessor::walkStaticAnchorFifoForTest(
        &mock_jvmti, &mock_jni, selected, 1000, &edges, &unwalked);
    follow_references_error = JVMTI_ERROR_NONE;
    EXPECT_EQ(0, edges) << "no anchor was descended";
    EXPECT_EQ(selected, unwalked)
        << "the failed descent and its successors must stay unwalked";

    tracker->stop();
}
