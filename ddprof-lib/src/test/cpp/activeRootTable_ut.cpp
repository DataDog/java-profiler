/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <atomic>
#include <memory>
#include <thread>
#include <vector>
#include "activeRootTable.h"
#include "counters.h"
#include "threadLocalData.h"

namespace {

// Distinct per test so a leaked slot from one test cannot satisfy another's assertion.
constexpr u64 ROOT_BASE = 0x5eed000000000000ULL;

ActiveRootSlot *group(u64 root) { return ActiveRootTable::groupFor(root); }

// The word of the slot root owns in its group, or 0 when it owns none.
u64 ownedWord(u64 root) {
  u64 fp = ActiveRootTable::fingerprint(root);
  for (u32 way = 0; way < ActiveRootTable::WAYS; way++) {
    u64 w = group(root)[way].word.load();
    if (ActiveRootTable::owners(w) != 0 && (w >> 32) == fp) {
      return w;
    }
  }
  return 0;
}

// Number of slots in root's group whose word carries root's fingerprint.
int slotsHolding(u64 root) {
  int held = 0;
  for (u32 way = 0; way < ActiveRootTable::WAYS; way++) {
    u64 w = group(root)[way].word.load();
    held += (ActiveRootTable::owners(w) != 0 && (w >> 32) == ActiveRootTable::fingerprint(root));
  }
  return held;
}

u64 groupAliens(u64 root) { return ActiveRootTable::aliens(group(root)->meta.load()); }

bool groupIdle(u64 root) {
  for (u32 way = 0; way < ActiveRootTable::WAYS; way++) {
    if (group(root)[way].word.load() != 0) {
      return false;
    }
  }
  return group(root)->meta.load() == 0;
}

// `count` roots of `root`'s group with distinct fingerprints, `root` first.
std::vector<u64> sameGroupRoots(u64 root, size_t count) {
  std::vector<u64> roots{root};
  for (u64 candidate = root + 1; roots.size() < count; candidate++) {
    bool distinct = true;
    for (u64 r : roots) {
      distinct = distinct && ActiveRootTable::fingerprint(r) != ActiveRootTable::fingerprint(candidate);
    }
    if (distinct && group(candidate) == group(root)) {
      roots.push_back(candidate);
    }
  }
  return roots;
}

struct ProfiledThreadDeleter {
  void operator()(ProfiledThread *thread) const { ProfiledThread::deleteForTest(thread); }
};

class ActiveRootTableTest : public ::testing::Test {
protected:
  void SetUp() override { ActiveRootTable::setEnabled(true); }
  void TearDown() override { ActiveRootTable::setEnabled(false); }
};

} // namespace

TEST_F(ActiveRootTableTest, TransitionCountsThreadsOnTheSameRoot) {
  const u64 root = ROOT_BASE + 1;
  ActiveRootRef a, b, c;
  ActiveRootTable::transition(a, root);
  EXPECT_EQ(1u, ActiveRootTable::activeCount(a));
  ActiveRootTable::transition(b, root);
  ActiveRootTable::transition(c, root);
  EXPECT_EQ(3u, ActiveRootTable::activeCount(a));
  EXPECT_EQ(3u, ActiveRootTable::activeCount(c));
  EXPECT_EQ(root, a.root);

  // Moving one thread to another root decrements the old slot and counts it on the new one.
  const u64 other = ROOT_BASE + 2;
  ActiveRootTable::transition(c, other);
  EXPECT_EQ(2u, ActiveRootTable::activeCount(a));
  EXPECT_EQ(1u, ActiveRootTable::activeCount(c));

  ActiveRootTable::clear(a);
  ActiveRootTable::clear(b);
  ActiveRootTable::clear(c);
  EXPECT_TRUE(groupIdle(root));
  EXPECT_TRUE(groupIdle(other));
}

