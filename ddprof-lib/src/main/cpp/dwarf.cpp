/*
 * Copyright 2021 Andrei Pangin
 * Copyright 2026, Datadog, Inc.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "dwarf.h"
#include "common.h"
#include "log.h"
#include <assert.h>
#include <limits.h>
#include <stdlib.h>

enum {
  DW_CFA_nop = 0x0,
  DW_CFA_set_loc = 0x1,
  DW_CFA_advance_loc1 = 0x2,
  DW_CFA_advance_loc2 = 0x3,
  DW_CFA_advance_loc4 = 0x4,
  DW_CFA_offset_extended = 0x5,
  DW_CFA_restore_extended = 0x6,
  DW_CFA_undefined = 0x7,
  DW_CFA_same_value = 0x8,
  DW_CFA_register = 0x9,
  DW_CFA_remember_state = 0xa,
  DW_CFA_restore_state = 0xb,
  DW_CFA_def_cfa = 0xc,
  DW_CFA_def_cfa_register = 0xd,
  DW_CFA_def_cfa_offset = 0xe,
  DW_CFA_def_cfa_expression = 0xf,
  DW_CFA_expression = 0x10,
  DW_CFA_offset_extended_sf = 0x11,
  DW_CFA_def_cfa_sf = 0x12,
  DW_CFA_def_cfa_offset_sf = 0x13,
  DW_CFA_val_offset = 0x14,
  DW_CFA_val_offset_sf = 0x15,
  DW_CFA_val_expression = 0x16,
  DW_CFA_AARCH64_negate_ra_state = 0x2d,
  DW_CFA_GNU_args_size = 0x2e,

  DW_CFA_advance_loc = 0x1,
  DW_CFA_offset = 0x2,
  DW_CFA_restore = 0x3,
};

enum {
  DW_OP_breg_pc = 0x70 + DW_REG_PC,
  DW_OP_const1u = 0x08,
  DW_OP_const1s = 0x09,
  DW_OP_const2u = 0x0a,
  DW_OP_const2s = 0x0b,
  DW_OP_const4u = 0x0c,
  DW_OP_const4s = 0x0d,
  DW_OP_constu = 0x10,
  DW_OP_consts = 0x11,
  DW_OP_minus = 0x1c,
  DW_OP_plus = 0x22,
};

enum {
  // DWARF Exception Header value format
  DW_EH_PE_uleb128 = 0x01,
  DW_EH_PE_udata2 = 0x02,
  DW_EH_PE_udata4 = 0x03,
  DW_EH_PE_udata8 = 0x04,
  DW_EH_PE_sleb128 = 0x09,
  DW_EH_PE_sdata2 = 0x0a,
  DW_EH_PE_sdata4 = 0x0b,
  DW_EH_PE_sdata8 = 0x0c,
  // DWARF Exception Header application
  DW_EH_PE_absptr = 0x00,
  DW_EH_PE_pcrel = 0x10,
  DW_EH_PE_datarel = 0x30,
  // valid in both
  DW_EH_PE_omit = 0xff,
};

// pc_off for a return-address rule the walker cannot evaluate (another register, an
// expression, a value rule); addRecord() marks such rows DW_REG_INVALID so the walk
// stops there instead of trusting a stale LR or stack slot.
static const int DW_PC_UNTRACKED = DW_LINK_REGISTER + 1;
// Parsing needs a separate end-of-stack state without reserving another row offset.
static constexpr int64_t DW_PC_END = static_cast<int64_t>(INT_MIN) - 1;

// The CFA expression binutils emits for x86-64 PLT stubs (bfd/elf64-x86-64.c,
// elf_x86_64_eh_frame_plt): CFA = rsp + 8 + (((rip & 15) >= 11) << 3).
// dwarfStep.inline.h applies this rule for DW_REG_PLT rows, so only a payload
// matching it byte-for-byte may select that tag.
static const u8 PLT_CFA_EXPRESSION[] = {
    0x77, 0x08,  // DW_OP_breg7 (rsp) +8
    0x80, 0x00,  // DW_OP_breg16 (rip) +0
    0x3f, 0x1a,  // DW_OP_lit15; DW_OP_and        -> rip & 15
    0x3b, 0x2a,  // DW_OP_lit11; DW_OP_ge         -> >= 11
    0x33, 0x24,  // DW_OP_lit3; DW_OP_shl         -> 0 or 8
    0x22,        // DW_OP_plus
};

FrameDesc FrameDesc::empty_frame = {0, DW_REG_SP | EMPTY_FRAME_SIZE << 8,
                                    DW_SAME_FP, INITIAL_PC_OFFSET};
FrameDesc FrameDesc::default_frame = {0, DW_REG_FP | LINKED_FRAME_SIZE << 8,
                                      -LINKED_FRAME_SIZE,
                                      -LINKED_FRAME_SIZE + DW_STACK_SLOT};
FrameDesc FrameDesc::default_clang_frame = {0, DW_REG_FP | LINKED_FRAME_CLANG_SIZE << 8, -LINKED_FRAME_CLANG_SIZE, -LINKED_FRAME_CLANG_SIZE + DW_STACK_SLOT};
FrameDesc FrameDesc::no_dwarf_frame = {0, DW_REG_INVALID, DW_REG_INVALID, DW_REG_INVALID};

void DwarfParser::init(const char *name, const char *image_base) {
  _name = name;
  _image_base = image_base;
  _section_start = nullptr;
  _section_end = nullptr;

  _capacity = 128;
  _count = 0;
  _table = (FrameDesc *)malloc(_capacity * sizeof(FrameDesc));
  _prev = NULL;

  _linked_frame_size = -1;
  _cie_memo_next = 0;
  for (int i = 0; i < kCieMemoSlots; i++) {
    _cie_memo_ptrs[i] = NULL;
  }
  _cie_warning_emitted = false;
  _untracked_cie_starts = 0;
}

DwarfParser::DwarfParser(const char *name, const char *image_base,
                         const char *eh_frame_hdr, size_t eh_frame_hdr_size,
                         EhFrameHdrTag, const ReadRange* ranges, size_t range_count) {
  init(name, image_base);
  parse(eh_frame_hdr, eh_frame_hdr_size, ranges, range_count);
}

DwarfParser::DwarfParser(const char *name, const char *image_base,
                         const char *eh_frame_hdr, size_t eh_frame_hdr_size,
                         EhFrameHdrTag, const char *image_end) {
  ReadRange range{reinterpret_cast<uintptr_t>(image_base), reinterpret_cast<uintptr_t>(image_end)};
  init(name, image_base);
  parse(eh_frame_hdr, eh_frame_hdr_size, &range, 1);
}

DwarfParser::DwarfParser(const char *name, const char *image_base,
                         const char *eh_frame, size_t eh_frame_size) {
  init(name, image_base);
  parseEhFrame(eh_frame, eh_frame_size);
}

static constexpr u8 omit_sign_bit(u8 value) {
  // each signed flag = unsigned equivalent | 0x80
  return value & 0xf7;
}

static constexpr u8 omit_sign_bit_mask_low(u8 value) {
  // each signed flag = unsigned equivalent | 0x80
  return value & 0x7;
}

// Overlapping loads may clip a mapping at different ends. Choose the longest
// containing range without joining ranges across mapping boundaries.
static const DwarfParser::ReadRange* findReadRange(const DwarfParser::ReadRange* ranges,
                                                  size_t count, uintptr_t address, size_t size) {
  const DwarfParser::ReadRange* best = nullptr;
  for (size_t i = 0; i < count; i++) {
    const auto& range = ranges[i];
    if (address >= range.start && address < range.end && size <= range.end - address &&
        (best == nullptr || range.end > best->end)) {
      best = &range;
    }
  }
  return best;
}

void DwarfParser::parse(const char *eh_frame_hdr, size_t size, const ReadRange* ranges, size_t range_count) {
  uintptr_t header = reinterpret_cast<uintptr_t>(eh_frame_hdr);
  if (eh_frame_hdr == nullptr || size < 16 || !findReadRange(ranges, range_count, header, size)) {
    return;
  }

  u8 version = eh_frame_hdr[0];
  u8 eh_frame_ptr_enc = eh_frame_hdr[1];
  u8 fde_count_enc = eh_frame_hdr[2];
  u8 table_enc = eh_frame_hdr[3];

  if (version != 1 ||
      omit_sign_bit_mask_low(eh_frame_ptr_enc) != DW_EH_PE_udata4 ||
      omit_sign_bit_mask_low(fde_count_enc) != DW_EH_PE_udata4
      // note that DW_EH_PE_pcrel is not supported, it remains to be seen
      // whether support should be added
      || omit_sign_bit(table_enc) != (DW_EH_PE_datarel | DW_EH_PE_udata4)) {
    Log::warn("Unsupported .eh_frame_hdr [%02x%02x%02x%02x] in %s", version,
              eh_frame_ptr_enc, fde_count_enc, table_enc, _name);
    return;
  }

  u32 fde_count;
  memcpy(&fde_count, eh_frame_hdr + 8, sizeof(fde_count));
  // Table starts at offset 12 (4-byte header + 4-byte eh_frame_ptr + 4-byte fde_count).
  // Each entry is a (initial_loc, fde_ptr) pair of 4-byte section-relative
  // offsets (DW_EH_PE_datarel | DW_EH_PE_udata4). Reject a count that would
  // make the table walk read past the section.
  const char* table = eh_frame_hdr + 12;
  if (fde_count > (size - 12) / 8) {
    Log::warn("Truncated or invalid .eh_frame_hdr (fde_count=%u, size=%lu) in %s",
              fde_count, (unsigned long)size, _name);
    return;
  }
  for (u32 i = 0; i < fde_count; i++) {
    // Read the signed FDE offset and validate its length field before forming a pointer.
    int32_t off;
    memcpy(&off, table + (static_cast<size_t>(i) * 2 + 1) * sizeof(off), sizeof(off));
    uintptr_t address;
    if (__builtin_add_overflow(header, off, &address) || address < reinterpret_cast<uintptr_t>(_image_base)) {
      continue;
    }
    const ReadRange* range = findReadRange(ranges, range_count, address, sizeof(u32));
    if (range == nullptr) continue;
    _section_start = reinterpret_cast<const char*>(range->start);
    _section_end = reinterpret_cast<const char*>(range->end);
    _ptr = reinterpret_cast<const char*>(address);
    parseFde(ranges, range_count);
  }
}

// Parse raw .eh_frame (or __eh_frame on macOS) without a binary-search index.
// Records are CIE/FDE sequences laid out linearly; terminated by a 4-byte zero or EOF.
void DwarfParser::parseEhFrame(const char *eh_frame, size_t size) {
  if (eh_frame == NULL || size < 4) {
    return;
  }
  // Publish the read window so the get*/skip* helpers clamp to it.
  _section_start = eh_frame;
  _section_end = eh_frame + size;
  _ptr = eh_frame;

  // Only tracked CIE record starts can be referenced by an FDE; a byte sequence
  // inside another record cannot become a CIE. The tracking array stays bounded.
  static constexpr int kTrackedCieStarts = 256;
  ptrdiff_t cie_start_offs[kTrackedCieStarts];
  int cie_start_count = 0;

  while (canRead(4)) {
    const char *record_start = _ptr;
    u32 length = get32();
    if (length == 0) {
      break;  // terminator
    }
    if (length == 0xffffffff) {
      break;  // 64-bit DWARF not supported
    }

    if (length > (size_t)(_section_end - record_start) - 4) {
      break;
    }
    const char *record_end = record_start + 4 + length;

    // The CIE id / CIE pointer is the first four bytes of the record. A shorter
    // record is neither a CIE nor an FDE; skip it without reading the id, which
    // would consume bytes of the next record.
    if (length < 4) {
      _ptr = record_end;
      continue;
    }
    u32 cie_id = get32();

    if (cie_id == 0) {
      if (cie_start_count < kTrackedCieStarts) {
        cie_start_offs[cie_start_count++] = record_start - _section_start;
      } else {
        _untracked_cie_starts++;
      }
    } else {
      // The FDE references a CIE backward from its CIE pointer field.
      const char *cie_ptr = NULL;
      ptrdiff_t ref = (record_start + 4) - _section_start - static_cast<ptrdiff_t>(cie_id);
      for (int i = 0; i < cie_start_count; i++) {
        if (cie_start_offs[i] == ref) {
          cie_ptr = _section_start + ref;
          break;
        }
      }
      if (cie_ptr == NULL) {
        _ptr = record_end;
        continue;
      }
      CieInfo cie = resolveCie(cie_ptr);
      if (!cie.valid) {
        _ptr = record_end;
        continue;
      }
      // After cie_id: [pcrel-range-start 4 bytes][range-len 4 bytes][aug-data-len LEB][aug-data][instructions]
      // Assumes DW_EH_PE_pcrel | DW_EH_PE_sdata4 encoding for range-start (clang macOS default).
      // The augmentation data length field (and the data itself) is only present when the CIE
      // augmentation string starts with 'z'.
      // rule 1: compare in integer space — `_ptr + 8` can form a pointer past
      // one-past-the-end when the record ends at the backing buffer boundary
      if (record_end - _ptr < 8) {
        // Same per-record granularity as the augmentation-length rejection
        // below: the record boundary is known, so skip it and keep parsing.
        _ptr = record_end;
        continue;
      }
      u32 range_start = getPcOffset();
      u32 range_len = get32();
      if (cie.has_z_augmentation) {
        // Either failure leaves the record boundary known: skip the record and
        // resume, so later valid FDEs keep their unwind rows. skipBytes()
        // checks the advance in integer space (an unchecked `_ptr += aug_len`
        // is UB past the section) and leaves _ptr at the record end on failure.
        u32 aug_len;
        if (!getLeb(record_end, aug_len) || !skipBytes(aug_len, record_end)) {
          _ptr = record_end;
          continue;
        }
      }
      if (parseInstructions(range_start, record_end, cie)) {
        addRecord(range_start + range_len, DW_REG_FP, LINKED_FRAME_CLANG_SIZE,
                  -LINKED_FRAME_CLANG_SIZE, -LINKED_FRAME_CLANG_SIZE + DW_STACK_SLOT,
                  recordFlags(cie));
      }
    }

    _ptr = record_end;
  }

  if (_count > 1) {
    qsort(_table, _count, sizeof(FrameDesc), FrameDesc::comparator);
  }
}

