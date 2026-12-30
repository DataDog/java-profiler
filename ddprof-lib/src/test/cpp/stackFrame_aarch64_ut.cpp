/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include "stackFrame.h"
#include <algorithm>
#include <iterator>
#include <vector>

#ifdef __aarch64__

// Assembler-verified AArch64 sequences from C1's subtype-check callers and
// MacroAssembler::call_VM_leaf_base. The pending pop belongs to the caller's
// temporary arguments, outside the nmethod's fixed frame size.
TEST(StackFrameArgumentsTest, C1SubtypeCheckDiscardsCallerArguments) {
    instruction_t code[] = {0xa9bf07e0, 0x94000000, 0xf84107e0};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 2, sp);
    EXPECT_EQ(0x1010u, sp);
}

TEST(StackFrameArgumentsTest, C1PairResultDiscardsCallerArguments) {
    instruction_t code[] = {0xa9bf07e0, 0x94000000, 0xa8c103e1};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 2, sp);
    EXPECT_EQ(0x1010u, sp);
}

TEST(StackFrameArgumentsTest, C1FarCallDiscardsCallerArguments) {
    instruction_t code[] = {0xa9bf07e0, 0x90000008, 0x91000108, 0xd63f0100, 0xf84107e0};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 4, sp);
    EXPECT_EQ(0x1010u, sp);
}

TEST(StackFrameArgumentsTest, VmLeafCallDiscardsTemporaryRegisters) {
    instruction_t code[] = {0xa9bf33e8, 0xd2824688, 0xf2aacf08, 0xf2c24688, 0xd63f0100, 0xa8c133e8};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 5, sp);
    EXPECT_EQ(0x1010u, sp);
}

TEST(StackFrameArgumentsTest, C1ArraycopyDiscardsArgumentsAndSavedArrays) {
    for (instruction_t branch : {0xb5000060u, 0x35000060u}) { // cbnz x0/w0, code + 7
        instruction_t code[] = {0xa9bf07e0, 0xa9bf07e0, 0x94000000, 0xa8c107e0,
                                branch, 0xa8c107e0, 0x14000002, 0xa8c107e0, 0xd503201f};
        StackFrame frame(nullptr);
        uintptr_t sp = 0x1000;
        frame.adjustSP(code, code + 3, sp);
        EXPECT_EQ(0x1020u, sp);
    }
}

TEST(StackFrameArgumentsTest, C1ArraycopyPreservesOuterSaveAcrossBranchAndBothPops) {
    // At cbnz and both branch restore sites, the inner 16 bytes are gone while the outer 16 remain.
    for (unsigned int reg : {0u, 8u}) {
        instruction_t push = 0xa9bf03e0u | ((reg + 1) << 10) | reg;
        instruction_t pop = 0xa8c103e0u | ((reg + 1) << 10) | reg;
        for (instruction_t base_branch : {0xb5000060u, 0x35000060u}) {
            SCOPED_TRACE(reg);
            instruction_t code[] = {push, push, 0x94000000, pop,
                                    base_branch | reg, pop, 0x14000002, pop, 0xd503201f};
            const struct { int pc_idx; uintptr_t expected_sp; } cases[] = {
                {3, 0x1020u},  // inner pop: both 16-byte saves live
                {4, 0x1010u},  // cbnz: outer 16-byte save still live
                {5, 0x1010u},  // fallthrough outer pop: still live
                {6, 0x1000u},  // after fallthrough pop: restored
                {7, 0x1010u},  // taken outer pop: still live
                {8, 0x1000u},  // after taken pop: restored
            };
            for (const auto& c : cases) {
                StackFrame frame(nullptr);
                uintptr_t sp = 0x1000;
                frame.adjustSP(code, code + c.pc_idx, sp);
                EXPECT_EQ(c.expected_sp, sp) << "pc_idx=" << c.pc_idx;
            }
        }
    }
    // Also works when far_call address setup precedes an indirect call.
    instruction_t far_code[] = {0xa9bf07e0, 0xa9bf07e0, 0x90000008, 0x91000108, 0xd63f0100,
                                0xa8c107e0, 0xb5000060, 0xa8c107e0, 0x14000002, 0xa8c107e0};
    for (int idx : {6, 7, 9}) {
        StackFrame frame(nullptr);
        uintptr_t sp = 0x1000;
        frame.adjustSP(far_code, far_code + idx, sp);
        EXPECT_EQ(0x1010u, sp) << "far_code idx=" << idx;
    }
}

