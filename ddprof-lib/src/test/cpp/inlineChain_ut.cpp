/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

// Leaf inline-chain trimming and the PcDesc neighbour lookup behind it. A table of fake scope
// records stands in for the nmethod's scope stream; no JVM is started.

#include <gtest/gtest.h>
#include <cstdint>
#include "hotspot/inlineChain.h"
#include "hotspot/vmStructs.h"

namespace {

// Distinct fake Method* identities; never dereferenced.
void* method(int id) { return reinterpret_cast<void*>(static_cast<uintptr_t>(id) * 16); }

// Scope records addressed by offset (1-based, 0 is the null offset): sender, method id, bci.
struct FakeRecord {
    int sender;
    int method_id;
    int bci;
};

class FakeScope {
    const FakeRecord* _records;
    const FakeRecord* _current = nullptr;

  public:
    explicit FakeScope(const FakeRecord* records) : _records(records) {}
    int decode(int offset) {
        _current = &_records[offset - 1];
        return _current->sender;
    }
    void* method() { return ::method(_current->method_id); }
    int bci() { return _current->bci; }
};

// Method 1 is the nmethod's root. Offsets: 1 = root@10; 2 = A@3 in root@10; 3 = B@5 in A@3 in root@10;
// 4 = root@20; 5 = C@1 in root@20; 6 = A@7 in root@10; 7 = D@2 in B@5 in A@3 in root@10.
const FakeRecord kRecords[] = {
    {0, 1, 10}, {1, 2, 3}, {2, 3, 5}, {0, 1, 20}, {4, 4, 1}, {1, 2, 7}, {3, 5, 2},
};
constexpr int kRoot10 = 1, kA3 = 2, kB5 = 3, kRoot20 = 4, kC1 = 5, kA7 = 6, kD2 = 7;

class TrimLeafChainTest : public ::testing::Test {
  protected:
    FakeScope scope{kRecords};
    InlineFrame next[kMaxLeafChain];
    LeafChainSlice slice{-1, -1, false};
};

}  // namespace

TEST(CollectInlineChainTest, InnermostFirst) {
    FakeScope scope(kRecords);
    InlineFrame out[kMaxLeafChain];
    ASSERT_EQ(3, collectInlineChain(scope, kB5, out, kMaxLeafChain));
    EXPECT_EQ(method(3), out[0].method);
    EXPECT_EQ(5, out[0].bci);
    EXPECT_EQ(method(2), out[1].method);
    EXPECT_EQ(3, out[1].bci);
    EXPECT_EQ(method(1), out[2].method);
    EXPECT_EQ(10, out[2].bci);
}

TEST(CollectInlineChainTest, NullOffsetIsEmpty) {
    FakeScope scope(kRecords);
    InlineFrame out[kMaxLeafChain];
    EXPECT_EQ(0, collectInlineChain(scope, 0, out, kMaxLeafChain));
    EXPECT_EQ(0, collectInlineChain(scope, -1, out, kMaxLeafChain));
}

TEST(CollectInlineChainTest, ChainFittingCapIsCollected) {
    FakeScope scope(kRecords);
    InlineFrame out[3];
    EXPECT_EQ(3, collectInlineChain(scope, kB5, out, 3));
}

TEST(CollectInlineChainTest, ChainOverCapIsRejected) {
    FakeScope scope(kRecords);
    InlineFrame out[2];
    EXPECT_EQ(-1, collectInlineChain(scope, kB5, out, 2));
}

TEST(CollectInlineChainTest, CyclicStreamIsBoundedByCap) {
    const FakeRecord cycle[] = {{2, 1, 0}, {1, 2, 0}};
    FakeScope scope(cycle);
    InlineFrame out[kMaxLeafChain];
    EXPECT_EQ(-1, collectInlineChain(scope, 1, out, kMaxLeafChain));
}

