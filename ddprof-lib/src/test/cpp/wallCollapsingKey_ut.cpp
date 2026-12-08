/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include "threadLocalData.h"
#include "threadLocalData.inline.h"

namespace {
constexpr u64 PC = 0x1000;
constexpr u64 SP = 0x2000;
constexpr u32 EPOCH = 7;
constexpr u64 SPAN = 0x3000;
constexpr u64 ROOT = 0x4000;
constexpr u64 CACHED_TRACE = 42;

// Frees the instance on every exit, ASSERTs included.
struct OwnedThread {
  ProfiledThread* thread = ProfiledThread::forTid(321);
  ~OwnedThread() { ProfiledThread::deleteForTest(thread); }
};

u64 lookup(ProfiledThread* thread) {
  return thread->lookupWallclockCallTraceId(PC, SP, EPOCH, true, SPAN, ROOT);
}
}

// A carrier that runs another virtual thread's task at the same PC and SP must unwind:
// the cached stack belongs to the previous task.
TEST(WallCollapsingKeyTest, TaskIdChangeMissesTheCache) {
  OwnedThread owned;
  ProfiledThread* thread = owned.thread;
  thread->setCpaTaskId(2);
  ASSERT_EQ(0u, lookup(thread));
  thread->recordCallTraceId(CACHED_TRACE);
  ASSERT_EQ(CACHED_TRACE, lookup(thread)) << "the same task collapses";

  thread->setCpaTaskId(3);
  EXPECT_EQ(0u, lookup(thread)) << "another task must not reuse the cached stack";
  thread->recordCallTraceId(CACHED_TRACE + 1);
  EXPECT_EQ(CACHED_TRACE + 1, lookup(thread)) << "the new task's stack is cached";
}
