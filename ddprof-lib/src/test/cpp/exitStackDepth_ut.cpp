/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include <atomic>
#include <thread>
#include <vector>

#include "counters.h"
#include "taskBlockRecorder.h"

class ExitStackDepthTest : public ::testing::Test {
 protected:
  void SetUp() override { resetExitStartDepthsForTest(); }
  void TearDown() override { resetExitStartDepthsForTest(); }
};

TEST_F(ExitStackDepthTest, UncalibratedExitsSkipOnlyTheNativeFrame) {
  EXPECT_EQ(1, exitStartDepth(ExitStackKind::PARK));
  EXPECT_EQ(1, exitStartDepth(ExitStackKind::PAIRED));
}

TEST_F(ExitStackDepthTest, MarkerDepthIsTheIndexOfTheMarkerFrame) {
  const char* names[] = {"parkExit0", "parkExit", "invokeSpecial", kExitStackMarker, "run"};
  EXPECT_EQ(3, exitMarkerDepth(names, 5));
}

TEST_F(ExitStackDepthTest, MarkerDepthTakesTheInnermostMarker) {
  const char* names[] = {"a", "b", kExitStackMarker, "c", kExitStackMarker};
  EXPECT_EQ(2, exitMarkerDepth(names, 5));
}

TEST_F(ExitStackDepthTest, MarkerDepthIgnoresFramesPastCount) {
  const char* names[] = {"a", "b", "c", kExitStackMarker};
  EXPECT_EQ(-1, exitMarkerDepth(names, 3));
}

TEST_F(ExitStackDepthTest, MarkerDepthRejectsAbsentMarkerAndUnresolvedNames) {
  const char* names[] = {"a", "b", nullptr, "ddprofExitStackMarker2", "markerless"};
  EXPECT_EQ(-1, exitMarkerDepth(names, 5));
  EXPECT_EQ(-1, exitMarkerDepth(names, 0));
}

TEST_F(ExitStackDepthTest, MarkerInTheTwoInnermostFramesIsRejected) {
  const char* at_native[] = {kExitStackMarker, "b", "c"};
  const char* at_entry[] = {"a", kExitStackMarker, "c"};
  EXPECT_EQ(-1, exitMarkerDepth(at_native, 3));
  EXPECT_EQ(-1, exitMarkerDepth(at_entry, 3));
}

TEST_F(ExitStackDepthTest, DepthBelowTwoIsRejectedAndKeepsPreviousValue) {
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PARK, 7));
  EXPECT_FALSE(setExitStartDepth(ExitStackKind::PARK, 1));
  EXPECT_FALSE(setExitStartDepth(ExitStackKind::PARK, 0));
  EXPECT_FALSE(setExitStartDepth(ExitStackKind::PARK, -3));
  EXPECT_EQ(7, exitStartDepth(ExitStackKind::PARK));
  EXPECT_TRUE(setExitStartDepth(ExitStackKind::PARK, 2));
  EXPECT_EQ(2, exitStartDepth(ExitStackKind::PARK));
}

TEST_F(ExitStackDepthTest, KindsAreCalibratedIndependentlyAndReset) {
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PARK, 9));
  EXPECT_EQ(9, exitStartDepth(ExitStackKind::PARK));
  EXPECT_EQ(1, exitStartDepth(ExitStackKind::PAIRED));
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PAIRED, 12));
  EXPECT_EQ(9, exitStartDepth(ExitStackKind::PARK));
  EXPECT_EQ(12, exitStartDepth(ExitStackKind::PAIRED));
  resetExitStartDepthsForTest();
  EXPECT_EQ(1, exitStartDepth(ExitStackKind::PARK));
  EXPECT_EQ(1, exitStartDepth(ExitStackKind::PAIRED));
}

TEST_F(ExitStackDepthTest, StackStartCarriesTheCalibratedAnchorPerKind) {
  jmethodID park_anchor = reinterpret_cast<jmethodID>(0x10);
  jmethodID paired_anchor = reinterpret_cast<jmethodID>(0x20);
  StackStart uncalibrated = exitStackStart(ExitStackKind::PARK);
  EXPECT_EQ(1, uncalibrated.depth);
  EXPECT_FALSE(uncalibrated.anchored());

  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PARK, 6, park_anchor));
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PAIRED, 8, paired_anchor));
  StackStart park = exitStackStart(ExitStackKind::PARK);
  StackStart paired = exitStackStart(ExitStackKind::PAIRED);
  EXPECT_EQ(6, park.depth);
  EXPECT_TRUE(park.matches(park_anchor));
  EXPECT_FALSE(park.matches(paired_anchor));
  EXPECT_EQ(8, paired.depth);
  EXPECT_TRUE(paired.matches(paired_anchor));
  EXPECT_FALSE(paired.matches(park_anchor));
}

