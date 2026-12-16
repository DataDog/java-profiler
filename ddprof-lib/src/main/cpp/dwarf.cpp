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

FrameDesc FrameDesc::empty_frame = {0, DW_REG_SP | EMPTY_FRAME_SIZE << 8,
                                    DW_SAME_FP, INITIAL_PC_OFFSET};
FrameDesc FrameDesc::default_frame = {0, DW_REG_FP | LINKED_FRAME_SIZE << 8,
                                      -LINKED_FRAME_SIZE,
                                      -LINKED_FRAME_SIZE + DW_STACK_SLOT};
FrameDesc FrameDesc::default_clang_frame = {0, DW_REG_FP | LINKED_FRAME_CLANG_SIZE << 8, -LINKED_FRAME_CLANG_SIZE, -LINKED_FRAME_CLANG_SIZE + DW_STACK_SLOT};
FrameDesc FrameDesc::no_dwarf_frame = {0, DW_REG_INVALID, DW_REG_INVALID, DW_REG_INVALID};

void DwarfParser::init(const char *name, const char *image_base, const char *image_end) {
  _name = name;
  _image_base = image_base;
  _section_start = NULL;
  _section_end = reinterpret_cast<const char*>(~(size_t)0);
  _image_end = image_end;

  _capacity = 128;
  _count = 0;
  _table = (FrameDesc *)malloc(_capacity * sizeof(FrameDesc));
  _prev = NULL;

  _linked_frame_size = -1;
  _last_cie_ptr = NULL;
  _last_cie = defaultCieInfo();
  _cie_warning_emitted = false;
  _truncated = false;
}

DwarfParser::DwarfParser(const char *name, const char *image_base,
                         const char *eh_frame_hdr, size_t eh_frame_hdr_size,
                         EhFrameHdrTag, const char *image_end) {
  init(name, image_base, image_end);
  parse(eh_frame_hdr, eh_frame_hdr_size, image_end);
}