// Parses the CIE starting at _ptr. The returned CieInfo carries the platform
// defaults with valid=false on every rejection path, so a caller that ignores
// `valid` still sees sane alignment factors rather than a previous record's.
DwarfParser::CieInfo DwarfParser::parseCie() {
  CieInfo cie = defaultCieInfo();

  // rule 1: canRead() bounds _ptr in integer space, on both ends.
  if (!canRead(4)) return cie;
  u32 cie_len = get32();
  if (cie_len == 0 || cie_len == 0xffffffff) {
    return cie;
  }

  const char *cie_start = _ptr;
  // rule 1: check the declared length against the remaining section bytes in
  // integer space before forming cie_end; canRead() left _ptr inside the
  // section, so the difference cannot underflow.
  if (cie_len > (size_t)(_section_end - cie_start)) return cie;
  const char *cie_end = cie_start + cie_len;

  if (cie_len < 5) return cie;
  u32 cie_id = get32();
  if (cie_id != 0) return cie;
  u8 version = get8();
  // Versions handled below: 1 (.eh_frame, and DWARF2/3 .debug_frame) and 3
  // share one layout; 4 inserts address_size and segment_selector_size
  // between the augmentation string and code_alignment_factor. Anything else
  // is a layout this parser cannot read, so the fields it wants are not where
  // it would look for them.
  if (version != 1 && version != 3 && version != 4) return cie;

  // The augmentation string is null-terminated. 'z' is only meaningful as the
  // first character (it declares the augmentation-data block); 'S' may appear
  // anywhere in the string and marks a signal frame.
  if (_ptr < cie_end) {
    cie.has_z_augmentation = (*_ptr == 'z');
  }
  while (_ptr < cie_end) {
    char c = *_ptr++;
    if (c == 0) break;
    if (c == 'S') cie.is_signal_frame = true;
  }

  if (version >= 4) {
    if (cie_end - _ptr < 2) return cie;
    _ptr += 2;  // address_size, segment_selector_size
  }

  // Zero code alignment collapses unwind rows; zero data alignment would make
  // the walker read saved registers from the CFA instead of their real slots.
  u32 code_align;
  int data_align;
  if (!getLeb(cie_end, code_align) || !getSLeb(cie_end, data_align) ||
      code_align == 0 || data_align == 0) {
    return cie;
  }
  cie.code_align = code_align;
  cie.data_align = data_align;

  // Read the CIE's return-address column and skip any augmentation data before
  // parsing the CIE's initial rules.
  if (version == 1) {
    if (cie_end - _ptr < 1) return cie;
    cie.return_register = get8();
  } else {
    if (!getLeb(cie_end, cie.return_register)) return cie;
  }
  if (cie.return_register != DW_REG_PC) {
    // Only the ABI return-address register has an implicit initial location (CFA-8 or LR).
    cie.initial.pc_off = DW_PC_UNTRACKED;
  }
  if (cie.has_z_augmentation) {
    u32 augmentation_size;
    if (!getLeb(cie_end, augmentation_size) || !skipBytes(augmentation_size, cie_end)) return cie;
  }
  if (!parseInstructions(0, cie_end, cie, &cie.initial)) return cie;
  _ptr = cie_end;
  cie.valid = true;
  return cie;
}