TEST_F(ActiveRootTableTest, SameRootTransitionIsSkipped) {
  const u64 root = ROOT_BASE + 3;
  ActiveRootRef a;
  ActiveRootTable::transition(a, root);
  ActiveRootSlot *slot = a.slot;
  // Child-span activations re-set the same root: they must not count the thread twice.
  ActiveRootTable::transition(a, root);
  ActiveRootTable::transition(a, root);
  EXPECT_EQ(slot, a.slot);
  EXPECT_EQ(1u, ActiveRootTable::owners(ownedWord(root)));
  ActiveRootTable::clear(a);
}

TEST_F(ActiveRootTableTest, ClearReleasesAndFreesSlotToZero) {
  const u64 root = ROOT_BASE + 4;
  ActiveRootRef a;
  ActiveRootTable::transition(a, root);
  ActiveRootSlot *slot = a.slot;
  ASSERT_NE(nullptr, slot);
  ActiveRootTable::clear(a);
  EXPECT_EQ(nullptr, a.slot);
  EXPECT_EQ(0u, a.root);
  EXPECT_EQ(0u, ActiveRootTable::activeCount(a));
  EXPECT_EQ(0u, slot->word.load()); // immediate free: the whole word, fingerprint included
  ActiveRootTable::clear(a);        // idempotent
  EXPECT_TRUE(groupIdle(root));
}

TEST_F(ActiveRootTableTest, RootsSharingAGroupKeepExactCounts) {
  // Four roots of one group: under direct mapping they would collide, here each gets a way.
  const std::vector<u64> roots = sameGroupRoots(ROOT_BASE + 5, 4);
  std::vector<ActiveRootRef> refs(2 * roots.size());
  for (size_t i = 0; i < refs.size(); i++) {
    ActiveRootTable::transition(refs[i], roots[i % roots.size()]);
  }
  for (size_t i = 0; i < refs.size(); i++) {
    EXPECT_FALSE(refs[i].alien);
    EXPECT_EQ(2u, ActiveRootTable::activeCount(refs[i])) << "root " << i % roots.size();
  }
  EXPECT_EQ(0u, groupAliens(roots[0]));
  for (ActiveRootRef &ref : refs) {
    ActiveRootTable::clear(ref);
  }
  EXPECT_TRUE(groupIdle(roots[0]));
}

TEST_F(ActiveRootTableTest, GroupOverflowReportsUnknownInsteadOfUndercount) {
  const std::vector<u64> roots = sameGroupRoots(ROOT_BASE + 6, ActiveRootTable::WAYS + 1);
  const u64 rival = roots.back();
  std::vector<ActiveRootRef> owners(ActiveRootTable::WAYS);
  for (u32 i = 0; i < ActiveRootTable::WAYS; i++) {
    ActiveRootTable::transition(owners[i], roots[i]);
    ASSERT_EQ(1u, ActiveRootTable::activeCount(owners[i]));
  }
  const long long contended = Counters::getCounter(CPA_ROOT_SLOT_CONTENDED);

  ActiveRootRef alien;
  ActiveRootTable::transition(alien, rival);
  EXPECT_TRUE(alien.alien);
  EXPECT_EQ(nullptr, alien.slot);
  EXPECT_EQ(1u, groupAliens(rival));
  EXPECT_EQ(contended + 1, Counters::getCounter(CPA_ROOT_SLOT_CONTENDED));
  // Every root of the group now reports 0 (unknown): no count there is trustworthy.
  for (ActiveRootRef &owner : owners) {
    EXPECT_EQ(0u, ActiveRootTable::activeCount(owner));
  }
  EXPECT_EQ(0u, ActiveRootTable::activeCount(alien));

  // A way frees and a second rival thread claims it. The first rival thread is still
  // uncounted, so reporting 1 here would claim false seriality.
  ActiveRootTable::clear(owners[0]);
  ActiveRootRef successor;
  ActiveRootTable::transition(successor, rival);
  EXPECT_FALSE(successor.alien);
  ASSERT_NE(nullptr, successor.slot);
  EXPECT_EQ(0u, ActiveRootTable::activeCount(successor));

  ActiveRootTable::clear(alien);
  EXPECT_EQ(0u, groupAliens(rival));
  EXPECT_EQ(1u, ActiveRootTable::activeCount(successor));
  EXPECT_EQ(1u, ActiveRootTable::activeCount(owners[1]));
  ActiveRootTable::clear(successor);
  for (ActiveRootRef &owner : owners) {
    ActiveRootTable::clear(owner);
  }
  EXPECT_TRUE(groupIdle(rival));
}

