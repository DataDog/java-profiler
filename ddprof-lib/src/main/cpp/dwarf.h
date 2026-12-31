/*
 * Copyright The async-profiler authors
 * Copyright 2025, 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _DWARF_H
#define _DWARF_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "arch.h"


const int DW_REG_PLT = 128;      // denotes special rule for PLT entries
const int DW_REG_INVALID = 255;  // denotes unsupported configuration

const int DW_PC_OFFSET = 1;
const int DW_SAME_FP = 0x80000000;
const int DW_LINK_REGISTER = 0x80000000;
const int DW_STACK_SLOT = sizeof(void*);


#if defined(__x86_64__)

#define DWARF_SUPPORTED true

const int DW_REG_FP = 6;
const int DW_REG_SP = 7;
const int DW_REG_PC = 16;
const int EMPTY_FRAME_SIZE = DW_STACK_SLOT;
const int LINKED_FRAME_SIZE = 2 * DW_STACK_SLOT;
const int LINKED_FRAME_CLANG_SIZE = LINKED_FRAME_SIZE;
const int INITIAL_PC_OFFSET = -EMPTY_FRAME_SIZE;
// DW_OP_breg<DW_REG_PC> names RIP, so a return-address expression is relative to the walking pc.
const bool DW_PC_EXPRESSION_SUPPORTED = true;

#elif defined(__aarch64__)

#define DWARF_SUPPORTED true

const int DW_REG_FP = 29;
const int DW_REG_SP = 31;
const int DW_REG_PC = 30;
const int EMPTY_FRAME_SIZE = 0;
const int LINKED_FRAME_SIZE = 0;
const int LINKED_FRAME_CLANG_SIZE = 2 * DW_STACK_SLOT;  // clang uses different frame layout than GCC
const int INITIAL_PC_OFFSET = DW_LINK_REGISTER;
// DW_OP_breg30 names LR, not the pc: canonical breg30 0 is the LR rule, any other such expression ends the walk.
const bool DW_PC_EXPRESSION_SUPPORTED = false;

#else

#define DWARF_SUPPORTED false

const int DW_REG_FP = 0;
const int DW_REG_SP = 1;
const int DW_REG_PC = 2;
const int EMPTY_FRAME_SIZE = 0;
const int LINKED_FRAME_SIZE = 0;
const int LINKED_FRAME_CLANG_SIZE = LINKED_FRAME_SIZE;
const int INITIAL_PC_OFFSET = DW_LINK_REGISTER;
const bool DW_PC_EXPRESSION_SUPPORTED = false;

#endif


struct FrameDesc {
    u32 loc;
    u32 cfa;
    int fp_off;
    int pc_off;
    // Per-row flags. A separate word rather than spare bits in the fields
    // above: `cfa` packs (cfa_off << 8 | cfa_reg) with cfa_off occupying the
    // full signed 24-bit range, and fp_off/pc_off already carry the
    // DW_PC_OFFSET and DW_LINK_REGISTER sentinels, so there is no bit left
    // that cannot collide. Costs 4 bytes per row, which
    // CodeCache::memoryUsage() accounts for automatically (it is sizeof-based).
    u32 flags;

    // The frame's CIE declared a signal-frame augmentation ('S'), so its
    // return-address column holds the exact interrupted PC rather than an
    // address after a call. Consumers must not apply the return-address
    // attribution adjustment to a pc recovered from such a row.
    static constexpr u32 FLAG_SIGNAL_FRAME = 1;
    static constexpr u32 FLAG_UNSUPPORTED_RETURN = 2;

    bool isSignalFrame() const { return (flags & FLAG_SIGNAL_FRAME) != 0; }
    bool hasUnsupportedReturn() const { return (flags & FLAG_UNSUPPORTED_RETURN) != 0; }

    static FrameDesc empty_frame;
    static FrameDesc default_frame;
    static FrameDesc default_clang_frame;
    static FrameDesc no_dwarf_frame;

    // Best-guess fallback frame layout when a PC doesn't map to any known library.
    // Per-library detection overrides this: on macOS via __eh_frame section presence,
    // on Linux via DwarfParser::detectedDefaultFrame().
    static const FrameDesc& fallback_default_frame() {
#if defined(__APPLE__) && defined(__aarch64__)
        return default_clang_frame;
#else
        return default_frame;
#endif
    }

    static int comparator(const void* p1, const void* p2) {
        FrameDesc* fd1 = (FrameDesc*)p1;
        FrameDesc* fd2 = (FrameDesc*)p2;
        return (int)(fd1->loc - fd2->loc);
    }
};


class DwarfParser {
  public:
    // One contiguous readable mapping of the ELF image, with an exclusive end.
    struct ReadRange {
        uintptr_t start;
        uintptr_t end;
    };

  private:
    const char* _name;
    const char* _image_base;
    const char* _ptr;
    // Raw section bounds, or the mapping of the indexed record being decoded.
    const char* _section_start;
    const char* _section_end;

    int _capacity;
    int _count;
    FrameDesc* _table;
    FrameDesc* _prev;

    int _linked_frame_size;  // detected from FP-based DWARF entries; -1 = undetected
    int _untracked_cie_starts;

    // A CFA rule plus the FP and return-address rules relative to it.
    struct InitialRules {
        u32 cfa_reg;
        int cfa_off;
        int fp_off;
        int64_t pc_off;
        // Tagged PC-relative offset, or 0 when no expression overrides pc_off.
        int pc_expr;
    };

    // The per-record slice of a CIE that the FDE path needs. With a CIE
    // resolved per FDE these values are per-record context, not parser-wide
    // state, so they travel by value; `valid` lets parseFde() skip a record
    // whose CIE is malformed instead of parsing its instructions with
    // defaults that would silently produce wrong unwind rows.
    struct CieInfo {
        u32 code_align;
        int data_align;
        u32 return_register;
        bool has_z_augmentation;
        // The augmentation string contains 'S': the FDEs referencing this CIE
        // describe signal frames, whose return-address column is the exact
        // interrupted PC. Becomes FrameDesc::FLAG_SIGNAL_FRAME on every row.
        bool is_signal_frame;
        bool valid;
        // Rules the CIE's initial instructions establish; every FDE starts from them.
        InitialRules initial;
    };

    // An incomplete operand also invalidates a CIE, whose rules other records inherit.
    // EXPR_TRUNCATED means the length or payload does not fit the enclosing record.
    enum ExpressionStatus {
        EXPR_OK,
        EXPR_MALFORMED,
        EXPR_INCOMPLETE_OPERAND,
        EXPR_TRUNCATED
    };

    static CieInfo defaultCieInfo() {
        return CieInfo{static_cast<u32>(sizeof(instruction_t)), -static_cast<int>(sizeof(void*)),
                       static_cast<u32>(DW_REG_PC), false, false, false,
                       {DW_REG_SP, EMPTY_FRAME_SIZE, DW_SAME_FP, INITIAL_PC_OFFSET, 0}};
    }

    // FrameDesc::flags value implied by `cie`.
    static u32 recordFlags(const CieInfo& cie) {
        return cie.is_signal_frame ? FrameDesc::FLAG_SIGNAL_FRAME : 0;
    }

    // Real toolchains emit long runs of FDEs sharing one CIE, so recently
    // resolved CIEs are memoized by start address: every FDE must resolve its
    // own CIE, but need not re-parse one already seen. The ring is small and
    // fixed so hostile sections cannot grow the memo; a wider working set
    // re-parses linearly, bounded by the tracked-CIE window.
    static const int kCieMemoSlots = 4;
    const char* _cie_memo_ptrs[kCieMemoSlots];
    CieInfo _cie_memo[kCieMemoSlots];
    int _cie_memo_next;
    // A malformed CIE degrades every FDE referencing it; warn once per
    // section rather than once per FDE.
    bool _cie_warning_emitted;

    // True if `size` bytes can be read at _ptr without leaving the section.
    // Guards against both over-reads (past _section_end) and under-reads
    // (_ptr moved before _section_start by an untrusted offset).
    bool canRead(size_t size) const {
        return _ptr >= _section_start && _ptr <= _section_end &&
               size <= (size_t)(_section_end - _ptr);
    }

    u8 get8() {
        if (!canRead(1)) {
            _ptr = _section_end;
            return 0;
        }
        return *_ptr++;
    }

    u16 get16() {
        if (!canRead(2)) {
            _ptr = _section_end;
            return 0;
        }
        const char* ptr = _ptr;
        _ptr += 2;
        u16 result;
        memcpy(&result, ptr, sizeof(u16));
        return result;
    }

    u32 get32() {
        if (!canRead(4)) {
            _ptr = _section_end;
            return 0;
        }
        const char* ptr = _ptr;
        _ptr += 4;
        u32 result;
        memcpy(&result, ptr, sizeof(u32));
        return result;
    }

    // A record-bounded LEB must terminate and fit in 32 bits. On failure, _ptr
    // advances to the earlier of the record and section ends, and out must not be used.
    bool getLeb(const char* end, u32& out) {
        if (end > _section_end) end = _section_end;
        u32 result = 0;
        for (u32 shift = 0; _ptr < end && shift < 35; shift += 7) {
            u8 b = *_ptr++;
            if (shift == 28 && (b & 0x70) != 0) break;  // bits above 32 would be lost
            result |= (u32)(b & 0x7f) << shift;
            if ((b & 0x80) == 0) {
                out = result;
                return true;
            }
        }
        out = 0;
        _ptr = end;
        return false;
    }

    // Signed counterpart of getLeb(end, out); same status and failure contract.
    bool getSLeb(const char* end, int& out) {
        if (end > _section_end) end = _section_end;
        int result = 0;
        for (u32 shift = 0; _ptr < end && shift < 35; shift += 7) {
            u8 b = *_ptr++;
            // A terminating fifth byte must be the sign extension of bit 31.
            if (shift == 28 && (b & 0x80) == 0 && (b & 0x78) != 0 && (b & 0x78) != 0x78) break;
            // Compute in unsigned to avoid signed left-shift overflow (UB) for
            // large shift values; the result is reinterpreted as signed below.
            result |= (int)((u32)(b & 0x7f) << shift);
            if ((b & 0x80) == 0) {
                if ((b & 0x40) != 0 && (shift += 7) < 32) {
                    result |= (int)(~0U << shift);
                }
                out = result;
                return true;
            }
        }
        out = 0;
        _ptr = end;
        return false;
    }

    // Record-bounded skip of an ignored LEB128 operand. Returns false when no
    // terminating byte lies before `end`; _ptr is left at `end`.
    bool skipLeb(const char* end) {
        if (end > _section_end) end = _section_end;
        while (_ptr < end) {
            u8 b = *_ptr++;
            if ((b & 0x80) == 0) return true;
        }
        return false;
    }

    // Advances _ptr by an image-supplied `len`, checked against `end` in integer
    // space before the pointer moves. Returns false when the block does not fit:
    // a length overrunning `end` (or _ptr already past it) leaves _ptr at `end`,
    // never past it.
    bool skipBytes(u32 len, const char* end) {
        if (end > _section_end) end = _section_end;
        if (_ptr > end || len > (size_t)(end - _ptr)) {
            _ptr = end;
            return false;
        }
        _ptr += len;
        return true;
    }

    // The PC is not read here; the table stores its image-relative offset.
    u32 getPcOffset() {
        uintptr_t field = reinterpret_cast<uintptr_t>(_ptr);
        return static_cast<u32>(field - reinterpret_cast<uintptr_t>(_image_base)) + get32();
    }

    void init(const char* name, const char* image_base);
    void parse(const char* eh_frame_hdr, size_t size, const ReadRange* ranges, size_t range_count);
    void parseEhFrame(const char* eh_frame, size_t size);
    CieInfo parseCie();
    CieInfo resolveCie(const char* cie_ptr, const ReadRange* range = nullptr);
    void parseFde(const ReadRange* ranges, size_t range_count);
    // Returns false when an operand is truncated or exceeds 32 bits, or a scaled offset
    // is out of range: the record's staged rows are discarded and no rule is published.
    bool parseInstructions(u32 loc, const char* end, const CieInfo& cie, InitialRules* initial = nullptr);
    ExpressionStatus parseExpression(const char *end, int &out);
    // Snapshot at record entry: addRecord() can rewrite the boundary row
    // in place and latch the fallback frame layout before validation completes.
    struct RowRollback {
        int base_count;
        int linked_frame_size;
        bool has_prev;
        FrameDesc prev;
    };
    // Restores the row table and layout detection, then returns false for
    // `return discardRecord(rollback)`.
    bool discardRecord(const RowRollback &rollback);
    // discardRecord() for a framing failure, which it logs.
    bool discardTruncatedRecord(const RowRollback &rollback);
    // Multiplies an operand by the CIE's data alignment factor. Returns false, with
    // `out` unchanged, if the product overflows int or equals a row sentinel.
    bool scaleOffset(long long off, int data_align, int &out);

    void addRecord(u32 loc, u32 cfa_reg, int cfa_off, int fp_off, int64_t pc_off, u32 flags);
    FrameDesc* addRecordRaw(u32 loc, int cfa, int fp_off, int pc_off, u32 flags);

  public:
    // Tag to disambiguate the .eh_frame_hdr (binary-search index) constructor
    // from the raw .eh_frame constructor below: with a size added, the two
    // would otherwise share a signature.
    struct EhFrameHdrTag {};
    // Indexed DWARF: the header and each CIE/FDE must fit in one readable range.
    DwarfParser(const char* name, const char* image_base, const char* eh_frame_hdr,
                size_t eh_frame_hdr_size, EhFrameHdrTag, const ReadRange* ranges, size_t range_count);
    DwarfParser(const char* name, const char* image_base, const char* eh_frame_hdr, size_t eh_frame_hdr_size,
                EhFrameHdrTag, const char* image_end);
    DwarfParser(const char* name, const char* image_base, const char* eh_frame, size_t eh_frame_size);

    // Ownership of the returned pointer transfers to the caller.
    // The caller is responsible for freeing it with free() (not delete[]).
    // DwarfParser has no destructor; _table is left dangling after this call is used.
    FrameDesc* table() {
        // Shrink the capacity-doubled buffer to _count entries here, at the
        // source, so every consumer of table()/count() already gets an
        // exactly-sized allocation instead of relying on a shared trim step
        // downstream.
        if (_table != nullptr && _count > 0 && _count < _capacity) {
            FrameDesc* trimmed = (FrameDesc*)realloc(_table, _count * sizeof(FrameDesc));
            if (trimmed != nullptr) {
                _table = trimmed;
            }
        }
        return _table;
    }

    int count() const {
        return _count;
    }

    // CIE record starts the raw .eh_frame scan could not track because the
    // bounded tracking window was full. Non-zero means FDEs referencing
    // later CIEs were skipped; the caller chooses how to surface it.
    int untrackedCieStarts() const {
        return _untracked_cie_starts;
    }

    const FrameDesc& detectedDefaultFrame() const {
        if (_linked_frame_size == LINKED_FRAME_CLANG_SIZE && LINKED_FRAME_CLANG_SIZE != LINKED_FRAME_SIZE) {
            return FrameDesc::default_clang_frame;
        }
        return FrameDesc::default_frame;
    }
};

#endif // _DWARF_H