// Resolves the CIE without moving the FDE cursor or changing its read window.
DwarfParser::CieInfo DwarfParser::resolveCie(const char *cie_ptr, const ReadRange* range) {
  for (int i = 0; i < kCieMemoSlots; i++) {
    if (cie_ptr == _cie_memo_ptrs[i]) {
      return _cie_memo[i];
    }
  }

  const char *saved_ptr = _ptr;
  const char* saved_start = _section_start;
  const char* saved_end = _section_end;
  if (range != nullptr) {
    _section_start = reinterpret_cast<const char*>(range->start);
    _section_end = reinterpret_cast<const char*>(range->end);
  }
  _ptr = cie_ptr;
  CieInfo cie = parseCie();
  _ptr = saved_ptr;
  _section_start = saved_start;
  _section_end = saved_end;

  int slot = _cie_memo_next;
  _cie_memo_next = (slot + 1) % kCieMemoSlots;
  _cie_memo_ptrs[slot] = cie_ptr;
  _cie_memo[slot] = cie;

  if (!cie.valid && !_cie_warning_emitted) {
    _cie_warning_emitted = true;
    Log::warn("Malformed CIE in %s; FDEs referencing it are skipped", _name);
  }
  return cie;
}

void DwarfParser::parseFde(const ReadRange* ranges, size_t range_count) {
  u32 fde_len = get32();
  if (fde_len == 0 || fde_len == 0xffffffff) {
    return;
  }

  const char *fde_start = _ptr;
  // Validate the complete FDE before reading its CIE offset or instructions.
  if (fde_len < sizeof(u32) || !canRead(fde_len)) return;
  const char *fde_end = fde_start + fde_len;

  uintptr_t field = reinterpret_cast<uintptr_t>(fde_start);
  u32 cie_offset = get32();
  if (cie_offset > field - reinterpret_cast<uintptr_t>(_image_base)) return;
  uintptr_t cie_address = field - cie_offset;
  const ReadRange* cie_range = findReadRange(ranges, range_count, cie_address, sizeof(u32));
  if (cie_range == nullptr) return;
  CieInfo cie = resolveCie(reinterpret_cast<const char*>(cie_address), cie_range);
  // Without a readable CIE, neither the alignment factors nor the presence of
  // the augmentation-data-length field is known. Parsing this FDE anyway
  // would feed misaligned bytes to parseInstructions and emit arbitrary
  // unwind rows; emitting no rows for it is strictly safer.
  if (!cie.valid) return;
  _ptr = fde_start + 4;

  if (fde_end - _ptr < 8) return;  // rule 1: integer-space bound, no pointer formed
  u32 range_start = getPcOffset();
  u32 range_len = get32();
  if (cie.has_z_augmentation) {
    // Same integer-space check as parseEhFrame(): an unchecked advance by the
    // image-supplied aug-data length forms a pointer past the section (UB);
    // skipBytes() also rejects _ptr already past fde_end.
    u32 aug_len;
    if (!getLeb(fde_end, aug_len) || !skipBytes(aug_len, fde_end)) {
      return;
    }
  }
  if (!parseInstructions(range_start, fde_end, cie)) {
    return;
  }
  addRecord(range_start + range_len, DW_REG_FP, LINKED_FRAME_SIZE,
            -LINKED_FRAME_SIZE, -LINKED_FRAME_SIZE + DW_STACK_SLOT,
            recordFlags(cie));
}

