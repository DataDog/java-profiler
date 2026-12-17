/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <cstddef>
#include <cstring>
#include "counters.h"
#include "hotspot/contEntryTable.h"
#include "hotspot/hotspotStackFrame.h"
#include "hotspot/vmStructs.inline.h"

#ifdef __x86_64__
namespace {

class ScopedOffset {
    int& _slot;
    int _saved;
public:
    ScopedOffset(int& slot, int value) : _slot(slot), _saved(slot) { slot = value; }
    ~ScopedOffset() { _slot = _saved; }
    ScopedOffset(const ScopedOffset&) = delete;
    ScopedOffset& operator=(const ScopedOffset&) = delete;
};

class ScopedCheckJniCalls : protected VMStructs {
    bool _saved;
public:
    ScopedCheckJniCalls() : _saved(_check_jni_calls) { _check_jni_calls = true; }
    ~ScopedCheckJniCalls() { _check_jni_calls = _saved; }
    ScopedCheckJniCalls(const ScopedCheckJniCalls&) = delete;
    ScopedCheckJniCalls& operator=(const ScopedCheckJniCalls&) = delete;
};

class ContinuationEntryX64Test : public ::testing::Test, protected VMStructs {
protected:
    struct Method {
        int words = 10;
        int size = sizeof(Method);
        short complete = 8;
        const void* code_begin = code;
        const void* entry = code;
        unsigned char code[1200];
    } method;
    ScopedOffset frame_size{_frame_size_offset, offsetof(Method, words)};
    ScopedOffset blob_size{_blob_size_offset, offsetof(Method, size)};
    ScopedOffset complete{_frame_complete_offset, offsetof(Method, complete)};
    ScopedOffset code_offset{_code_offset, -1};
    ScopedOffset code_address{_code_address, offsetof(Method, code_begin)};
    ScopedOffset entry_offset{_nmethod_entry_offset, -1};
    ScopedOffset entry_address{_nmethod_entry_address, offsetof(Method, entry)};

    void SetUp() override {
        memset(method.code, 0x90, sizeof(method.code));
        const unsigned char setup[] = {0x55, 0x48, 0x8b, 0xec, 0x48, 0x83, 0xec, 0x40};
        memcpy(method.code, setup, sizeof(setup));
    }

    int wordsAt(int offset) {
        HotspotStackFrame frame(nullptr);
        return frame.continuationEntryFrameWords(HotspotStackFrame::ContinuationEntryCode(reinterpret_cast<VMNMethod*>(&method)),
                                                 method.code + offset);
    }

    void exitSequence(bool large = false) {
        // gen_continuation_enter (OpenJDK 21u, 25u and main): the normal
        // add rsp; pop rbp; ret precedes the separate exception exit.
        const unsigned char normal[] = {0x48, 0x83, 0xc4, 0x40, 0x5d, 0xc3};
        const unsigned char normal_large[] = {0x48, 0x81, 0xc4, 0x80, 0, 0, 0, 0x5d, 0xc3};
        const unsigned char restore_parent[] = {0x49, 0x89, 0x9f, 0x38, 0x05, 0, 0};
        memcpy(method.code + 25, restore_parent, sizeof(restore_parent));
        memcpy(method.code + 32, large ? normal_large : normal, large ? sizeof(normal_large) : sizeof(normal));
        // The resolver's address setup/alignment is omitted. The exception
        // stack phases, including the final return PC in RDX, are retained.
        const unsigned char exception[] = {
            0x48, 0x83, 0xc4, 0x40, // cleanup: add rsp, 64
            0x5d,                   // pop rbp
            0x49, 0x8b, 0xff,       // mov rdi, r15
            0x48, 0x8b, 0x34, 0x24, // mov rsi, [rsp]
            0x50,                   // push rax (exception oop)
            0xe8, 0, 0, 0, 0,      // call resolver
            0x48, 0x8b, 0xd8,       // mov rbx, rax (handler)
            0x58,                   // pop rax
            0x5a,                   // pop rdx (return PC)
            0xff, 0xe3,             // jmp rbx
        };
        memcpy(method.code + 64, exception, sizeof(exception));
    }

