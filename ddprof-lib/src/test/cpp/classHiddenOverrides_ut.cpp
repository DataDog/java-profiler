/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */
#include <gtest/gtest.h>

#include "flightRecorder.h"

// ClassHiddenOverrides directly: Recording cannot be constructed in a plain
// gtest binary (its constructor needs a live JVMTI environment), so the
// sorted-vector overrides table is exercised on its own.

// find() must return true and fill `*value` on a hit, and return false on a
// miss without touching `*value` (it enters poisoned).
static bool hit(const ClassHiddenOverrides &overrides, u32 class_id, bool *value) {
    *value = !*value;
    bool poisoned = *value;
    bool found = overrides.find(class_id, value);
    if (!found) {
        EXPECT_EQ(poisoned, *value) << "a miss must not touch *value for id " << class_id;
    }
    return found;
}

TEST(ClassHiddenOverridesTest, EmptyTableMisses) {
    ClassHiddenOverrides overrides;
    ASSERT_TRUE(overrides.empty());
    bool value = false;
    EXPECT_FALSE(hit(overrides, 1, &value));
    EXPECT_FALSE(hit(overrides, 0, &value));
}

TEST(ClassHiddenOverridesTest, OutOfOrderInsertsStaySortedAndResolvePerId) {
    ClassHiddenOverrides overrides;
    overrides.set(5, true);
    overrides.set(1, false);
    overrides.set(3, true);

    ASSERT_FALSE(overrides.empty());
    bool value = false;
    EXPECT_TRUE(hit(overrides, 5, &value));
    EXPECT_TRUE(value);
    EXPECT_TRUE(hit(overrides, 1, &value));
    EXPECT_FALSE(value);
    EXPECT_TRUE(hit(overrides, 3, &value));
    EXPECT_TRUE(value);
    EXPECT_FALSE(hit(overrides, 2, &value));
    EXPECT_FALSE(hit(overrides, 4, &value));
    EXPECT_FALSE(hit(overrides, 6, &value));
}

TEST(ClassHiddenOverridesTest, SettingTheSameIdOverwritesWithoutGrowing) {
    ClassHiddenOverrides overrides;
    overrides.set(7, true);
    overrides.set(7, false);
    overrides.set(7, true);

    ASSERT_EQ(1u, overrides.size());
    bool value = false;
    EXPECT_TRUE(hit(overrides, 7, &value));
    EXPECT_TRUE(value);
}

TEST(ClassHiddenOverridesTest, MissBetweenAndAboveExistingIds) {
    ClassHiddenOverrides overrides;
    overrides.set(3, false);
    overrides.set(9, true);

    bool value = true;
    EXPECT_TRUE(hit(overrides, 9, &value));
    EXPECT_TRUE(value);
    EXPECT_FALSE(hit(overrides, 4, &value));
    EXPECT_FALSE(hit(overrides, 8, &value));
    EXPECT_FALSE(hit(overrides, 10, &value));
    EXPECT_FALSE(hit(overrides, UINT32_MAX, &value));
}

TEST(ClassHiddenOverridesTest, ExtremeIdsUpdateInPlace) {
    ClassHiddenOverrides overrides;
    overrides.set(UINT32_MAX, true);
    overrides.set(0, false);
    ASSERT_EQ(2u, overrides.size());

    bool value = false;
    EXPECT_TRUE(hit(overrides, UINT32_MAX, &value));
    EXPECT_TRUE(value);
    EXPECT_TRUE(hit(overrides, 0, &value));
    EXPECT_FALSE(value);

    // Updating the last and first entries of the table must not grow it.
    overrides.set(UINT32_MAX, false);
    overrides.set(0, true);
    EXPECT_EQ(2u, overrides.size());
    EXPECT_TRUE(hit(overrides, UINT32_MAX, &value));
    EXPECT_FALSE(value);
    EXPECT_TRUE(hit(overrides, 0, &value));
    EXPECT_TRUE(value);
}

TEST(ClassHiddenOverridesTest, DescendingInsertsStaySortedAcrossGrowth) {
    // 200 descending ids force several vector reallocations through the
    // CountingAllocator (200 inserts into a growing std::vector must
    // reallocate); every id must still resolve to its own value.
    ClassHiddenOverrides overrides;
    for (u32 i = 200; i >= 1; i--) {
        overrides.set(i, (i % 2) == 1);
    }
    ASSERT_EQ(200u, overrides.size());
    bool value = false;
    for (u32 i = 200; i >= 1; i--) {
        ASSERT_TRUE(hit(overrides, i, &value)) << "id " << i;
        EXPECT_EQ((i % 2) == 1, value) << "id " << i;
    }
    EXPECT_FALSE(hit(overrides, 201, &value));
    EXPECT_FALSE(hit(overrides, 0, &value));
}