// Parses the CFI instructions of one record bounded by `end`: the bytes past it
// belong to a following record, so an operand that crosses it rejects this one.
bool DwarfParser::parseInstructions(u32 loc, const char *end, const CieInfo &cie, InitialRules* initial) {
  // `end` is derived from an untrusted record length; never let it run past
  // the section. Every operand read inside the loop is bounded by `end`, and
  // this clamp keeps the loop bound honest even on a miscomputed caller.
  if (end > _section_end) {
    end = _section_end;
  }
  const u32 code_align = cie.code_align;
  const int data_align = cie.data_align;
  const u32 return_reg = cie.return_register;
  const bool abi_return_reg = (return_reg == DW_REG_PC);
  const u32 record_flags = recordFlags(cie);

  const bool has_base_prev = _prev != NULL && _count > 0;
  const RowRollback rollback = {
      _count,
      _linked_frame_size,
      has_base_prev,
      has_base_prev ? *_prev : FrameDesc(),
  };

  u32 cfa_reg = cie.initial.cfa_reg;
  int cfa_off = cie.initial.cfa_off;
  int fp_off = cie.initial.fp_off;
  int64_t pc_off = cie.initial.pc_off;
  int pc_expr = cie.initial.pc_expr;

  u32 rem_cfa_reg = cfa_reg;
  int rem_cfa_off = cfa_off;
  int rem_fp_off = fp_off;
  int64_t rem_pc_off = pc_off;
  int rem_pc_expr = pc_expr;
  // FrameDesc stores a PC expression in fp_off; the walker then keeps FP unchanged.
  auto emit = [&](u32 at) {
    addRecord(at, cfa_reg, cfa_off, pc_expr != 0 ? pc_expr : fp_off, pc_off, record_flags);
  };

  while (_ptr < end) {
    u8 op = get8();
    switch (op >> 6) {
    case 0:
      switch (op) {
      case DW_CFA_nop:
        break;
      case DW_CFA_set_loc:
        if (initial != nullptr) return false;
        _ptr = end;
        break;
      case DW_CFA_advance_loc1:
        if (initial == nullptr) emit(loc);
        if ((size_t)(end - _ptr) < 1) {
          return discardTruncatedRecord(rollback);
        }
        loc += get8() * code_align;
        break;
      case DW_CFA_advance_loc2:
        if (initial == nullptr) emit(loc);
        if ((size_t)(end - _ptr) < 2) {
          return discardTruncatedRecord(rollback);
        }
        loc += get16() * code_align;
        break;
      case DW_CFA_advance_loc4:
        if (initial == nullptr) emit(loc);
        if ((size_t)(end - _ptr) < 4) {
          return discardTruncatedRecord(rollback);
        }
        loc += get32() * code_align;
        break;
      case DW_CFA_offset_extended: {
        u32 reg;
        if (!getLeb(end, reg)) {
          return discardTruncatedRecord(rollback);
        }
        if (reg == DW_REG_FP || reg == return_reg) {
          u32 off;
          if (!getLeb(end, off)) return discardTruncatedRecord(rollback);
          int scaled;
          if (!scaleOffset(off, data_align, scaled)) return discardRecord(rollback);
          if (reg == DW_REG_FP) fp_off = scaled;
          if (reg == return_reg) {
            pc_off = scaled;
            pc_expr = 0;
          }
        } else {
          if (!skipLeb(end)) return discardTruncatedRecord(rollback);
        }
        break;
      }
      case DW_CFA_restore_extended:
      case DW_CFA_same_value: {
        // Restore takes the CIE's rule, which can be a non-default slot; same_value
        // means "as on entry", which only the ABI return-address register can represent.
        u32 reg;
        if (!getLeb(end, reg)) {
          return discardTruncatedRecord(rollback);
        }
        if (reg == DW_REG_FP) {
          fp_off = op == DW_CFA_restore_extended ? cie.initial.fp_off : DW_SAME_FP;
        }
        if (reg == return_reg) {
          pc_off = op == DW_CFA_restore_extended ? cie.initial.pc_off
                                                 : (abi_return_reg ? INITIAL_PC_OFFSET : DW_PC_UNTRACKED);
          pc_expr = op == DW_CFA_restore_extended ? cie.initial.pc_expr : 0;
        }
        break;
      }
      case DW_CFA_undefined: {
        u32 reg;
        if (!getLeb(end, reg)) return discardTruncatedRecord(rollback);
        if (reg == DW_REG_FP) {
          fp_off = DW_SAME_FP;
        }
        if (reg == return_reg) {
          // An explicitly undefined return address is an outermost frame, not a failed unwind.
          pc_off = DW_PC_END;
          pc_expr = 0;
        }
        break;
      }
      case DW_CFA_register: {
        u32 reg;
        if (!getLeb(end, reg) || !skipLeb(end)) {
          return discardTruncatedRecord(rollback);
        }
        if (reg == return_reg) {
          pc_off = DW_PC_UNTRACKED;
          pc_expr = 0;
        }
        break;
      }
      case DW_CFA_remember_state:
        rem_cfa_reg = cfa_reg;
        rem_cfa_off = cfa_off;
        rem_fp_off = fp_off;
        rem_pc_off = pc_off;
        rem_pc_expr = pc_expr;
        break;
      case DW_CFA_restore_state:
        cfa_reg = rem_cfa_reg;
        cfa_off = rem_cfa_off;
        fp_off = rem_fp_off;
        pc_off = rem_pc_off;
        pc_expr = rem_pc_expr;
        break;
      case DW_CFA_def_cfa: {
        u32 reg, off;
        if (!getLeb(end, reg) || !getLeb(end, off)) {
          return discardTruncatedRecord(rollback);
        }
        cfa_reg = reg;
        if (!scaleOffset(off, 1, cfa_off)) return discardRecord(rollback);
        break;
      }
      case DW_CFA_def_cfa_register: {
        u32 reg;
        if (!getLeb(end, reg)) {
          return discardTruncatedRecord(rollback);
        }
        cfa_reg = reg;
        break;
      }
      case DW_CFA_def_cfa_offset: {
        u32 off;
        if (!getLeb(end, off)) {
          return discardTruncatedRecord(rollback);
        }
        if (!scaleOffset(off, 1, cfa_off)) return discardRecord(rollback);
        break;
      }
      case DW_CFA_def_cfa_expression: {
        // The PLT rule applies only to a payload that both fits the record and
        // matches the expression binutils emits for PLT stubs; an unreadable
        // length or an overrunning payload discards the record as a whole.
        u32 len;
        if (!getLeb(end, len) || len > (size_t)(end - _ptr)) {
          return discardTruncatedRecord(rollback);
        }
        cfa_reg = len == sizeof(PLT_CFA_EXPRESSION) &&
                          memcmp(_ptr, PLT_CFA_EXPRESSION, sizeof(PLT_CFA_EXPRESSION)) == 0
                      ? DW_REG_PLT
                      : DW_REG_INVALID;
        cfa_off = DW_STACK_SLOT;
        _ptr += len;
        break;
      }
      case DW_CFA_expression: {
        u32 reg, len;
        if (!getLeb(end, reg) || !getLeb(end, len) || !skipBytes(len, end)) {
          return discardTruncatedRecord(rollback);
        }
        if (reg == return_reg) {
          pc_off = DW_PC_UNTRACKED;
          pc_expr = 0;
        }
        break;
      }
      case DW_CFA_offset_extended_sf: {
        u32 reg;
        if (!getLeb(end, reg)) {
          return discardTruncatedRecord(rollback);
        }
        if (reg == DW_REG_FP || reg == return_reg) {
          int off;
          if (!getSLeb(end, off)) return discardTruncatedRecord(rollback);
          int scaled;
          if (!scaleOffset(off, data_align, scaled)) return discardRecord(rollback);
          if (reg == DW_REG_FP) fp_off = scaled;
          if (reg == return_reg) {
            pc_off = scaled;
            pc_expr = 0;
          }
        } else {
          if (!skipLeb(end)) return discardTruncatedRecord(rollback);
        }
        break;
      }
      case DW_CFA_def_cfa_sf: {
        u32 reg;
        int off;
        if (!getLeb(end, reg) || !getSLeb(end, off)) {
          return discardTruncatedRecord(rollback);
        }
        cfa_reg = reg;
        if (!scaleOffset(off, data_align, cfa_off)) return discardRecord(rollback);
        break;
      }
      case DW_CFA_def_cfa_offset_sf: {
        int off;
        if (!getSLeb(end, off)) {
          return discardTruncatedRecord(rollback);
        }
        if (!scaleOffset(off, data_align, cfa_off)) return discardRecord(rollback);
        break;
      }
      case DW_CFA_val_offset:
      case DW_CFA_val_offset_sf: {
        u32 reg;
        if (!getLeb(end, reg) || !skipLeb(end)) return discardTruncatedRecord(rollback);
        if (reg == return_reg) {
          pc_off = DW_PC_UNTRACKED;
          pc_expr = 0;
        }
        break;
      }
      case DW_CFA_val_expression: {
        const char *reg_start = _ptr;
        u32 reg;
        if (!getLeb(end, reg)) return discardTruncatedRecord(rollback);
        if (reg != return_reg) {
          u32 len;
          if (!getLeb(end, len) || !skipBytes(len, end)) return discardTruncatedRecord(rollback);
          break;
        }
        if (!abi_return_reg) {
          u32 len;
          if (!getLeb(end, len) || !skipBytes(len, end)) return discardTruncatedRecord(rollback);
          pc_off = DW_PC_UNTRACKED;
          pc_expr = 0;
          break;
        }

        const char *block = _ptr;
        int offset;
        ExpressionStatus status = parseExpression(end, offset);
        if (status == EXPR_TRUNCATED || (initial != nullptr && status == EXPR_INCOMPLETE_OPERAND)) {
          return discardTruncatedRecord(rollback);
        }
        // On arm64 breg30 names LR, not PC. Only the exact LR + 0 block is usable.
        bool link_register = !DW_PC_EXPRESSION_SUPPORTED && status == EXPR_OK &&
                             block - reg_start == 1 && _ptr - block == 3 &&
                             block[0] == 2 && static_cast<u8>(block[1]) == DW_OP_breg_pc && block[2] == 0;
        if (status == EXPR_OK && DW_PC_EXPRESSION_SUPPORTED && offset != 0) {
          pc_off = INITIAL_PC_OFFSET;
          pc_expr = DW_PC_OFFSET | static_cast<int>(static_cast<u32>(offset) << 1);
        } else {
          // An unusable replacement must not expose the previous return-address rule.
          pc_off = link_register ? DW_LINK_REGISTER : DW_PC_UNTRACKED;
          pc_expr = 0;
        }
        break;
      }
#ifdef __aarch64__
      case DW_CFA_AARCH64_negate_ra_state:
        break;
#endif
      case DW_CFA_GNU_args_size:
        if (!skipLeb(end)) {
          return discardTruncatedRecord(rollback);
        }
        break;
      default:
        Log::warn("Unknown DWARF instruction 0x%x in %s", op, _name);
        // FDE rows already emitted describe earlier PCs; a partial CIE has no usable initial state.
        return initial == nullptr;
      }
      break;
    case DW_CFA_advance_loc:
      if (initial == nullptr) emit(loc);
      loc += (op & 0x3f) * code_align;
      break;
    case DW_CFA_offset: {
      u32 off;
      if (!getLeb(end, off)) {
        return discardTruncatedRecord(rollback);
      }
      u32 reg = op & 0x3f;
      if (reg == DW_REG_FP || reg == return_reg) {
        int scaled;
        if (!scaleOffset(off, data_align, scaled)) return discardRecord(rollback);
        if (reg == DW_REG_FP) fp_off = scaled;
        if (reg == return_reg) {
          pc_off = scaled;
          pc_expr = 0;
        }
      }
      break;
    }
    case DW_CFA_restore: {
      u32 reg = op & 0x3f;
      if (reg == DW_REG_FP) {
        fp_off = cie.initial.fp_off;
      }
      if (reg == return_reg) {
        pc_off = cie.initial.pc_off;
        pc_expr = cie.initial.pc_expr;
      }
      break;
    }
    }
  }

  if (initial != nullptr) {
    *initial = InitialRules{cfa_reg, cfa_off, fp_off, pc_off, pc_expr};
  } else {
    emit(loc);
  }
  return true;
}