    // A normal exit at 32 followed by an exception exit the decoder accepts (OpenJDK 21u):
    // two cleanup pairs, add rsp; pop rbp, resolver arguments and the alignment diamond.
    void acceptedExceptionExit() {
        const unsigned char code[] = {
            0x49, 0x89, 0x9f, 0x38, 0x05, 0, 0,          // 25: restore parent entry
            0x48, 0x83, 0xc4, 0x40, 0x5d, 0xc3,          // 32: normal add rsp; pop rbp; ret
            0x48, 0x8b, 0x5c, 0x24, 0x28,                // 38: exception cleanup pairs
            0x49, 0x89, 0x9f, 0x40, 0x05, 0, 0,
            0x48, 0x8b, 0x5c, 0x24, 0x08,
            0x49, 0x89, 0x9f, 0x38, 0x05, 0, 0,          // 55: same store as the normal exit
            0x48, 0x83, 0xc4, 0x40, 0x5d,                // 62: add rsp, 64; pop rbp
            0x49, 0x8b, 0xff, 0x48, 0x8b, 0x34, 0x24,    // 67: mov rdi, r15; mov rsi, [rsp]
            0x50,                                        // 74: push rax (exception oop)
            0xf7, 0xc4, 0x0f, 0, 0, 0,                   // 75: test esp, 15
            0x0f, 0x84, 0x12, 0, 0, 0,                   // 81: je 105
            0x48, 0x83, 0xec, 0x08,                      // 87: sub rsp, 8
            0xe8, 0, 0, 0, 0,                            // 91: padded resolver call
            0x48, 0x83, 0xc4, 0x08,                      // 96: add rsp, 8
            0xe9, 0x05, 0, 0, 0,                         // 100: jmp 110
            0xe8, 0, 0, 0, 0,                            // 105: aligned resolver call
            0x48, 0x8b, 0xd8, 0x58, 0x5a, 0xff, 0xe3,    // 110: mov rbx, rax; pop rax; pop rdx; jmp rbx
        };
        memcpy(method.code + 25, code, sizeof(code));
    }