TEST_F(ExitStackDepthTest, AnchorsAtTheSameDepthAccumulateWithoutDuplicates) {
  jmethodID a = reinterpret_cast<jmethodID>(0x10);
  jmethodID b = reinterpret_cast<jmethodID>(0x20);
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PAIRED, 6, a));
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PAIRED, 6, b));
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PAIRED, 6, a));
  StackStart start = exitStackStart(ExitStackKind::PAIRED);
  EXPECT_EQ(a, start.anchors[0]);
  EXPECT_EQ(b, start.anchors[1]);
  EXPECT_EQ(nullptr, start.anchors[2]);
}

TEST_F(ExitStackDepthTest, ConcurrentProbesAtANewDepthKeepEveryAnchor) {
  constexpr int kProbes = StackStart::kMaxAnchors;
  constexpr int kRounds = 3000;
  for (int round = 0; round < kRounds; round++) {
    resetExitStartDepthsForTest();
    std::atomic<int> ready{0};
    std::vector<std::thread> probes;
    for (int p = 0; p < kProbes; p++) {
      probes.emplace_back([&ready, p] {
        ready.fetch_add(1);
        while (ready.load() < kProbes) std::this_thread::yield();
        setExitStartDepth(ExitStackKind::PARK, 6, reinterpret_cast<jmethodID>((p + 1) * 0x10));
      });
    }
    for (std::thread& probe : probes) probe.join();
    StackStart start = exitStackStart(ExitStackKind::PARK);
    ASSERT_EQ(6, start.depth) << "round " << round;
    for (int p = 0; p < kProbes; p++) {
      ASSERT_TRUE(start.matches(reinterpret_cast<jmethodID>((p + 1) * 0x10)))
          << "anchor " << p << " lost in round " << round;
    }
  }
}

TEST_F(ExitStackDepthTest, ANewDepthDropsTheAnchorsOfTheOldOne) {
  jmethodID a = reinterpret_cast<jmethodID>(0x10);
  jmethodID b = reinterpret_cast<jmethodID>(0x20);
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PAIRED, 6, a));
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PAIRED, 7, b));
  StackStart start = exitStackStart(ExitStackKind::PAIRED);
  EXPECT_EQ(7, start.depth);
  EXPECT_FALSE(start.matches(a));
  EXPECT_TRUE(start.matches(b));
}

TEST_F(ExitStackDepthTest, AnchorsBeyondTheCapacityAreDropped) {
  for (int i = 1; i <= StackStart::kMaxAnchors + 1; i++) {
    ASSERT_TRUE(setExitStartDepth(ExitStackKind::PAIRED, 6, reinterpret_cast<jmethodID>(i * 0x10)));
  }
  StackStart start = exitStackStart(ExitStackKind::PAIRED);
  EXPECT_TRUE(start.matches(reinterpret_cast<jmethodID>(StackStart::kMaxAnchors * 0x10)));
  EXPECT_FALSE(start.matches(reinterpret_cast<jmethodID>((StackStart::kMaxAnchors + 1) * 0x10)));
}

TEST_F(ExitStackDepthTest, RejectedDepthKeepsThePreviousAnchorsAndResetClearsThem) {
  jmethodID anchor = reinterpret_cast<jmethodID>(0x10);
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PARK, 6, anchor));
  EXPECT_FALSE(setExitStartDepth(ExitStackKind::PARK, 1, nullptr));
  EXPECT_TRUE(exitStackStart(ExitStackKind::PARK).matches(anchor));
  resetExitStartDepthsForTest();
  EXPECT_FALSE(exitStackStart(ExitStackKind::PARK).anchored());
}

TEST_F(ExitStackDepthTest, StackStartFromADepthHasNoAnchor) {
  StackStart start = 5;
  EXPECT_EQ(5, start.depth);
  EXPECT_FALSE(start.anchored());
  EXPECT_FALSE(start.matches(nullptr));
}