bool DwarfParser::scaleOffset(long long off, int data_align, int &out) {
  long long scaled = off * data_align;
  // The two lowest int values are row sentinels, not offsets.
  if (scaled <= DW_PC_UNTRACKED || scaled > INT_MAX) {
    Log::warn("DWARF offset out of range in %s", _name);
    return false;
  }
  out = static_cast<int>(scaled);
  return true;
}

bool DwarfParser::discardTruncatedRecord(const RowRollback &rollback) {
  Log::warn("Truncated DWARF instruction in %s", _name);
  return discardRecord(rollback);
}

bool DwarfParser::discardRecord(const RowRollback &rollback) {
  _count = rollback.base_count;
  _linked_frame_size = rollback.linked_frame_size;
  // A realloc inside addRecordRaw() can invalidate the saved _prev address.
  _prev = rollback.base_count > 0 ? &_table[rollback.base_count - 1] : NULL;
  if (rollback.has_prev) {
    _table[rollback.base_count - 1] = rollback.prev;
  }
  return false;
}

static size_t fixedOperandSize(u8 op) {
  switch (op) {
  case DW_OP_const1u:
  case DW_OP_const1s:
    return 1;
  case DW_OP_const2u:
  case DW_OP_const2s:
    return 2;
  case DW_OP_const4u:
  case DW_OP_const4s:
    return 4;
  default:
    return 0;
  }
}

