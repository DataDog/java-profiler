# Untrusted Binary Parsing

Applies to code that decodes ELF images and DWARF unwind data: `ElfParser` in
`symbols_linux.cpp`, `DwarfParser` in `dwarf.h`/`dwarf.cpp`. Every offset, size, count,
index and LEB128 value read from the image is attacker-controlled.

## Rules

1. **Validate in integer space, then form the pointer.** Check
   `off > size || len > size - off` before computing `base + off`. Never form
   `base + off` and range-check the result: pointer arithmetic beyond one-past-end
   is undefined behavior on its own — the address overflow a sanitizer can diagnose
   is only one of its outcomes, so the integer checks stand even in sanitizer builds.
   See `ElfParser::contentAt()` and `phdrAt()`. The same applies to
   subtraction: check `cie_offset > fde_start - _section_start` before `fde_start - cie_offset`.
2. **One accessor per kind of read, on every path.** Once a parser has a bounded accessor
   (`inImage()`, `sectionAt()`, `phdrAt()`, `contentAt()`, `strAt()`, `canRead()`), every
   read of that kind goes through it — file-section and dynamic-section paths, section and
   program headers, `.rela.plt` and `.rela.dyn` loops. Bound a symbol index by the table
   size before dereferencing the entry. Before finishing, grep the file for the raw form
   (`strtab +`, `_ptr +=`, `e_phoff`) and route or justify each hit.
3. **Check decoded lengths before advancing.** Bound the length read and the subsequent
   advance by the earlier of the record end and section end. After decoding, compare the
   length with the bytes remaining in that range. Reject the record if it does not fit:
   `DwarfParser::parseInstructions()` discards every row staged for the record and the
   record's own rule, and parsing continues with the next record. Form the new pointer
   only after this check passes. Every CFI operand read — not only expression lengths —
   is bounded by the record, and a recognized rule is selected by the payload content,
   not its length alone: `DW_CFA_def_cfa_expression` emits `DW_REG_PLT` only for the
   exact expression binutils generates for PLT stubs. The record is also rejected when
   an offset multiplied by the data alignment factor overflows `int` or equals a row
   sentinel: `DwarfParser::scaleOffset()` computes the product in 64 bits.
   When an unsupported opcode stops decoding a CIE, skip the FDEs that reference it:
   a decoded prefix does not establish their initial rules.
4. **A missing size needs an independent bound.** Use a fallback only if a validated
   enclosing range bounds the read. Otherwise log the missing size and skip the data.
   For example, the dynamic ELF parser skips symbols and imports when `DT_STRSZ` is absent or zero.
   On Linux, the DWARF index and each FDE or CIE must fit in a readable range.
   The parser intersects the selected image's file-backed loads with its readable
   mappings from `/proc/self/maps`. A file ID alone does not identify the image.
5. **Pin each bound with a gtest.** Add the case to `ddprof-lib/src/test/cpp`
   (`elfparser_ut.cpp`, `dwarf_ut.cpp`) and reach the branch: set the flag that gates it
   (e.g. `use_debug=true` for `addRelocationSymbols`). Fuzz targets
   (`ddprof-lib/src/test/fuzz/`) run nightly and on the `test:fuzz` label only, so they do
   not replace the gtest. Pair each rejected input with an accepted one, because a
   result such as `count() == 0` holds for any early exit.
