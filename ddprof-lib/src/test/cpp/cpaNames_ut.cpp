/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <cstdio>
#include <cstring>
#include "cpaNames.h"

namespace {

u32 internName(StringDictionary &dict, const char *prefix, int i) {
  char name[32];
  int length = snprintf(name, sizeof(name), "%s-%d", prefix, i);
  return internCpaName(&dict, name, static_cast<size_t>(length));
}

} // namespace

TEST(CpaNamesTest, CpaNamesStopAtTheirLimitAndLeaveRoomForContextAttributes) {
  StringDictionary dict;
  for (int i = 0; i < CPA_NAME_DICT_LIMIT; i++) {
    ASSERT_NE(0u, internName(dict, "task", i)) << i;
  }
  ASSERT_EQ(CPA_NAME_DICT_LIMIT, dict.activeSize());

  // Past the limit a new CPA name gets the null reference, but known names still resolve.
  EXPECT_EQ(0u, internName(dict, "task", CPA_NAME_DICT_LIMIT));
  EXPECT_EQ(CPA_NAME_DICT_LIMIT, dict.activeSize());
  u32 first = internName(dict, "task", 0);
  EXPECT_NE(0u, first);
  EXPECT_EQ(first, internName(dict, "task", 0));

  // Context attributes insert under their own 1 << 16 cap, which CPA names cannot reach.
  const char *attribute = "context-attribute";
  EXPECT_NE(0u, dict.bounded_lookup(attribute, strlen(attribute), 1 << 16));
  EXPECT_EQ(CPA_NAME_DICT_LIMIT + 1, dict.activeSize());
}
