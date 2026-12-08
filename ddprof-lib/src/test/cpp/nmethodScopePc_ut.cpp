/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

// VMNMethod::scopePc picks the pc walkVM decodes a compiled frame's bci and
// inlined frames from. A byte buffer stands in for the nmethod, laid out as
// the JDK 9-22 (deopt handler addresses) or JDK 23+ (header-relative offsets)
// vmStructs fields describe it; no JVM is started.

#include <gtest/gtest.h>
#include <cstdint>
#include <cstring>
#include "hotspot/vmStructs.h"
#include "hotspot/vmStructs.inline.h"

// Scoped override of the process-global VMStructs offsets scopePc reads; vmStructs.h
// befriends this name, and each test translation unit defines its own.
class VMStructsTestAccessor {
    offset _blob_size = VMStructs::_blob_size_offset;
    offset _frame_complete = VMStructs::_frame_complete_offset;
    offset _code_offset = VMStructs::_code_offset;
    offset _code_address = VMStructs::_code_address;
    offset _orig_pc = VMStructs::_nmethod_orig_pc_offset;
    offset _deopt_address = VMStructs::_nmethod_deopt_handler_address;
    offset _deopt_mh_address = VMStructs::_nmethod_deopt_mh_handler_address;
    offset _deopt_offset = VMStructs::_nmethod_deopt_handler_offset;
    offset _deopt_mh_offset = VMStructs::_nmethod_deopt_mh_handler_offset;

  public:
    VMStructsTestAccessor(const VMStructsTestAccessor&) = delete;
    VMStructsTestAccessor& operator=(const VMStructsTestAccessor&) = delete;
    VMStructsTestAccessor() = default;
    ~VMStructsTestAccessor() {
        VMStructs::_blob_size_offset = _blob_size;
        VMStructs::_frame_complete_offset = _frame_complete;
        VMStructs::_code_offset = _code_offset;
        VMStructs::_code_address = _code_address;
        VMStructs::_nmethod_orig_pc_offset = _orig_pc;
        VMStructs::_nmethod_deopt_handler_address = _deopt_address;
        VMStructs::_nmethod_deopt_mh_handler_address = _deopt_mh_address;
        VMStructs::_nmethod_deopt_handler_offset = _deopt_offset;
        VMStructs::_nmethod_deopt_mh_handler_offset = _deopt_mh_offset;
    }

    void setBlob(offset blob_size, offset frame_complete) {
        VMStructs::_blob_size_offset = blob_size;
        VMStructs::_frame_complete_offset = frame_complete;
    }
    void setCode(offset code_offset, offset code_address) {
        VMStructs::_code_offset = code_offset;
        VMStructs::_code_address = code_address;
    }
    void setOrigPc(offset value) { VMStructs::_nmethod_orig_pc_offset = value; }
    void setDeoptAddresses(offset handler, offset mh_handler) {
        VMStructs::_nmethod_deopt_handler_address = handler;
        VMStructs::_nmethod_deopt_mh_handler_address = mh_handler;
    }
    void setDeoptOffsets(offset handler, offset mh_handler) {
        VMStructs::_nmethod_deopt_handler_offset = handler;
        VMStructs::_nmethod_deopt_mh_handler_offset = mh_handler;
    }
};

namespace {

// Field slots in the fake nmethod header, then where its code and deopt handlers sit.
constexpr int kBlobSizeField = 0;       // int
constexpr int kFrameCompleteField = 4;  // short
constexpr int kCodeField = 8;           // int offset (JDK 23+) or code address (JDK 9-22)
constexpr int kOrigPcField = 16;        // int: saved pc slot, relative to the frame's sp
constexpr int kDeoptField = 24;         // int offset (JDK 23+) or address (JDK 9-22)
constexpr int kDeoptMhField = 32;       // same, for method handle call sites
constexpr int kNMethodSize = 512;
constexpr int kCodeStart = 128;
constexpr int kFrameComplete = 16;
constexpr int kDeoptHandler = 400;
constexpr int kDeoptMhHandler = 416;
constexpr int kSavedPcSlot = 2 * sizeof(void*);
constexpr int kOriginalPc = kCodeStart + 64;

class NMethodScopePcTest : public ::testing::Test {
  protected:
    void SetUp() override {
        memset(_nmethod, 0, sizeof(_nmethod));
        memset(_stack, 0, sizeof(_stack));
        put<int>(kBlobSizeField, kNMethodSize);
        put<short>(kFrameCompleteField, kFrameComplete);
        put<int>(kOrigPcField, kSavedPcSlot);
        _vm.setBlob(kBlobSizeField, kFrameCompleteField);
        _vm.setOrigPc(kOrigPcField);
        saveOriginalPc(at(kOriginalPc));
    }

    // JDK 23+: code and deopt handlers are int offsets from the nmethod header.
    void useHeaderOffsets(bool with_mh_handler) {
        put<int>(kCodeField, kCodeStart);
        put<int>(kDeoptField, kDeoptHandler);
        put<int>(kDeoptMhField, kDeoptMhHandler);
        _vm.setCode(kCodeField, -1);
        _vm.setDeoptAddresses(-1, -1);
        _vm.setDeoptOffsets(kDeoptField, with_mh_handler ? kDeoptMhField : -1);
    }