TEST_F(ActiveRootTableTest, OwnerCountSaturatesWithoutWrapping) {
  const u64 root = ROOT_BASE + 7;
  std::vector<ActiveRootRef> refs(ActiveRootTable::COUNT_MAX + 1);
  for (u64 i = 0; i < ActiveRootTable::COUNT_MAX; i++) {
    ActiveRootTable::transition(refs[i], root);
  }
  EXPECT_EQ(ActiveRootTable::COUNT_MAX, ActiveRootTable::activeCount(refs[0]));

  // One past the 16-bit maximum: an alien, never a second slot for the same root, and the
  // count does not wrap into the fingerprint.
  ActiveRootRef &extra = refs[ActiveRootTable::COUNT_MAX];
  ActiveRootTable::transition(extra, root);
  EXPECT_TRUE(extra.alien);
  EXPECT_EQ(1, slotsHolding(root));
  EXPECT_EQ(ActiveRootTable::COUNT_MAX, ActiveRootTable::owners(ownedWord(root)));
  EXPECT_EQ(ActiveRootTable::fingerprint(root), ownedWord(root) >> 32);
  EXPECT_EQ(0u, ActiveRootTable::activeCount(refs[0]));

  ActiveRootTable::clear(extra);
  EXPECT_EQ(ActiveRootTable::COUNT_MAX, ActiveRootTable::activeCount(refs[0]));
  for (ActiveRootRef &ref : refs) {
    ActiveRootTable::clear(ref);
  }
  EXPECT_TRUE(groupIdle(root));
}

TEST_F(ActiveRootTableTest, SaturatedAliensLeaveThreadUntrackedUntilItRetries) {
  const std::vector<u64> roots = sameGroupRoots(ROOT_BASE + 8, ActiveRootTable::WAYS + 1);
  const u64 rival = roots.back();
  std::vector<ActiveRootRef> owners(ActiveRootTable::WAYS);
  for (u32 i = 0; i < ActiveRootTable::WAYS; i++) {
    ActiveRootTable::transition(owners[i], roots[i]);
  }
  std::vector<ActiveRootRef> aliens(ActiveRootTable::COUNT_MAX);
  for (ActiveRootRef &ref : aliens) {
    ActiveRootTable::transition(ref, rival);
  }
  ASSERT_EQ(ActiveRootTable::COUNT_MAX, groupAliens(rival));

  const long long untracked_before = Counters::getCounter(CPA_ROOT_UNTRACKED);
  ActiveRootRef untracked;
  ActiveRootTable::transition(untracked, rival);
  EXPECT_EQ(nullptr, untracked.slot);
  EXPECT_FALSE(untracked.alien);
  EXPECT_EQ(rival, untracked.root);
  EXPECT_EQ(ActiveRootTable::COUNT_MAX, groupAliens(rival));
  // The same-root activation retries, so the counter counts attempts, not threads.
  ActiveRootTable::transition(untracked, rival);
  EXPECT_EQ(untracked_before + 2, Counters::getCounter(CPA_ROOT_UNTRACKED));

  // Once an alien leaves, the next same-root activation counts the thread.
  ActiveRootTable::clear(aliens.back());
  ActiveRootTable::transition(untracked, rival);
  EXPECT_TRUE(untracked.alien);
  EXPECT_EQ(ActiveRootTable::COUNT_MAX, groupAliens(rival));

  ActiveRootTable::clear(untracked);
  for (ActiveRootRef &ref : aliens) {
    ActiveRootTable::clear(ref);
  }
  EXPECT_EQ(0u, groupAliens(rival));
  EXPECT_EQ(1u, ActiveRootTable::activeCount(owners[0]));
  for (ActiveRootRef &owner : owners) {
    ActiveRootTable::clear(owner);
  }
  EXPECT_TRUE(groupIdle(rival));
}