TEST(SharedOuterFramesTest, IdenticalChainsShareAll) {
    InlineFrame a[] = {{method(3), 5}, {method(1), 10}};
    EXPECT_EQ(2, sharedOuterFrames(a, 2, a, 2));
}

TEST(SharedOuterFramesTest, StopsAtFirstDifferenceFromOutside) {
    InlineFrame a[] = {{method(3), 5}, {method(2), 3}, {method(1), 10}};
    InlineFrame b[] = {{method(4), 1}, {method(2), 3}, {method(1), 10}};
    EXPECT_EQ(2, sharedOuterFrames(a, 3, b, 3));
}

TEST(SharedOuterFramesTest, SameMethodAtDifferentBciIsNotShared) {
    InlineFrame a[] = {{method(1), 10}};
    InlineFrame b[] = {{method(1), 20}};
    EXPECT_EQ(0, sharedOuterFrames(a, 1, b, 1));
}

TEST(SharedOuterFramesTest, ShorterChainBoundsTheResult) {
    InlineFrame a[] = {{method(2), 3}, {method(1), 10}};
    InlineFrame b[] = {{method(1), 10}};
    EXPECT_EQ(1, sharedOuterFrames(a, 2, b, 1));
    EXPECT_EQ(1, sharedOuterFrames(b, 1, a, 2));
    EXPECT_EQ(0, sharedOuterFrames(a, 2, b, 0));
}

TEST_F(TrimLeafChainTest, IdenticalChainsAreLeftAlone) {
    EXPECT_FALSE(trimLeafChain(scope, kB5, kB5, next, slice));
}

TEST_F(TrimLeafChainTest, WholeNextChainSharedIsLeftAlone) {
    // The pc sits in A@3 or deeper in B@5: A@3 is the whole next chain's outer part and nothing drops.
    EXPECT_FALSE(trimLeafChain(scope, kA3, kB5, next, slice));
}

TEST_F(TrimLeafChainTest, PartialSuffixKeepsTheSharedOuterMethods) {
    // next = B@5 < A@3 < root@10 and before = A@7 < root@10 share root@10 only.
    ASSERT_TRUE(trimLeafChain(scope, kB5, kA7, next, slice));
    EXPECT_FALSE(slice.root_bci_unknown);
    ASSERT_EQ(1, slice.count);
    ASSERT_EQ(2, slice.first);
    EXPECT_EQ(method(1), next[slice.first].method);
    EXPECT_EQ(10, next[slice.first].bci);
}

TEST_F(TrimLeafChainTest, SharedPartKeepsInnerMethodsOfTheSharedSuffix) {
    // next = D@2 < B@5 < A@3 < root@10 and before = B@5 < A@3 < root@10 share three frames.
    ASSERT_TRUE(trimLeafChain(scope, kD2, kB5, next, slice));
    EXPECT_FALSE(slice.root_bci_unknown);
    ASSERT_EQ(3, slice.count);
    ASSERT_EQ(1, slice.first);
    EXPECT_EQ(method(3), next[slice.first].method);
    EXPECT_EQ(method(2), next[slice.first + 1].method);
    EXPECT_EQ(method(1), next[slice.first + 2].method);
}

TEST_F(TrimLeafChainTest, NothingSharedReportsTheRootWithUnknownBci) {
    ASSERT_TRUE(trimLeafChain(scope, kB5, kC1, next, slice));
    EXPECT_TRUE(slice.root_bci_unknown);
    ASSERT_EQ(1, slice.count);
    ASSERT_EQ(2, slice.first);
    EXPECT_EQ(method(1), next[slice.first].method);
}

TEST_F(TrimLeafChainTest, RootAtTwoCallSitesIsNotShared) {
    ASSERT_TRUE(trimLeafChain(scope, kRoot10, kRoot20, next, slice));
    EXPECT_TRUE(slice.root_bci_unknown);
    EXPECT_EQ(1, slice.count);
    EXPECT_EQ(0, slice.first);
}

