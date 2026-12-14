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

#ifdef __aarch64__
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

class ContinuationEntryAarch64Test : public ::testing::Test, protected VMStructs {
protected:
    struct Method {
        int words = 10;
        int size = sizeof(Method);
        short complete = 64;
        const void* code_begin = code;
        const void* entry = code;
        instruction_t code[64];
    } method;
    ScopedOffset frame_size{_frame_size_offset, offsetof(Method, words)};
    ScopedOffset blob_size{_blob_size_offset, offsetof(Method, size)};
    ScopedOffset complete{_frame_complete_offset, offsetof(Method, complete)};
    ScopedOffset code_offset{_code_offset, -1};
    ScopedOffset code_address{_code_address, offsetof(Method, code_begin)};
    ScopedOffset entry_offset{_nmethod_entry_offset, -1};
    ScopedOffset entry_address{_nmethod_entry_address, offsetof(Method, entry)};

    void SetUp() override {
        for (auto& instruction : method.code) instruction = 0xd503201f; // nop
        setup(0);
    }

    // MacroAssembler::enter, then continuation_enter_setup's sub sp, sp, #(words - 2) * 8.
    void setup(int at) {
        method.code[at] = 0xa9bf7bfd;     // stp x29, x30, [sp, #-16]!
        method.code[at + 1] = 0x910003fd; // mov x29, sp
        method.code[at + 2] = 0xd10003ffU | ((method.words - 2) * sizeof(uintptr_t) << 10);
    }

    void cutAfter(int bytes) { method.size = offsetof(Method, code) + bytes; }

    int wordsAt(int index) {
        HotspotStackFrame frame(nullptr);
        return frame.continuationEntryFrameWords(HotspotStackFrame::ContinuationEntryCode(reinterpret_cast<VMNMethod*>(&method)),
                                                 method.code + index);
    }
};

TEST_F(ContinuationEntryAarch64Test, DecodesProloguePhases) {
    EXPECT_EQ(0, wordsAt(0));  // before stp: FP and LR are still in registers
    EXPECT_EQ(2, wordsAt(1));
    EXPECT_EQ(2, wordsAt(2));
    EXPECT_EQ(10, wordsAt(3)); // storage allocated
}

TEST_F(ContinuationEntryAarch64Test, AcceptsTheLargestFrameSize) {
    method.words = 256;
    setup(0);
    EXPECT_EQ(256, wordsAt(3));
    method.words = 258;
    setup(0); // matching storage: only the size bound rejects it
    EXPECT_EQ(-1, wordsAt(3));
}

TEST_F(ContinuationEntryAarch64Test, RejectsAPrologueWindowCutOffByTheBlobEnd) {
    cutAfter(27); // four padding words plus stp/mov/sub need 28 bytes from the entry
    EXPECT_EQ(-1, wordsAt(0));
    cutAfter(28);
    EXPECT_EQ(0, wordsAt(0));
}

TEST_F(ContinuationEntryAarch64Test, RejectsPcsOutsideTheBlob) {
    method.complete = 8; // a frame-complete PC skips the prologue window
    cutAfter(8);
    EXPECT_EQ(-1, wordsAt(3));
    cutAfter(16);
    EXPECT_EQ(10, wordsAt(3));
}

TEST_F(ContinuationEntryAarch64Test, RejectsAnEntryOutsideTheBlob) {
    method.entry = method.code + 8;
    cutAfter(28); // the prologue window fits, but the verified entry lies outside
    EXPECT_EQ(-1, wordsAt(0));
}

// call_VM_leaf_base's spill (stp x8, x12), target load, blr x8 and restore (ldp x8, x12).
static constexpr instruction_t SPILL = 0xa9bf33e8, LOAD = 0xd2824688, CALL = 0xd63f0100, RESTORE = 0xa8c133e8;

TEST_F(ContinuationEntryAarch64Test, AddsTwoWordsOnlyWhileARecognizedSpillIsLive) {
    const instruction_t leaf[] = {SPILL, LOAD, CALL, RESTORE};
    memcpy(method.code + 20, leaf, sizeof(leaf));
    method.complete = 12;
    EXPECT_EQ(10, wordsAt(20)); // before stp
    EXPECT_EQ(12, wordsAt(21));
    EXPECT_EQ(12, wordsAt(23)); // before ldp
    EXPECT_EQ(10, wordsAt(24)); // restored
}