    // JDK 9-22: code and deopt handlers are stored as addresses.
    void useAddresses() {
        put<const char*>(kCodeField, at(kCodeStart));
        put<const char*>(kDeoptField, at(kDeoptHandler));
        put<const char*>(kDeoptMhField, at(kDeoptMhHandler));
        _vm.setCode(-1, kCodeField);
        _vm.setDeoptAddresses(kDeoptField, kDeoptMhField);
        _vm.setDeoptOffsets(-1, -1);
    }

    template <typename T> void put(int field, T value) {
        memcpy(reinterpret_cast<char*>(_nmethod) + field, &value, sizeof(T));
    }

    const char* at(int offset) { return reinterpret_cast<const char*>(_nmethod) + offset; }

    void saveOriginalPc(const void* pc) {
        memcpy(reinterpret_cast<char*>(_stack) + kSavedPcSlot, &pc, sizeof(pc));
    }

    const void* scopePc(int pc_offset) { return scopePc(at(pc_offset)); }

    const void* scopePc(const void* pc) {
        return VMNMethod::cast_raw(_nmethod)->scopePc(pc, reinterpret_cast<uintptr_t>(_stack));
    }

    VMStructsTestAccessor _vm;
    uintptr_t _nmethod[kNMethodSize / sizeof(uintptr_t)];
    uintptr_t _stack[8];
};

TEST_F(NMethodScopePcTest, HeaderOffsetsDeoptHandlerDecodesFromSavedPc) {
    useHeaderOffsets(true);
    EXPECT_EQ(at(kOriginalPc), scopePc(kDeoptHandler));
}

TEST_F(NMethodScopePcTest, HeaderOffsetsMhDeoptHandlerDecodesFromSavedPc) {
    useHeaderOffsets(true);
    EXPECT_EQ(at(kOriginalPc), scopePc(kDeoptMhHandler));
}

// JDK 26+ exports no method handle deopt handler: only the single entry matches.
TEST_F(NMethodScopePcTest, HeaderOffsetsWithoutMhHandlerMatchOnlyTheDeoptHandler) {
    useHeaderOffsets(false);
    EXPECT_EQ(at(kOriginalPc), scopePc(kDeoptHandler));
    EXPECT_EQ(at(kDeoptMhHandler), scopePc(kDeoptMhHandler));
}

TEST_F(NMethodScopePcTest, AddressesDeoptHandlerDecodesFromSavedPc) {
    useAddresses();
    EXPECT_EQ(at(kOriginalPc), scopePc(kDeoptHandler));
}

TEST_F(NMethodScopePcTest, AddressesMhDeoptHandlerDecodesFromSavedPc) {
    useAddresses();
    EXPECT_EQ(at(kOriginalPc), scopePc(kDeoptMhHandler));
}

TEST_F(NMethodScopePcTest, NonDeoptPcIsKept) {
    useHeaderOffsets(true);
    EXPECT_EQ(at(kCodeStart + 32), scopePc(kCodeStart + 32));
    useAddresses();
    EXPECT_EQ(at(kCodeStart + 32), scopePc(kCodeStart + 32));
}

// JDK 8 exports no deopt handler field: the deopt pc is decoded as before.
TEST_F(NMethodScopePcTest, MissingDeoptHandlerFieldsKeepThePc) {
    useAddresses();
    _vm.setDeoptAddresses(-1, -1);
    EXPECT_EQ(at(kDeoptHandler), scopePc(kDeoptHandler));
    EXPECT_EQ(at(kDeoptMhHandler), scopePc(kDeoptMhHandler));
}

TEST_F(NMethodScopePcTest, MissingOrigPcFieldKeepsThePc) {
    useHeaderOffsets(true);
    _vm.setOrigPc(-1);
    EXPECT_EQ(at(kDeoptHandler), scopePc(kDeoptHandler));
}

TEST_F(NMethodScopePcTest, NullSavedPcKeepsThePc) {
    useHeaderOffsets(true);
    saveOriginalPc(nullptr);
    EXPECT_EQ(at(kDeoptHandler), scopePc(kDeoptHandler));
}

TEST_F(NMethodScopePcTest, SavedPcOutsideTheNMethodKeepsThePc) {
    useHeaderOffsets(true);
    saveOriginalPc(at(kNMethodSize));
    EXPECT_EQ(at(kDeoptHandler), scopePc(kDeoptHandler));
}

TEST_F(NMethodScopePcTest, SavedPcBeforeFrameCompleteKeepsThePc) {
    useHeaderOffsets(true);
    saveOriginalPc(at(kCodeStart + kFrameComplete - 1));
    EXPECT_EQ(at(kDeoptHandler), scopePc(kDeoptHandler));
    // The first frame-complete pc is accepted: the bound is inclusive.
    saveOriginalPc(at(kCodeStart + kFrameComplete));
    EXPECT_EQ(at(kCodeStart + kFrameComplete), scopePc(kDeoptHandler));
}

}  // namespace