TEST(StackFrameArgumentsTest, ArraycopyOuterPopRespectsWindowLimitsAndLeadingCall) {
    // Taken outer pop at +1024 bytes is recognized; +1028 bytes is outside the bounded window.
    for (instruction_t words : {256u, 257u}) {
        std::vector<instruction_t> code(words + 6, 0xd503201f);
        const instruction_t prefix[] = {0xa9bf07e0, 0xa9bf07e0, 0x94000000, 0xa8c107e0,
                                        0xb5000000u | (words << 5), 0xa8c107e0, 0x14000002};
        std::copy(std::begin(prefix), std::end(prefix), code.begin());
        code[4 + words] = 0xa8c107e0;
        StackFrame frame(nullptr);
        uintptr_t sp = 0x1000;
        frame.adjustSP(code.data(), code.data() + 4 + words, sp);
        EXPECT_EQ(words == 256u ? 0x1010u : 0x1000u, sp) << "words=" << words;
    }
    // A slow-path bl right before the taken outer pop must not mask the taken-branch match.
    instruction_t call_before_taken[] = {0xa9bf07e0, 0xa9bf07e0, 0x94000000, 0xa8c107e0,
                                         0xb5000060, 0xa8c107e0, 0x94000010, 0xa8c107e0};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(call_before_taken, call_before_taken + 7, sp);
    EXPECT_EQ(0x1010u, sp);

    // An unrelated post-index pop or cbnz without the arraycopy sequence must not adjust SP.
    instruction_t unrelated[] = {0xd503201f, 0xa8c107e0, 0xb5000040, 0xa8c107e0, 0xa8c17bfd};
    for (int idx : {1, 2, 3, 4}) {
        sp = 0x1000;
        frame.adjustSP(unrelated, unrelated + idx, sp);
        EXPECT_EQ(0x1000u, sp) << "unrelated idx=" << idx;
    }
}

TEST(StackFrameArgumentsTest, ArraycopyDecodesBranchOffsetsForHighRegisters) {
    // Registers >= 8 set bits [4:3] of Rt, which must not leak into the byte offset.
    for (unsigned int reg : {8u, 16u, 24u}) {
        instruction_t push = 0xa9bf03e0u | ((reg + 1) << 10) | reg;
        instruction_t pop = 0xa8c103e0u | ((reg + 1) << 10) | reg;
        for (instruction_t base_branch : {0xb5000060u, 0x35000060u}) {
            SCOPED_TRACE(reg);
            instruction_t code[] = {push, push, 0x94000000, pop,
                                    base_branch | reg, pop, 0x14000002, pop, 0xd503201f};
            StackFrame frame(nullptr);
            uintptr_t sp = 0x1000;
            frame.adjustSP(code, code + 3, sp);
            EXPECT_EQ(0x1020u, sp);
        }
    }
}

TEST(StackFrameArgumentsTest, ArraycopyRequiresTheOuterPopOnBothBranchPaths) {
    instruction_t code[] = {0xa9bf07e0, 0xa9bf07e0, 0x94000000, 0xa8c107e0,
                            0xb5000060, 0xa8c107e0, 0x14000002, 0xd503201f, 0xd503201f};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 3, sp);
    EXPECT_EQ(0x1010u, sp);
}

TEST(StackFrameArgumentsTest, ArraycopyRequiresTheBranchToUseThePoppedResult) {
    instruction_t code[] = {0xa9bf07e0, 0xa9bf07e0, 0x94000000, 0xa8c107e0,
                            0xb5000061, 0xa8c107e0, 0x14000002, 0xa8c107e0, 0xd503201f};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 3, sp);
    EXPECT_EQ(0x1010u, sp);
}