TEST_F(TrimLeafChainTest, MissingBeforeScopeReportsTheRoot) {
    ASSERT_TRUE(trimLeafChain(scope, kB5, 0, next, slice));
    EXPECT_TRUE(slice.root_bci_unknown);
    EXPECT_EQ(1, slice.count);
    EXPECT_EQ(2, slice.first);
    ASSERT_TRUE(trimLeafChain(scope, kB5, -1, next, slice));
    EXPECT_TRUE(slice.root_bci_unknown);
}

TEST_F(TrimLeafChainTest, ChainTooLongToCompareIsLeftAlone) {
    FakeRecord deep[kMaxLeafChain + 1];
    for (int i = 0; i <= kMaxLeafChain; i++) {
        deep[i] = {i == kMaxLeafChain ? 0 : i + 2, i + 1, 0};
    }
    FakeScope deep_scope(deep);
    EXPECT_FALSE(trimLeafChain(deep_scope, 1, 2, next, slice));
    EXPECT_FALSE(trimLeafChain(deep_scope, 2, 1, next, slice));
}

namespace {
// Sentinels as HotSpot lays them out, then real PcDescs.
const PcDesc kPcDescs[] = {
    {-1, 0, 0, 0}, {16, 100, 0, 0}, {32, 200, 0, 0}, {48, 0, 0, 0}, {0x7fffffff, 0, 0, 0},
};
const PcDesc* const kEnd = kPcDescs + 5;
}  // namespace

TEST(PcDescLookupTest, ExactMatchHasNoNeighbour) {
    ScopeLookup r = PcDesc::lookup(kPcDescs, kEnd, 32);
    EXPECT_EQ(200, r.offset);
    EXPECT_EQ(-1, r.before);
    EXPECT_FALSE(r.inexact);
}

TEST(PcDescLookupTest, BetweenTwoPcDescsReturnsBothNeighbours) {
    ScopeLookup r = PcDesc::lookup(kPcDescs, kEnd, 20);
    EXPECT_EQ(200, r.offset);
    EXPECT_EQ(100, r.before);
    EXPECT_TRUE(r.inexact);
}

TEST(PcDescLookupTest, JustAboveAPcDescTakesItAsBefore) {
    ScopeLookup r = PcDesc::lookup(kPcDescs, kEnd, 17);
    EXPECT_EQ(100, r.before);
    ScopeLookup lo = PcDesc::lookup(kPcDescs, kEnd, 31);
    EXPECT_EQ(100, lo.before);
    EXPECT_EQ(200, lo.offset);
}

TEST(PcDescLookupTest, BelowTheFirstRealPcDescHasTheNullSentinelBefore) {
    ScopeLookup r = PcDesc::lookup(kPcDescs, kEnd, 0);
    EXPECT_EQ(100, r.offset);
    EXPECT_EQ(0, r.before);
    EXPECT_TRUE(r.inexact);
}

TEST(PcDescLookupTest, AboveTheLastRealPcDescHasANullScopeNext) {
    ScopeLookup r = PcDesc::lookup(kPcDescs, kEnd, 60);
    EXPECT_EQ(0, r.offset);
    EXPECT_EQ(0, r.before);
    EXPECT_TRUE(r.inexact);
}

TEST(PcDescLookupTest, TableWithoutSentinelsHasNoBeforeBelowItsFirstEntry) {
    ScopeLookup r = PcDesc::lookup(kPcDescs + 1, kEnd - 1, 8);
    EXPECT_EQ(100, r.offset);
    EXPECT_EQ(-1, r.before);
    EXPECT_TRUE(r.inexact);
}

TEST(PcDescLookupTest, PastTheEndOfATableWithoutSentinelHasNoNext) {
    ScopeLookup r = PcDesc::lookup(kPcDescs + 1, kEnd - 2, 40);
    EXPECT_EQ(-1, r.offset);
    EXPECT_EQ(200, r.before);
    EXPECT_TRUE(r.inexact);
}