    bool exceptionAt(int offset, bool return_address, HotspotStackFrame::ContinuationEntryLayout& layout) {
        return HotspotStackFrame::continuationEntryExceptionLayout(
                HotspotStackFrame::ContinuationEntryCode(reinterpret_cast<VMNMethod*>(&method)),
                method.code + offset, return_address, layout);
    }
};

TEST_F(ContinuationEntryX64Test, RejectsExceptionSectionBeforeAndAfterRestoringRegisters) {
    exitSequence();
    for (int phase : {0, 4, 5, 8, 12, 13, 18, 21, 22, 23}) {
        EXPECT_EQ(-1, wordsAt(64 + phase)) << "exception byte offset=" << phase;
    }
}

TEST_F(ContinuationEntryX64Test, PreservesNormalEntryBodyAndExitPhases) {
    exitSequence();
    EXPECT_EQ(1, wordsAt(0));
    EXPECT_EQ(2, wordsAt(1));
    EXPECT_EQ(2, wordsAt(4));
    EXPECT_EQ(10, wordsAt(8));
    EXPECT_EQ(10, wordsAt(32));
    EXPECT_EQ(2, wordsAt(36));
    EXPECT_EQ(1, wordsAt(37));
}

TEST_F(ContinuationEntryX64Test, HandlesLargeImmediateSetupAndCleanup) {
    method.words = 18;
    method.complete = 11;
    const unsigned char setup[] = {0x55, 0x48, 0x8b, 0xec, 0x48, 0x81, 0xec, 0x80, 0, 0, 0};
    memcpy(method.code, setup, sizeof(setup));
    exitSequence(true);
    EXPECT_EQ(2, wordsAt(4));
    EXPECT_EQ(18, wordsAt(11));
    EXPECT_EQ(2, wordsAt(39));
    EXPECT_EQ(1, wordsAt(40));
    EXPECT_EQ(-1, wordsAt(64));
}

TEST_F(ContinuationEntryX64Test, RequiresMatchingStoragePopAndReturn) {
    // Without a recognized normal exit, no PC may use the complete frame size.
    exitSequence();
    method.code[35] = 0x30; // wrong storage size
    EXPECT_EQ(-1, wordsAt(8));
    EXPECT_EQ(-1, wordsAt(48));
    method.code[35] = 0x40;
    method.code[36] = 0x58; // pop rax instead of rbp
    EXPECT_EQ(-1, wordsAt(48));
    method.code[36] = 0x5d;
    method.code[37] = 0x90; // no ret
    EXPECT_EQ(-1, wordsAt(48));
}

TEST_F(ContinuationEntryX64Test, UnrecognizedExitRejectsExceptionJump) {
    exitSequence();
    method.code[27] = 0x90; // the cleanup store no longer precedes add rsp
    EXPECT_EQ(-1, wordsAt(64 + 23)) << "final jmp rbx after pop rdx";
    EXPECT_EQ(-1, wordsAt(64 + 4)) << "exception pop rbp";
}

TEST_F(ContinuationEntryX64Test, DoesNotScanBeforeTheVerifiedEntry) {
    exitSequence();
    // A second exit after the verified entry: a scan from code would instead see the one at 32.
    const unsigned char restore_parent[] = {0x49, 0x89, 0x9f, 0x38, 0x05, 0, 0};
    const unsigned char normal[] = {0x48, 0x83, 0xc4, 0x40, 0x5d, 0xc3};
    memcpy(method.code + 100, restore_parent, sizeof(restore_parent));
    memcpy(method.code + 107, normal, sizeof(normal));
    method.entry = method.code + 48;
    method.complete = 48;
    EXPECT_EQ(10, wordsAt(64));
}

TEST_F(ContinuationEntryX64Test, IgnoresEpilogueBytesInsideAnImmediate) {
    const unsigned char literal[] = {0x48, 0xb8, 0x48, 0x83, 0xc4, 0x40, 0x5d, 0xc3, 0, 0};
    memcpy(method.code + 16, literal, sizeof(literal));
    exitSequence();
    EXPECT_EQ(10, wordsAt(30));
}

TEST_F(ContinuationEntryX64Test, RejectsOutOfBlobAndUnboundedCodePositions) {
    EXPECT_EQ(-1, wordsAt(1100));
    method.size = offsetof(Method, code) + 16;
    EXPECT_EQ(-1, wordsAt(32));
}

TEST_F(ContinuationEntryX64Test, IgnoresAnExitThatStraddlesTheBlobEnd) {
    exitSequence();
    method.size = offsetof(Method, code) + 37; // the exit's ret lies outside the nmethod
    EXPECT_EQ(-1, wordsAt(8));
}

TEST_F(ContinuationEntryX64Test, RejectsInvalidFrameSizes) {
    for (int words : {0, 2, 9, 258}) {
        method.words = words;
        EXPECT_EQ(-1, wordsAt(8));
    }
}

TEST_F(ContinuationEntryX64Test, AcceptsTheLargestFrameSize) {
    method.words = 256;
    method.complete = 64;
    const unsigned char setup[] = {0x55, 0x48, 0x8b, 0xec, 0x48, 0x81, 0xec, 0xf0, 0x07, 0, 0};
    memcpy(method.code, setup, sizeof(setup));
    EXPECT_EQ(256, wordsAt(11));
    method.words = 258;
    method.code[7] = 0x00; // storage (258 - 2) * 8 = 0x800: only the size bound rejects it
    method.code[8] = 0x08;
    EXPECT_EQ(-1, wordsAt(11));
}

TEST_F(ContinuationEntryX64Test, RejectsAPrologueCutOffByTheBlobEnd) {
    method.complete = 64;
    method.size = offsetof(Method, code) + 7; // sub rsp's imm8 lies outside the nmethod
    EXPECT_EQ(-1, wordsAt(0));
    method.size = offsetof(Method, code) + 8;
    EXPECT_EQ(1, wordsAt(0));

    const unsigned char setup[] = {0x55, 0x48, 0x8b, 0xec, 0x48, 0x81, 0xec, 0x40, 0, 0, 0};
    memcpy(method.code, setup, sizeof(setup));
    method.size = offsetof(Method, code) + 10; // the imm32's last byte lies outside
    EXPECT_EQ(-1, wordsAt(0));
    method.size = offsetof(Method, code) + 11;
    EXPECT_EQ(1, wordsAt(0));
}

TEST_F(ContinuationEntryX64Test, DecodesTheAcceptedExceptionExit) {
    acceptedExceptionExit();
    HotspotStackFrame::ContinuationEntryLayout layout{-1, false};
    ASSERT_TRUE(exceptionAt(38, false, layout)); // cleanup: FP still saved
    EXPECT_EQ(10, layout.words);
    EXPECT_TRUE(layout.saved_fp);
    ASSERT_TRUE(exceptionAt(67, false, layout)); // after pop rbp
    EXPECT_EQ(1, layout.words);
    EXPECT_FALSE(layout.saved_fp);
    EXPECT_FALSE(exceptionAt(67, true, layout)); // not a call return
    ASSERT_TRUE(exceptionAt(96, true, layout));  // return from the padded resolver call
    EXPECT_EQ(3, layout.words);
}

TEST_F(ContinuationEntryX64Test, ExceptionExitRequiresANormalExit) {
    acceptedExceptionExit();
    method.code[25] = 0x90; // the cleanup store no longer precedes the normal add rsp
    HotspotStackFrame::ContinuationEntryLayout layout{-1, false};
    EXPECT_FALSE(exceptionAt(38, false, layout));
    EXPECT_FALSE(exceptionAt(96, true, layout));
}

TEST_F(ContinuationEntryX64Test, FindsTheNormalExitWhenReadingTheNMethod) {
    exitSequence();
    VMNMethod* nm = reinterpret_cast<VMNMethod*>(&method);
    HotspotStackFrame::ContinuationEntryCode small(nm);
    EXPECT_EQ(method.code + 32, small.normal_exit);
    EXPECT_EQ(6, small.normal_exit_size);
    method.words = 18;
    exitSequence(true);
    HotspotStackFrame::ContinuationEntryCode large(nm);
    EXPECT_EQ(method.code + 32, large.normal_exit);
    EXPECT_EQ(9, large.normal_exit_size);
    method.words = 11; // odd, so invalid, although the exit below matches its storage
    exitSequence();
    method.code[35] = 0x48;
    EXPECT_EQ(nullptr, HotspotStackFrame::ContinuationEntryCode(nm).normal_exit);
    method.words = 10;
    method.code[35] = 0x40; // a valid frame and a matching exit again
    method.entry = method.code + sizeof(method.code); // outside the blob: no scan
    EXPECT_EQ(nullptr, HotspotStackFrame::ContinuationEntryCode(nm).normal_exit);
}

TEST_F(ContinuationEntryX64Test, RejectsCompleteFramePcsWhenCheckingJniCalls) {
    exitSequence();
    ASSERT_EQ(10, wordsAt(8));
    ScopedCheckJniCalls check_jni_calls;
    EXPECT_EQ(1, wordsAt(0)); // the prologue precedes the cleanup's VM call
    EXPECT_EQ(2, wordsAt(1));
    for (int offset : {8, 32, 36, 37}) EXPECT_EQ(-1, wordsAt(offset)) << "offset=" << offset;
}

TEST_F(ContinuationEntryX64Test, DecodesOnlyFromTheSnapshot) {
    acceptedExceptionExit();
    const HotspotStackFrame::ContinuationEntryCode wrapper(reinterpret_cast<VMNMethod*>(&method));
    method.words = 0; // the nmethod changes after the snapshot
    method.size = 0;
    EXPECT_EQ(-1, wordsAt(36));
    EXPECT_EQ(2, HotspotStackFrame::continuationEntryFrameWords(wrapper, method.code + 36));
    HotspotStackFrame::ContinuationEntryLayout layout{-1, false};
    EXPECT_TRUE(HotspotStackFrame::continuationEntryExceptionLayout(wrapper, method.code + 67, false, layout));
    EXPECT_EQ(1, layout.words);
}

class ContEntryTableAccess : public ContEntryTable {
public:
    static int& state() { return _state; }
    static constexpr int building() { return BUILDING; }
};

class ContEntryTableX64Test : public ContinuationEntryX64Test {
protected:
    void SetUp() override {
        ContinuationEntryX64Test::SetUp();
        method.size = offsetof(Method, code) + ContEntryTable::MAX_CODE_BYTES; // fits the table
        ContEntryTable::resetForTesting();
    }
    void TearDown() override { ContEntryTable::resetForTesting(); }