TEST_F(ActiveRootTableTest, DisabledTableOnlyReleases) {
  const u64 root = ROOT_BASE + 9;
  ActiveRootRef held, late;
  ActiveRootTable::transition(held, root);

  ActiveRootTable::setEnabled(false);
  ActiveRootTable::transition(late, root);
  EXPECT_EQ(nullptr, late.slot);
  EXPECT_EQ(root, late.root);
  EXPECT_EQ(1u, ActiveRootTable::owners(ownedWord(root)));
  // A held slot is still released while disabled, or stop() would leak counts.
  ActiveRootTable::clear(held);
  EXPECT_TRUE(groupIdle(root));

  // Re-enabled: the next same-root activation counts the thread that was skipped.
  ActiveRootTable::setEnabled(true);
  ActiveRootTable::transition(late, root);
  EXPECT_NE(nullptr, late.slot);
  EXPECT_EQ(1u, ActiveRootTable::activeCount(late));
  ActiveRootTable::clear(late);
  EXPECT_TRUE(groupIdle(root));
}

TEST_F(ActiveRootTableTest, ProfiledThreadDestructionReleasesSlot) {
  const u64 root = ROOT_BASE + 10;
  std::unique_ptr<ProfiledThread, ProfiledThreadDeleter> survivor(ProfiledThread::forTid(1));
  ProfiledThread *dying = ProfiledThread::forTid(2);
  ActiveRootTable::transition(survivor->activeRoot(), root);
  ActiveRootTable::transition(dying->activeRoot(), root);
  ASSERT_EQ(2u, survivor->cpaActiveCount());

  ProfiledThread::deleteForTest(dying);
  EXPECT_EQ(1u, survivor->cpaActiveCount());
  ActiveRootTable::clear(survivor->activeRoot());
  EXPECT_TRUE(groupIdle(root));
}

TEST_F(ActiveRootTableTest, UnclaimAndResetReleasesSlotAndTaskId) {
  const u64 root = ROOT_BASE + 11;
  std::unique_ptr<ProfiledThread, ProfiledThreadDeleter> thread(ProfiledThread::forTid(3));
  ActiveRootTable::transition(thread->activeRoot(), root);
  thread->setCpaTaskId(42);
  ASSERT_EQ(1u, ActiveRootTable::owners(ownedWord(root)));

  // The pool hands this instance to another thread next, which must start uncounted.
  thread->unclaimAndResetForTest();
  EXPECT_TRUE(groupIdle(root));
  EXPECT_EQ(nullptr, thread->activeRoot().slot);
  EXPECT_EQ(0u, thread->activeRoot().root);
  EXPECT_EQ(0u, thread->cpaTaskId());
}

TEST_F(ActiveRootTableTest, ClearCpaStateReleasesAlienAndResetsTaskId) {
  const std::vector<u64> roots = sameGroupRoots(ROOT_BASE + 12, ActiveRootTable::WAYS + 1);
  std::vector<ActiveRootRef> owners(ActiveRootTable::WAYS);
  for (u32 i = 0; i < ActiveRootTable::WAYS; i++) {
    ActiveRootTable::transition(owners[i], roots[i]);
  }
  std::unique_ptr<ProfiledThread, ProfiledThreadDeleter> thread(ProfiledThread::forTid(4));
  ActiveRootTable::transition(thread->activeRoot(), roots.back());
  thread->setCpaTaskId(9);
  ASSERT_TRUE(thread->activeRoot().alien);

  thread->clearCpaState();
  EXPECT_FALSE(thread->activeRoot().alien);
  EXPECT_EQ(0u, groupAliens(roots[0]));
  EXPECT_EQ(0u, thread->cpaTaskId());
  for (ActiveRootRef &owner : owners) {
    ActiveRootTable::clear(owner);
  }
  EXPECT_TRUE(groupIdle(roots[0]));
}