TEST(StackFrameArgumentsTest, ArraycopyDoesNotProbeBackwardOrDistantBranchTargets) {
    for (instruction_t branch : {0xb5ffffe0u, 0xb5002020u}) { // -4 and +1028 bytes
        instruction_t code[] = {0xa9bf07e0, 0xa9bf07e0, 0x94000000, 0xa8c107e0,
                                branch, 0xa8c107e0, 0x14000002, 0xa8c107e0, 0xd503201f};
        StackFrame frame(nullptr);
        uintptr_t sp = 0x1000;
        frame.adjustSP(code, code + 3, sp);
        EXPECT_EQ(0x1010u, sp);
    }
}

TEST(StackFrameArgumentsTest, ArraycopyAcceptsBranchTargetsAtTheWindowLimits) {
    for (instruction_t words : {1u, 256u}) { // cbnz x0, +4 and +1024 bytes
        SCOPED_TRACE(words);
        std::vector<instruction_t> code(262, 0xd503201f);
        const instruction_t prefix[] = {0xa9bf07e0, 0xa9bf07e0, 0x94000000, 0xa8c107e0,
                                        0xb5000000u | (words << 5), 0xa8c107e0, 0x14000002};
        std::copy(std::begin(prefix), std::end(prefix), code.begin());
        code[4 + words] = 0xa8c107e0;
        StackFrame frame(nullptr);
        uintptr_t sp = 0x1000;
        frame.adjustSP(code.data(), code.data() + 3, sp);
        EXPECT_EQ(0x1020u, sp);
    }
}

TEST(StackFrameArgumentsTest, DoesNotAdjustAfterThePop) {
    instruction_t code[] = {0xa9bf07e0, 0x94000000, 0xf84107e0, 0xd503201f};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 3, sp);
    EXPECT_EQ(0x1000u, sp);
}

TEST(StackFrameArgumentsTest, DoesNotTreatTheFixedFrameAsArguments) {
    instruction_t code[] = {0xa9bf7bfd, 0x94000000, 0xa8c17bfd};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 2, sp);
    EXPECT_EQ(0x1000u, sp);
}

TEST(StackFrameArgumentsTest, RequiresAMatchingArgumentPush) {
    instruction_t code[] = {0xd503201f, 0x94000000, 0xf84107e0};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 2, sp);
    EXPECT_EQ(0x1000u, sp);
}

TEST(StackFrameArgumentsTest, DoesNotSearchBeforeTheMethodEntry) {
    instruction_t code[] = {0xa9bf07e0, 0x94000000, 0xf84107e0};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code + 1, code + 2, sp);
    EXPECT_EQ(0x1000u, sp);
}

TEST(StackFrameArgumentsTest, CallAtMethodStartDoesNotReadBeforeEntry) {
    instruction_t code[] = {0xd63f0100, 0xf84107e0};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 1, sp);
    EXPECT_EQ(0x1000u, sp);
}

TEST(StackFrameArgumentsTest, NativeLeafCallAtMethodStartIgnoresPushBeforeEntry) {
    // The dummy-link push sits before entry, so it belongs to another method.
    instruction_t code[] = {0xa9bf27ff, 0xd63f0100, 0xd503201f};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code + 1, code + 2, sp);
    EXPECT_EQ(0x1000u, sp);
}

TEST(StackFrameArgumentsTest, RejectsUnrelatedAddressSetup) {
    instruction_t code[] = {0xa9bf07e0, 0xd503201f, 0xd63f0100, 0xf84107e0};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 3, sp);
    EXPECT_EQ(0x1000u, sp);
}

TEST(StackFrameArgumentsTest, RejectsSetupForADifferentCallRegister) {
    instruction_t code[] = {0xa9bf07e0, 0x90000009, 0xd63f0100, 0xf84107e0};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 3, sp);
    EXPECT_EQ(0x1000u, sp);
}

TEST(StackFrameArgumentsTest, RejectsADifferentPushSize) {
    instruction_t code[] = {0xa9be07e0, 0x94000000, 0xf84107e0};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 2, sp);
    EXPECT_EQ(0x1000u, sp);
}

TEST(StackFrameArgumentsTest, PreservesC2NativeLeafAdjustment) {
    instruction_t code[] = {0xa9bf27ff, 0xd63f0100, 0x910043ff};
    StackFrame frame(nullptr);
    uintptr_t sp = 0x1000;
    frame.adjustSP(code, code + 2, sp);
    EXPECT_EQ(0x1010u, sp);
}

#endif // __aarch64__