    VMNMethod* nm() { return reinterpret_cast<VMNMethod*>(&method); }
};

TEST_F(ContEntryTableX64Test, MatchesTheDecodersAtEveryOffset) {
    acceptedExceptionExit();
    int saved_fp_layouts = 0, restored_fp_layouts = 0, return_layouts = 0;
    for (int offset = 0; offset < ContEntryTable::MAX_CODE_BYTES; offset++) {
        const void* pc = method.code + offset;
        EXPECT_EQ(wordsAt(offset), ContEntryTable::frameWords(nm(), pc)) << "offset=" << offset;
        for (bool return_address : {false, true}) {
            HotspotStackFrame::ContinuationEntryLayout decoded{-1, false}, table{-1, false};
            bool found = exceptionAt(offset, return_address, decoded);
            ASSERT_EQ(found, ContEntryTable::exceptionLayout(nm(), pc, return_address, table)) << "offset=" << offset;
            if (!found) continue;
            EXPECT_EQ(decoded.words, table.words) << "offset=" << offset;
            EXPECT_EQ(decoded.saved_fp, table.saved_fp) << "offset=" << offset;
            if (return_address) return_layouts++;
            else if (decoded.saved_fp) saved_fp_layouts++;
            else restored_fp_layouts++;
        }
    }
    // Both saved-FP bits and both modes were compared, not only absent layouts.
    EXPECT_GT(saved_fp_layouts, 0);
    EXPECT_GT(restored_fp_layouts, 0);
    EXPECT_GT(return_layouts, 0);
}

TEST_F(ContEntryTableX64Test, MatchesTheDecodersWithALargeNormalExit) {
    method.words = 18;
    method.complete = 11;
    const unsigned char setup[] = {0x55, 0x48, 0x8b, 0xec, 0x48, 0x81, 0xec, 0x80, 0, 0, 0};
    memcpy(method.code, setup, sizeof(setup));
    exitSequence(true);
    for (int offset = 0; offset < ContEntryTable::MAX_CODE_BYTES; offset++) {
        EXPECT_EQ(wordsAt(offset), ContEntryTable::frameWords(nm(), method.code + offset)) << "offset=" << offset;
    }
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 39)); // the 9-byte exit's pop FP phase
}