TEST_F(ContinuationEntryAarch64Test, RejectsALiveSpillWithAnUnknownCallSequence) {
    method.complete = 12;
    const instruction_t unknown_call[] = {SPILL, LOAD, 0xd503201f, RESTORE}; // nop instead of blr x8
    const instruction_t unknown_restore[] = {SPILL, LOAD, CALL, 0xd503201f};
    const instruction_t no_load[] = {SPILL, CALL, RESTORE, 0xd503201f};
    for (const instruction_t* leaf : {unknown_call, unknown_restore, no_load}) {
        memcpy(method.code + 20, leaf, sizeof(unknown_call));
        HotspotStackFrame frame(nullptr);
        EXPECT_EQ(-1, frame.continuationEntrySpillWords(HotspotStackFrame::ContinuationEntryCode(reinterpret_cast<VMNMethod*>(&method)),
                                                         method.code + 21));
        EXPECT_EQ(-1, wordsAt(21)); // SP is two words lower; the plain frame size would misplace the carrier
        EXPECT_EQ(-1, wordsAt(24)); // whether ldp ran is unknown
    }
}

TEST_F(ContinuationEntryAarch64Test, RejectsASpillWhoseRestoreLiesOutsideTheBlob) {
    const instruction_t leaf[] = {SPILL, LOAD, CALL, RESTORE};
    memcpy(method.code + 20, leaf, sizeof(leaf));
    method.complete = 12;
    cutAfter(23 * sizeof(instruction_t)); // ends before ldp
    EXPECT_EQ(-1, wordsAt(21));
    cutAfter(24 * sizeof(instruction_t));
    EXPECT_EQ(12, wordsAt(21));
}

class ContEntryTableAccess : public ContEntryTable {
public:
    static int& state() { return _state; }
    static constexpr int building() { return BUILDING; }
};

class ContEntryTableAarch64Test : public ContinuationEntryAarch64Test {
protected:
    void SetUp() override {
        ContinuationEntryAarch64Test::SetUp();
        ContEntryTable::resetForTesting();
    }
    void TearDown() override { ContEntryTable::resetForTesting(); }

    VMNMethod* nm() { return reinterpret_cast<VMNMethod*>(&method); }
};

TEST_F(ContEntryTableAarch64Test, MatchesTheDecodersAtEveryInstruction) {
    // call_VM_leaf_base's spill around the exception-handler lookup, inside the complete frame.
    const instruction_t spill[] = {0xa9bf33e8, 0xd2824688, 0xd63f0100, 0xa8c133e8};
    memcpy(method.code + 20, spill, sizeof(spill));
    method.complete = 12;
    for (int index = 0; index < 64; index++) {
        const void* pc = method.code + index;
        EXPECT_EQ(wordsAt(index), ContEntryTable::frameWords(nm(), pc)) << "index=" << index;
        EXPECT_EQ(HotspotStackFrame::continuationEntrySpillWords(HotspotStackFrame::ContinuationEntryCode(nm()), pc),
                  ContEntryTable::spillWords(nm(), pc))
                << "index=" << index;
    }
    EXPECT_EQ(2, ContEntryTable::spillWords(nm(), method.code + 22)); // the spill case is reached
}

TEST_F(ContEntryTableAarch64Test, DecodesTheWrapperOnce) {
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 1));
    method.code[0] = 0xd503201f; // the decoders now reject the prologue
    EXPECT_EQ(-1, wordsAt(1));
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 1));
    ContEntryTable::resetForTesting();
    EXPECT_EQ(-1, ContEntryTable::frameWords(nm(), method.code + 1));
}