DwarfParser::DwarfParser(const char *name, const char *image_base,
                         const char *eh_frame, size_t eh_frame_size) {
  init(name, image_base, eh_frame + eh_frame_size);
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

void DwarfParser::parse(const char *eh_frame_hdr, size_t size, const char *image_end) {
  // Fixed .eh_frame_hdr header: version (1) + 3 encoding bytes + eh_frame_ptr (4)
  // + fde_count at offset 8 (4), binary-search table starting at offset 12.
  // Refuse anything too small.
  if (eh_frame_hdr == NULL || size < 16) {
    return;
  }
  // The version/encoding bytes [0..3] and fde_count [8..11] are read directly
  // (not via canRead), so reject if image_end does not cover the 12-byte prefix.
  if (image_end < eh_frame_hdr + 12) {
    return;
  }
  // Bound FDE reads to the full ELF image [image_base, image_end) so that
  // pointers into the adjacent .eh_frame section are validated against mapped
  // memory, not left unbounded.
  _section_start = _image_base;
  _section_end = image_end;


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

  u32 fde_count = *(u32 *)(eh_frame_hdr + 8);
  // Table starts at offset 12 (4-byte header + 4-byte eh_frame_ptr + 4-byte fde_count).
  // Each entry is a (initial_loc, fde_ptr) pair of 4-byte section-relative
  // offsets (DW_EH_PE_datarel | DW_EH_PE_udata4). Reject a count that would
  // make the table walk read past the section.
  u32 *table = (u32 *)(eh_frame_hdr + 12);
  if (fde_count > (size - 12) / 8) {
    Log::warn("Truncated or invalid .eh_frame_hdr (fde_count=%u, size=%lu) in %s",
              fde_count, (unsigned long)size, _name);
    return;
  }
  for (u32 i = 0; i < fde_count; i++) {
    // table[i*2] is initial_loc; table[i*2+1] is the FDE pointer (datarel sdata4).
    // Cast to int to correctly handle negative offsets (FDE before the header).
    _ptr = eh_frame_hdr + (int)table[i * 2 + 1];
    parseFde();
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

  while (_ptr + 4 <= _section_end) {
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

    u32 cie_id = get32();

    if (cie_id != 0) {
      // FDE: its CIE pointer counts back from the pointer field, as in parseFde.
      // Without a readable CIE, neither the alignment factors nor the presence
      // of the augmentation-data-length field is known, so the FDE is skipped.
      const char *cie_field = record_start + 4;
      // Defensive: canRead also rejects a CIE before the section; this keeps the
      // pointer arithmetic inside it.
      if (cie_id > static_cast<size_t>(cie_field - _section_start)) {
        _ptr = record_end;
        continue;
      }
      CieInfo cie = resolveCie(cie_field - cie_id);
      if (!cie.valid) {
        _ptr = record_end;
        continue;
      }
      // After cie_id: [pcrel-range-start 4 bytes][range-len 4 bytes][aug-data-len LEB][aug-data][instructions]
      // Assumes DW_EH_PE_pcrel | DW_EH_PE_sdata4 encoding for range-start (clang macOS default).
      // The augmentation data length field (and the data itself) is only present when the CIE
      // augmentation string starts with 'z'.
      if (_ptr + 8 > record_end) {
        break;
      }
      u32 range_start = (u32)(getPtr() - _image_base);
      u32 range_len = get32();
      if (cie.has_z_augmentation) {
        _ptr += getLeb(record_end);  // getLeb reads the length; advance past the augmentation data bytes
        if (_ptr > record_end) {
          break;
        }
      }
      parseInstructions(range_start, record_end, cie);
      addRecord(range_start + range_len, DW_REG_FP, LINKED_FRAME_CLANG_SIZE,
                -LINKED_FRAME_CLANG_SIZE, -LINKED_FRAME_CLANG_SIZE + DW_STACK_SLOT,
                recordFlags(cie));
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

  if (_ptr + 4 > _image_end) return cie;
  u32 cie_len = get32();
  if (cie_len == 0 || cie_len == 0xffffffff) {
    return cie;
  }

  const char *cie_start = _ptr;
  const char *cie_end = cie_start + cie_len;
  if (cie_end > _section_end) return cie;

  if (!canRead(5)) { _ptr = _section_end; return cie; }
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

  // A header field that does not terminate within the CIE or 32 bits leaves _ptr mid-field.
  _truncated = false;
  cie.code_align = getLeb(cie_end);
  cie.data_align = getSLeb(cie_end);
  // Neither factor is ever legitimately zero: code_align multiplies every
  // DW_CFA_advance_loc delta (zero collapses all rows onto range_start) and
  // data_align multiplies every register offset (zero makes walkDwarf read
  // the caller pc from sp+0). Zero is also what getLeb()/getSLeb() return
  // when the CIE's declared length stops before the field, so this one check
  // covers both the malformed-value and the truncated-record cases.
  if (cie.code_align == 0 || cie.data_align == 0) {
    cie.code_align = sizeof(instruction_t);
    cie.data_align = -(int)sizeof(void *);
    return cie;
  }

  // Consume the return-address column and optional augmentation block to
  // locate the CIE's initial rules. Register columns remain architecture-based.
  if (_ptr >= cie_end) return cie;
  if (version == 1) get8(); else getLeb(cie_end);
  if (cie.has_z_augmentation) {
    if (_ptr >= cie_end) return cie;
    u32 augmentation_size = getLeb(cie_end);
    if (augmentation_size > static_cast<size_t>(cie_end - _ptr)) return cie;
    _ptr += augmentation_size;
  }
  if (_truncated) return cie;
  parseInstructions(0, cie_end, cie, &cie.initial);
  // A rule whose operand is cut off would read 0, e.g. a return address at CFA+0.
  if (_truncated) { _ptr = cie_end; return cie; }
  _ptr = cie_end;
  cie.valid = true;
  return cie;
}

// Resolves (and memoizes) the CIE at `cie_ptr`. Leaves _ptr untouched.
DwarfParser::CieInfo DwarfParser::resolveCie(const char *cie_ptr) {
  if (cie_ptr == _last_cie_ptr) {
    return _last_cie;
  }

  const char *saved_ptr = _ptr;
  _ptr = cie_ptr;
  CieInfo cie = parseCie();
  _ptr = saved_ptr;

  _last_cie_ptr = cie_ptr;
  _last_cie = cie;

  if (!cie.valid && !_cie_warning_emitted) {
    _cie_warning_emitted = true;
    Log::warn("Malformed CIE in %s; FDEs referencing it are skipped", _name);
  }
  return cie;
}

void DwarfParser::parseFde() {
  if (_ptr + 4 > _image_end) return;
  u32 fde_len = get32();
  if (fde_len == 0 || fde_len == 0xffffffff) {
    return;
  }

  const char *fde_start = _ptr;
  const char *fde_end = fde_start + fde_len;
  if (fde_end > _image_end) return;

  if (_ptr + 4 > fde_end) return;
  u32 cie_offset = get32();
  if (cie_offset > (size_t)(fde_start - _section_start)) {
    return;
  }
  CieInfo cie = resolveCie(fde_start - cie_offset);
  // Without a readable CIE, neither the alignment factors nor the presence of
  // the augmentation-data-length field is known. Parsing this FDE anyway
  // would feed misaligned bytes to parseInstructions and emit arbitrary
  // unwind rows; emitting no rows for it is strictly safer.
  if (!cie.valid) return;
  _ptr = fde_start + 4;

  if (_ptr + 8 > fde_end) return;
  u32 range_start = getPtr() - _image_base;
  u32 range_len = get32();
  if (cie.has_z_augmentation) {
    _ptr += getLeb(fde_end);  // getLeb reads the length; advance past the augmentation data bytes
    if (_ptr > fde_end) return;
  }
  parseInstructions(range_start, fde_end, cie);
  addRecord(range_start + range_len, DW_REG_FP, LINKED_FRAME_SIZE,
            -LINKED_FRAME_SIZE, -LINKED_FRAME_SIZE + DW_STACK_SLOT,
            recordFlags(cie));
}

void DwarfParser::parseInstructions(u32 loc, const char *end, const CieInfo &cie, InitialRules* initial) {
  // `end` is derived from an untrusted record length; never let it run past
  // the section. Reads inside the loop are clamped by the get*/skip* helpers,
  // but clamping here keeps the loop bound honest and _ptr in range.
  if (end > _section_end) {
    end = _section_end;
  }
  ReadWindowScope read_window(_section_end, end);
  const u32 code_align = cie.code_align;
  const int data_align = cie.data_align;
  const u32 record_flags = recordFlags(cie);

  u32 cfa_reg = cie.initial.cfa_reg;
  int cfa_off = cie.initial.cfa_off;
  int fp_off = cie.initial.fp_off;
  int pc_off = cie.initial.pc_off;
  int pc_expr = cie.initial.pc_expr;

  u32 rem_cfa_reg = cfa_reg;
  int rem_cfa_off = cfa_off;
  int rem_fp_off = fp_off;
  int rem_pc_off = pc_off;
  int rem_pc_expr = pc_expr;
  // FrameDesc stores a PC expression in fp_off; the walker then keeps FP unchanged.
  auto emit = [&](u32 at) {
    addRecord(at, cfa_reg, cfa_off, pc_expr != 0 ? DW_PC_OFFSET | (pc_expr << 1) : fp_off, pc_off, record_flags);
  };

  while (_ptr < end) {
    u8 op = get8();
    switch (op >> 6) {
    case 0:
      switch (op) {
      case DW_CFA_nop:
        break;
      case DW_CFA_set_loc:
        _ptr = end;
        break;
      case DW_CFA_advance_loc1:
        if (initial == nullptr) emit(loc);
        loc += get8() * code_align;
        break;
      case DW_CFA_advance_loc2:
        if (initial == nullptr) emit(loc);
        loc += get16() * code_align;
        break;
      case DW_CFA_advance_loc4:
        if (initial == nullptr) emit(loc);
        loc += get32() * code_align;
        break;
      case DW_CFA_offset_extended:
        switch (getLeb()) {
        case DW_REG_FP:
          fp_off = getLeb() * data_align;
          break;
        case DW_REG_PC:
          pc_off = getLeb() * data_align;
          pc_expr = 0;
          break;
        default:
          skipLeb();
        }
        break;
      case DW_CFA_restore_extended:
      case DW_CFA_same_value: {
        // Restore takes the CIE's rule, which can be a non-default slot; same_value
        // means "as on entry", which leaves the return address in LR on aarch64.
        u32 reg = getLeb();
        if (reg == DW_REG_FP) {
          fp_off = op == DW_CFA_restore_extended ? cie.initial.fp_off : DW_SAME_FP;
        } else if (reg == DW_REG_PC) {
          pc_off = op == DW_CFA_restore_extended ? cie.initial.pc_off : INITIAL_PC_OFFSET;
          pc_expr = op == DW_CFA_restore_extended ? cie.initial.pc_expr : 0;
        }
        break;
      }
      case DW_CFA_undefined: {
        u32 reg = getLeb();
        if (reg == DW_REG_FP) {
          fp_off = DW_SAME_FP;
        } else if (reg == DW_REG_PC) {
          // An undefined return address marks the outermost frame: no caller to unwind to.
          pc_off = DW_PC_UNTRACKED;
          pc_expr = 0;
        }
        break;
      }
      case DW_CFA_register:
        if (getLeb() == DW_REG_PC) {
          pc_off = DW_PC_UNTRACKED;
          pc_expr = 0;
        }
        skipLeb();
        break;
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
      case DW_CFA_def_cfa:
        cfa_reg = getLeb();
        cfa_off = getLeb();
        break;
      case DW_CFA_def_cfa_register:
        cfa_reg = getLeb();
        break;
      case DW_CFA_def_cfa_offset:
        cfa_off = getLeb();
        break;
      case DW_CFA_def_cfa_expression: {
        u32 len = getLeb();
        cfa_reg = len == 11 ? DW_REG_PLT : DW_REG_INVALID;
        cfa_off = DW_STACK_SLOT;
        _ptr += len;
        if (_ptr > _section_end) { _ptr = _section_end; _truncated = true; }
        break;
      }
      // A return-address rule the walker cannot evaluate ends the walk at its rows,
      // rather than leaving an earlier (possibly CIE-inherited) slot active.
      case DW_CFA_expression:
        if (getLeb() == DW_REG_PC) {
          pc_off = DW_PC_UNTRACKED;
          pc_expr = 0;
        }
        _ptr += getLeb();
        if (_ptr > _section_end) { _ptr = _section_end; _truncated = true; }
        break;
      case DW_CFA_offset_extended_sf:
        switch (getLeb()) {
        case DW_REG_FP:
          fp_off = getSLeb() * data_align;
          break;
        case DW_REG_PC:
          pc_off = getSLeb() * data_align;
          pc_expr = 0;
          break;
        default:
          skipLeb();
        }
        break;
      case DW_CFA_def_cfa_sf:
        cfa_reg = getLeb();
        cfa_off = getSLeb() * data_align;
        break;
      case DW_CFA_def_cfa_offset_sf:
        cfa_off = getSLeb() * data_align;
        break;
      case DW_CFA_val_offset:
      case DW_CFA_val_offset_sf:
        if (getLeb() == DW_REG_PC) {
          pc_off = DW_PC_UNTRACKED;
          pc_expr = 0;
        }
        skipLeb();
        break;
      case DW_CFA_val_expression:
        if (getLeb() == DW_REG_PC) {
          bool breg_form;
          int expr_off = parseExpression(&breg_form);
          // On aarch64 an exactly evaluated LR-relative expression worth LR + 0 is LR itself.
          bool link_register = !DW_PC_EXPRESSION_SUPPORTED && breg_form && expr_off == 0;
          if (DW_PC_EXPRESSION_SUPPORTED && expr_off != 0) {
            pc_off = INITIAL_PC_OFFSET;
            pc_expr = expr_off;
          } else if (link_register) {
            pc_off = DW_LINK_REGISTER;
            pc_expr = 0;
          } else {
            // Any other LR-relative result (aarch64), or an expression not evaluated exactly.
            pc_off = DW_PC_UNTRACKED;
            pc_expr = 0;
          }
        } else {
          _ptr += getLeb();
          if (_ptr > _section_end) { _ptr = _section_end; _truncated = true; }
        }
        break;
#ifdef __aarch64__
      case DW_CFA_AARCH64_negate_ra_state:
        break;
#endif
      case DW_CFA_GNU_args_size:
        skipLeb();
        break;
      default:
        Log::warn("Unknown DWARF instruction 0x%x in %s", op, _name);
        if (initial == nullptr) return;
        _ptr = end;  // a CIE keeps the rules parsed so far
        break;
      }
      break;
    case DW_CFA_advance_loc:
      if (initial == nullptr) emit(loc);
      loc += (op & 0x3f) * code_align;
      break;
    case DW_CFA_offset:
      switch (op & 0x3f) {
      case DW_REG_FP:
        fp_off = getLeb() * data_align;
        break;
      case DW_REG_PC:
        pc_off = getLeb() * data_align;
        pc_expr = 0;
        break;
      default:
        skipLeb();
      }
      break;
    case DW_CFA_restore:
      if ((op & 0x3f) == DW_REG_FP) {
        fp_off = cie.initial.fp_off;
      } else if ((op & 0x3f) == DW_REG_PC) {
        pc_off = cie.initial.pc_off;
        pc_expr = cie.initial.pc_expr;
      }
      break;
    }
  }

  if (initial != nullptr) {
    *initial = InitialRules{cfa_reg, cfa_off, fp_off, pc_off, pc_expr};
  } else {
    emit(loc);
  }
}

// Parse the DW_CFA_val_expression subset that offsets the previous PC from the current
// one, and return that offset. *breg_form is true only for an untruncated block of
// DW_OP_breg<DW_REG_PC> followed by const-then-plus/minus pairs, the shape this evaluates exactly.
int DwarfParser::parseExpression(bool* breg_form) {
  int pc_off = 0;
  int tos = 0;
  // pc_off and tos are 32-bit; the exact_* shadows are 64-bit and decide breg_form.
  long long exact_off = 0;
  long long exact_tos = 0;
  // 0: expects the breg; 1: complete; 2: a const awaits plus/minus; -1: another shape.
  int form = 0;
  bool was_truncated = _truncated;
  _truncated = false;
  if (breg_form != nullptr) *breg_form = false;

  const char *length = _ptr;
  u32 len = getLeb();
  // Like an operand, a length LEB128 longer than 4 bytes may have lost bits above 32.
  bool exact_length = _ptr - length <= 4;
  const char *end = _ptr + len;
  if (end > _section_end) {
    end = _section_end;
    _truncated = true;
  }
  // Operands stay inside the block: a short block is truncated, not read past.
  ReadWindowScope block(_section_end, end);

  while (_ptr < end) {
    u8 op = get8();
    // A LEB128 longer than 4 bytes may have lost bits above 32 in getLeb/getSLeb.
    const char *operand = _ptr;
    switch (op) {
    case DW_OP_breg_pc:
      pc_off = getSLeb();
      exact_off = pc_off;
      form = form == 0 && _ptr - operand <= 4 ? 1 : -1;
      break;
    case DW_OP_const1u:
      exact_tos = tos = get8();
      form = form == 1 ? 2 : -1;
      break;
    case DW_OP_const1s:
      exact_tos = tos = (signed char)get8();
      form = form == 1 ? 2 : -1;
      break;
    case DW_OP_const2u:
      exact_tos = tos = get16();
      form = form == 1 ? 2 : -1;
      break;
    case DW_OP_const2s:
      exact_tos = tos = (short)get16();
      form = form == 1 ? 2 : -1;
      break;
    case DW_OP_const4u: {
      u32 value = get32();
      tos = value;
      exact_tos = value;
      form = form == 1 ? 2 : -1;
      break;
    }
    case DW_OP_const4s:
      exact_tos = tos = get32();
      form = form == 1 ? 2 : -1;
      break;
    case DW_OP_constu: {
      u32 value = getLeb();
      tos = value;
      exact_tos = value;
      form = form == 1 && _ptr - operand <= 4 ? 2 : -1;
      break;
    }
    case DW_OP_consts:
      exact_tos = tos = getSLeb();
      form = form == 1 && _ptr - operand <= 4 ? 2 : -1;
      break;
    case DW_OP_minus:
      pc_off = static_cast<int>(static_cast<u32>(pc_off) - static_cast<u32>(tos));
      exact_off -= exact_tos;
      form = form == 2 ? 1 : -1;
      break;
    case DW_OP_plus:
      pc_off = static_cast<int>(static_cast<u32>(pc_off) + static_cast<u32>(tos));
      exact_off += exact_tos;
      form = form == 2 ? 1 : -1;
      break;
    default:
      Log::warn("Unknown DWARF opcode 0x%x in %s", op, _name);
      _ptr = end;
      _truncated = _truncated || was_truncated;
      return 0;
    }
  }

  // Truncation is judged for this block alone, then merged back into the parser's state.
  bool truncated = _truncated;
  _truncated = truncated || was_truncated;
  if (breg_form != nullptr) *breg_form = exact_length && form == 1 && !truncated && exact_off == pc_off;
  return pc_off;
}

void DwarfParser::addRecord(u32 loc, u32 cfa_reg, int cfa_off, int fp_off,
                            int pc_off, u32 flags) {
  // cfa_reg and cfa_off are packed into a single u32 (cfa_off << 8 | cfa_reg),
  // so cfa_reg must fit in 8 bits (0..255) and cfa_off in a signed 24-bit range
  // (-2^23 .. 2^23-1). Well-formed compiler-generated DWARF always satisfies
  // this, but a malformed or corrupt .eh_frame from an untrusted ELF may not.
  // Rather than pack a truncated (wrong) descriptor, drop the record: the stack
  // walker treats a missing entry for a PC the same as any other unwind miss.
  if (cfa_reg > 0xFF || cfa_off < -8388608 || cfa_off > 8388607) {
    return;
  }
  if (pc_off == DW_PC_UNTRACKED) {
    cfa_reg = DW_REG_INVALID;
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