TEST_F(ContEntryTableX64Test, DecodesTheWrapperOnce) {
    auto unknown_before = Counters::getCounter(WALKVM_CONT_ENTRY_LAYOUT_UNKNOWN);
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 1));
    method.code[0] = 0x90; // the decoders now reject the prologue
    EXPECT_EQ(-1, wordsAt(1));
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 1));
    EXPECT_EQ(unknown_before, Counters::getCounter(WALKVM_CONT_ENTRY_LAYOUT_UNKNOWN));
    ContEntryTable::resetForTesting();
    EXPECT_EQ(-1, ContEntryTable::frameWords(nm(), method.code + 1));
}

TEST_F(ContEntryTableX64Test, CountsAnUnknownLayoutOnce) {
    memset(method.code, 0x90, sizeof(method.code)); // no prologue and no normal exit
    auto unknown_before = Counters::getCounter(WALKVM_CONT_ENTRY_LAYOUT_UNKNOWN);
    EXPECT_EQ(-1, ContEntryTable::frameWords(nm(), method.code + 8));
    EXPECT_EQ(-1, ContEntryTable::frameWords(nm(), method.code + 9));
    EXPECT_EQ(unknown_before + 1, Counters::getCounter(WALKVM_CONT_ENTRY_LAYOUT_UNKNOWN));
}