// Only expressions derived from the return-address register produce an offset.
// _ptr ends at the expression boundary unless its length or payload overruns
// the record, in which case no rows from that record can be used.
DwarfParser::ExpressionStatus DwarfParser::parseExpression(const char *end, int &out) {
  out = 0;

  if (end > _section_end) end = _section_end;
  u32 len;
  if (!getLeb(end, len)) {
    Log::warn("Unreadable DWARF expression length in %s", _name);
    return EXPR_TRUNCATED;
  }
  // Bound in integer space, as skipBytes() does: `_ptr + len` with an
  // image-supplied len can point past the record (UB before any comparison).
  // A successful read leaves _ptr <= end, so `end - _ptr` cannot underflow. An
  // expression cut off by the record end is not a prefix to evaluate.
  if (len > (size_t)(end - _ptr)) {
    Log::warn("DWARF expression overruns its record in %s", _name);
    _ptr = end;
    return EXPR_TRUNCATED;
  }
  const char *expr_end = _ptr + len;

  // A wider accumulator preserves intermediate values outside the tagged range.
  long long pc_off = 0;
  long long tos = 0;
  // Set when DW_OP_breg_pc supplies the accumulator's PC-derived term. Only a
  // result carrying this term describes the previous PC relative to the
  // current one; see the function comment.
  bool pc_derived = false;

  // Every operand read is bounded by expr_end, so an operand cannot consume
  // the CFI bytes that follow the expression.
  while (_ptr < expr_end) {
    u8 op = get8();
    // _ptr <= expr_end here: get8() consumed one byte below expr_end.
    if (fixedOperandSize(op) > (size_t)(expr_end - _ptr)) {
      Log::warn("Truncated DWARF opcode 0x%x operand in %s", op, _name);
      _ptr = expr_end;
      return EXPR_INCOMPLETE_OPERAND;
    }
    switch (op) {
    case DW_OP_breg_pc: {
      int off;
      if (!getSLeb(expr_end, off)) return EXPR_INCOMPLETE_OPERAND;
      pc_off = off;
      pc_derived = true;
      break;
    }
    case DW_OP_const1u:
      tos = get8();
      break;
    case DW_OP_const1s:
      tos = (signed char)get8();
      break;
    case DW_OP_const2u:
      tos = get16();
      break;
    case DW_OP_const2s:
      tos = (short)get16();
      break;
    case DW_OP_const4u:
      // Zero-extend: const4u pushes an unsigned value, and the minus path
      // below must not reinterpret 0xffffffff as -1.
      tos = (u64)(u32)get32();
      break;
    case DW_OP_const4s:
      tos = (int)get32();
      break;
    case DW_OP_constu: {
      u32 v;
      if (!getLeb(expr_end, v)) return EXPR_INCOMPLETE_OPERAND;
      tos = v;
      break;
    }
    case DW_OP_consts: {
      int v;
      if (!getSLeb(expr_end, v)) return EXPR_INCOMPLETE_OPERAND;
      tos = v;
      break;
    }
    case DW_OP_minus:
      pc_off -= tos;
      break;
    case DW_OP_plus:
      pc_off += tos;
      break;
    default:
      Log::warn("Unknown DWARF opcode 0x%x in %s", op, _name);
      _ptr = expr_end;
      return EXPR_MALFORMED;
    }
    // Each step changes the accumulator by less than 2^32; keep headroom for the next.
    if (pc_off > (1LL << 62) || pc_off < -(1LL << 62)) {
      Log::warn("DWARF expression overflow in %s", _name);
      _ptr = expr_end;
      return EXPR_MALFORMED;
    }
  }

  // The caller packs the result as DW_PC_OFFSET | (offset << 1) and the walker
  // recovers it with an arithmetic shift: an offset outside the signed 31 bits
  // the tag leaves would be published as a different, apparently valid value
  // (INT_MAX decodes to -1).
  if (pc_off < -(1LL << 30) || pc_off > (1LL << 30) - 1) {
    Log::warn("DWARF PC offset out of range in %s", _name);
    _ptr = expr_end;
    return EXPR_MALFORMED;
  }
  // A constant-only or empty payload cannot locate a caller relative to PC.
  if (!pc_derived) {
    Log::warn("DWARF PC expression without a PC term in %s", _name);
    _ptr = expr_end;
    return EXPR_MALFORMED;
  }
  out = (int)pc_off;
  return EXPR_OK;
}