TEST_F(ExitStackDepthTest, DepthWithoutAnchorIsNotTrustedAndExitsStartAtOne) {
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PARK, 9));
  EXPECT_EQ(9, exitStartDepth(ExitStackKind::PARK));
  StackStart start = exitStackStart(ExitStackKind::PARK);
  EXPECT_EQ(1, start.depth);
  EXPECT_FALSE(start.anchored());
}

TEST_F(ExitStackDepthTest, AnchorOverflowIsCountedOncePerDroppedAnchor) {
  Counters::set(TASK_BLOCK_EXIT_ANCHOR_OVERFLOW, 0);
  for (int i = 1; i <= StackStart::kMaxAnchors; i++) {
    ASSERT_TRUE(setExitStartDepth(ExitStackKind::PAIRED, 6, reinterpret_cast<jmethodID>(i * 0x10)));
  }
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EXIT_ANCHOR_OVERFLOW));
  // A repeat of a stored anchor is not an overflow.
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PAIRED, 6, reinterpret_cast<jmethodID>(0x10)));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EXIT_ANCHOR_OVERFLOW));
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PAIRED, 6, reinterpret_cast<jmethodID>(0x990)));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EXIT_ANCHOR_OVERFLOW));
}

static ASGCT_CallFrame frameOf(uintptr_t method) {
  ASGCT_CallFrame frame{};
  frame.method_id = reinterpret_cast<jmethodID>(method);
  return frame;
}

TEST_F(ExitStackDepthTest, FindAnchorReturnsTheInnermostAnchorFrameInTheWindow) {
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PARK, 6, reinterpret_cast<jmethodID>(0x10)));
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PARK, 6, reinterpret_cast<jmethodID>(0x20)));
  StackStart start = exitStackStart(ExitStackKind::PARK);
  ASGCT_CallFrame at_depth[] = {frameOf(0x10), frameOf(0x99)};
  ASGCT_CallFrame shifted[] = {frameOf(0x98), frameOf(0x20), frameOf(0x10), frameOf(0x99)};
  EXPECT_EQ(0, start.findAnchor(at_depth, 2, 0, 2));
  EXPECT_EQ(1, start.findAnchor(shifted, 4, 0, 2));
}

TEST_F(ExitStackDepthTest, FindAnchorIgnoresAnchorsOutsideTheWindow) {
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PARK, 6, reinterpret_cast<jmethodID>(0x10)));
  StackStart start = exitStackStart(ExitStackKind::PARK);
  // An outer bridge frame far below the calibrated depth must not be trimmed at.
  ASGCT_CallFrame frames[] = {frameOf(0x98), frameOf(0x97), frameOf(0x96), frameOf(0x10),
                              frameOf(0x99)};
  EXPECT_EQ(-1, start.findAnchor(frames, 5, 0, 2));
  EXPECT_EQ(3, start.findAnchor(frames, 5, 1, 3));
  EXPECT_EQ(-1, start.findAnchor(frames, 5, 4, 6));
  // A negative lower bound starts at the innermost frame.
  ASGCT_CallFrame innermost[] = {frameOf(0x10), frameOf(0x99)};
  EXPECT_EQ(0, start.findAnchor(innermost, 2, -3, 1));
}

TEST_F(ExitStackDepthTest, FindAnchorNeedsAFrameBelowTheAnchor) {
  ASSERT_TRUE(setExitStartDepth(ExitStackKind::PARK, 6, reinterpret_cast<jmethodID>(0x10)));
  StackStart start = exitStackStart(ExitStackKind::PARK);
  ASGCT_CallFrame anchor_last[] = {frameOf(0x98), frameOf(0x10)};
  ASGCT_CallFrame absent[] = {frameOf(0x98), frameOf(0x99), frameOf(0x97)};
  EXPECT_EQ(-1, start.findAnchor(anchor_last, 2, 0, 2));
  EXPECT_EQ(-1, start.findAnchor(absent, 3, 0, 2));
  EXPECT_EQ(-1, start.findAnchor(anchor_last, 0, 0, 2));
}

TEST_F(ExitStackDepthTest, UnanchoredStartFindsNoAnchor) {
  StackStart start(5);
  ASGCT_CallFrame frames[] = {frameOf(0), frameOf(0x10)};
  EXPECT_EQ(-1, start.findAnchor(frames, 2, 0, 2));
}