TEST_F(ContEntryTableX64Test, DecodesDirectlyWhileAnotherThreadBuilds) {
    acceptedExceptionExit();
    ContEntryTableAccess::state() = ContEntryTableAccess::building();
    auto pending_before = Counters::getCounter(WALKVM_CONT_ENTRY_TABLE_PENDING);
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 1));
    EXPECT_EQ(10, ContEntryTable::frameWords(nm(), method.code + 30)); // body, before the normal exit
    HotspotStackFrame::ContinuationEntryLayout layout{-1, false};
    ASSERT_TRUE(ContEntryTable::exceptionLayout(nm(), method.code + 96, true, layout));
    EXPECT_EQ(3, layout.words);
    EXPECT_FALSE(ContEntryTable::exceptionLayout(nm(), method.code + 30, false, layout));
    EXPECT_EQ(ContEntryTableAccess::building(), ContEntryTableAccess::state()); // no second builder
    EXPECT_EQ(pending_before + 4, Counters::getCounter(WALKVM_CONT_ENTRY_TABLE_PENDING));
}

TEST_F(ContEntryTableX64Test, CountsNoPendingLookupOnceBuilt) {
    auto pending_before = Counters::getCounter(WALKVM_CONT_ENTRY_TABLE_PENDING);
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 1));
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 4));
    EXPECT_EQ(pending_before, Counters::getCounter(WALKVM_CONT_ENTRY_TABLE_PENDING));
}

TEST_F(ContEntryTableX64Test, IsUnknownForAnotherNMethod) {
    acceptedExceptionExit();
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 1));
    Method other;
    memcpy(other.code, method.code, sizeof(other.code));
    VMNMethod* other_nm = reinterpret_cast<VMNMethod*>(&other);
    const HotspotStackFrame::ContinuationEntryCode other_code(other_nm);
    EXPECT_EQ(2, HotspotStackFrame::continuationEntryFrameWords(other_code, other.code + 1));
    EXPECT_EQ(-1, ContEntryTable::frameWords(other_nm, other.code + 1));
    HotspotStackFrame::ContinuationEntryLayout layout{-1, false};
    ASSERT_TRUE(HotspotStackFrame::continuationEntryExceptionLayout(other_code, other.code + 96, true, layout));
    EXPECT_FALSE(ContEntryTable::exceptionLayout(other_nm, other.code + 96, true, layout));
}

TEST_F(ContEntryTableX64Test, PublishesCompleteFramePcsAsUnknownWhenCheckingJniCalls) {
    exitSequence();
    ASSERT_EQ(10, wordsAt(8));
    ScopedCheckJniCalls check_jni_calls;
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 1));
    EXPECT_EQ(-1, ContEntryTable::frameWords(nm(), method.code + 8));
}

TEST_F(ContEntryTableX64Test, CountsAWrapperLargerThanTheTable) {
    method.size = offsetof(Method, code) + ContEntryTable::MAX_CODE_BYTES + 1;
    auto unknown_before = Counters::getCounter(WALKVM_CONT_ENTRY_LAYOUT_UNKNOWN);
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 1));
    EXPECT_EQ(unknown_before + 1, Counters::getCounter(WALKVM_CONT_ENTRY_LAYOUT_UNKNOWN));
}

TEST_F(ContEntryTableX64Test, CoversOnlyTheFirstMaxCodeBytes) {
    method.size = sizeof(Method);
    ASSERT_GT(sizeof(method.code), ContEntryTable::MAX_CODE_BYTES + 6u);
    // A normal exit right at the bound keeps both PCs around it inside the complete frame.
    const unsigned char restore_parent[] = {0x49, 0x89, 0x9f, 0x38, 0x05, 0, 0};
    const unsigned char normal[] = {0x48, 0x83, 0xc4, 0x40, 0x5d, 0xc3};
    memcpy(method.code + ContEntryTable::MAX_CODE_BYTES - 7, restore_parent, sizeof(restore_parent));
    memcpy(method.code + ContEntryTable::MAX_CODE_BYTES, normal, sizeof(normal));
    ASSERT_EQ(10, wordsAt(ContEntryTable::MAX_CODE_BYTES - 1));
    ASSERT_EQ(10, wordsAt(ContEntryTable::MAX_CODE_BYTES));
    EXPECT_EQ(10, ContEntryTable::frameWords(nm(), method.code + ContEntryTable::MAX_CODE_BYTES - 1));
    EXPECT_EQ(-1, ContEntryTable::frameWords(nm(), method.code + ContEntryTable::MAX_CODE_BYTES));
}

} // namespace
#else
TEST(ContinuationEntryX64Test, RequiresX64) {
    GTEST_SKIP() << "x64 continuation entry decoding";
}
#endif