TEST_F(ContEntryTableAarch64Test, CountsAnUnknownLayoutOnce) {
    for (auto& instruction : method.code) instruction = 0xd503201f; // no prologue
    auto unknown_before = Counters::getCounter(WALKVM_CONT_ENTRY_LAYOUT_UNKNOWN);
    EXPECT_EQ(-1, ContEntryTable::frameWords(nm(), method.code + 1));
    EXPECT_EQ(-1, ContEntryTable::frameWords(nm(), method.code + 2));
    EXPECT_EQ(unknown_before + 1, Counters::getCounter(WALKVM_CONT_ENTRY_LAYOUT_UNKNOWN));
}

TEST_F(ContEntryTableAarch64Test, DecodesDirectlyWhileAnotherThreadBuilds) {
    ContEntryTableAccess::state() = ContEntryTableAccess::building();
    auto pending_before = Counters::getCounter(WALKVM_CONT_ENTRY_TABLE_PENDING);
    method.code[0] = 0xd503201f; // differs from a published table: the decoders reject the prologue
    EXPECT_EQ(-1, ContEntryTable::frameWords(nm(), method.code + 1));
    setup(0);
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 1));
    EXPECT_EQ(ContEntryTableAccess::building(), ContEntryTableAccess::state()); // no second builder
    EXPECT_EQ(pending_before + 2, Counters::getCounter(WALKVM_CONT_ENTRY_TABLE_PENDING));
}

TEST_F(ContEntryTableAarch64Test, IsUnknownForAnotherNMethod) {
    const instruction_t leaf[] = {SPILL, LOAD, CALL, RESTORE};
    memcpy(method.code + 20, leaf, sizeof(leaf));
    EXPECT_EQ(2, ContEntryTable::spillWords(nm(), method.code + 22));
    Method other;
    memcpy(other.code, method.code, sizeof(other.code));
    VMNMethod* other_nm = reinterpret_cast<VMNMethod*>(&other);
    EXPECT_EQ(2, HotspotStackFrame::continuationEntrySpillWords(HotspotStackFrame::ContinuationEntryCode(other_nm), other.code + 22));
    EXPECT_EQ(-1, ContEntryTable::spillWords(other_nm, other.code + 22));
    EXPECT_EQ(-1, ContEntryTable::frameWords(other_nm, other.code + 1));
}

TEST_F(ContEntryTableAarch64Test, CountsNoPendingLookupOnceBuilt) {
    auto pending_before = Counters::getCounter(WALKVM_CONT_ENTRY_TABLE_PENDING);
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 1));
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 2));
    EXPECT_EQ(pending_before, Counters::getCounter(WALKVM_CONT_ENTRY_TABLE_PENDING));
}

TEST_F(ContEntryTableAarch64Test, DecodesTheSpillWhileAnotherThreadBuilds) {
    const instruction_t spill[] = {0xa9bf33e8, 0xd2824688, 0xd63f0100, 0xa8c133e8};
    memcpy(method.code + 20, spill, sizeof(spill));
    ContEntryTableAccess::state() = ContEntryTableAccess::building();
    EXPECT_EQ(2, ContEntryTable::spillWords(nm(), method.code + 22));
    EXPECT_EQ(0, ContEntryTable::spillWords(nm(), method.code + 1));
}

TEST_F(ContEntryTableAarch64Test, PublishesAnUnknownSpillAsUnknown) {
    const instruction_t leaf[] = {SPILL, LOAD, 0xd503201f, RESTORE};
    memcpy(method.code + 20, leaf, sizeof(leaf));
    method.complete = 12;
    EXPECT_EQ(-1, ContEntryTable::spillWords(nm(), method.code + 21));
    EXPECT_EQ(-1, ContEntryTable::frameWords(nm(), method.code + 21));
    EXPECT_EQ(10, ContEntryTable::frameWords(nm(), method.code + 19)); // before stp
}

TEST_F(ContEntryTableAarch64Test, RejectsAPcBetweenInstructions) {
    EXPECT_EQ(2, ContEntryTable::frameWords(nm(), method.code + 1));
    EXPECT_EQ(-1, ContEntryTable::frameWords(nm(), reinterpret_cast<const char*>(method.code + 1) + 2));
}

} // namespace
#else
TEST(ContinuationEntryAarch64Test, RequiresAarch64) {
    GTEST_SKIP() << "aarch64 continuation entry decoding";
}
#endif