// Lookup is constructible without a JVMTI environment (existing tests do it),
// so the recordClassHidden/isClassHidden guards are exercised here too.
class LookupClassHiddenAccessor {
public:
    static void recordClassHidden(Lookup &lookup, u32 class_id,
                                  const char *stored_name, size_t stored_name_len,
                                  bool hidden, bool authoritative) {
        lookup.recordClassHidden(class_id, stored_name, stored_name_len, hidden,
                                 authoritative);
    }
};

TEST(LookupClassHiddenTest, RecordsOnlyAuthoritativeDisagreements) {
    MethodMap method_map;
    StringDictionary classes;
    ClassHiddenOverrides overrides;
    Lookup lookup(/*rec=*/nullptr, &method_map, &classes, &overrides);

    // Non-authoritative verdicts are skipped entirely.
    bool value = true;
    LookupClassHiddenAccessor::recordClassHidden(
        lookup, 11, "com/example/Foo$$Lambda$1", strlen("com/example/Foo$$Lambda$1"),
        true, /*authoritative=*/false);
    EXPECT_FALSE(overrides.find(11, &value));

    // A verdict that agrees with the name heuristic is not stored.
    LookupClassHiddenAccessor::recordClassHidden(
        lookup, 12, "com/example/Foo$$Lambda.0x1234",
        strlen("com/example/Foo$$Lambda.0x1234"), true, /*authoritative=*/true);
    EXPECT_FALSE(overrides.find(12, &value));

    // A disagreement is stored; class_id 0 is never stored.
    LookupClassHiddenAccessor::recordClassHidden(
        lookup, 13, "com/example/CustomHidden", strlen("com/example/CustomHidden"),
        true, /*authoritative=*/true);
    ASSERT_TRUE(overrides.find(13, &value));
    EXPECT_TRUE(value);
    LookupClassHiddenAccessor::recordClassHidden(
        lookup, 0, "com/example/CustomHidden", strlen("com/example/CustomHidden"),
        true, /*authoritative=*/true);
    EXPECT_EQ(1u, overrides.size());

    // A hidden=false verdict that disagrees with the name heuristic is stored
    // too (an ordinary verdict on a name-shaped-hidden class; the .0x shape is
    // hidden under any version and VM, so the case is independent of ambient
    // VM::_java_version/_openj9 globals).
    LookupClassHiddenAccessor::recordClassHidden(
        lookup, 14, "com/example/Foo$$Lambda.0x1234",
        strlen("com/example/Foo$$Lambda.0x1234"), false,
        /*authoritative=*/true);
    ASSERT_TRUE(overrides.find(14, &value));
    EXPECT_FALSE(value);
    EXPECT_EQ(2u, overrides.size());

    // A hidden=false verdict that agrees with the heuristic is not stored.
    LookupClassHiddenAccessor::recordClassHidden(
        lookup, 15, "com/example/Normal", strlen("com/example/Normal"), false,
        /*authoritative=*/true);
    EXPECT_FALSE(overrides.find(15, &value));
    EXPECT_EQ(2u, overrides.size());
}

TEST(LookupClassHiddenTest, IsClassHiddenFallsBackToNameOnMiss) {
    MethodMap method_map;
    StringDictionary classes;
    ClassHiddenOverrides overrides;
    Lookup lookup(/*rec=*/nullptr, &method_map, &classes, &overrides);
    // Unoverridden ids use the name heuristic, empty table included.
    EXPECT_TRUE(lookup.isClassHidden(50, "com/example/Bar$$Lambda.0x1234"));
    EXPECT_FALSE(lookup.isClassHidden(51, "com/example/Normal"));

    // A null table behaves the same way.
    Lookup no_table(/*rec=*/nullptr, &method_map, &classes);
    EXPECT_TRUE(no_table.isClassHidden(52, "com/example/Bar$$Lambda.0x1234"));
    EXPECT_FALSE(no_table.isClassHidden(53, "com/example/Normal"));
}