void DwarfParser::addRecord(u32 loc, u32 cfa_reg, int cfa_off, int fp_off,
                            int64_t pc_off, u32 flags) {
  // cfa_reg and cfa_off are packed into a single u32 (cfa_off << 8 | cfa_reg),
  // so cfa_reg must fit in 8 bits (0..255) and cfa_off in a signed 24-bit range
  // (-2^23 .. 2^23-1). Well-formed compiler-generated DWARF always satisfies
  // this, but a malformed or corrupt .eh_frame from an untrusted ELF may not.
  // Rather than pack a truncated (wrong) descriptor, drop the record: the stack
  // walker treats a missing entry for a PC the same as any other unwind miss.
  if (cfa_reg > 0xFF || cfa_off < -8388608 || cfa_off > 8388607) {
    return;
  }
  if (pc_off == DW_PC_UNTRACKED || pc_off == DW_PC_END) {
    cfa_reg = DW_REG_INVALID;
    if (pc_off == DW_PC_UNTRACKED) flags |= FrameDesc::FLAG_UNSUPPORTED_RETURN;
    pc_off = DW_PC_UNTRACKED;
  }

  // cfa_reg and cfa_off can be encoded to a single 32 bit value, considering the existing and supported systems
  u32 cfa = static_cast<u32>(cfa_off) << 8 | static_cast<u32>(cfa_reg & 0xff);

  // Detect the linked frame size from the first FP-based entry with a non-zero offset.
  // Both GCC and Clang emit DW_REG_FP with cfa_off = LINKED_FRAME_CLANG_SIZE in function
  // bodies after the prologue completes. Terminal records use cfa_off = 0 (LINKED_FRAME_SIZE
  // on aarch64) and do not influence detection.
  if (_linked_frame_size < 0 && cfa_reg == DW_REG_FP && cfa_off > 0) {
    _linked_frame_size = cfa_off;
  }

  if (_prev == NULL || (_prev->loc == loc && --_count >= 0) ||
      _prev->cfa != cfa || _prev->fp_off != fp_off || _prev->pc_off != pc_off ||
      _prev->flags != flags) {
    _prev = addRecordRaw(loc, cfa, fp_off, pc_off, flags);
  }
}

FrameDesc *DwarfParser::addRecordRaw(u32 loc, int cfa, int fp_off, int pc_off,
                                     u32 flags) {
  if (_count >= _capacity) {
    FrameDesc *frameDesc =
        (FrameDesc *)realloc(_table, _capacity * 2 * sizeof(FrameDesc));
    if (frameDesc) {
      _capacity *= 2;
      _table = frameDesc;
    } else {
      return NULL;
    }
  }

  FrameDesc *f = &_table[_count++];
  f->loc = loc;
  f->cfa = cfa;
  f->fp_off = fp_off;
  f->pc_off = pc_off;
  f->flags = flags;
  return f;
}