TEST_F(ActiveRootTableTest, ConcurrentFirstActivationsNeverSplitARoot) {
  // Churn threads keep changing which ways are free, so racing claimers see different free
  // ways; without the group claim lock they would claim two slots for one root.
  constexpr int CLAIMERS = 6;
  constexpr int ROUNDS = 300;
  const std::vector<u64> roots = sameGroupRoots(ROOT_BASE + 13, ActiveRootTable::WAYS);
  const u64 target = roots[0];
  std::atomic<bool> stop{false};
  std::vector<std::thread> churn;
  for (size_t c = 1; c < roots.size(); c++) {
    churn.emplace_back([&, c] {
      ActiveRootRef ref;
      while (!stop.load()) {
        ActiveRootTable::transition(ref, roots[c]);
        ActiveRootTable::clear(ref);
      }
    });
  }
  int splits = 0;
  for (int round = 0; round < ROUNDS; round++) {
    std::vector<ActiveRootRef> refs(CLAIMERS);
    std::atomic<int> ready{0};
    std::vector<std::thread> claimers;
    for (int t = 0; t < CLAIMERS; t++) {
      claimers.emplace_back([&, t] {
        ready.fetch_add(1);
        while (ready.load() < CLAIMERS) {
        }
        ActiveRootTable::transition(refs[t], target);
      });
    }
    for (std::thread &t : claimers) {
      t.join();
    }
    splits += slotsHolding(target) > 1;
    for (ActiveRootRef &ref : refs) {
      // Churn holds at most three ways, so every claimer found a slot.
      EXPECT_EQ(static_cast<u32>(CLAIMERS), ActiveRootTable::activeCount(ref));
    }
    for (ActiveRootRef &ref : refs) {
      ActiveRootTable::clear(ref);
    }
  }
  stop.store(true);
  for (std::thread &t : churn) {
    t.join();
  }
  EXPECT_EQ(0, splits);
  EXPECT_TRUE(groupIdle(target));
}

TEST_F(ActiveRootTableTest, ConcurrentTransitionsKeepExactCounts) {
  constexpr int THREADS = 16;
  constexpr int ITERATIONS = 20000;
  // Six roots of one group (two more than its ways) plus "no root": claims, joins, alien
  // joins and releases all race.
  const std::vector<u64> group_roots = sameGroupRoots(ROOT_BASE + 14, ActiveRootTable::WAYS + 2);
  std::vector<u64> roots(group_roots);
  roots.push_back(0);
  const int root_count = static_cast<int>(roots.size());
  std::vector<ActiveRootRef> refs(THREADS);
  std::atomic<int> ready{0};
  std::atomic<int> cleared{0};
  std::vector<std::thread> workers;
  for (int t = 0; t < THREADS; t++) {
    workers.emplace_back([&, t] {
      ready.fetch_add(1);
      while (ready.load() < THREADS) {
      }
      for (int i = 0; i < ITERATIONS; i++) {
        ActiveRootTable::transition(refs[t], roots[(t + i) % root_count]);
      }
      // Everyone leaves before the deterministic final state: thread t ends on roots[t % 2].
      ActiveRootTable::clear(refs[t]);
      cleared.fetch_add(1);
      while (cleared.load() < THREADS) {
      }
      ActiveRootTable::transition(refs[t], roots[t % 2]);
    });
  }
  for (std::thread &w : workers) {
    w.join();
  }
  EXPECT_EQ(0u, groupAliens(roots[0]));
  EXPECT_EQ(1, slotsHolding(roots[0]));
  EXPECT_EQ(1, slotsHolding(roots[1]));
  EXPECT_EQ(static_cast<u32>(THREADS / 2), ActiveRootTable::activeCount(refs[0]));
  EXPECT_EQ(static_cast<u32>(THREADS / 2), ActiveRootTable::activeCount(refs[1]));
  for (ActiveRootRef &ref : refs) {
    ActiveRootTable::clear(ref);
  }
  EXPECT_TRUE(groupIdle(roots[0]));
}
