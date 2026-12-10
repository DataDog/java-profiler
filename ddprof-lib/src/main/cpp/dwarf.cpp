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

// Parser-only pc_off state after DW_CFA_register moved the return address to a
// register the walker does not track; addRecord() marks such rows DW_REG_INVALID
// so the walk stops there instead of trusting a stale LR or stack slot.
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

  CieInfo cie = defaultCieInfo();

  // canRead(), not `_ptr + 4 <= _section_end`: a per-record `continue` can leave
  // _ptr at the section end, and forming _ptr + 4 from there is a pointer past
  // one-past-the-end (UB) even though it is never dereferenced.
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
    // record is neither a CIE nor an FDE: reading the id anyway would take bytes
    // from the next record, and a zero there would pass for a CIE and clear the
    // active one, so every later FDE would be skipped.
    if (length < 4) {
      _ptr = record_end;
      continue;
    }
    u32 cie_id = get32();

    if (cie_id == 0) {
      // CIE: update code and data alignment factors.
      // Layout after cie_id: [1-byte version][augmentation string \0][code_align LEB][data_align SLEB]
      //   [return_address_register][augmentation data (if 'z')]...
      // return_address_register and everything after data_align are not consumed; _ptr = record_end
      // at the bottom of the loop skips them.
      //
      // `cie` below is overwritten by every CIE encountered.  The DWARF spec allows
      // multiple CIEs with different augmentation strings in a single .eh_frame section, so
      // strictly speaking each FDE should resolve its own CIE via the backward cie_id offset.
      // We intentionally skip that: macOS binaries compiled by clang typically emit a single CIE
      // per module, and this parser is only called for macOS __eh_frame sections.  Multi-CIE
      // binaries are not produced by the toolchains we target here.  The state is local to this
      // function so that this single-CIE policy stays independent of parseFde()'s per-FDE one.
      cie = defaultCieInfo();  // every field assigned fresh per CIE, never latched
      if (_ptr >= record_end) {
        _ptr = record_end;
        continue;
      }
      _ptr++;  // skip version
      if (_ptr >= record_end) {
        _ptr = record_end;
        continue;
      }
      cie.has_z_augmentation = (*_ptr == 'z');
      while (_ptr < record_end) {
        char c = *_ptr++;
        if (c == 0) break;
        if (c == 'S') cie.is_signal_frame = true;
      }
      if (_ptr >= record_end) {
        _ptr = record_end;
        continue;
      }
      // Same terms as parseCie(): a factor that is unreadable (the record ended
      // or the LEB is unterminated) or zero leaves the platform defaults, invalid.
      u32 code_align;
      int data_align;
      if (getLeb(record_end, code_align) && getSLeb(record_end, data_align) &&
          code_align != 0 && data_align != 0) {
        cie.code_align = code_align;
        cie.data_align = data_align;
        cie.valid = true;
      }
    } else {
      // FDE: parse frame description for the covered PC range. Without a
      // readable CIE ahead of it -- none seen yet, or the last one rejected --
      // neither the alignment factors nor the presence of the
      // augmentation-data-length field is known, so the record is skipped
      // rather than decoded against platform defaults.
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
      u32 range_start = (u32)(getPtr() - _image_base);
      u32 range_len = get32();
      if (cie.has_z_augmentation) {
        // An unreadable length, or one that overruns the record, rejects this record.
        // Check in integer space before the advance (an unchecked `_ptr += aug_len` is
        // UB past the section); a successful read leaves _ptr <= record_end, so the
        // difference cannot underflow. Rejecting this record must not stop the section
        // parse: the record boundary is still known, so later records remain parseable
        // -- same granularity as parseFde().
        u32 aug_len;
        if (!getLeb(record_end, aug_len) || aug_len > (size_t)(record_end - _ptr)) {
          _ptr = record_end;
          continue;
        }
        _ptr += aug_len;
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

  // Neither factor is ever legitimately zero: code_align multiplies every
  // DW_CFA_advance_loc delta (zero collapses all rows onto range_start) and
  // data_align multiplies every register offset (zero makes walkDwarf read
  // the caller pc from sp+0). A factor the read could not decode (the CIE's
  // declared length stops before it, or the LEB never terminates) is rejected
  // the same way: the defaults stay and the CIE stays invalid.
  u32 code_align;
  int data_align;
  if (!getLeb(cie_end, code_align) || !getSLeb(cie_end, data_align) ||
      code_align == 0 || data_align == 0) {
    return cie;
  }
  cie.code_align = code_align;
  cie.data_align = data_align;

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

  if (fde_end - _ptr < 8) return;  // rule 1: integer-space bound, no pointer formed
  u32 range_start = getPtr() - _image_base;
  u32 range_len = get32();
  if (cie.has_z_augmentation) {
    // Same integer-space check as parseEhFrame(): an unchecked advance by the
    // image-supplied aug-data length forms a pointer past the section (UB).
    u32 aug_len;
    if (!getLeb(fde_end, aug_len) || aug_len > (size_t)(fde_end - _ptr)) {
      return;
    }
    _ptr += aug_len;
  }
  parseInstructions(range_start, fde_end, cie);
  addRecord(range_start + range_len, DW_REG_FP, LINKED_FRAME_SIZE,
            -LINKED_FRAME_SIZE, -LINKED_FRAME_SIZE + DW_STACK_SLOT,
            recordFlags(cie));
}

void DwarfParser::parseInstructions(u32 loc, const char *end, const CieInfo &cie) {
  // `end` is derived from an untrusted record length; never let it run past
  // the section. Reads inside the loop are clamped by the get*/skip* helpers,
  // but clamping here keeps the loop bound honest and _ptr in range.
  if (end > _section_end) {
    end = _section_end;
  }
  const u32 code_align = cie.code_align;
  const int data_align = cie.data_align;
  const u32 record_flags = recordFlags(cie);

  u32 cfa_reg = DW_REG_SP;
  int cfa_off = EMPTY_FRAME_SIZE;
  int fp_off = DW_SAME_FP;
  int pc_off = INITIAL_PC_OFFSET;

  u32 rem_cfa_reg = DW_REG_SP;
  int rem_cfa_off = EMPTY_FRAME_SIZE;
  int rem_fp_off = DW_SAME_FP;
  int rem_pc_off = INITIAL_PC_OFFSET;

  while (_ptr < end) {
    u8 op = get8();
    switch (op >> 6) {
    case 0:
      switch (op) {
      case DW_CFA_nop:
      case DW_CFA_set_loc:
        _ptr = end;
        break;
      case DW_CFA_advance_loc1:
        addRecord(loc, cfa_reg, cfa_off, fp_off, pc_off, record_flags);
        loc += get8() * code_align;
        break;
      case DW_CFA_advance_loc2:
        addRecord(loc, cfa_reg, cfa_off, fp_off, pc_off, record_flags);
        loc += get16() * code_align;
        break;
      case DW_CFA_advance_loc4:
        addRecord(loc, cfa_reg, cfa_off, fp_off, pc_off, record_flags);
        loc += get32() * code_align;
        break;
      case DW_CFA_offset_extended:
        switch (getLeb()) {
        case DW_REG_FP:
          fp_off = getLeb() * data_align;
          break;
        case DW_REG_PC:
          pc_off = getLeb() * data_align;
          break;
        default:
          skipLeb();
        }
        break;
      case DW_CFA_restore_extended:
      case DW_CFA_same_value: {
        // For the return-address column both mean "as on entry": still in LR on aarch64.
        u32 reg = getLeb();
        if (reg == DW_REG_FP) {
          fp_off = DW_SAME_FP;
        } else if (reg == DW_REG_PC) {
          pc_off = INITIAL_PC_OFFSET;
        }
        break;
      }
      case DW_CFA_undefined:
        if (getLeb() == DW_REG_FP) {
          fp_off = DW_SAME_FP;
        }
        break;
      case DW_CFA_register:
        if (getLeb() == DW_REG_PC) {
          pc_off = DW_PC_UNTRACKED;
        }
        skipLeb();
        break;
      case DW_CFA_remember_state:
        rem_cfa_reg = cfa_reg;
        rem_cfa_off = cfa_off;
        rem_fp_off = fp_off;
        rem_pc_off = pc_off;
        break;
      case DW_CFA_restore_state:
        cfa_reg = rem_cfa_reg;
        cfa_off = rem_cfa_off;
        fp_off = rem_fp_off;
        pc_off = rem_pc_off;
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
        // The PLT rule is selected by the payload length, so only a payload that
        // is wholly inside the record may select it. An unreadable length or a
        // payload overrunning the record leaves the CFA unknown, as any other
        // expression does, and ends the record (both reads leave _ptr at `end`).
        u32 len;
        bool fits = getLeb(end, len) && skipBytes(len, end);
        cfa_reg = fits && len == 11 ? DW_REG_PLT : DW_REG_INVALID;
        cfa_off = DW_STACK_SLOT;
        break;
      }
      case DW_CFA_expression: {
        skipLeb();
        u32 len;
        if (getLeb(end, len)) {
          skipBytes(len, end);
        }
        break;
      }
      case DW_CFA_offset_extended_sf:
        switch (getLeb()) {
        case DW_REG_FP:
          fp_off = getSLeb() * data_align;
          break;
        case DW_REG_PC:
          pc_off = getSLeb() * data_align;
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
        skipLeb();
        skipLeb();
        break;
      case DW_CFA_val_expression: {
        u32 reg;
        if (!getLeb(end, reg)) {
          break;  // unreadable register: the record ends, no rule changes
        }
        if (reg == DW_REG_PC) {
          int pc_off = parseExpression(end);
          if (pc_off != 0) {
            fp_off = DW_PC_OFFSET | (pc_off << 1);
          }
        } else {
          u32 len;
          if (getLeb(end, len)) {
            skipBytes(len, end);
          }
        }
        break;
      }
#ifdef __aarch64__
      case DW_CFA_AARCH64_negate_ra_state:
        break;
#endif
      case DW_CFA_GNU_args_size:
        skipLeb();
        break;
      default:
        Log::warn("Unknown DWARF instruction 0x%x in %s", op, _name);
        return;
      }
      break;
    case DW_CFA_advance_loc:
      addRecord(loc, cfa_reg, cfa_off, fp_off, pc_off, record_flags);
      loc += (op & 0x3f) * code_align;
      break;
    case DW_CFA_offset:
      switch (op & 0x3f) {
      case DW_REG_FP:
        fp_off = getLeb() * data_align;
        break;
      case DW_REG_PC:
        pc_off = getLeb() * data_align;
        break;
      default:
        skipLeb();
      }
      break;
    case DW_CFA_restore:
      if ((op & 0x3f) == DW_REG_FP) {
        fp_off = DW_SAME_FP;
      } else if ((op & 0x3f) == DW_REG_PC) {
        pc_off = INITIAL_PC_OFFSET;
      }
      break;
    }
  }

  addRecord(loc, cfa_reg, cfa_off, fp_off, pc_off, record_flags);
}

// Width of the fixed-size operand following `op`; 0 for LEB or no operand.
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

// Parse a limited subset of DWARF expressions, which is used in
// DW_CFA_val_expression to point to the previous PC relative to the current PC.
// Returns the offset of the previous PC from the current PC, or 0 when the
// expression is rejected: an unreadable length, a payload that does not fit
// the record, or an operand that cannot be decoded. A rejected expression is
// never evaluated, and _ptr is left at the end of the window the failure
// concerns, so the caller resumes at (or past the end of) its record.
// `end` is the enclosing record's end: an image-supplied expression length
// overrunning the record must not feed the next record's bytes into the
// expression decoder.
int DwarfParser::parseExpression(const char *end) {
  int pc_off = 0;
  int tos = 0;

  if (end > _section_end) end = _section_end;
  u32 len;
  if (!getLeb(end, len)) {
    Log::warn("Unreadable DWARF expression length in %s", _name);
    return 0;
  }
  // Bound in integer space, as skipBytes() does: `_ptr + len` with an
  // image-supplied len can point past the record (UB before any comparison).
  // A successful read leaves _ptr <= end, so `end - _ptr` cannot underflow. An
  // expression cut off by the record end is not a prefix to evaluate.
  if (len > (size_t)(end - _ptr)) {
    Log::warn("DWARF expression overruns its record in %s", _name);
    _ptr = end;
    return 0;
  }
  const char *expr_end = _ptr + len;

  // Every operand read is bounded by expr_end, so an operand cannot consume
  // the CFI bytes that follow the expression.
  while (_ptr < expr_end) {
    u8 op = get8();
    // _ptr <= expr_end here: get8() consumed one byte below expr_end.
    if (fixedOperandSize(op) > (size_t)(expr_end - _ptr)) {
      Log::warn("Truncated DWARF opcode 0x%x operand in %s", op, _name);
      _ptr = expr_end;
      return 0;
    }
    switch (op) {
    case DW_OP_breg_pc:
      if (!getSLeb(expr_end, pc_off)) return 0;
      break;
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
    case DW_OP_const4s:
      tos = get32();
      break;
    case DW_OP_constu: {
      u32 v;
      if (!getLeb(expr_end, v)) return 0;
      tos = v;
      break;
    }
    case DW_OP_consts:
      if (!getSLeb(expr_end, tos)) return 0;
      break;
    case DW_OP_minus:
      pc_off -= tos;
      break;
    case DW_OP_plus:
      pc_off += tos;
      break;
    default:
      Log::warn("Unknown DWARF opcode 0x%x in %s", op, _name);
      _ptr = expr_end;
      return 0;
    }
  }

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
