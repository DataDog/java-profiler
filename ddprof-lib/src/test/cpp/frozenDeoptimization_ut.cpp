/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <array>
#include <cstddef>
#include "hotspot/vmStructs.h"
#include "vmEntry.h"

class VMStructsTestAccessor {
public:
    static std::array<offset*, 8> deoptimizationOffsets() {
        return {{&VMStructs::_nmethod_orig_pc_offset,
                 &VMStructs::_nmethod_deopt_handler_address,
                 &VMStructs::_nmethod_deopt_mh_handler_address,
                 &VMStructs::_nmethod_deopt_handler_offset,
                 &VMStructs::_nmethod_deopt_mh_handler_offset,
                 &VMStructs::_code_address, &VMStructs::_code_offset,
                 &VMStructs::_blob_size_offset}};
    }
};

// Scoped HotSpot major version: only JDK 26+ may export a single deopt handler entry.
class VMTestAccessor {
    bool _old_hotspot = VM::_hotspot;
    int _old_version = VM::_hotspot_version;

public:
    explicit VMTestAccessor(int version) { VM::_hotspot = true; VM::_hotspot_version = version; }
    ~VMTestAccessor() { VM::_hotspot = _old_hotspot; VM::_hotspot_version = _old_version; }
    VMTestAccessor(const VMTestAccessor&) = delete;
    VMTestAccessor& operator=(const VMTestAccessor&) = delete;
};

namespace {

constexpr uintptr_t call_size = VMNMethod::deoptHandlerCallSize;

// The same recovery code must handle absolute handler addresses on JDK 21/22
// and relative offsets on JDK 23+, with a single handler entry on JDK 26+.
class FrozenDeoptimizationTest : public ::testing::TestWithParam<int> {
protected:
    struct Metadata {
        int size;
        int original_slot;
        const void* code;
        const void* handler;
        const void* mh_handler;
        int handler_offset;
        int mh_handler_offset;
        int code_offset;
    };

    alignas(16) char blob[512] = {};
    uintptr_t stack[16] = {};
    std::array<offset*, 8> fields = VMStructsTestAccessor::deoptimizationOffsets();
    std::array<offset, 8> saved;
    VMTestAccessor jdk{GetParam() == 0 ? 21 : GetParam() == 1 ? 23 : 26};

    void SetUp() override {
        for (size_t i = 0; i < fields.size(); i++) saved[i] = *fields[i];
        *fields[0] = offsetof(Metadata, original_slot);
        *fields[1] = GetParam() ? -1 : offsetof(Metadata, handler);
        *fields[2] = GetParam() ? -1 : offsetof(Metadata, mh_handler);
        *fields[3] = GetParam() ? offsetof(Metadata, handler_offset) : -1;
        *fields[4] = GetParam() == 1 ? offsetof(Metadata, mh_handler_offset) : -1;
        *fields[5] = GetParam() ? -1 : offsetof(Metadata, code);
        *fields[6] = GetParam() ? offsetof(Metadata, code_offset) : -1;
        *fields[7] = offsetof(Metadata, size);
        metadata().size = sizeof(blob);
        metadata().original_slot = 0;
        metadata().code = blob + 128;
        metadata().handler = blob + 256;
        metadata().mh_handler = blob + 288;
        metadata().handler_offset = 256;
        metadata().mh_handler_offset = 288;
        metadata().code_offset = 128;
        stack[4] = (uintptr_t)(blob + 160);
    }

    void TearDown() override {
        for (size_t i = 0; i < fields.size(); i++) *fields[i] = saved[i];
    }

    Metadata& metadata() { return *(Metadata*)blob; }

