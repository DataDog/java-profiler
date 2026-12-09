/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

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