    const void* resolve(const void* pc) {
        return ((VMNMethod*)blob)->originalPC(pc, (uintptr_t)&stack[4],
                                            (uintptr_t)&stack[0], (uintptr_t)&stack[12]);
    }
};

TEST_P(FrozenDeoptimizationTest, LeavesOrdinaryReturnPcUnchanged) {
    EXPECT_EQ(blob + 176, resolve(blob + 176));
}

TEST_P(FrozenDeoptimizationTest, RestoresNormalAndMethodHandleHandlersAtSlotZero) {
    EXPECT_EQ(blob + 160, resolve(blob + 256));
    if (GetParam() != 2) EXPECT_EQ(blob + 160, resolve(blob + 288));
}

TEST_P(FrozenDeoptimizationTest, UsesByteOffsetFromUnextendedSp) {
    metadata().original_slot = 2 * sizeof(uintptr_t);
    stack[4] = 0;
    stack[6] = (uintptr_t)(blob + 176);
    EXPECT_EQ(blob + 176, resolve(blob + 256));
}

TEST_P(FrozenDeoptimizationTest, AcceptsLastSlotButRejectsReadAcrossFrameEnd) {
    metadata().original_slot = 7 * sizeof(uintptr_t);
    stack[11] = (uintptr_t)(blob + 176);
    EXPECT_EQ(blob + 176, resolve(blob + 256));
    metadata().original_slot++;
    EXPECT_EQ(nullptr, resolve(blob + 256));
    metadata().original_slot = 8 * sizeof(uintptr_t);
    EXPECT_EQ(nullptr, resolve(blob + 256));
}

TEST_P(FrozenDeoptimizationTest, RejectsNegativeAndUnalignedOffsets) {
    metadata().original_slot = -1;
    EXPECT_EQ(nullptr, resolve(blob + 256));
    metadata().original_slot = 1;
    EXPECT_EQ(nullptr, resolve(blob + 256));
}

TEST_P(FrozenDeoptimizationTest, RejectsJvmciReturnPcAfterHandlerCall) {
    EXPECT_EQ(nullptr, resolve(blob + 256 + call_size));
    if (GetParam() != 2) EXPECT_EQ(nullptr, resolve(blob + 288 + call_size));
    EXPECT_EQ(blob + 256 + call_size + 4, resolve(blob + 256 + call_size + 4)) << "only the call's return PC";
}

TEST_P(FrozenDeoptimizationTest, AbsentHandlerMatchesNoPc) {
    if (GetParam() != 0) GTEST_SKIP() << "only absolute handler addresses can be null";
    const void* after_null_call = reinterpret_cast<const void*>(call_size);
    metadata().mh_handler = nullptr;
    EXPECT_EQ(after_null_call, resolve(after_null_call));
    EXPECT_EQ(blob + 160, resolve(blob + 256));
    EXPECT_EQ(nullptr, resolve(blob + 256 + call_size));
    metadata().mh_handler = blob + 288;
    metadata().handler = nullptr;
    EXPECT_EQ(blob + 160, resolve(blob + 288));
    EXPECT_EQ(nullptr, resolve(blob + 288 + call_size));
    metadata().mh_handler = nullptr;
    EXPECT_EQ(after_null_call, resolve(after_null_call));
    EXPECT_EQ(blob + 256, resolve(blob + 256));
}

TEST_P(FrozenDeoptimizationTest, RejectsInvalidFrameBounds) {
    auto* nm = (VMNMethod*)blob;
    uintptr_t low = (uintptr_t)&stack[0];
    uintptr_t sp = (uintptr_t)&stack[4];
    EXPECT_EQ(nullptr, nm->originalPC(blob + 256, sp, sp + 8, sp + 64));
    EXPECT_EQ(nullptr, nm->originalPC(blob + 256, sp, low, sp - 8));
    EXPECT_EQ(nullptr, nm->originalPC(blob + 256, sp, low, sp));
}

TEST_P(FrozenDeoptimizationTest, RejectsHandlerNullMetadataAndForeignSavedPcs) {
    for (const void* pc : std::array<const void*, 5>{{nullptr, blob + 256, GetParam() == 2 ? blob + 256 : blob + 288,
                                                   blob + 16, blob + sizeof(blob)}}) {
        stack[4] = (uintptr_t)pc;
        EXPECT_EQ(nullptr, resolve(blob + 256));
    }
}

TEST_P(FrozenDeoptimizationTest, MissingMetadataDeclinesRecovery) {
    *fields[0] = -1;
    EXPECT_EQ(nullptr, resolve(blob + 256));
    *fields[0] = offsetof(Metadata, original_slot);
    *fields[1] = *fields[2] = *fields[3] = *fields[4] = -1;
    EXPECT_EQ(nullptr, resolve(blob + 256));
}

TEST_P(FrozenDeoptimizationTest, PartialHandlerMetadataDeclinesRecovery) {
    if (GetParam() == 0) {
        *fields[2] = -1;
        EXPECT_EQ(nullptr, resolve(blob + 256));
        *fields[2] = offsetof(Metadata, mh_handler);
        *fields[1] = -1;
        EXPECT_EQ(nullptr, resolve(blob + 288));
    } else if (GetParam() == 1) {
        *fields[4] = -1;
        EXPECT_EQ(nullptr, resolve(blob + 256));
    } else {
        VMTestAccessor jdk25(25);
        EXPECT_EQ(nullptr, resolve(blob + 256)) << "a single handler entry is JDK 26+ only";
    }
}

INSTANTIATE_TEST_SUITE_P(HandlerLayouts, FrozenDeoptimizationTest, ::testing::Values(0, 1, 2));

} // namespace
