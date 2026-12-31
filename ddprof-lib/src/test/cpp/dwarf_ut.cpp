/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include "codeCache.h"
#include "dwarf.h"
#include "../../main/cpp/gtest_crash_handler.h"

#include <algorithm>
#include <climits>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <memory>
#include <vector>

// Test name for crash handler
static constexpr char DWARF_TEST_NAME[] = "DwarfTest";

class DwarfGlobalSetup {
  public:
    DwarfGlobalSetup() {
        installGtestCrashHandler<DWARF_TEST_NAME>();
    }
    ~DwarfGlobalSetup() {
        restoreDefaultSignalHandlers();
    }
};
static DwarfGlobalSetup dwarf_global_setup;

#if DWARF_SUPPORTED

// Helpers to write little-endian integers into a byte buffer.
static void put32(std::vector<uint8_t>& buf, uint32_t v) {
    buf.push_back(static_cast<uint8_t>(v));
    buf.push_back(static_cast<uint8_t>(v >> 8));
    buf.push_back(static_cast<uint8_t>(v >> 16));
    buf.push_back(static_cast<uint8_t>(v >> 24));
}

static void put8(std::vector<uint8_t>& buf, uint8_t v) {
    buf.push_back(v);
}

// Append a minimal CIE with "z" augmentation to buf.
// Layout: [4-len=11][4-cie_id=0][1-ver=1][2-aug="z\0"][1-code_align=4][1-data_align=-8][1-ra=30][1-aug_data_len=0]
// Total: 15 bytes.
static void appendCie(std::vector<uint8_t>& buf) {
    // body size = cie_id(4) + version(1) + "z\0"(2) + code_align(1) + data_align(1) + ra_col(1) + aug_data_len(1) = 11
    put32(buf, 11);   // length
    put32(buf, 0);    // cie_id = 0
    put8(buf, 1);     // version
    put8(buf, 'z');   // augmentation "z"
    put8(buf, 0);     // null terminator
    put8(buf, 4);     // code_align = 4 (LEB128)
    put8(buf, 0x78);  // data_align = -8 (SLEB128: 0x78)
    put8(buf, static_cast<uint8_t>(DW_REG_PC));  // return address column
    put8(buf, 0);     // augmentation data length = 0 (LEB128)
}

// Append an FDE referencing the CIE at cie_start_offset from the buf start.
// cie_offset in the FDE = offset from FDE's cie_id field to the CIE start.
// range_start is encoded as a 4-byte PC-relative signed integer (pcrel).
// With pcrel=0 and image_base=&buf[0]: range_start = offset_of_pcrel_field_within_buf.
// Layout: [4-len=13][4-cie_offset][4-pcrel=0][4-range_len][1-aug_data_len=0]
// Total: 17 bytes.
static void appendFde(std::vector<uint8_t>& buf, uint32_t cie_start_offset, uint32_t range_len) {
    // The FDE's cie_id field will be at buf.size() + 4 (after length field).
    uint32_t cie_id_field_offset = static_cast<uint32_t>(buf.size()) + 4;
    uint32_t cie_offset = cie_id_field_offset - cie_start_offset;

    // body = cie_offset(4) + range_start(4) + range_len(4) + aug_data_len(1) = 13
    put32(buf, 13);          // length
    put32(buf, cie_offset);  // cie_offset from this field back to CIE start
    put32(buf, 0);           // range_start pcrel = 0 (absolute value = field_address - image_base)
    put32(buf, range_len);   // range_len
    put8(buf, 0);            // aug data length = 0 (LEB128, for "z" augmentation)
    // no DWARF call frame instructions
}

static void appendTerminator(std::vector<uint8_t>& buf) {
    put32(buf, 0);
}

// Parse a raw __eh_frame section using the linear DwarfParser constructor.
// image_base is set to buf.data() so that pcrel=0 yields range_start = field_offset_in_buf.
static DwarfParser* parseBuf(const std::vector<uint8_t>& buf) {
    const char* base = reinterpret_cast<const char*>(buf.data());
    return new DwarfParser("test", base, base, buf.size());
}

static std::vector<uint8_t> buildEhFrameHdrImage(const std::vector<uint8_t>& body,
                                                const std::vector<uint32_t>& fde_offsets);

// Append appendCie's CIE with the return address in DW_REG_PC and `rules` as its
// initial instructions; returns the CIE's offset in buf.
static uint32_t appendCieWithRules(std::vector<uint8_t>& buf, const std::vector<uint8_t>& rules,
                                   uint8_t augmentation_length = 0, uint8_t data_align = 0x78) {
    uint32_t start = static_cast<uint32_t>(buf.size());
    appendCie(buf);
    buf[start + 12] = data_align;
    buf[start + 13] = DW_REG_PC;
    buf[start + 14] = augmentation_length;
    buf[start] += rules.size();
    buf.insert(buf.end(), rules.begin(), rules.end());
    return start;
}

// Build a real CIE/FDE instruction stream and own the parser's resulting rows.
static std::unique_ptr<FrameDesc, decltype(&free)> parseInstructionRows(
        const std::vector<uint8_t>& instructions, int& count,
        const std::vector<uint8_t>& initial_rules = {}, bool indexed = false,
        uint8_t augmentation_length = 0, uint8_t data_align = 0x78) {
    std::vector<uint8_t> buf;
    appendCieWithRules(buf, initial_rules, augmentation_length, data_align);
    uint32_t fde_offset = static_cast<uint32_t>(buf.size());
    uint32_t cie_offset = fde_offset + 4;
    put32(buf, 13 + static_cast<uint32_t>(instructions.size()));
    put32(buf, cie_offset);
    put32(buf, 0);
    put32(buf, 256);
    put8(buf, 0);
    buf.insert(buf.end(), instructions.begin(), instructions.end());
    appendTerminator(buf);
    if (indexed) {
        auto image = buildEhFrameHdrImage(buf, {fde_offset});
        const char* base = reinterpret_cast<const char*>(image.data());
        DwarfParser parser("native-clock", base, base, image.size(),
                           DwarfParser::EhFrameHdrTag{}, base + image.size());
        count = parser.count();
        return {parser.table(), &free};
    }
    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser parser("native-clock", base, base, buf.size());
    count = parser.count();
    return {parser.table(), &free};
}

TEST(DwarfEhFrame, SignalFrameCieUsesDeclaredReturnAddressColumn) {
    // A signal-frame CIE can declare a separate PC column (e.g. 32 on arm64) while
    // saving the ABI return-address register (x30/rip) in its own slot.
    auto parseCustomCie = [](uint8_t version, uint8_t return_col,
                             const std::vector<uint8_t>& cie_rules,
                             const std::vector<uint8_t>& fde_rules,
                             bool indexed, int& count) -> std::unique_ptr<FrameDesc, decltype(&free)> {
        std::vector<uint8_t> cie_body;
        put32(cie_body, 0);          // cie_id
        put8(cie_body, version);
        put8(cie_body, 'z');
        put8(cie_body, 'S');         // signal frame
        put8(cie_body, 0);
        put8(cie_body, 4);           // code_align = 4
        put8(cie_body, 0x78);        // data_align = -8
        put8(cie_body, return_col);  // single-byte ubyte (v1) or 1-byte ULEB128 (v3, < 128)
        put8(cie_body, 0);           // augmentation data length
        cie_body.insert(cie_body.end(), cie_rules.begin(), cie_rules.end());

        std::vector<uint8_t> buf;
        put32(buf, static_cast<uint32_t>(cie_body.size()));
        buf.insert(buf.end(), cie_body.begin(), cie_body.end());
        uint32_t fde_offset = static_cast<uint32_t>(buf.size());
        put32(buf, 13 + static_cast<uint32_t>(fde_rules.size()));
        put32(buf, fde_offset + 4);
        put32(buf, 0);
        put32(buf, 256);
        put8(buf, 0);
        buf.insert(buf.end(), fde_rules.begin(), fde_rules.end());
        appendTerminator(buf);
        if (indexed) {
            auto image = buildEhFrameHdrImage(buf, {fde_offset});
            const char* base = reinterpret_cast<const char*>(image.data());
            DwarfParser parser("signal-cie", base, base, image.size(),
                               DwarfParser::EhFrameHdrTag{}, base + image.size());
            count = parser.count();
            return {parser.table(), &free};
        }
        const char* base = reinterpret_cast<const char*>(buf.data());
        DwarfParser parser("signal-cie", base, base, buf.size());
        count = parser.count();
        return {parser.table(), &free};
    };

    const uint8_t abi_pc = static_cast<uint8_t>(DW_REG_PC);
    const uint8_t custom_col = 32;  // AArch64 DWARF PC column (< 64)
    const uint8_t high_col = 96;    // extended column (>= 64)
    for (bool indexed : {false, true}) {
        for (uint8_t version : {uint8_t(1), uint8_t(3)}) {
            SCOPED_TRACE(testing::Message() << (indexed ? "indexed" : "linear") << " v" << int(version));
            // Separate ABI LR save (-8) and declared column 32 save (-32); column 32 must win.
            int count;
            auto rows = parseCustomCie(version, custom_col,
                                       {uint8_t(0x80 | abi_pc), 1, uint8_t(0x80 | custom_col), 4},
                                       {0x41}, indexed, count);
            ASSERT_GE(count, 1);
            EXPECT_EQ(FrameDesc::FLAG_SIGNAL_FRAME, rows.get()[0].flags);
            EXPECT_EQ(static_cast<u32>(DW_REG_SP), rows.get()[0].cfa & 0xff);
            EXPECT_EQ(-32, rows.get()[0].pc_off);

            // Without a rule for column 32, saving the ABI column must not supply the PC.
            rows = parseCustomCie(version, custom_col, {uint8_t(0x80 | abi_pc), 1}, {0x41}, indexed, count);
            ASSERT_GE(count, 1);
            EXPECT_EQ(static_cast<u32>(DW_REG_INVALID), rows.get()[0].cfa & 0xff);

            // same_value and val_expression on a non-ABI column must stop, while restore recovers the CIE slot.
            rows = parseCustomCie(
                version, custom_col,
                {uint8_t(0x80 | custom_col), 4},
                {0x41, 0x08, custom_col, 0x41,                          // DW_CFA_same_value(32)
                 uint8_t(0xc0 | custom_col), 0x41,                      // DW_CFA_restore(32)
                 0x16, custom_col, 2, uint8_t(0x70 + abi_pc), 0, 0x41}, // DW_CFA_val_expression(32, breg<abi_pc> 0)
                indexed, count);
            ASSERT_GE(count, 4);
            EXPECT_EQ(-32, rows.get()[0].pc_off);
            EXPECT_EQ(static_cast<u32>(DW_REG_INVALID), rows.get()[1].cfa & 0xff);
            EXPECT_EQ(static_cast<u32>(DW_REG_SP), rows.get()[2].cfa & 0xff);
            EXPECT_EQ(-32, rows.get()[2].pc_off);
            EXPECT_EQ(static_cast<u32>(DW_REG_INVALID), rows.get()[3].cfa & 0xff);

            // High ULEB128 column (>= 64) via DW_CFA_offset_extended ignores the ABI column rule.
            rows = parseCustomCie(version, high_col,
                                  {uint8_t(0x80 | abi_pc), 1, 0x05, high_col, 5},
                                  {0x41}, indexed, count);
            ASSERT_GE(count, 1);
            EXPECT_EQ(static_cast<u32>(DW_REG_SP), rows.get()[0].cfa & 0xff);
            EXPECT_EQ(-40, rows.get()[0].pc_off);
        }
    }
}

TEST(DwarfEhFrame, RestoreUsesCieDefinedReturnAddressRule) {
    // A real CIE can define a return slot different from the ABI default.
    // Exercise both ELF-header and linear readers, and both restore encodings.
    const uint8_t reg = DW_REG_PC;
    for (bool indexed : {false, true}) {
        for (const auto& restore : std::vector<std::vector<uint8_t>>{{uint8_t(0xc0 | reg)}, {0x06, reg}}) {
            std::vector<uint8_t> code{uint8_t(0x80 | reg), 3, 0x41};
            code.insert(code.end(), restore.begin(), restore.end());
            code.push_back(0x41);
            int count;
            auto rows = parseInstructionRows(code, count, {0, uint8_t(0x80 | reg), 2}, indexed);
            ASSERT_GE(count, 3);
            EXPECT_EQ(-24, rows.get()[0].pc_off);
            EXPECT_EQ(-16, rows.get()[1].pc_off);
        }
    }
}

TEST(DwarfEhFrame, FdeRowsStartFromTheCieInitialRules) {
    // A CIE can move the CFA and save FP and the return address relative to it.
    const uint8_t fp = DW_REG_FP, pc = DW_REG_PC;
    const u32 cie_cfa = 32 << 8 | DW_REG_FP;
    for (bool indexed : {false, true}) {
        for (const auto& restore_fp : std::vector<std::vector<uint8_t>>{{uint8_t(0xc0 | fp)}, {0x06, fp}}) {
            // Rows: CIE rules; FP and CFA changed; FP restored; state restored without a remember.
            std::vector<uint8_t> code{0x41, uint8_t(0x80 | fp), 1, 0x0e, 48, 0x41};
            code.insert(code.end(), restore_fp.begin(), restore_fp.end());
            code.insert(code.end(), {0x41, 0x0b, 0x41});
            int count;
            auto rows = parseInstructionRows(code, count,
                                             {0x0c, fp, 32, uint8_t(0x80 | fp), 4, uint8_t(0x80 | pc), 3}, indexed);
            ASSERT_GE(count, 4);
            const FrameDesc* row = rows.get();
            EXPECT_EQ(cie_cfa, row[0].cfa);
            EXPECT_EQ(-32, row[0].fp_off);
            EXPECT_EQ(-24, row[0].pc_off);
            EXPECT_EQ(-8, row[1].fp_off);
            EXPECT_EQ(static_cast<u32>(48 << 8 | DW_REG_FP), row[1].cfa);
            EXPECT_EQ(-32, row[2].fp_off) << "restore takes the CIE's FP rule";
            EXPECT_EQ(cie_cfa, row[3].cfa) << "remembered state starts from the CIE rules";
        }
    }
}

TEST(DwarfEhFrame, CieKeepsRulesParsedBeforeAnUnknownInstruction) {
    int count;
    auto rows = parseInstructionRows({}, count, {0x0e, 32, 0x3f});
    ASSERT_EQ(2, count);
    EXPECT_EQ(32, static_cast<int>(rows.get()[0].cfa) >> 8);
}

// DW_CFA_val_expression for the return address: DW_OP_breg<PC> + 8.
static const std::vector<uint8_t> PC_PLUS_8{0x16, DW_REG_PC, 2, uint8_t(0x70 + DW_REG_PC), 8};
static const int PC_PLUS_8_ROW = DW_PC_OFFSET | (8 << 1);

// A PC_PLUS_8 row carries the expression where it applies to the walking pc; on
// aarch64, where DW_OP_breg30 names LR, it is a row that ends the walk.
static ::testing::AssertionResult isPcPlus8Row(const FrameDesc& row) {
    if (DW_PC_EXPRESSION_SUPPORTED ? row.fp_off == PC_PLUS_8_ROW
                                   : (row.cfa & 0xff) == static_cast<u32>(DW_REG_INVALID)) {
        return ::testing::AssertionSuccess();
    }
    return ::testing::AssertionFailure() << "fp_off=" << row.fp_off << " cfa=" << row.cfa;
}

TEST(DwarfEhFrame, PcExpressionOutlivesAnFpRuleAndYieldsToAReturnAddressRule) {
    const uint8_t fp = DW_REG_FP, pc = DW_REG_PC;
    std::vector<uint8_t> code = PC_PLUS_8;
    // The CFA change keeps row 1 distinct from row 0, which addRecord would merge.
    code.insert(code.end(), {0x41, uint8_t(0x80 | fp), 1, 0x0e, 32, 0x41, uint8_t(0x80 | pc), 2, 0x41});
    int count;
    auto rows = parseInstructionRows(code, count);
    ASSERT_GE(count, 3);
    EXPECT_TRUE(isPcPlus8Row(rows.get()[0]));
    EXPECT_TRUE(isPcPlus8Row(rows.get()[1])) << "an FP rule must not erase the PC expression";
    EXPECT_EQ(-8, rows.get()[2].fp_off) << "a return-address rule replaces the PC expression";
    EXPECT_EQ(-16, rows.get()[2].pc_off);
}

TEST(DwarfEhFrame, RestoreUsesCieDefinedPcExpression) {
    const uint8_t pc = DW_REG_PC;
    for (bool indexed : {false, true}) {
        for (const auto& restore : std::vector<std::vector<uint8_t>>{{uint8_t(0xc0 | pc)}, {0x06, pc}}) {
            std::vector<uint8_t> code{0x41, uint8_t(0x80 | pc), 2, 0x41};
            code.insert(code.end(), restore.begin(), restore.end());
            code.push_back(0x41);
            int count;
            auto rows = parseInstructionRows(code, count, PC_PLUS_8, indexed);
            ASSERT_GE(count, 3);
            EXPECT_TRUE(isPcPlus8Row(rows.get()[0]));
            EXPECT_EQ(DW_SAME_FP, rows.get()[1].fp_off);
            EXPECT_EQ(-16, rows.get()[1].pc_off);
            EXPECT_TRUE(isPcPlus8Row(rows.get()[2]));
        }
    }
}

TEST(DwarfEhFrame, PcExpressionReplacesAnUntrackedReturnAddressRule) {
    if (!DW_PC_EXPRESSION_SUPPORTED) GTEST_SKIP() << "PC expression rows end the walk on this architecture";
    // The CIE keeps the return address in another register, which the walker cannot follow.
    for (bool indexed : {false, true}) {
        int count;
        auto rows = parseInstructionRows(PC_PLUS_8, count, {0x09, DW_REG_PC, 1}, indexed);
        ASSERT_GE(count, 1);
        EXPECT_EQ(static_cast<u32>(DW_REG_SP), rows.get()[0].cfa & 0xff) << "the CFA stays usable";
        EXPECT_TRUE(isPcPlus8Row(rows.get()[0]));
    }
}

TEST(DwarfEhFrame, CieWithAnOverlongAugmentationLengthIsRejected) {
    // The augmentation length continues for five bytes, past the 32-bit reader; the bytes
    // after it would otherwise read as "return address at CFA-16".
    const uint8_t pc = DW_REG_PC;
    for (bool indexed : {false, true}) {
        int count;
        parseInstructionRows({}, count, {0x80, 0x80, 0x80, 0x80, uint8_t(0x80 | pc), 2}, indexed, 0x80);
        EXPECT_EQ(0, count) << (indexed ? "indexed" : "linear");
    }
}

TEST(DwarfEhFrame, UnevaluableReturnAddressRulesReplaceASavedSlot) {
    // The CIE saves the return address in a slot; each FDE replaces it with a rule the
    // walker cannot evaluate, which must end the walk rather than keep the slot.
    const uint8_t pc = DW_REG_PC;
    const std::vector<std::vector<uint8_t>> rules{
        {0x10, pc, 1, 0x30},  // DW_CFA_expression, DW_OP_lit0
        {0x14, pc, 1},        // DW_CFA_val_offset
        {0x15, pc, 1},        // DW_CFA_val_offset_sf
        {0x16, pc, 1, 0x30},  // DW_CFA_val_expression parseExpression rejects
    };
    for (bool indexed : {false, true}) {
        for (const auto& rule : rules) {
            int count;
            auto rows = parseInstructionRows(rule, count, {uint8_t(0x80 | pc), 2}, indexed);
            ASSERT_GE(count, 1);
            EXPECT_EQ(static_cast<u32>(DW_REG_INVALID), rows.get()[0].cfa & 0xff)
                << "opcode 0x" << std::hex << int(rule[0]) << (indexed ? " indexed" : " linear");
        }
    }
}

TEST(DwarfEhFrame, ZeroOffsetLinkRegisterExpressionUsesTheLinkRegister) {
    if (DW_PC_EXPRESSION_SUPPORTED) GTEST_SKIP() << "breg<DW_REG_PC> names the pc on this architecture";
    // The CIE saves the return address in a slot; each FDE replaces it with an LR-relative
    // expression. Only the canonical DW_OP_breg30 0 is the LR rule.
    const uint8_t pc = DW_REG_PC, breg = uint8_t(0x70 + pc);
    const std::vector<std::pair<std::vector<uint8_t>, bool>> cases{
        {{0x16, pc, 2, breg, 0}, true},                          // DW_OP_breg30 0
        {{0x16, pc, 2, breg, 8}, false},                         // DW_OP_breg30 8
        {{0x16, pc, 3, breg, 0x80, 0x00}, false},                // padded zero: not canonical
        {{0x16, pc, 5, breg, 0, 0x08, 0, 0x22}, false},          // LR + 0 + 0: not canonical
        {{0x16, pc, 3, breg, 0, 0x30}, false},                   // DW_OP_lit0 is rejected
        {{0x16, uint8_t(0x80 | pc), 0, 2, breg, 0}, false},      // padded register
        {{0x16, pc, 0x82, 0, breg, 0}, false},                   // padded length
    };
    for (const auto& c : cases) {
        SCOPED_TRACE(testing::PrintToString(c.first));
        int count;
        auto rows = parseInstructionRows(c.first, count, {uint8_t(0x80 | pc), 2});
        ASSERT_GE(count, 1);
        const FrameDesc& row = rows.get()[0];
        if (c.second) {
            EXPECT_EQ(DW_LINK_REGISTER, row.pc_off);
            EXPECT_NE(static_cast<u32>(DW_REG_INVALID), row.cfa & 0xff);
            EXPECT_FALSE(row.fp_off & DW_PC_OFFSET) << "no expression offset is left on the row";
        } else {
            EXPECT_EQ(static_cast<u32>(DW_REG_INVALID), row.cfa & 0xff);
        }
    }
}

// Intermediate sums exceed int even when the final offset fits the row encoding.
TEST(DwarfEhFrame, CieExpressionArithmeticUsesWideIntermediate) {
    const uint8_t pc = DW_REG_PC, breg = uint8_t(0x70 + pc);
    int count;
    // breg<PC> 8; const4s INT_MAX; plus; const4s INT_MAX; minus: ends at 8.
    auto rows = parseInstructionRows(
        {}, count,
        {0x16, pc, 14, breg, 8, 0x0d, 0xff, 0xff, 0xff, 0x7f, 0x22, 0x0d, 0xff, 0xff, 0xff, 0x7f, 0x1c});
    ASSERT_GE(count, 1) << "the CIE stays valid";
    EXPECT_TRUE(isPcPlus8Row(rows.get()[0]));
}

TEST(DwarfEhFrame, PcExpressionFollowsRememberedStateAndSameValue) {
    const uint8_t pc = DW_REG_PC;
    std::vector<uint8_t> remembered = PC_PLUS_8;
    remembered.insert(remembered.end(), {0x0a, 0x41, uint8_t(0x80 | pc), 2, 0x41, 0x0b, 0x41});
    int count;
    auto rows = parseInstructionRows(remembered, count);
    ASSERT_GE(count, 3);
    EXPECT_EQ(-16, rows.get()[1].pc_off);
    EXPECT_TRUE(isPcPlus8Row(rows.get()[2])) << "restore_state brings the PC expression back";

    std::vector<uint8_t> same_value = PC_PLUS_8;
    same_value.insert(same_value.end(), {0x41, 0x08, pc, 0x41});
    rows = parseInstructionRows(same_value, count);
    ASSERT_GE(count, 2);
    EXPECT_EQ(DW_SAME_FP, rows.get()[1].fp_off) << "same_value replaces the PC expression";
    EXPECT_EQ(INITIAL_PC_OFFSET, rows.get()[1].pc_off);
}

TEST(DwarfEhFrame, CieWithATruncatedOperandIsRejected) {
    // Each rule's operand runs past the CIE or its block: a missing offset, unterminated
    // LEBs, a short advance_loc2, and expression blocks longer or shorter than their operands.
    for (bool indexed : {false, true}) {
        for (const auto& rules : std::vector<std::vector<uint8_t>>{
                 {uint8_t(0x80 | DW_REG_PC)}, {0x0e, 0x80}, {0x16, DW_REG_PC, 5, uint8_t(0x70 + DW_REG_PC)},
                 {0x03, 1}, {0x81, 0x80}, {0x16, DW_REG_PC, 1, uint8_t(0x70 + DW_REG_PC), 8}}) {
            int count;
            auto rows = parseInstructionRows({0x41}, count, rules, indexed);
            EXPECT_EQ(0, count) << "an FDE of a truncated CIE must emit no rows";
        }
    }
}

TEST(DwarfEhFrame, CieWithUnsupportedInstructionRejectsItsInitialRules) {
    const std::vector<uint8_t> initial{0x0e, 32};  // DW_CFA_def_cfa_offset 32
    constexpr uint8_t set_loc = 0x01;
    constexpr uint8_t unknown = 0x1c;
    for (bool indexed : {false, true}) {
        SCOPED_TRACE(indexed ? "indexed" : "linear");
        int count;
        auto rows = parseInstructionRows({0x41}, count, initial, indexed);
        ASSERT_EQ(2, count);
        EXPECT_EQ(32, static_cast<int>(rows.get()[0].cfa) >> 8);

        for (uint8_t op : {set_loc, unknown}) {
            SCOPED_TRACE(op);
            auto rules = initial;
            rules.push_back(op);
            rows = parseInstructionRows({0x41}, count, rules, indexed);
            EXPECT_EQ(0, count) << "an FDE must not inherit only the decoded prefix of its CIE";
        }
    }
}

TEST(DwarfEhFrame, ScaledOffsetOutsideTheRowRangeRejectsTheRecord) {
    const uint8_t fp = DW_REG_FP, pc = DW_REG_PC, minus_1 = 0x7f, minus_8 = 0x78;
    struct Operand {
        std::vector<uint8_t> leb;
        uint8_t data_align;
        bool is_signed;
        bool accepted;
        int scaled;  // checked only when accepted
    };
    const std::vector<Operand> operands{
        {{0xfe, 0xff, 0xff, 0xff, 0x07}, minus_1, false, true, -(INT_MAX - 1)},
        {{0xff, 0xff, 0xff, 0xff, 0x07}, minus_1, false, false, 0},  // -INT_MAX: untracked PC sentinel
        {{0x80, 0x80, 0x80, 0x80, 0x01}, minus_8, false, false, 0},  // INT_MIN: same FP / LR sentinel
        {{0x81, 0x80, 0x80, 0x80, 0x02}, minus_8, false, false, 0},  // -2^32 - 8 wraps to -8
        {{0x81, 0x80, 0x80, 0x80, 0x78}, minus_1, true, true, INT_MAX},
        {{0x80, 0x80, 0x80, 0x80, 0x78}, minus_1, true, false, 0},   // INT_MAX + 1
        {{0xff, 0xff, 0xff, 0xff, 0x7d}, minus_8, true, false, 0},   // 2^32 + 8 wraps to 8
    };
    struct Rule {
        std::vector<uint8_t> code;
        bool is_signed;
        int FrameDesc::*field;  // null for a CFA rule, whose limits lie outside a row's 24 bits
    };
    const std::vector<Rule> rules{
        {{uint8_t(0x80 | fp)}, false, &FrameDesc::fp_off},  // DW_CFA_offset
        {{uint8_t(0x80 | pc)}, false, &FrameDesc::pc_off},
        {{0x05, fp}, false, &FrameDesc::fp_off},            // DW_CFA_offset_extended
        {{0x05, pc}, false, &FrameDesc::pc_off},
        {{0x11, fp}, true, &FrameDesc::fp_off},             // DW_CFA_offset_extended_sf
        {{0x11, pc}, true, &FrameDesc::pc_off},
        {{0x12, DW_REG_SP}, true, nullptr},                 // DW_CFA_def_cfa_sf
        {{0x13}, true, nullptr},                            // DW_CFA_def_cfa_offset_sf
    };
    // A valid CFA follows the rule, so an accepted record always has the row checked below.
    const std::vector<uint8_t> valid_cfa{0x41, 0x0e, 32, 0x41};
    for (const auto& rule : rules) {
        for (const auto& operand : operands) {
            if (operand.is_signed && !rule.is_signed) continue;
            std::vector<uint8_t> scaled_rule = rule.code;
            scaled_rule.insert(scaled_rule.end(), operand.leb.begin(), operand.leb.end());
            for (bool in_cie : {false, true}) {
                for (bool indexed : {false, true}) {
                    SCOPED_TRACE(testing::Message() << testing::PrintToString(scaled_rule)
                                                    << (in_cie ? " CIE" : " FDE") << (indexed ? " indexed" : " linear"));
                    // The leading advance stages a row, which a rejected FDE must discard.
                    std::vector<uint8_t> code{0x41};
                    if (!in_cie) code.insert(code.end(), scaled_rule.begin(), scaled_rule.end());
                    code.insert(code.end(), valid_cfa.begin(), valid_cfa.end());
                    int count;
                    auto rows = parseInstructionRows(code, count, in_cie ? scaled_rule : std::vector<uint8_t>{},
                                                     indexed, 0, operand.data_align);
                    if (!operand.accepted) {
                        EXPECT_EQ(0, count);
                        continue;
                    }
                    const FrameDesc* begin = rows.get();
                    const FrameDesc* end = begin + count;
                    const FrameDesc* row = std::find_if(begin, end, [](const FrameDesc& r) {
                        return static_cast<int>(r.cfa) >> 8 == 32;
                    });
                    ASSERT_NE(end, row);
                    if (rule.field != nullptr) {
                        EXPECT_EQ(operand.scaled, row->*rule.field);
                    }
                }
            }
        }
    }
}

TEST(DwarfEhFrame, UnsignedDefCfaOffsetAboveIntMaxRejectsTheRecord) {
    struct Operand {
        std::vector<uint8_t> leb;
        bool accepted;
    };
    const std::vector<Operand> operands{
        {{0xff, 0xff, 0xff, 0xff, 0x07}, true},   // INT_MAX: fits signed int (addRecord drops > 24-bit)
        {{0x80, 0x80, 0x80, 0x80, 0x08}, false},  // INT_MAX + 1: wraps to INT_MIN
        {{0xff, 0xff, 0xff, 0xff, 0x0f}, false},  // UINT32_MAX: would wrap to -1 and pass addRecord
    };
    const std::vector<std::vector<uint8_t>> rules{
        {0x0c, DW_REG_SP},  // DW_CFA_def_cfa
        {0x0e},             // DW_CFA_def_cfa_offset
    };
    // A valid CFA follows, so accepted records publish a row while rejected ones publish none.
    const std::vector<uint8_t> valid_cfa{0x41, 0x0e, 32, 0x41};
    for (const auto& rule : rules) {
        for (const auto& operand : operands) {
            std::vector<uint8_t> def_rule = rule;
            def_rule.insert(def_rule.end(), operand.leb.begin(), operand.leb.end());
            for (bool in_cie : {false, true}) {
                for (bool indexed : {false, true}) {
                    SCOPED_TRACE(testing::Message() << testing::PrintToString(def_rule)
                                                    << (in_cie ? " CIE" : " FDE")
                                                    << (indexed ? " indexed" : " linear"));
                    std::vector<uint8_t> code{0x41};
                    if (!in_cie) code.insert(code.end(), def_rule.begin(), def_rule.end());
                    code.insert(code.end(), valid_cfa.begin(), valid_cfa.end());
                    int count;
                    auto rows = parseInstructionRows(code, count, in_cie ? def_rule : std::vector<uint8_t>{},
                                                     indexed, 0, 0x78);
                    if (!operand.accepted) {
                        EXPECT_EQ(0, count);
                    } else {
                        const FrameDesc* begin = rows.get();
                        const FrameDesc* end = begin + count;
                        EXPECT_NE(end, std::find_if(begin, end, [](const FrameDesc& r) {
                            return static_cast<int>(r.cfa) >> 8 == 32;
                        }));
                    }
                }
            }
        }
    }
}

TEST(DwarfEhFrame, NopDoesNotEndInstructionParsing) {
    for (bool indexed : {false, true}) {
        int count;
        auto rows = parseInstructionRows({0x00, 0x0e, 32, 0x41}, count, {}, indexed);
        ASSERT_EQ(2, count);
        EXPECT_EQ(32, static_cast<int>(rows.get()[0].cfa) >> 8);
    }
}

TEST(DwarfEhFrame, AdvanceInCieInitialRulesAddsNoRow) {
    for (bool indexed : {false, true}) {
        for (const auto& advance : std::vector<std::vector<uint8_t>>{
                 {0x41}, {0x02, 1}, {0x03, 1, 0}, {0x04, 1, 0, 0, 0}}) {
            // A CIE row would sit at loc 0, before the FDE's first row.
            int count;
            auto rows = parseInstructionRows({0x0e, 32}, count, advance, indexed);
            ASSERT_EQ(2, count);
            EXPECT_EQ(32, static_cast<int>(rows.get()[0].cfa) >> 8);
        }
    }
}

TEST(DwarfEhFrame, LeafReturnAddressUsesArchitectureRegisterOrStackSlot) {
    int count;
    auto rows = parseInstructionRows({}, count);
    ASSERT_EQ(2, count);
    EXPECT_EQ(INITIAL_PC_OFFSET, rows.get()[0].pc_off);
    EXPECT_EQ(DW_SAME_FP, rows.get()[0].fp_off);
}

#ifdef __aarch64__
TEST(DwarfEhFrame, RestoredLinkRegisterReplacesSavedReturnAddressSlot) {
    // clock_gettime saves LR at CFA-8, then restores it before returning.
    // Compact restore, extended restore and same_value must all stop reading
    // the released stack slot once LR holds the return address again.
    for (const auto& restore : std::vector<std::vector<uint8_t>>{{0xde}, {0x06, 30}, {0x08, 30}}) {
        std::vector<uint8_t> code{0x0e, 16, 0x9e, 1, 0x41};
        code.insert(code.end(), restore.begin(), restore.end());
        code.insert(code.end(), {0x0e, 0, 0x41});
        int count;
        auto rows = parseInstructionRows(code, count);
        ASSERT_GE(count, 3);
        EXPECT_EQ(-8, rows.get()[0].pc_off);
        EXPECT_EQ(DW_LINK_REGISTER, rows.get()[1].pc_off);
        EXPECT_EQ(static_cast<u32>(DW_REG_SP), rows.get()[1].cfa);
    }
}

TEST(DwarfEhFrame, SameValueUsesLrEvenWhenCieDefinesStackSlot) {
    int count;
    auto rows = parseInstructionRows({0x08, 30}, count, {0x9e, 2});
    ASSERT_EQ(2, count);
    EXPECT_EQ(DW_LINK_REGISTER, rows.get()[0].pc_off);
}
#endif

TEST(DwarfEhFrame, EmptySection) {
    std::vector<uint8_t> buf;
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_EQ(dwarf->count(), 0);
    free(dwarf->table());
    delete dwarf;
}

TEST(DwarfEhFrame, TerminatorOnly) {
    std::vector<uint8_t> buf;
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_EQ(dwarf->count(), 0);
    free(dwarf->table());
    delete dwarf;
}

TEST(DwarfEhFrame, CieOnly) {
    std::vector<uint8_t> buf;
    appendCie(buf);
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    // CIE alone generates no frame records.
    EXPECT_EQ(dwarf->count(), 0);
    free(dwarf->table());
    delete dwarf;
}

TEST(DwarfEhFrame, CieAndFde) {
    // CIE starts at offset 0.
    std::vector<uint8_t> buf;
    appendCie(buf);                    // 15 bytes
    appendFde(buf, 0, 256);            // 17 bytes (cie_offset = 19)
    appendTerminator(buf);             // 4 bytes
    ASSERT_EQ(buf.size(), static_cast<size_t>(36));

    DwarfParser* dwarf = parseBuf(buf);
    // The FDE with no instructions generates two records:
    // one from parseInstructions (initial state at range_start) and one sentinel (at range_start + range_len).
    EXPECT_EQ(dwarf->count(), 2);

    // Table must be in ascending loc order (sorted).
    const FrameDesc* table = dwarf->table();
    ASSERT_NE(table, nullptr);
    EXPECT_LT(table[0].loc, table[1].loc);

    // Sentinel record covers the end of the FDE's range.
    // range_start = offset of pcrel field in buf = 15+4+4 = 23; range_end = 23+256 = 279.
    EXPECT_EQ(table[1].loc, static_cast<uint32_t>(279));

    free(dwarf->table());
    delete dwarf;
}

// --- Bounds-guard tests ---

TEST(DwarfEhFrame, TruncatedRecord) {
    // Build a valid CIE then truncate the buffer so record_end > section_end.
    // The length-overflow guard should fire and produce no records.
    std::vector<uint8_t> buf;
    appendCie(buf);   // 15 bytes: length=11, so record_end = 15
    buf.resize(10);   // section_end = 10 < record_end → overflow guard triggers
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_EQ(dwarf->count(), 0);
    free(dwarf->table());
    delete dwarf;
}

TEST(DwarfEhFrame, ShortCieBody) {
    // CIE with length=4: body is exactly cie_id (4 bytes), nothing else.
    // After reading cie_id, _ptr == record_end; the version/augmentation guard triggers.
    std::vector<uint8_t> buf;
    put32(buf, 4);   // length = 4
    put32(buf, 0);   // cie_id = 0 → CIE
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_EQ(dwarf->count(), 0);
    free(dwarf->table());
    delete dwarf;
}

TEST(DwarfEhFrame, FdeAugDataOverrun) {
    // CIE with 'z' augmentation followed by an FDE whose aug-data-length encodes
    // a value (100) larger than remaining bytes in the record (0).
    // The FDE should be skipped without a crash.
    std::vector<uint8_t> buf;
    appendCie(buf);  // 15 bytes; CIE advertises a "z" augmentation

    // FDE body: cie_offset(4) + range_start(4) + range_len(4) + aug_data_len(1) = 13
    // aug_data_len = 100 exceeds the 0 bytes left in the record → the integer-space
    // check rejects it before the pointer moves → the record is skipped
    uint32_t cie_id_field_offset = static_cast<uint32_t>(buf.size()) + 4;
    put32(buf, 13);                       // length
    put32(buf, cie_id_field_offset - 0);  // cie_offset back to CIE at offset 0
    put32(buf, 0);                        // range_start pcrel
    put32(buf, 128);                      // range_len
    put8(buf, 100);                       // aug_data_len = 100 but 0 bytes of aug data follow
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_EQ(dwarf->count(), 0);
    free(dwarf->table());
    delete dwarf;
}


// CIE + FDE whose body ends at exactly the last byte of the section (no
// terminator appended). Verifies that _image_end-bounded reads are not
// spuriously rejected when the FDE occupies the full section.
TEST(DwarfEhFrame, FdeAtExactImageBoundary) {
    std::vector<uint8_t> buf;
    appendCie(buf);          // 15 bytes
    appendFde(buf, 0, 256);  // 17 bytes; FDE ends at offset 32 == image_end
    ASSERT_EQ(buf.size(), static_cast<size_t>(32));
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_EQ(dwarf->count(), 2);  // normal result; boundary must not be spuriously rejected
    free(dwarf->table());
    delete dwarf;
}

// An FDE where fde_len makes fde_end > _image_end.
// parseFde()'s `fde_end > _image_end` guard must reject it without reading past
// the buffer. Uses the .eh_frame_hdr constructor path (parse → parseFde).
//
// Buffer layout (24 bytes):
//   [0-3]   .eh_frame_hdr header (version + 3 encoding bytes)
//   [4-7]   eh_frame_ptr = 0
//   [8-11]  fde_count = 1
//   [12-15] table[0].initial_loc = 0
//   [16-19] table[0].fde_ptr = 20  (offset from hdr start to fde_len field below)
//   [20-23] fde_len = 100          (fde_end = hdr+24+100 = hdr+124 > image_end=hdr+24)
TEST(DwarfEhFrameHdr, FdeExceedsImageEnd) {
    std::vector<uint8_t> hdr(24, 0);
    hdr[0] = 1;     // version
    hdr[1] = 0x03;  // eh_frame_ptr_enc = DW_EH_PE_udata4
    hdr[2] = 0x03;  // fde_count_enc    = DW_EH_PE_udata4
    hdr[3] = 0x33;  // table_enc        = DW_EH_PE_datarel | DW_EH_PE_udata4
    hdr[8]  = 1;    // fde_count = 1
    hdr[16] = 20;   // table[0].fde_ptr: points to the fde_len field below
    hdr[20] = 100;  // fde_len = 100 → fde_end = hdr+124 > image_end = hdr+24

    const char* base = reinterpret_cast<const char*>(hdr.data());
    DwarfParser dwarf("test", base, base, hdr.size(), DwarfParser::EhFrameHdrTag{}, base + hdr.size());
    EXPECT_EQ(dwarf.count(), 0);  // rejected: fde_end > image_end, no crash
    free(dwarf.table());
}

// A table entry whose fde_ptr sits below the image must be rejected without a
// read: the sdata4 offset is image-supplied and can be negative. Pairs with
// FdeExceedsImageEnd on the upper bound.
TEST(DwarfEhFrameHdr, FdePtrBelowImageStart) {
    std::vector<uint8_t> hdr(24, 0);
    hdr[0] = 1;     // version
    hdr[1] = 0x03;  // eh_frame_ptr_enc = DW_EH_PE_udata4
    hdr[2] = 0x03;  // fde_count_enc    = DW_EH_PE_udata4
    hdr[3] = 0x3b;  // table_enc = DW_EH_PE_datarel | DW_EH_PE_sdata4
    hdr[8]  = 1;    // fde_count = 1
    // table[0].fde_ptr = 0xFFFFFFF0 = -16 as sdata4 -> below image_base.
    hdr[16] = 0xF0;
    hdr[17] = 0xFF;
    hdr[18] = 0xFF;
    hdr[19] = 0xFF;

    const char* base = reinterpret_cast<const char*>(hdr.data());
    DwarfParser dwarf("test", base, base, hdr.size(), DwarfParser::EhFrameHdrTag{}, base + hdr.size());
    EXPECT_EQ(dwarf.count(), 0);  // rejected: below the image, no crash
    free(dwarf.table());
}

// Regression test for the .eh_frame_hdr hardening (found by fuzz_dwarf).
// A hostile .eh_frame_hdr can claim a large fde_count while providing no
// binary-search table; pre-hardening, parse() walked `table[i*2]` off the end
// of the section. The bounded parser rejects a fde_count that cannot fit in the
// section. The header is a heap buffer sized to exactly 16 bytes (header only,
// no table entries), so ASan's redzone catches any over-read deterministically.
TEST(DwarfEhFrameHdr, FdeCountOverrun) {
    std::vector<uint8_t> hdr(16, 0);  // 16-byte header; the table would start at 16
    hdr[0] = 1;     // version
    hdr[1] = 0x03;  // eh_frame_ptr_enc = DW_EH_PE_udata4
    hdr[2] = 0x03;  // fde_count_enc    = DW_EH_PE_udata4
    hdr[3] = 0x33;  // table_enc        = DW_EH_PE_datarel | DW_EH_PE_udata4
    // fde_count at offset 8 (little-endian): claim 1024 entries that aren't there.
    hdr[8] = 0x00;
    hdr[9] = 0x04;

    const char* base = reinterpret_cast<const char*>(hdr.data());
    DwarfParser dwarf("test", base, base, hdr.size(), DwarfParser::EhFrameHdrTag{}, base + hdr.size());
    EXPECT_EQ(dwarf.count(), 0);  // rejected: no records, no crash
    free(dwarf.table());
}

// Append a CIE with a caller-chosen code_align and no augmentation string
// (so the referencing FDE needs no aug-data-length byte).
// Layout: [4-len=9][4-cie_id=0][1-ver=1][1-aug="\0"][1-code_align][1-data_align=-8][1-ra=30]
static void appendCieWithCodeAlign(std::vector<uint8_t>& buf, uint8_t code_align) {
    put32(buf, 9);           // length
    put32(buf, 0);           // cie_id = 0
    put8(buf, 1);            // version
    put8(buf, 0);            // empty augmentation string
    put8(buf, code_align);   // code_align (LEB128, fits in one byte for the values used here)
    put8(buf, 0x78);         // data_align = -8 (SLEB128)
    put8(buf, static_cast<uint8_t>(DW_REG_PC));  // return address column
}

// Append an FDE (no augmentation, so no aug-data-length byte) referencing the CIE at
// cie_start_offset. Instructions: advance_loc1(delta1), then def_cfa_offset(16) to force
// a genuine state change (addRecord coalesces consecutive records with identical
// cfa/fp/pc, so a second advance alone would not produce an observable record), then
// advance_loc1(delta2).
static void appendFdeWithAdvances(std::vector<uint8_t>& buf, uint32_t cie_start_offset,
                                   uint32_t range_len, uint8_t delta1, uint8_t delta2) {
    uint32_t cie_id_field_offset = static_cast<uint32_t>(buf.size()) + 4;
    uint32_t cie_offset = cie_id_field_offset - cie_start_offset;

    // body = cie_offset(4) + range_start(4) + range_len(4) + advance_loc1(2) +
    //        def_cfa_offset(2) + advance_loc1(2) = 18
    put32(buf, 18);
    put32(buf, cie_offset);
    put32(buf, 0);    // range_start pcrel = 0
    put32(buf, range_len);
    put8(buf, 0x02);  // DW_CFA_advance_loc1
    put8(buf, delta1);
    put8(buf, 0x0e);  // DW_CFA_def_cfa_offset
    put8(buf, 16);    // new cfa_off (LEB128, fits in one byte)
    put8(buf, 0x02);  // DW_CFA_advance_loc1
    put8(buf, delta2);
}

static bool hasLoc(const FrameDesc* table, int count, uint32_t loc) {
    for (int i = 0; i < count; i++) {
        if (table[i].loc == loc) return true;
    }
    return false;
}

// A negative table offset that still lands inside the image must parse: the
// entry is signed (datarel sdata4) and an FDE placed before the header is
// valid. The signed span comparison must not fold such an entry into the
// out-of-image rejection.
TEST(DwarfEhFrameHdr, FdePtrBeforeTheHeaderInsideTheImageParses) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);  // non-z CIE at 0, 13 bytes
    uint32_t fde_offset = static_cast<uint32_t>(buf.size());
    appendFdeWithAdvances(buf, 0, 100, 10, 5);

    // .eh_frame_hdr placed after the FDE, so its table entry is negative. Pad
    // to alignment first: parse() loads the count and entries through u32*.
    const size_t alignment = alignof(uint32_t);
    buf.resize((buf.size() + alignment - 1) / alignment * alignment, 0);
    const uint32_t HDR_SIZE = 28;  // 12-byte fixed header + one 8-byte entry
    uint32_t hdr_offset = static_cast<uint32_t>(buf.size());
    for (uint32_t i = 0; i < HDR_SIZE; i++) {
        buf.push_back(0);
    }
    buf[hdr_offset] = 1;     // version
    buf[hdr_offset + 1] = 0x03;  // eh_frame_ptr_enc = DW_EH_PE_udata4
    buf[hdr_offset + 2] = 0x03;  // fde_count_enc    = DW_EH_PE_udata4
    buf[hdr_offset + 3] = 0x3b;  // table_enc  = DW_EH_PE_datarel | DW_EH_PE_sdata4
    buf[hdr_offset + 8] = 1;     // fde_count = 1
    uint32_t entry = hdr_offset + 16;  // table[0].fde_ptr field
    int32_t off = (int32_t)fde_offset - (int32_t)hdr_offset;  // negative, in-image
    for (int b = 0; b < 4; b++) {
        buf[entry + b] = static_cast<uint8_t>((uint32_t)off >> (8 * b));
    }

    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base + hdr_offset, HDR_SIZE, DwarfParser::EhFrameHdrTag{},
                      base + buf.size());
    uint32_t range_start = fde_offset + 8;
    ASSERT_EQ(dwarf.count(), 3);
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), range_start));
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), range_start + 40));
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), range_start + 100));
    free(dwarf.table());
}


// Regression test for per-FDE CIE resolution (parseFde() resolves and parses each
// FDE's own CIE rather than caching the first one seen): a code_align factor from
// one CIE must not leak into a neighboring FDE that resolves a different CIE.
TEST(DwarfEhFrameHdr, PerFdeCieAlignmentDoesNotLeak) {
    std::vector<uint8_t> body;
    uint32_t cie1_offset = static_cast<uint32_t>(body.size());
    appendCieWithCodeAlign(body, 1);  // CIE1: code_align = 1
    uint32_t fde1_offset = static_cast<uint32_t>(body.size());
    appendFdeWithAdvances(body, cie1_offset, 100, 10, 5);

    uint32_t cie2_offset = static_cast<uint32_t>(body.size());
    appendCieWithCodeAlign(body, 4);  // CIE2: code_align = 4
    uint32_t fde2_offset = static_cast<uint32_t>(body.size());
    appendFdeWithAdvances(body, cie2_offset, 100, 10, 5);

    // .eh_frame_hdr: 12-byte fixed header + 2 table entries (8 bytes each) = 28 bytes,
    // followed directly by the CIE/FDE body built above.
    const uint32_t HDR_SIZE = 28;
    std::vector<uint8_t> buf(HDR_SIZE, 0);
    buf[0] = 1;     // version
    buf[1] = 0x03;  // eh_frame_ptr_enc = DW_EH_PE_udata4
    buf[2] = 0x03;  // fde_count_enc    = DW_EH_PE_udata4
    buf[3] = 0x33;  // table_enc        = DW_EH_PE_datarel | DW_EH_PE_udata4
    buf[8] = 2;     // fde_count = 2

    auto putFdePtr = [&](size_t idx, uint32_t fde_len_field_offset) {
        size_t off = 12 + idx * 8 + 4;  // skip this entry's initial_loc field
        buf[off]     = static_cast<uint8_t>(fde_len_field_offset);
        buf[off + 1] = static_cast<uint8_t>(fde_len_field_offset >> 8);
        buf[off + 2] = static_cast<uint8_t>(fde_len_field_offset >> 16);
        buf[off + 3] = static_cast<uint8_t>(fde_len_field_offset >> 24);
    };
    putFdePtr(0, HDR_SIZE + fde1_offset);
    putFdePtr(1, HDR_SIZE + fde2_offset);

    buf.insert(buf.end(), body.begin(), body.end());

    // range_start of each FDE = the absolute offset of its pcrel field (pcrel value is 0
    // and image_base == buf.data()), i.e. HDR_SIZE + fde_offset + 8 (past length+cie_offset).
    uint32_t range_start1 = HDR_SIZE + fde1_offset + 8;
    uint32_t range_start2 = HDR_SIZE + fde2_offset + 8;

    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size(), DwarfParser::EhFrameHdrTag{}, base + buf.size());

    const FrameDesc* table = dwarf.table();
    ASSERT_NE(table, nullptr);
    ASSERT_EQ(dwarf.count(), 6);  // 2 FDEs x (initial state + post-advance state + sentinel)

    EXPECT_TRUE(hasLoc(table, dwarf.count(), range_start1));
    // CIE1's code_align = 1: first advance_loc1(10) moves loc by 10*1 = 10.
    EXPECT_TRUE(hasLoc(table, dwarf.count(), range_start1 + 10));

    EXPECT_TRUE(hasLoc(table, dwarf.count(), range_start2));
    // CIE2's code_align = 4: first advance_loc1(10) moves loc by 10*4 = 40. If CIE2's
    // resolution leaked CIE1's code_align instead, this would land at range_start2 + 10.
    EXPECT_TRUE(hasLoc(table, dwarf.count(), range_start2 + 40));
    EXPECT_FALSE(hasLoc(table, dwarf.count(), range_start2 + 10));

    free(dwarf.table());
}

// ---------------------------------------------------------------------------
// CIE validation / augmentation-gate coverage for the per-FDE CIE path
// (parseFde -> resolveCie -> parseCie). Every test below drives the
// .eh_frame_hdr constructor, which is the only path that reaches parseFde().
// ---------------------------------------------------------------------------

// A CIE with full control over the fields parseCie() validates.
struct CieSpec {
    uint32_t cie_id = 0;
    uint8_t version = 1;
    bool z_augmentation = false;
    // Extra augmentation characters emitted after the leading 'z' (if any),
    // e.g. "S" for a signal frame or "RS" for a signal frame with a pointer
    // encoding. Not interpreted by the builder.
    const char* extra_augmentation = "";
    uint8_t code_align = 1;
    // Cut the declared length short so the record ends right after the
    // augmentation string, leaving no room for code_alignment_factor.
    bool truncate_before_code_align = false;
    // Cut it short one field later: code_alignment_factor is present,
    // data_alignment_factor is not.
    bool truncate_before_data_align = false;
};

// Returns the offset of the appended CIE within buf.
static uint32_t appendCie(std::vector<uint8_t>& buf, const CieSpec& spec) {
    uint32_t cie_offset = static_cast<uint32_t>(buf.size());

    std::vector<uint8_t> body;
    put32(body, spec.cie_id);
    put8(body, spec.version);
    if (spec.z_augmentation) {
        put8(body, 'z');
    }
    for (const char* c = spec.extra_augmentation; *c != 0; c++) {
        put8(body, static_cast<uint8_t>(*c));
    }
    put8(body, 0);  // augmentation string terminator
    uint32_t len_through_aug_string = static_cast<uint32_t>(body.size());
    if (spec.version >= 4) {
        // DWARF4 inserts these two between the augmentation string and
        // code_alignment_factor.
        put8(body, sizeof(void*));  // address_size
        put8(body, 0);              // segment_selector_size
    }
    put8(body, spec.code_align);  // code_align (LEB128, one byte for the values used here)
    uint32_t len_through_code_align = static_cast<uint32_t>(body.size());
    put8(body, 0x78);             // data_align = -8 (SLEB128)
    put8(body, static_cast<uint8_t>(DW_REG_PC));  // return address column
    if (spec.z_augmentation) {
        put8(body, 0);  // augmentation data length
    }

    uint32_t declared_len = static_cast<uint32_t>(body.size());
    if (spec.truncate_before_code_align) {
        declared_len = len_through_aug_string;
    } else if (spec.truncate_before_data_align) {
        declared_len = len_through_code_align;
    }
    put32(buf, declared_len);
    buf.insert(buf.end(), body.begin(), body.end());
    return cie_offset;
}

// An FDE carrying an explicit augmentation-data blob, as every "z" CIE's FDEs
// do. Instructions: advance_loc1(delta), then def_cfa_offset(16) so the
// advanced loc produces an observable record (addRecord coalesces records
// with identical cfa/fp/pc).
static void appendFdeWithAugData(std::vector<uint8_t>& buf, uint32_t cie_start_offset,
                                  uint32_t range_len, uint8_t delta,
                                  const std::vector<uint8_t>& aug_data) {
    uint32_t cie_id_field_offset = static_cast<uint32_t>(buf.size()) + 4;
    uint32_t cie_offset = cie_id_field_offset - cie_start_offset;

    std::vector<uint8_t> body;
    put32(body, cie_offset);
    put32(body, 0);          // range_start pcrel = 0
    put32(body, range_len);
    put8(body, static_cast<uint8_t>(aug_data.size()));  // aug data length (LEB128)
    body.insert(body.end(), aug_data.begin(), aug_data.end());
    put8(body, 0x02);        // DW_CFA_advance_loc1
    put8(body, delta);
    put8(body, 0x0e);        // DW_CFA_def_cfa_offset
    put8(body, 16);

    put32(buf, static_cast<uint32_t>(body.size()));
    buf.insert(buf.end(), body.begin(), body.end());
}

static uint32_t hdrSizeFor(size_t fde_count) {
    return 12 + static_cast<uint32_t>(fde_count) * 8;  // fixed header + 8-byte table entries
}

// Wraps `body` in a .eh_frame_hdr whose binary-search table points at each
// offset in `fde_offsets` (offsets relative to the start of body).
static std::vector<uint8_t> buildEhFrameHdrImage(const std::vector<uint8_t>& body,
                                                  const std::vector<uint32_t>& fde_offsets) {
    const uint32_t HDR_SIZE = hdrSizeFor(fde_offsets.size());
    std::vector<uint8_t> buf(HDR_SIZE, 0);
    buf[0] = 1;     // version
    buf[1] = 0x03;  // eh_frame_ptr_enc = DW_EH_PE_udata4
    buf[2] = 0x03;  // fde_count_enc    = DW_EH_PE_udata4
    buf[3] = 0x33;  // table_enc        = DW_EH_PE_datarel | DW_EH_PE_udata4
    buf[8] = static_cast<uint8_t>(fde_offsets.size());

    for (size_t i = 0; i < fde_offsets.size(); i++) {
        uint32_t fde_len_field_offset = HDR_SIZE + fde_offsets[i];
        size_t off = 12 + i * 8 + 4;  // skip this entry's initial_loc field
        buf[off]     = static_cast<uint8_t>(fde_len_field_offset);
        buf[off + 1] = static_cast<uint8_t>(fde_len_field_offset >> 8);
        buf[off + 2] = static_cast<uint8_t>(fde_len_field_offset >> 16);
        buf[off + 3] = static_cast<uint8_t>(fde_len_field_offset >> 24);
    }
    buf.insert(buf.end(), body.begin(), body.end());
    return buf;
}

// Builds a single-FDE image from `spec` and reports how many records the
// parser produced plus whether the FDE's first advance landed where
// `spec.code_align` says it should.
struct SingleFdeResult {
    int count;
    bool has_range_start;
    bool has_advanced_loc;
};

static SingleFdeResult parseSingleFde(const CieSpec& spec, uint8_t delta,
                                       uint32_t expected_advance) {
    std::vector<uint8_t> body;
    uint32_t cie_offset = appendCie(body, spec);
    uint32_t fde_offset = static_cast<uint32_t>(body.size());
    if (spec.z_augmentation) {
        appendFdeWithAugData(body, cie_offset, 100, delta, {});
    } else {
        appendFdeWithAdvances(body, cie_offset, 100, delta, 1);
    }

    std::vector<uint8_t> buf = buildEhFrameHdrImage(body, {fde_offset});
    uint32_t range_start = hdrSizeFor(1) + fde_offset + 8;

    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size(), DwarfParser::EhFrameHdrTag{},
                      base + buf.size());
    const FrameDesc* table = dwarf.table();
    SingleFdeResult r{dwarf.count(), false, false};
    if (table != nullptr) {
        r.has_range_start = hasLoc(table, dwarf.count(), range_start);
        r.has_advanced_loc = hasLoc(table, dwarf.count(), range_start + expected_advance);
    }
    free(dwarf.table());
    return r;
}

// A well-formed version-1 CIE is the control for every rejection test below:
// it must produce records, otherwise those tests would pass for the wrong
// reason.
TEST(DwarfEhFrameHdr, ValidCieProducesRecords) {
    CieSpec spec;
    spec.code_align = 4;
    SingleFdeResult r = parseSingleFde(spec, 10, 40);
    EXPECT_EQ(3, r.count);  // initial state + post-advance state + sentinel
    EXPECT_TRUE(r.has_range_start);
    EXPECT_TRUE(r.has_advanced_loc);
}

// An FDE whose cie_offset resolves to a record with a non-zero CIE id is not
// pointing at a CIE at all; the alignment factors read out of it would be
// arbitrary, so the FDE must contribute no rows.
TEST(DwarfEhFrameHdr, NonZeroCieIdRejectsFde) {
    CieSpec spec;
    spec.cie_id = 1;  // an FDE's cie_offset, not a CIE marker
    spec.code_align = 4;
    SingleFdeResult r = parseSingleFde(spec, 10, 40);
    EXPECT_EQ(0, r.count);
}

// Version 3 shares version 1's field layout.
TEST(DwarfEhFrameHdr, CieVersion3Accepted) {
    CieSpec spec;
    spec.version = 3;
    spec.code_align = 4;
    SingleFdeResult r = parseSingleFde(spec, 10, 40);
    EXPECT_EQ(3, r.count);
    EXPECT_TRUE(r.has_advanced_loc)
        << "a version-3 CIE must be read with the same layout as version 1";
}

// Version 4 inserts address_size and segment_selector_size before
// code_alignment_factor. Reading straight through them would take
// address_size (8) as the code alignment factor, scaling this FDE's
// advance_loc1(10) to 80 instead of 40.
TEST(DwarfEhFrameHdr, CieVersion4SkipsAddressSizeFields) {
    CieSpec spec;
    spec.version = 4;
    spec.code_align = 4;
    SingleFdeResult r = parseSingleFde(spec, 10, 40);
    EXPECT_EQ(3, r.count);
    EXPECT_TRUE(r.has_advanced_loc)
        << "version-4 address_size/segment_selector_size must be skipped before "
        << "code_alignment_factor is read";
}

// Anything outside the handled set is a layout this parser cannot read.
TEST(DwarfEhFrameHdr, UnsupportedCieVersionRejectsFde) {
    CieSpec spec;
    spec.version = 5;
    spec.code_align = 4;
    SingleFdeResult r = parseSingleFde(spec, 10, 40);
    EXPECT_EQ(0, r.count);
}

// The declared CIE length can stop before code_alignment_factor. Reading it
// anyway yields code_align = 0, which collapses every advance_loc delta onto
// range_start and zeroes every register offset -- and, since the CIE is
// resolved per FDE, would do so for every FDE referencing it.
TEST(DwarfEhFrameHdr, TruncatedCieRejectsFde) {
    CieSpec spec;
    spec.truncate_before_code_align = true;
    spec.code_align = 4;
    SingleFdeResult r = parseSingleFde(spec, 10, 40);
    EXPECT_EQ(0, r.count);
}

// Same for a length that stops one field later: code_alignment_factor reads
// fine, data_alignment_factor comes back as 0 and would zero every register
// offset, making walkDwarf read the caller pc from sp+0.
TEST(DwarfEhFrameHdr, CieTruncatedBeforeDataAlignRejectsFde) {
    CieSpec spec;
    spec.truncate_before_data_align = true;
    spec.code_align = 4;
    SingleFdeResult r = parseSingleFde(spec, 10, 40);
    EXPECT_EQ(0, r.count);
}

// A zero code alignment factor is malformed for the same reason.
TEST(DwarfEhFrameHdr, ZeroCodeAlignRejectsFde) {
    CieSpec spec;
    spec.code_align = 0;
    SingleFdeResult r = parseSingleFde(spec, 10, 0);
    EXPECT_EQ(0, r.count);
}

// The branch that runs for every GCC/clang-emitted "zR" CIE: parseFde() must
// skip the FDE's augmentation-data-length field and the blob itself before
// decoding CFI. Left unskipped, the 0x41 bytes below decode as
// DW_CFA_advance_loc(1) and shift every subsequent row.
TEST(DwarfEhFrameHdr, ZAugmentedFdeSkipsAugmentationData) {
    CieSpec spec;
    spec.z_augmentation = true;
    spec.code_align = 4;

    std::vector<uint8_t> body;
    uint32_t cie_offset = appendCie(body, spec);
    uint32_t fde_offset = static_cast<uint32_t>(body.size());
    appendFdeWithAugData(body, cie_offset, 100, 10, {0x41, 0x41, 0x41, 0x41});

    std::vector<uint8_t> buf = buildEhFrameHdrImage(body, {fde_offset});
    uint32_t range_start = hdrSizeFor(1) + fde_offset + 8;

    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size(), DwarfParser::EhFrameHdrTag{},
                      base + buf.size());
    const FrameDesc* table = dwarf.table();
    ASSERT_NE(table, nullptr);

    EXPECT_TRUE(hasLoc(table, dwarf.count(), range_start));
    EXPECT_TRUE(hasLoc(table, dwarf.count(), range_start + 40))
        << "advance_loc1(10) with code_align 4 must land at range_start + 40; a "
        << "different loc means the augmentation data was decoded as CFI";
    free(dwarf.table());
}

// A z-augmented FDE whose CIE is rejected must be skipped outright. Falling
// back to defaults would also clear has_z_augmentation, feeding the
// augmentation-length ULEB and the blob to the CFI decoder.
TEST(DwarfEhFrameHdr, ZAugmentedFdeWithRejectedCieProducesNoRows) {
    CieSpec spec;
    spec.z_augmentation = true;
    spec.version = 5;  // rejected
    spec.code_align = 4;

    std::vector<uint8_t> body;
    uint32_t cie_offset = appendCie(body, spec);
    uint32_t fde_offset = static_cast<uint32_t>(body.size());
    appendFdeWithAugData(body, cie_offset, 100, 10, {0x41, 0x41, 0x41, 0x41});

    std::vector<uint8_t> buf = buildEhFrameHdrImage(body, {fde_offset});
    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size(), DwarfParser::EhFrameHdrTag{},
                      base + buf.size());
    EXPECT_EQ(0, dwarf.count());
    free(dwarf.table());
}

// A z-augmented FDE whose aug-data-length exceeds the bytes left in the record
// must be rejected by the integer-space check before the pointer advance
// (parseFde()'s augmentation-length branch), yielding no rows and no crash.
TEST(DwarfEhFrameHdr, ZAugmentedFdeAugDataOverrunProducesNoRows) {
    CieSpec spec;
    spec.z_augmentation = true;
    spec.code_align = 4;

    std::vector<uint8_t> body;
    uint32_t cie_offset = appendCie(body, spec);
    // FDE: [4-len=13][4-cie_offset][4-pcrel=0][4-range_len][1-aug_data_len=100]
    // aug_data_len = 100 but 0 aug-data bytes follow: the record header is
    // well-formed, so only the augmentation-length check rejects it.
    uint32_t fde_offset = static_cast<uint32_t>(body.size());
    put32(body, 13);                                  // length
    put32(body, fde_offset + 4 - cie_offset);         // cie_offset back to CIE
    put32(body, 0);                                   // range_start pcrel
    put32(body, 128);                                 // range_len
    put8(body, 100);                                  // aug_data_len = 100, 0 bytes follow

    std::vector<uint8_t> buf = buildEhFrameHdrImage(body, {fde_offset});
    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size(), DwarfParser::EhFrameHdrTag{},
                      base + buf.size());
    EXPECT_EQ(0, dwarf.count());
    free(dwarf.table());
}

// Boundary control for the test above: an aug-data length exactly equal to the
// bytes left in the record is well-formed and must be accepted by parseFde().
TEST(DwarfEhFrameHdr, ZAugmentedFdeAugDataFillingRecordProducesRows) {
    CieSpec spec;
    spec.z_augmentation = true;
    spec.code_align = 4;

    std::vector<uint8_t> body;
    uint32_t cie_offset = appendCie(body, spec);
    // FDE: [4-len=17][4-cie_offset][4-pcrel=0][4-range_len][1-aug_data_len=4][4-aug data]
    uint32_t fde_offset = static_cast<uint32_t>(body.size());
    put32(body, 17);                                  // length
    put32(body, fde_offset + 4 - cie_offset);         // cie_offset back to CIE
    put32(body, 0);                                   // range_start pcrel
    put32(body, 100);                                 // range_len
    put8(body, 4);                                    // aug_data_len = bytes left in record
    for (int i = 0; i < 4; i++) {
        put8(body, 0x41);
    }

    std::vector<uint8_t> buf = buildEhFrameHdrImage(body, {fde_offset});
    uint32_t range_start = hdrSizeFor(1) + fde_offset + 8;
    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size(), DwarfParser::EhFrameHdrTag{},
                      base + buf.size());
    ASSERT_EQ(2, dwarf.count());  // initial state + sentinel
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), range_start));
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), range_start + 100));
    free(dwarf.table());
}

// Real toolchains emit long runs of FDEs sharing one CIE, which parseFde()
// resolves through a memoized last-CIE slot. Every FDE in such a run must see
// that CIE's alignment factors, not a stale or default set.
TEST(DwarfEhFrameHdr, FdesSharingOneCieAllUseItsAlignment) {
    CieSpec spec;
    spec.code_align = 4;

    std::vector<uint8_t> body;
    uint32_t cie_offset = appendCie(body, spec);
    uint32_t fde1_offset = static_cast<uint32_t>(body.size());
    appendFdeWithAdvances(body, cie_offset, 100, 10, 1);
    uint32_t fde2_offset = static_cast<uint32_t>(body.size());
    appendFdeWithAdvances(body, cie_offset, 100, 10, 1);

    std::vector<uint8_t> buf = buildEhFrameHdrImage(body, {fde1_offset, fde2_offset});
    uint32_t range_start1 = hdrSizeFor(2) + fde1_offset + 8;
    uint32_t range_start2 = hdrSizeFor(2) + fde2_offset + 8;

    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size(), DwarfParser::EhFrameHdrTag{},
                      base + buf.size());
    const FrameDesc* table = dwarf.table();
    ASSERT_NE(table, nullptr);

    EXPECT_TRUE(hasLoc(table, dwarf.count(), range_start1 + 40));
    EXPECT_TRUE(hasLoc(table, dwarf.count(), range_start2 + 40))
        << "the second FDE sharing this CIE must still see code_align 4";
    EXPECT_FALSE(hasLoc(table, dwarf.count(), range_start2 + 10));
    free(dwarf.table());
}

// Returns the flags of the row covering `loc`, or 0xffffffff if no row does.
static uint32_t flagsAtLoc(const FrameDesc* table, int count, uint32_t loc) {
    for (int i = 0; i < count; i++) {
        if (table[i].loc == loc) return table[i].flags;
    }
    return 0xffffffffu;
}

// Builds a single-FDE image from `spec` and returns the flags on the row at
// the FDE's range_start.
static uint32_t parseSingleFdeFlags(const CieSpec& spec) {
    std::vector<uint8_t> body;
    uint32_t cie_offset = appendCie(body, spec);
    uint32_t fde_offset = static_cast<uint32_t>(body.size());
    if (spec.z_augmentation) {
        appendFdeWithAugData(body, cie_offset, 100, 10, {});
    } else {
        appendFdeWithAdvances(body, cie_offset, 100, 10, 1);
    }

    std::vector<uint8_t> buf = buildEhFrameHdrImage(body, {fde_offset});
    uint32_t range_start = hdrSizeFor(1) + fde_offset + 8;

    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size(), DwarfParser::EhFrameHdrTag{},
                      base + buf.size());
    const FrameDesc* table = dwarf.table();
    uint32_t flags = table != nullptr ? flagsAtLoc(table, dwarf.count(), range_start)
                                      : 0xffffffffu;
    free(dwarf.table());
    return flags;
}

// A signal-frame CIE ('S' in the augmentation string) declares that its FDEs'
// return-address column holds the exact interrupted PC, not an address after a
// call. Every row it produces must carry FLAG_SIGNAL_FRAME so walkDwarf can
// suppress the return-address attribution adjustment for it.
TEST(DwarfEhFrameHdr, SignalFrameCieSetsRowFlag) {
    CieSpec spec;
    spec.extra_augmentation = "S";
    spec.code_align = 4;
    EXPECT_EQ(FrameDesc::FLAG_SIGNAL_FRAME, parseSingleFdeFlags(spec));
}

// 'S' is not required to be the first character: with a 'z' augmentation it
// necessarily follows it, so the whole string has to be scanned.
TEST(DwarfEhFrameHdr, SignalFrameFlagFoundAfterZAugmentation) {
    CieSpec spec;
    spec.z_augmentation = true;
    spec.extra_augmentation = "S";
    spec.code_align = 4;
    EXPECT_EQ(FrameDesc::FLAG_SIGNAL_FRAME, parseSingleFdeFlags(spec));
}

// An ordinary CIE must not set it, or every frame would skip the adjustment.
TEST(DwarfEhFrameHdr, OrdinaryCieLeavesSignalFrameFlagClear) {
    CieSpec spec;
    spec.code_align = 4;
    EXPECT_EQ(0u, parseSingleFdeFlags(spec));

    CieSpec z_spec;
    z_spec.z_augmentation = true;
    z_spec.code_align = 4;
    EXPECT_EQ(0u, parseSingleFdeFlags(z_spec));
}

// A character that merely contains an 'S' elsewhere in the alphabet must not
// trip the scan, and an augmentation this parser does not interpret ('R') must
// not either.
TEST(DwarfEhFrameHdr, UninterpretedAugmentationLeavesFlagClear) {
    CieSpec spec;
    spec.z_augmentation = true;
    spec.extra_augmentation = "R";
    spec.code_align = 4;
    EXPECT_EQ(0u, parseSingleFdeFlags(spec));
}

// ---------------------------------------------------------------------------
// The linear __eh_frame path (parseEhFrame) applies the same "no readable CIE,
// no rows" rule as the .eh_frame_hdr path above.
// ---------------------------------------------------------------------------

// An FDE that appears before any CIE has no alignment factors to be decoded
// against.
TEST(DwarfEhFrame, FdeBeforeAnyCieProducesNoRows) {
    std::vector<uint8_t> buf;
    appendFdeWithAdvances(buf, /*cie_start_offset=*/0, 100, 10, 5);
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_EQ(dwarf->count(), 0);
    free(dwarf->table());
    delete dwarf;
}

// Nor does one following a CIE that was rejected.
TEST(DwarfEhFrame, FdeAfterRejectedCieProducesNoRows) {
    std::vector<uint8_t> buf;
    uint32_t cie_offset = static_cast<uint32_t>(buf.size());
    appendCieWithCodeAlign(buf, 0);  // zero code alignment factor: malformed
    appendFdeWithAdvances(buf, cie_offset, 100, 10, 5);
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_EQ(dwarf->count(), 0);
    free(dwarf->table());
    delete dwarf;
}

// Control: the same shape with a well-formed CIE does produce rows, so the two
// tests above cannot pass for the wrong reason.
TEST(DwarfEhFrame, FdeAfterValidCieProducesRows) {
    std::vector<uint8_t> buf;
    uint32_t cie_offset = static_cast<uint32_t>(buf.size());
    appendCieWithCodeAlign(buf, 4);
    appendFdeWithAdvances(buf, cie_offset, 100, 10, 5);
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_GT(dwarf->count(), 0);
    free(dwarf->table());
    delete dwarf;
}

// A CIE between an FDE and the CIE it references must not supply the FDE's rules.
TEST(DwarfEhFrame, FdeUsesTheCieItReferences) {
    const uint8_t pc = DW_REG_PC;
    std::vector<uint8_t> buf;
    uint32_t referenced = appendCieWithRules(buf, {uint8_t(0x80 | pc), 3});
    appendCieWithRules(buf, {uint8_t(0x80 | pc), 2});
    appendFde(buf, referenced, 256);
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    ASSERT_GT(dwarf->count(), 0);
    EXPECT_EQ(-24, dwarf->table()[0].pc_off);
    free(dwarf->table());
    delete dwarf;
}

// An FDE whose CIE pointer leaves the section gets no rows, even when readable
// memory holding a valid CIE lies before the section.
TEST(DwarfEhFrame, FdeWithCiePointerBeforeTheSectionProducesNoRows) {
    std::vector<uint8_t> buf;
    appendCieWithRules(buf, {});
    size_t section = buf.size();
    appendFde(buf, 0, 256);
    appendTerminator(buf);
    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser whole("test", base, base, buf.size());
    EXPECT_GT(whole.count(), 0) << "control: the CIE itself is valid";
    free(whole.table());
    DwarfParser tail("test", base, base + section, buf.size() - section);
    EXPECT_EQ(0, tail.count());
    free(tail.table());
}

// ---------------------------------------------------------------------------
// Return-address column (pc_off) rules. INITIAL_PC_OFFSET is the CIE's
// assumed rule: DW_LINK_REGISTER on aarch64 (x30 not yet saved), [CFA-8] on
// x86_64. Each test is written against the constants, so it runs on both.
// ---------------------------------------------------------------------------

namespace {

constexpr uint8_t DW_CFA_advance_loc_4 = 0x40 | 4;
// DW_CFA_offset <reg>, 2 with data_align -8: a slot that differs from
// INITIAL_PC_OFFSET on every architecture.
constexpr uint8_t kSavedSlotFactor = 2;
constexpr int kSavedSlot = -8 * kSavedSlotFactor;
constexpr uint32_t kFdeRangeLen = 100;

// Parses one FDE whose call frame instructions are `insns`, against a CIE with
// code_align 1 and data_align -8, and keeps the rows for lookup.
class PcColumnFde {
  public:
    explicit PcColumnFde(const std::vector<uint8_t>& insns) {
        std::vector<uint8_t> body;
        uint32_t cie_offset = static_cast<uint32_t>(body.size());
        appendCieWithCodeAlign(body, 1);
        uint32_t fde_offset = static_cast<uint32_t>(body.size());
        uint32_t cie_id_field_offset = fde_offset + 4;
        put32(body, static_cast<uint32_t>(12 + insns.size()));  // cie_offset + range_start + range_len
        put32(body, cie_id_field_offset - cie_offset);
        put32(body, 0);  // range_start pcrel = 0
        put32(body, kFdeRangeLen);
        body.insert(body.end(), insns.begin(), insns.end());

        _image = buildEhFrameHdrImage(body, {fde_offset});
        _range_start = hdrSizeFor(1) + fde_offset + 8;
        const char* base = reinterpret_cast<const char*>(_image.data());
        DwarfParser dwarf("test", base, base, _image.size(), DwarfParser::EhFrameHdrTag{},
                          base + _image.size());
        _table = dwarf.table();
        _count = dwarf.count();
    }
    ~PcColumnFde() { free(_table); }
    PcColumnFde(const PcColumnFde&) = delete;
    PcColumnFde& operator=(const PcColumnFde&) = delete;

    // The row in effect `offset` bytes into the FDE (addRecord() merges identical
    // neighbours, so rows are never indexed). Keep offsets below kFdeRangeLen,
    // where the parser appends its own range-end row.
    const FrameDesc* rowAt(uint32_t offset) const {
        const FrameDesc* best = nullptr;
        for (int i = 0; i < _count; i++) {
            if (_table[i].loc <= _range_start + offset &&
                (best == nullptr || _table[i].loc >= best->loc)) {
                best = &_table[i];
            }
        }
        return best;
    }

  private:
    std::vector<uint8_t> _image;
    uint32_t _range_start = 0;
    FrameDesc* _table = nullptr;
    int _count = 0;
};

std::vector<uint8_t> savePcInSlot() {
    return {static_cast<uint8_t>(0x80 | DW_REG_PC), kSavedSlotFactor};  // DW_CFA_offset
}

}  // namespace

// A function that never saves the return-address register (an arm64 leaf)
// must keep the CIE rule in every row, not a stack slot at CFA+0.
TEST(DwarfPcColumn, RowsWithoutRaSaveCarryInitialPcOffset) {
    PcColumnFde fde({0x0e, 16,  // DW_CFA_def_cfa_offset 16
                     DW_CFA_advance_loc_4,
                     0x0e, 32,  // DW_CFA_def_cfa_offset 32
                     DW_CFA_advance_loc_4});
    for (uint32_t offset : {0u, 4u, 8u}) {
        const FrameDesc* row = fde.rowAt(offset);
        ASSERT_NE(nullptr, row) << "offset " << offset;
        EXPECT_EQ(INITIAL_PC_OFFSET, row->pc_off) << "offset " << offset;
    }
}

// DW_CFA_restore, DW_CFA_restore_extended and DW_CFA_same_value of the
// return-address column all put it back where the CIE had it (for x30: still
// in LR), so the epilogue rows after them must not keep the saved slot.
TEST(DwarfPcColumn, RestoreOfPcResetsToInitialPcOffset) {
    std::vector<uint8_t> insns = savePcInSlot();
    insns.push_back(DW_CFA_advance_loc_4);
    insns.push_back(static_cast<uint8_t>(0xc0 | DW_REG_PC));  // DW_CFA_restore
    insns.push_back(DW_CFA_advance_loc_4);
    PcColumnFde fde(insns);
    ASSERT_NE(nullptr, fde.rowAt(0));
    EXPECT_EQ(kSavedSlot, fde.rowAt(0)->pc_off);
    ASSERT_NE(nullptr, fde.rowAt(4));
    EXPECT_EQ(INITIAL_PC_OFFSET, fde.rowAt(4)->pc_off);
}

TEST(DwarfPcColumn, RestoreExtendedOfPcResetsToInitialPcOffset) {
    std::vector<uint8_t> insns = savePcInSlot();
    insns.insert(insns.end(), {DW_CFA_advance_loc_4,
                               0x06, static_cast<uint8_t>(DW_REG_PC),  // DW_CFA_restore_extended
                               DW_CFA_advance_loc_4});
    PcColumnFde fde(insns);
    ASSERT_NE(nullptr, fde.rowAt(4));
    EXPECT_EQ(kSavedSlot, fde.rowAt(0)->pc_off);
    EXPECT_EQ(INITIAL_PC_OFFSET, fde.rowAt(4)->pc_off);
}

TEST(DwarfPcColumn, SameValueOfPcResetsToInitialPcOffset) {
    std::vector<uint8_t> insns = savePcInSlot();
    insns.insert(insns.end(), {DW_CFA_advance_loc_4,
                               0x08, static_cast<uint8_t>(DW_REG_PC),  // DW_CFA_same_value
                               DW_CFA_advance_loc_4});
    PcColumnFde fde(insns);
    ASSERT_NE(nullptr, fde.rowAt(4));
    EXPECT_EQ(kSavedSlot, fde.rowAt(0)->pc_off);
    EXPECT_EQ(INITIAL_PC_OFFSET, fde.rowAt(4)->pc_off);
}

// DW_CFA_undefined marks an outermost frame, not a return address in LR or a
// saved slot, so its rows end the walk. Restoring an unrelated register must
// not revive the column: the case split reads its operand once.
TEST(DwarfPcColumn, UndefinedOfPcEndsTheWalkAndRestoreOfOtherRegisterKeepsIt) {
    const uint8_t other_reg = 19;
    static_assert(other_reg != DW_REG_PC && other_reg != DW_REG_FP, "must be a third register");
    std::vector<uint8_t> insns = savePcInSlot();
    insns.insert(insns.end(), {DW_CFA_advance_loc_4,
                               0x07, static_cast<uint8_t>(DW_REG_PC),  // DW_CFA_undefined
                               0x0e, 16,                               // force a new row
                               DW_CFA_advance_loc_4,
                               0x06, other_reg,                        // DW_CFA_restore_extended
                               0x08, other_reg,                        // DW_CFA_same_value
                               static_cast<uint8_t>(0xc0 | other_reg), // DW_CFA_restore
                               0x0e, 32,
                               DW_CFA_advance_loc_4});
    PcColumnFde fde(insns);
    ASSERT_NE(nullptr, fde.rowAt(0));
    EXPECT_EQ(kSavedSlot, fde.rowAt(0)->pc_off);
    for (uint32_t offset : {4u, 8u}) {
        ASSERT_NE(nullptr, fde.rowAt(offset)) << "offset " << offset;
        EXPECT_EQ(static_cast<u32>(DW_REG_INVALID), fde.rowAt(offset)->cfa & 0xff) << "offset " << offset;
    }
}

// DW_CFA_restore_state with nothing remembered yields the parser's initial
// remembered state, which must also carry the CIE rule.
TEST(DwarfPcColumn, RestoreStateWithoutRememberUsesInitialPcOffset) {
    std::vector<uint8_t> insns = savePcInSlot();
    insns.insert(insns.end(), {DW_CFA_advance_loc_4,
                               0x0b,  // DW_CFA_restore_state
                               DW_CFA_advance_loc_4});
    PcColumnFde fde(insns);
    ASSERT_NE(nullptr, fde.rowAt(4));
    EXPECT_EQ(kSavedSlot, fde.rowAt(0)->pc_off);
    EXPECT_EQ(INITIAL_PC_OFFSET, fde.rowAt(4)->pc_off);
}

TEST(DwarfPcColumn, RememberRestoreStateRoundTripsPcOffset) {
    std::vector<uint8_t> insns = savePcInSlot();
    insns.insert(insns.end(), {0x0a,  // DW_CFA_remember_state
                               DW_CFA_advance_loc_4,
                               static_cast<uint8_t>(0xc0 | DW_REG_PC),  // DW_CFA_restore
                               DW_CFA_advance_loc_4,
                               0x0b,  // DW_CFA_restore_state
                               DW_CFA_advance_loc_4});
    PcColumnFde fde(insns);
    ASSERT_NE(nullptr, fde.rowAt(8));
    EXPECT_EQ(kSavedSlot, fde.rowAt(0)->pc_off);
    EXPECT_EQ(INITIAL_PC_OFFSET, fde.rowAt(4)->pc_off);
    EXPECT_EQ(kSavedSlot, fde.rowAt(8)->pc_off);
}

// The frame-pointer column keeps its existing rule for all three ops.
TEST(DwarfPcColumn, RestoreExtendedSameValueAndUndefinedOfFpResetFp) {
    const uint8_t save_fp[] = {static_cast<uint8_t>(0x80 | DW_REG_FP), kSavedSlotFactor};
    std::vector<uint8_t> insns;
    for (uint8_t op : {static_cast<uint8_t>(0x06), static_cast<uint8_t>(0x08),
                       static_cast<uint8_t>(0x07)}) {
        insns.insert(insns.end(), std::begin(save_fp), std::end(save_fp));
        insns.push_back(DW_CFA_advance_loc_4);
        insns.push_back(op);
        insns.push_back(static_cast<uint8_t>(DW_REG_FP));
        insns.push_back(DW_CFA_advance_loc_4);
    }
    PcColumnFde fde(insns);
    for (uint32_t offset : {0u, 8u, 16u}) {
        ASSERT_NE(nullptr, fde.rowAt(offset + 4)) << "offset " << offset;
        EXPECT_EQ(kSavedSlot, fde.rowAt(offset)->fp_off) << "offset " << offset;
        EXPECT_EQ(DW_SAME_FP, fde.rowAt(offset + 4)->fp_off) << "offset " << offset;
    }
}

// DW_CFA_register moves the return address to a register the walker does not
// track, so those rows must stop the walk; restoring x30 makes them usable again.
TEST(DwarfPcColumn, RegisterOfPcStopsTheWalkUntilRestored) {
    PcColumnFde fde({0x09, static_cast<uint8_t>(DW_REG_PC), 9,  // DW_CFA_register PC, x9
                     DW_CFA_advance_loc_4,
                     static_cast<uint8_t>(0xc0 | DW_REG_PC),  // DW_CFA_restore
                     DW_CFA_advance_loc_4});
    ASSERT_NE(nullptr, fde.rowAt(0));
    EXPECT_EQ(static_cast<u32>(DW_REG_INVALID), fde.rowAt(0)->cfa & 0xff);
    ASSERT_NE(nullptr, fde.rowAt(4));
    EXPECT_EQ(static_cast<u32>(DW_REG_SP), fde.rowAt(4)->cfa & 0xff);
    EXPECT_EQ(INITIAL_PC_OFFSET, fde.rowAt(4)->pc_off);
}

// Moving another register leaves the column alone, and both operands are
// consumed: the following DW_CFA_def_cfa_offset still applies.
TEST(DwarfPcColumn, RegisterOfOtherRegisterKeepsThePcRule) {
    std::vector<uint8_t> insns = savePcInSlot();
    insns.insert(insns.end(), {DW_CFA_advance_loc_4,
                               0x09, 19, 9,  // DW_CFA_register x19, x9
                               0x0e, 32,     // DW_CFA_def_cfa_offset 32
                               DW_CFA_advance_loc_4});
    PcColumnFde fde(insns);
    ASSERT_NE(nullptr, fde.rowAt(4));
    EXPECT_EQ(kSavedSlot, fde.rowAt(4)->pc_off);
    EXPECT_EQ(static_cast<u32>(DW_REG_SP), fde.rowAt(4)->cfa & 0xff);
    EXPECT_EQ(32, static_cast<int>(fde.rowAt(4)->cfa) >> 8);
}

// A pc in the PLT range below the first row is served FrameDesc::empty_frame.
// PLT entries do not save x30, so that row must carry the CIE rule too.
TEST(DwarfPcColumn, PltRangeBelowFirstRowUsesInitialPcOffset) {
    static char text[0x200];
    CodeCache cc("dwarf_pc_column_plt", /*lib_index=*/-1, text, text + sizeof(text), text);
    cc.setTextBase(text);
    cc.setPlt(/*plt_offset=*/0, /*plt_size=*/0x40);
    FrameDesc* table = static_cast<FrameDesc*>(malloc(sizeof(FrameDesc)));
    ASSERT_NE(nullptr, table);
    *table = FrameDesc::default_frame;
    table->loc = 0x100;
    cc.setDwarfTable(table, 1);

    FrameDesc row = cc.findFrameDesc(text + 0x10);
    // empty_frame, not the default frame: CFA is SP-based.
    EXPECT_EQ(static_cast<u32>(DW_REG_SP), row.cfa & 0xff);
    EXPECT_EQ(INITIAL_PC_OFFSET, row.pc_off);
    EXPECT_EQ(DW_SAME_FP, row.fp_off) << "PLT stubs do not save FP";
}


// Boundary control for FdeAugDataOverrun: an aug-data length exactly equal to
// the bytes left in the record is well-formed and must be accepted by
// parseEhFrame().
TEST(DwarfEhFrame, FdeAugDataFillingRecordProducesRows) {
    std::vector<uint8_t> buf;
    appendCie(buf);  // 15 bytes; CIE advertises a "z" augmentation

    // FDE body: cie_offset(4) + range_start(4) + range_len(4) + aug_data_len(1) + aug data(4) = 17
    uint32_t cie_id_field_offset = static_cast<uint32_t>(buf.size()) + 4;
    put32(buf, 17);                       // length
    put32(buf, cie_id_field_offset - 0);  // cie_offset back to CIE at offset 0
    put32(buf, 0);                        // range_start pcrel
    put32(buf, 256);                      // range_len
    put8(buf, 4);                         // aug_data_len = bytes left in the record
    for (int i = 0; i < 4; i++) {
        put8(buf, 0x41);
    }
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    // range_start = offset of the pcrel field = 15+4+4 = 23; sentinel at 23+256 = 279.
    ASSERT_EQ(dwarf->count(), 2);
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), 23));
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), 279));
    free(dwarf->table());
    delete dwarf;
}

// ---------------------------------------------------------------------------
// Expression-length skips in parseInstructions(): every length is checked
// against the record end before the pointer moves.
// ---------------------------------------------------------------------------

// Appends a non-augmented FDE (no aug-data-length byte) whose CFI program is `instrs`.
static void appendFdeWithInstructions(std::vector<uint8_t>& buf, uint32_t cie_start_offset,
                                      uint32_t range_len, const std::vector<uint8_t>& instrs) {
    uint32_t cie_id_field_offset = static_cast<uint32_t>(buf.size()) + 4;
    put32(buf, 12 + static_cast<uint32_t>(instrs.size()));  // cie_offset + pcrel + range_len
    put32(buf, cie_id_field_offset - cie_start_offset);
    put32(buf, 0);  // range_start pcrel = 0
    put32(buf, range_len);
    buf.insert(buf.end(), instrs.begin(), instrs.end());
}

// The opcode (and register operand) of each CFA instruction whose block length
// is skipped. DW_CFA_val_expression names a register other than DW_REG_PC so it
// takes the skip rather than parseExpression().
static std::vector<std::vector<uint8_t>> expressionSkipPrefixes() {
    return {
        {0x0f},     // DW_CFA_def_cfa_expression
        {0x10, 3},  // DW_CFA_expression, register 3
        {0x16, 3},  // DW_CFA_val_expression, register 3
    };
}

static std::vector<uint8_t> concat(std::vector<uint8_t> a, const std::vector<uint8_t>& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

// [4-len=9 CIE, code_align 4] then the FDE: range_start = 13 + 8 = 21.
static constexpr uint32_t SKIP_TEST_RANGE_START = 21;
// advance_loc1(10) then def_cfa_offset(16): lands a row at range_start + 40.
static const std::vector<uint8_t> ADVANCE_THEN_STATE_CHANGE = {0x02, 10, 0x0e, 16};

// An FDE whose aug-data-length overruns its record must not stop the section
// parse: later records in the same section still produce rows, matching
// parseFde()'s per-FDE rejection on the .eh_frame_hdr path. Both FDEs reference
// the one "z" CIE, so the follow-up row also shows the scan recovered.
TEST(DwarfEhFrame, FdeAugDataOverrunKeepsParsingLaterRecords) {
    std::vector<uint8_t> buf;
    appendCie(buf);  // CIE at offset 0, 15 bytes; advertises a "z" augmentation

    // Malformed FDE at 15..31: aug_data_len = 100, no aug data follows.
    uint32_t bad_fde_offset = static_cast<uint32_t>(buf.size());
    put32(buf, 13);
    put32(buf, bad_fde_offset + 4);  // cie_offset back to the CIE at 0
    put32(buf, 0);
    put32(buf, 128);
    put8(buf, 100);

    // Well-formed FDE against the same CIE: the malformed record's rows are
    // dropped but this one's are not (fails on the previous whole-section stop).
    uint32_t good_fde_offset = static_cast<uint32_t>(buf.size());
    appendFdeWithAugData(buf, 0, 100, 10, {});
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    // The rejected FDE emits no rows at all -- not even the range-end sentinel:
    // only the good FDE's initial row, its advanced row and its sentinel remain.
    EXPECT_EQ(dwarf->count(), 3);
    EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), bad_fde_offset + 8))
        << "the rejected FDE must emit no rows";
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), good_fde_offset + 8 + 10 * 4));
    free(dwarf->table());
    delete dwarf;
}

// A rejected record that ends exactly at the section end (no terminator) leaves
// the cursor at the end of an exactly sized buffer; the record loop must stop
// there without testing a pointer past the section.
TEST(DwarfEhFrame, RejectedRecordEndingTheSectionStopsTheLoop) {
    std::vector<uint8_t> buf;
    appendCie(buf);  // "z" CIE at 0

    uint32_t bad_fde_offset = static_cast<uint32_t>(buf.size());
    put32(buf, 13);
    put32(buf, bad_fde_offset + 4);
    put32(buf, 0);
    put32(buf, 128);
    put8(buf, 100);  // aug_data_len overruns; the record is the last bytes of the section
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_EQ(dwarf->count(), 0);
    free(dwarf->table());
    delete dwarf;
}

// The same recovery for an augmentation length that never terminates: the
// accumulated bits would read as 0 and let the bytes after it decode as CFI.
TEST(DwarfEhFrame, FdeAugDataLengthLebCutOffKeepsParsingLaterRecords) {
    std::vector<uint8_t> buf;
    appendCie(buf);  // "z" CIE at 0

    // Malformed FDE: five continuation bytes where the aug-data-length LEB goes,
    // then an advance_loc1 that would decode if the length were taken as 0.
    uint32_t bad_fde_offset = static_cast<uint32_t>(buf.size());
    put32(buf, 12 + 5 + 2);
    put32(buf, bad_fde_offset + 4);
    put32(buf, 0);
    put32(buf, 128);
    for (int i = 0; i < 5; i++) put8(buf, 0x80);
    put8(buf, 0x02);  // DW_CFA_advance_loc1
    put8(buf, 10);

    uint32_t good_fde_offset = static_cast<uint32_t>(buf.size());
    appendFdeWithAugData(buf, 0, 100, 10, {});
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    // The rejected FDE emits no rows at all: only the good FDE's initial row,
    // its advanced row and its sentinel remain.
    EXPECT_EQ(dwarf->count(), 3);
    EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), bad_fde_offset + 8))
        << "the rejected FDE must emit no rows";
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), good_fde_offset + 8 + 10 * 4));
    free(dwarf->table());
    delete dwarf;
}

// A truncated FDE header (fewer than 8 bytes after the CIE pointer) must not
// stop the section parse either: the record boundary is known, so later
// records still produce rows. The CIE is non-"z" so the augmentation-length
// read cannot reject the record: only the header guard stands between the
// section-bounded range reads and rows built from the next record's bytes.
TEST(DwarfEhFrame, TruncatedFdeHeaderKeepsParsingLaterRecords) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);  // non-z CIE at 0, 13 bytes

    // Malformed FDE at 13..22: the length claims a body with only 2 bytes after
    // the CIE pointer, so range_start and range_len cannot fit.
    uint32_t bad_fde_offset = static_cast<uint32_t>(buf.size());
    put32(buf, 6);
    put32(buf, bad_fde_offset + 4);  // cie_offset back to the CIE at 0
    put8(buf, 0x41);
    put8(buf, 0x42);

    // Well-formed FDE against the same CIE: rows at its range_start and the
    // advance, plus the sentinel, and nothing from the rejected record.
    uint32_t good_fde_offset = static_cast<uint32_t>(buf.size());
    appendFdeWithInstructions(buf, 0, 100, ADVANCE_THEN_STATE_CHANGE);
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_EQ(dwarf->count(), 3) << "the rejected FDE must emit no rows";
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), good_fde_offset + 8));
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), good_fde_offset + 8 + 10 * 4));
    free(dwarf->table());
    delete dwarf;
}

// An FDE whose header fits the record exactly -- the 8 bytes after the CIE
// pointer are precisely range_start and range_len -- is accepted on the linear
// path: the header guard rejects only fewer bytes. Pairs with
// TruncatedFdeHeaderKeepsParsingLaterRecords on the rejected side.
TEST(DwarfEhFrame, FdeHeaderFittingTheRecordExactlyIsAccepted) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);  // non-z CIE, 13 bytes
    uint32_t fde_offset = static_cast<uint32_t>(buf.size());
    put32(buf, 12);  // cie_offset(4) + range_start(4) + range_len(4); nothing after
    put32(buf, fde_offset + 4);
    put32(buf, 0);
    put32(buf, 100);
    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size());
    // The empty program emits its initial row and the range-end sentinel.
    ASSERT_EQ(dwarf.count(), 2);
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), fde_offset + 8));
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), fde_offset + 8 + 100));
    free(dwarf.table());
}

// The same exact fit on the .eh_frame_hdr path; the buffer outlives the parser.
TEST(DwarfEhFrameHdr, FdeHeaderFittingTheRecordExactlyIsAccepted) {
    std::vector<uint8_t> body;
    appendCieWithCodeAlign(body, 4);  // non-z CIE, 13 bytes
    uint32_t fde_offset = static_cast<uint32_t>(body.size());
    put32(body, 12);
    put32(body, fde_offset + 4);
    put32(body, 0);
    put32(body, 100);
    std::vector<uint8_t> buf = buildEhFrameHdrImage(body, {fde_offset});
    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size(), DwarfParser::EhFrameHdrTag{},
                      base + buf.size());
    uint32_t range_start = hdrSizeFor(1) + fde_offset + 8;
    ASSERT_EQ(dwarf.count(), 2);
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), range_start));
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), range_start + 100));
    free(dwarf.table());
}

// A record too short to hold the CIE id is skipped without reading the id,
// which would consume bytes of the next record. The scan resumes at the
// record boundary: the following FDE still decodes against the CIE it names.
TEST(DwarfEhFrame, ShortRecordKeepsLaterRecordsParsable) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);  // non-z CIE at 0, 13 bytes

    // Short record at 13..19: length 3, body 0 0 0; the id read would end on the
    // next record's first length byte (0x00).
    put32(buf, 3);
    put8(buf, 0);
    put8(buf, 0);
    put8(buf, 0);

    // FDE of length 256: the instructions, then no-ops to pad it out.
    uint32_t good_fde_offset = static_cast<uint32_t>(buf.size());
    std::vector<uint8_t> instrs = ADVANCE_THEN_STATE_CHANGE;
    instrs.resize(256 - 12, 0x00);
    appendFdeWithInstructions(buf, 0, 100, instrs);
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), good_fde_offset + 8 + 10 * 4))
        << "the FDE after a short record must still resolve the CIE it names";
    free(dwarf->table());
    delete dwarf;
}

// An FDE whose CIE pointer does not name a CIE must be skipped: the reference
// is resolved on its own terms, and offset 1 is not a CIE. The record is
// skipped whole; a well-referencing FDE after it still parses.
TEST(DwarfEhFrame, FdeWithDanglingCieReferenceIsSkipped) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);  // non-z CIE at 0, 13 bytes

    // FDE whose cie_offset points one byte past the CIE start: no CIE there.
    uint32_t bad_fde_offset = static_cast<uint32_t>(buf.size());
    put32(buf, 12);
    put32(buf, bad_fde_offset + 3);  // references offset 1, not the CIE at 0
    put32(buf, 0);
    put32(buf, 100);

    uint32_t good_fde_offset = static_cast<uint32_t>(buf.size());
    appendFdeWithInstructions(buf, 0, 100, ADVANCE_THEN_STATE_CHANGE);
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_EQ(dwarf->count(), 3) << "the misreferencing FDE must emit no rows";
    EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), bad_fde_offset + 8));
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), good_fde_offset + 8));
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), good_fde_offset + 8 + 10 * 4));
    free(dwarf->table());
    delete dwarf;
}

// Each FDE resolves the CIE its backward reference names, so a section with
// two CIEs and one FDE per CIE decodes both with their own factors: the FDE
// referencing the earlier CIE is not dropped, and neither inherits the other
// CIE's factors.
TEST(DwarfEhFrame, FdesReferencingDifferentCiesUseTheirOwnFactors) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 1);  // CIE A at 0, 13 bytes, code_align 1
    uint32_t cie_b_offset = static_cast<uint32_t>(buf.size());
    appendCieWithCodeAlign(buf, 4);  // CIE B, code_align 4

    uint32_t fde_a_offset = static_cast<uint32_t>(buf.size());
    appendFdeWithInstructions(buf, 0, 100, ADVANCE_THEN_STATE_CHANGE);
    uint32_t fde_b_offset = static_cast<uint32_t>(buf.size());
    appendFdeWithInstructions(buf, cie_b_offset, 100, ADVANCE_THEN_STATE_CHANGE);
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_EQ(dwarf->count(), 6);
    // FDE A resolves CIE A (code_align 1): the advance moves 10 * 1.
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), fde_a_offset + 8 + 10));
    EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), fde_a_offset + 8 + 10 * 4));
    // FDE B resolves CIE B (code_align 4): the advance moves 10 * 4.
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), fde_b_offset + 8 + 10 * 4));
    EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), fde_b_offset + 8 + 10));
    free(dwarf->table());
    delete dwarf;
}

// An FDE whose CIE pointer names bytes inside another record must not be
// decoded even when those bytes would parse as a CIE: only CIE record starts
// seen by the scan are valid reference targets.
TEST(DwarfEhFrame, FdeReferencingMidRecordFakeCieIsSkipped) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);  // non-z CIE at 0, 13 bytes

    // Carrier FDE: valid reference to the CIE at 0; a DW_CFA_nop ends its
    // program, so the byte-for-byte valid CIE record embedded after it is
    // never decoded as CFI and no scan step begins there.
    const uint8_t fake_cie[] = {9, 0, 0, 0, 0, 0, 0, 0, 1, 0, 4, 0x78, 30};
    uint32_t carrier_offset = static_cast<uint32_t>(buf.size());
    put32(buf, 12 + 1 + sizeof(fake_cie));  // cie_offset + range + nop + payload
    put32(buf, carrier_offset + 4);
    put32(buf, 0);
    put32(buf, 100);
    put8(buf, 0x00);  // DW_CFA_nop: the rest of the record is skipped
    buf.insert(buf.end(), std::begin(fake_cie), std::end(fake_cie));
    const uint32_t fake_cie_offset = carrier_offset + 17;

    // FDE referencing the embedded fake CIE: skipped, its rows must not appear.
    uint32_t bad_fde_offset = static_cast<uint32_t>(buf.size());
    put32(buf, 12);
    put32(buf, bad_fde_offset + 4 - fake_cie_offset);
    put32(buf, 0);
    put32(buf, 100);

    uint32_t good_fde_offset = static_cast<uint32_t>(buf.size());
    appendFdeWithInstructions(buf, 0, 100, ADVANCE_THEN_STATE_CHANGE);
    appendTerminator(buf);
    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size());
    EXPECT_EQ(dwarf.count(), 5);  // carrier 2 + good 3; the mid-record reference emits none
    EXPECT_FALSE(hasLoc(dwarf.table(), dwarf.count(), bad_fde_offset + 8));
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), carrier_offset + 8));
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), good_fde_offset + 8 + 40));
    free(dwarf.table());
}

// The CIE-start tracking window is bounded: a CIE record beyond it is counted
// in untrackedCieStarts() and FDEs referencing it are skipped, while FDEs
// referencing CIEs inside the window still parse. The counter also pins the
// window bound: an off-by-one write past the array leaves the counter at zero.
TEST(DwarfEhFrame, CieStartsBeyondTheTrackingWindowAreCounted) {
    std::vector<uint8_t> buf;
    for (int i = 0; i < 257; i++) {
        appendCieWithCodeAlign(buf, 4);  // 13 bytes each; CIE N starts at N * 13
    }

    // FDE referencing the 257th CIE: outside the window, skipped.
    uint32_t bad_fde_offset = static_cast<uint32_t>(buf.size());
    put32(buf, 12);
    put32(buf, bad_fde_offset + 4 - 256 * 13);
    put32(buf, 0);
    put32(buf, 100);

    // FDE referencing the first CIE: inside the window, parses.
    uint32_t good_fde_offset = static_cast<uint32_t>(buf.size());
    appendFdeWithInstructions(buf, 0, 100, ADVANCE_THEN_STATE_CHANGE);
    appendTerminator(buf);
    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size());
    EXPECT_EQ(dwarf.untrackedCieStarts(), 1);
    EXPECT_EQ(dwarf.count(), 3);  // the good FDE's rows only
    EXPECT_FALSE(hasLoc(dwarf.table(), dwarf.count(), bad_fde_offset + 8));
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), good_fde_offset + 8));
    EXPECT_TRUE(hasLoc(dwarf.table(), dwarf.count(), good_fde_offset + 8 + 40));
    free(dwarf.table());
}

// A block length within the record is skipped exactly: the 0x41 block bytes
// would decode as DW_CFA_advance_loc(1) and shift the advanced row.
TEST(DwarfEhFrame, ExpressionBlockWithinRecordIsSkippedExactly) {
    for (const std::vector<uint8_t>& prefix : expressionSkipPrefixes()) {
        SCOPED_TRACE(testing::Message() << "opcode " << static_cast<int>(prefix[0]));
        std::vector<uint8_t> buf;
        appendCieWithCodeAlign(buf, 4);
        appendFdeWithInstructions(
            buf, 0, 100,
            concat(concat(prefix, {4, 0x41, 0x41, 0x41, 0x41}), ADVANCE_THEN_STATE_CHANGE));
        appendTerminator(buf);
        DwarfParser* dwarf = parseBuf(buf);
        EXPECT_EQ(dwarf->count(), 3);  // initial state + post-advance state + sentinel
        EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40));
        free(dwarf->table());
        delete dwarf;
    }
}

// A block length overrunning the record is a framing failure: the FDE's rows
// are discarded and the instructions after it are not decoded; the next FDE is
// parsed normally.
TEST(DwarfEhFrame, ExpressionBlockOverrunningRecordStopsAtRecordEnd) {
    for (const std::vector<uint8_t>& prefix : expressionSkipPrefixes()) {
        SCOPED_TRACE(testing::Message() << "opcode " << static_cast<int>(prefix[0]));
        std::vector<uint8_t> buf;
        appendCieWithCodeAlign(buf, 4);
        // Block length 100, but only the 4 instruction bytes follow in the record.
        appendFdeWithInstructions(buf, 0, 100, concat(concat(prefix, {100}), ADVANCE_THEN_STATE_CHANGE));
        uint32_t fde2_offset = static_cast<uint32_t>(buf.size());
        appendFdeWithAdvances(buf, 0, 100, 10, 5);
        appendTerminator(buf);
        DwarfParser* dwarf = parseBuf(buf);
        EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START))
            << "an FDE with an overrunning block must publish no rows";
        EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
            << "instructions past an overrunning block must not be decoded";
        EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), fde2_offset + 8 + 40))
            << "the FDE after the overrunning one must still be parsed";
        free(dwarf->table());
        delete dwarf;
    }
}

// Returns the cfa register of the row at `loc`, or DW_REG_INVALID if no row is there.
static uint32_t cfaRegAtLoc(const FrameDesc* table, int count, uint32_t loc) {
    for (int i = 0; i < count; i++) {
        if (table[i].loc == loc) return table[i].cfa & 0xff;
    }
    return DW_REG_INVALID;
}

// A block-length LEB whose continuation bit is set on the record's last byte is
// unterminated within the record: the next record's first byte (0x12) must not
// terminate it. A cut-off length is a framing failure: the FDE publishes no
// rows, so neither the PLT rule nor any other rule can be selected from it.
TEST(DwarfEhFrame, ExpressionLengthLebStopsAtRecordEnd) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);
    appendFdeWithInstructions(buf, 0, 100, {0x0f, 0x80 | 11});  // DW_CFA_def_cfa_expression
    uint32_t fde2_offset = static_cast<uint32_t>(buf.size());
    appendFdeWithAdvances(buf, 0, 100, 10, 5);  // starts with its length byte, 18 = 0x12
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START))
        << "an unterminated length is not the PLT length 11, and the cut-off record publishes no rows";
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), fde2_offset + 8 + 40));
    free(dwarf->table());
    delete dwarf;
}

// Parses a single-FDE section whose CFI program is `instrs` and returns the
// parser (caller frees the table). The constructor decodes the whole section,
// so `buf` is not needed after it returns.
static DwarfParser* parseProgram(const std::vector<uint8_t>& instrs) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);
    appendFdeWithInstructions(buf, 0, 100, instrs);
    appendTerminator(buf);
    return parseBuf(buf);
}

// Length encodings that are not a length: each decodes to 11 (the PLT length)
// under an accumulate-and-continue reader.
//  - no terminator within the five bytes a 32-bit LEB may take;
//  - a fifth byte carrying bits above bit 31.
static const std::vector<std::vector<uint8_t>>& cutOffLengthEncodings() {
    static const std::vector<std::vector<uint8_t>> encodings = {
        {0x80 | 11, 0x80, 0x80, 0x80, 0x80},
        {0x80 | 11, 0x80, 0x80, 0x80, 0x10},
    };
    return encodings;
}

// The CFA expression binutils emits for x86-64 PLT stubs (bfd/elf64-x86-64.c):
// the only payload that may select the PLT rule.
static const std::vector<uint8_t> PLT_CFA_PAYLOAD = {
    0x77, 0x08,  // DW_OP_breg7 (rsp) +8
    0x80, 0x00,  // DW_OP_breg16 (rip) +0
    0x3f, 0x1a,  // DW_OP_lit15; DW_OP_and
    0x3b, 0x2a,  // DW_OP_lit11; DW_OP_ge
    0x33, 0x24,  // DW_OP_lit3; DW_OP_shl
    0x22,        // DW_OP_plus
};

// DW_CFA_def_cfa_expression carrying the recognized 11-byte PLT expression
// selects the PLT rule (the control for the rejections below).
TEST(DwarfEhFrame, DefCfaExpressionOfPltLengthSelectsPltRule) {
    DwarfParser* dwarf = parseProgram(
        concat(concat({0x0f, 11}, PLT_CFA_PAYLOAD), ADVANCE_THEN_STATE_CHANGE));
    ASSERT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START));
    EXPECT_EQ(cfaRegAtLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START),
              static_cast<uint32_t>(DW_REG_PLT));
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40));
    free(dwarf->table());
    delete dwarf;
}

// A payload of the PLT length that does not match the recognized expression
// must take the unknown-CFA fallback, not the PLT rule.
TEST(DwarfEhFrame, DefCfaExpressionWithForeignPayloadOfPltLengthSelectsNoRule) {
    DwarfParser* dwarf = parseProgram(
        concat(concat({0x0f, 11}, std::vector<uint8_t>(11, 0x41)), ADVANCE_THEN_STATE_CHANGE));
    ASSERT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START));
    EXPECT_EQ(cfaRegAtLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START),
              static_cast<uint32_t>(DW_REG_INVALID))
        << "filler bytes of the PLT length must not select the PLT rule";
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
        << "decoding must resume after the matched-length payload";
    free(dwarf->table());
    delete dwarf;
}

// The PLT length selects the PLT rule only when the whole payload is inside the
// record: a payload cut off by the record end is a framing failure, and the FDE
// publishes no rows at all.
TEST(DwarfEhFrame, DefCfaExpressionPayloadOverrunningRecordSelectsNoRule) {
    DwarfParser* dwarf = parseProgram(concat({0x0f, 11}, std::vector<uint8_t>(5, 0x41)));
    EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START));
    free(dwarf->table());
    delete dwarf;
}

// A length that is not a valid 32-bit LEB is a framing failure: no rows for the
// FDE, even with a PLT-sized payload behind it.
TEST(DwarfEhFrame, DefCfaExpressionWithCutOffLengthSelectsNoRule) {
    for (const std::vector<uint8_t>& len : cutOffLengthEncodings()) {
        SCOPED_TRACE(testing::Message() << "length encoding of " << len.size() << " bytes, last "
                                        << static_cast<int>(len.back()));
        DwarfParser* dwarf = parseProgram(
            concat(concat(concat({0x0f}, len), std::vector<uint8_t>(11, 0x41)),
                   ADVANCE_THEN_STATE_CHANGE));
        EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START));
        EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
            << "the record ends at the unreadable length";
        free(dwarf->table());
        delete dwarf;
    }
}

// The skipped-block instructions end the record at an invalid length too: the
// bytes after it are not decoded as CFI.
TEST(DwarfEhFrame, ExpressionBlockWithCutOffLengthStopsAtRecordEnd) {
    for (const std::vector<uint8_t>& prefix : expressionSkipPrefixes()) {
        for (const std::vector<uint8_t>& len : cutOffLengthEncodings()) {
            SCOPED_TRACE(testing::Message() << "opcode " << static_cast<int>(prefix[0]));
            DwarfParser* dwarf = parseProgram(
                concat(concat(concat(prefix, len), std::vector<uint8_t>(11, 0x41)),
                       ADVANCE_THEN_STATE_CHANGE));
            EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START))
                << "the cut-off length discards the FDE's rows";
            EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
                << "the record ends at the unreadable length";
            free(dwarf->table());
            delete dwarf;
        }
    }
}

// Returns the exact row at loc, not a fallback from another PC range.
static const FrameDesc* exactRowAt(const FrameDesc* table, int count, uint32_t loc) {
    for (int i = 0; i < count; i++) {
        if (table[i].loc == loc) return &table[i];
    }
    return nullptr;
}

static void expectPcValExpressionRow(DwarfParser& dwarf, bool supportedOffset) {
    const FrameDesc* row = exactRowAt(dwarf.table(), dwarf.count(), SKIP_TEST_RANGE_START);
    ASSERT_NE(nullptr, row);
    if (supportedOffset && DW_PC_EXPRESSION_SUPPORTED) {
        EXPECT_EQ(DW_PC_OFFSET | (4 << 1), row->fp_off);
        EXPECT_NE(static_cast<u32>(DW_REG_INVALID), row->cfa & 0xff);
    } else {
        EXPECT_EQ(static_cast<u32>(DW_REG_INVALID), row->cfa & 0xff);
        EXPECT_FALSE(row->fp_off & DW_PC_OFFSET);
    }
}

static const uint8_t OP_BREG_PC = static_cast<uint8_t>(0x70 + DW_REG_PC);

// An in-record expression length bounds the expression exactly: decoding
// resumes at the instruction after it.
TEST(DwarfEhFrame, PcValExpressionWithinRecordIsDecodedExactly) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);
    appendFdeWithInstructions(
        buf, 0, 100,
        concat({0x16, static_cast<uint8_t>(DW_REG_PC), 2, OP_BREG_PC, 4}, ADVANCE_THEN_STATE_CHANGE));
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    expectPcValExpressionRow(*dwarf, true);
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
        << "the instructions after the expression must be decoded as CFI";
    free(dwarf->table());
    delete dwarf;
}

// A LEB operand is bounded by the expression end: DW_OP_breg_pc with no operand
// byte left must not consume the advance_loc1 opcode (0x02) that follows.
TEST(DwarfEhFrame, PcValExpressionLebOperandStopsAtExpressionEnd) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);
    appendFdeWithInstructions(
        buf, 0, 100,
        concat({0x16, static_cast<uint8_t>(DW_REG_PC), 1, OP_BREG_PC}, ADVANCE_THEN_STATE_CHANGE));
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    expectPcValExpressionRow(*dwarf, false);
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
        << "decoding must resume at the expression end";
    free(dwarf->table());
    delete dwarf;
}

// A fixed-width operand crossing the expression end drops the expression and
// resumes at its end; one that fits exactly is decoded.
TEST(DwarfEhFrame, PcValExpressionFixedOperandBoundedByExpressionEnd) {
    const uint8_t ops[] = {0x08, 0x0a, 0x0c};  // DW_OP_const1u, const2u, const4u
    const size_t widths[] = {1, 2, 4};
    for (int i = 0; i < 3; i++) {
        for (size_t present : {widths[i] - 1, widths[i]}) {
            SCOPED_TRACE(testing::Message() << "opcode " << static_cast<int>(ops[i])
                                            << ", operand bytes " << present);
            std::vector<uint8_t> expr = {OP_BREG_PC, 4, ops[i]};
            expr.insert(expr.end(), present, 0x41);
            std::vector<uint8_t> instrs = {0x16, static_cast<uint8_t>(DW_REG_PC),
                                           static_cast<uint8_t>(expr.size())};
            std::vector<uint8_t> buf;
            appendCieWithCodeAlign(buf, 4);
            appendFdeWithInstructions(buf, 0, 100,
                                      concat(concat(instrs, expr), ADVANCE_THEN_STATE_CHANGE));
            appendTerminator(buf);
            DwarfParser* dwarf = parseBuf(buf);
            expectPcValExpressionRow(*dwarf, present == widths[i]);
            EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
                << "decoding must resume at the expression end";
            free(dwarf->table());
            delete dwarf;
        }
    }
}

// An unknown opcode drops the expression and resumes at its end: the 0x41 after
// it would decode as DW_CFA_advance_loc(1) and shift the row at range_start + 40.
TEST(DwarfEhFrame, PcValExpressionUnknownOpcodeResumesAtExpressionEnd) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);
    appendFdeWithInstructions(
        buf, 0, 100,
        concat({0x16, static_cast<uint8_t>(DW_REG_PC), 4, OP_BREG_PC, 4, 0x00, 0x41},
               ADVANCE_THEN_STATE_CHANGE));
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    expectPcValExpressionRow(*dwarf, false);
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
        << "decoding must resume at the expression end";
    free(dwarf->table());
    delete dwarf;
}

// An expression length overrunning the record must be bounded by the record
// end, not the section end, and the framing failure discards the FDE's rows:
// the next record's bytes must not decode as expression ops for this FDE. The
// next record's length field is chosen so its first two bytes decode as
// DW_OP_breg_pc(4) under a section-end bound.
TEST(DwarfEhFrame, PcValExpressionOverrunningRecordStopsAtRecordEnd) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);
    // The expression length (0x20 = 32) overruns this FDE's remaining 0 bytes
    // and, unbounded, would reach 32 bytes past the record.
    appendFdeWithInstructions(buf, 0, 100, {0x16, static_cast<uint8_t>(DW_REG_PC), 0x20});
    // Next record's length field, little-endian. Its first two bytes are
    // OP_BREG_PC and 4: with a section-end bound on the expression window
    // they decode as DW_OP_breg_pc(4) for this FDE.
    put8(buf, OP_BREG_PC);
    put8(buf, 4);
    // Section ends here: no terminator, the trailing bytes end the buffer.
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START))
        << "the next record's bytes must not decode as expression ops for this FDE, "
           "and the cut-off record publishes no rows";
    free(dwarf->table());
    delete dwarf;
}

// A register LEB continuing past the record end must not let the trailing bytes
// decode as expression ops (DW_OP_breg_pc(-63) below). The record-bounded
// register read rejects it as a framing failure, so the FDE publishes no rows;
// parseExpression()'s own bound would refuse it too, so this case pins the pair.
TEST(DwarfEhFrame, PcValExpressionRegisterLebOverrunStopsAtRecordEnd) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);
    // FDE body: [4-len=14][4-cie_offset][4-pcrel=0][4-range_len=100]
    //            [0x16][register LEB first byte]
    // The register LEB's first byte is the record's last byte; an unbounded
    // read would take the first trailing byte as its continuation.
    uint32_t cie_id_field_offset = static_cast<uint32_t>(buf.size()) + 4;
    put32(buf, 14);
    put32(buf, cie_id_field_offset);
    put32(buf, 0);
    put32(buf, 100);
    put8(buf, 0x16);
    put8(buf, static_cast<uint8_t>((DW_REG_PC & 0x7f) | 0x80));
    // Trailing bytes, never parsed as a record (their u32 length overruns the
    // section): [0x00] would end an unbounded register LEB at DW_REG_PC; then
    // the expression length (2) and DW_OP_breg_pc(-63).
    put8(buf, 0x00);
    put8(buf, 0x02);
    put8(buf, OP_BREG_PC);
    put8(buf, 0x41);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START))
        << "bytes past the record end must not decode as expression ops for this FDE, "
           "and the cut-off record publishes no rows";
    free(dwarf->table());
    delete dwarf;
}

// The register read alone: an unterminated register LEB whose bytes all lie
// inside the record, followed by a well-formed in-record expression. Under a
// reader that returns the accumulated bits, the register decodes as DW_REG_PC,
// nothing else refuses, and the expression is evaluated and published.
TEST(DwarfEhFrame, PcValExpressionInvalidRegisterLebIsRejected) {
    for (uint8_t last : {0x80, 0x10}) {
        SCOPED_TRACE(last);
        DwarfParser* dwarf = parseProgram(
            {0x16, static_cast<uint8_t>((DW_REG_PC & 0x7f) | 0x80), 0x80, 0x80, 0x80, last,
             2, OP_BREG_PC, 4});
        EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START))
            << "an unterminated or out-of-range register LEB discards the FDE's rows";
        free(dwarf->table());
        delete dwarf;
    }
}

// An expression whose declared length reaches past the record is rejected as a
// whole: its in-record prefix (DW_OP_breg_pc(4)) is not evaluated, and the FDE
// publishes no rows.
TEST(DwarfEhFrame, PcValExpressionPayloadOverrunningRecordIsNotEvaluated) {
    DwarfParser* dwarf = parseProgram(
        {0x16, static_cast<uint8_t>(DW_REG_PC), 0x20, OP_BREG_PC, 4});
    EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START))
        << "a prefix of an incomplete expression must not publish a PC offset";
    free(dwarf->table());
    delete dwarf;
}

// A cut-off expression length is rejected, not read as the accumulated value:
// 0x82 0x80 0x80 0x80 0x80 would be 2, the length of the DW_OP_breg_pc(4) after it.
TEST(DwarfEhFrame, PcValExpressionCutOffLengthIsRejected) {
    for (const std::vector<uint8_t>& len : {std::vector<uint8_t>{0x82, 0x80, 0x80, 0x80, 0x80},
                                           std::vector<uint8_t>{0x82, 0x80, 0x80, 0x80, 0x10}}) {
        SCOPED_TRACE(testing::Message() << "last length byte " << static_cast<int>(len.back()));
        DwarfParser* dwarf = parseProgram(
            concat(concat({0x16, static_cast<uint8_t>(DW_REG_PC)}, len), {OP_BREG_PC, 4}));
        EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START));
        free(dwarf->table());
        delete dwarf;
    }
}

// A LEB operand without a terminator inside the expression is rejected, not
// used with its accumulated bits: DW_OP_breg_pc with 0x84 0x80 0x80 0x80 0x80
// would publish an offset of 4.
TEST(DwarfEhFrame, PcValExpressionCutOffOperandIsRejected) {
    DwarfParser* dwarf = parseProgram(
        concat({0x16, static_cast<uint8_t>(DW_REG_PC), 6, OP_BREG_PC, 0x84, 0x80, 0x80, 0x80, 0x80},
               ADVANCE_THEN_STATE_CHANGE));
    expectPcValExpressionRow(*dwarf, false);
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
        << "decoding must resume at the expression end";
    free(dwarf->table());
    delete dwarf;
}

// The exact zero expression is usable only when breg names LR, not PC.
TEST(DwarfEhFrame, PcValExpressionZeroOffsetCannotUnwindToItself) {
    DwarfParser* dwarf = parseProgram(
        concat({0x16, static_cast<uint8_t>(DW_REG_PC), 2, OP_BREG_PC, 0x00},
               ADVANCE_THEN_STATE_CHANGE));
    const FrameDesc* row = exactRowAt(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START);
    ASSERT_NE(nullptr, row);
    EXPECT_FALSE(row->fp_off & DW_PC_OFFSET);
    if (DW_PC_EXPRESSION_SUPPORTED) {
        EXPECT_EQ(static_cast<u32>(DW_REG_INVALID), row->cfa & 0xff);
    } else {
        EXPECT_NE(static_cast<u32>(DW_REG_INVALID), row->cfa & 0xff);
        EXPECT_EQ(DW_LINK_REGISTER, row->pc_off);
    }
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40));
    free(dwarf->table());
    delete dwarf;
}

// An empty payload cannot recover a caller, but decoding resumes after it.
TEST(DwarfEhFrame, PcValExpressionEmptyPayloadStopsUnwinding) {
    DwarfParser* dwarf = parseProgram(
        concat({0x16, static_cast<uint8_t>(DW_REG_PC), 0}, ADVANCE_THEN_STATE_CHANGE));
    expectPcValExpressionRow(*dwarf, false);
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
        << "decoding must resume at the expression end";
    free(dwarf->table());
    delete dwarf;
}

// A constant-only payload cannot locate the caller relative to the register.
TEST(DwarfEhFrame, PcValExpressionConstantOnlyPayloadStopsUnwinding) {
    DwarfParser* dwarf = parseProgram(
        concat({0x16, static_cast<uint8_t>(DW_REG_PC), 2, 0x08 /* DW_OP_const1u */, 7},
               ADVANCE_THEN_STATE_CHANGE));
    expectPcValExpressionRow(*dwarf, false);
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
        << "decoding must resume at the expression end";
    free(dwarf->table());
    delete dwarf;
}

// An in-range operand that does not fit the tagged fp_off representation (the
// tag occupies bit 0, so the offset must fit the signed 31 remaining bits) is
// rejected instead of being published as a different, apparently valid offset:
// INT_MAX packed and shifted back decodes to -1.
TEST(DwarfEhFrame, PcValExpressionOffsetBeyondTaggedRangeIsRejected) {
    DwarfParser* dwarf = parseProgram(
        concat({0x16, static_cast<uint8_t>(DW_REG_PC), 6, OP_BREG_PC,
                0xff, 0xff, 0xff, 0xff, 0x07},  // INT_MAX
               ADVANCE_THEN_STATE_CHANGE));
    expectPcValExpressionRow(*dwarf, false);
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
        << "decoding must resume at the expression end";
    free(dwarf->table());
    delete dwarf;
}

// An offset below -2^30 is rejected by the lower bound of the tagged-range
// check: at -2^30 - 1 the tagged encoding would decode to a different value.
TEST(DwarfEhFrame, PcValExpressionOffsetBelowTaggedRangeIsRejected) {
    DwarfParser* dwarf = parseProgram(
        concat({0x16, static_cast<uint8_t>(DW_REG_PC), 6, OP_BREG_PC,
                0xff, 0xff, 0xff, 0xff, 0x7b},  // -2^30 - 1
               ADVANCE_THEN_STATE_CHANGE));
    expectPcValExpressionRow(*dwarf, false);
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40))
        << "decoding must resume at the expression end";
    free(dwarf->table());
    delete dwarf;
}

// A narrow accumulator would wrap UINT32_MAX + 8 to a usable offset of 7.
TEST(DwarfEhFrame, PcValExpressionArithmeticOutOfRangeIsRejected) {
    if (!DW_PC_EXPRESSION_SUPPORTED) GTEST_SKIP() << "the offset is only usable on x64";
    DwarfParser* dwarf = parseProgram(
        concat({0x16, static_cast<uint8_t>(DW_REG_PC), 8, OP_BREG_PC, 8,
                0x0c, 0xff, 0xff, 0xff, 0xff,  // DW_OP_const4u UINT32_MAX
                0x22},                         // DW_OP_plus
               ADVANCE_THEN_STATE_CHANGE));
    expectPcValExpressionRow(*dwarf, false);
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40));
    free(dwarf->table());
    delete dwarf;
}

// ---------------------------------------------------------------------------
// Ordinary CFI operands are bounded by the record end like expression lengths:
// an operand cut off by the record end is a framing failure and the FDE
// publishes no rows. Both FDE readers share parseInstructions(), so the linear
// path shown here covers the indexed one too.
// ---------------------------------------------------------------------------

// Appends an FDE whose last byte is `opcode` (its operand would have to come
// from the bytes of the following record), then a well-formed FDE.
// Appends an FDE whose last bytes are `instrs` (their remaining operands would
// have to come from the bytes of the following record).
static void appendFdeEndingIn(std::vector<uint8_t>& buf, const std::vector<uint8_t>& instrs) {
    uint32_t cie_id_field_offset = static_cast<uint32_t>(buf.size()) + 4;
    // body = cie_offset(4) + pcrel(4) + range_len(4) + the instruction bytes
    put32(buf, static_cast<uint32_t>(12 + instrs.size()));
    put32(buf, cie_id_field_offset);  // CIE starts at offset 0
    put32(buf, 0);
    put32(buf, 100);
    buf.insert(buf.end(), instrs.begin(), instrs.end());
}

static void appendFdeEndingInOpcode(std::vector<uint8_t>& buf, uint8_t opcode) {
    appendFdeEndingIn(buf, {opcode});
}

// An operand cut off by the record end discards the FDE's staged rows, even
// though the advance_loc row for the initial state was already emitted: the
// next record's first byte (0x12) must not decode as the operand.
TEST(DwarfEhFrame, TruncatedCfiOperandDiscardsStagedRows) {
    for (uint8_t opcode :
         {0x02, 0x03, 0x04, 0x0e,  // advance_loc1/2/4, def_cfa_offset
          0x86,                    // DW_CFA_offset, FP register
          0x12, 0x13,              // def_cfa_sf, def_cfa_offset_sf
          0x14,                    // val_offset
          0x2e}) {                 // GNU_args_size
        SCOPED_TRACE(testing::Message() << "opcode " << static_cast<int>(opcode));
        std::vector<uint8_t> buf;
        appendCieWithCodeAlign(buf, 4);
        appendFdeEndingInOpcode(buf, opcode);
        uint32_t fde2_offset = static_cast<uint32_t>(buf.size());
        appendFdeWithAdvances(buf, 0, 100, 10, 5);
        appendTerminator(buf);
        DwarfParser* dwarf = parseBuf(buf);
        EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START))
            << "a record cut off inside an instruction must publish no rows";
        EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START + 40));
        EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), fde2_offset + 8 + 40))
            << "the FDE after the truncated one must still be parsed";
        free(dwarf->table());
        delete dwarf;
    }
}

TEST(DwarfEhFrame, TruncatedFdeDoesNotDetermineDefaultFrameLayout) {
    if (LINKED_FRAME_SIZE == LINKED_FRAME_CLANG_SIZE) {
        GTEST_SKIP() << "default frame layouts are indistinguishable on this architecture";
    }

    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);
    // The advance stages an FP-based row before def_cfa_offset runs out of bytes.
    appendFdeWithInstructions(buf, 0, 100,
                              {0x0c, DW_REG_FP, 2 * LINKED_FRAME_CLANG_SIZE, 0x41, 0x0e});
    const uint32_t valid_start = static_cast<uint32_t>(buf.size()) + 8;
    appendFdeWithInstructions(buf, 0, 100, {0x0c, DW_REG_FP, LINKED_FRAME_CLANG_SIZE});
    appendTerminator(buf);

    const char* base = reinterpret_cast<const char*>(buf.data());
    DwarfParser dwarf("test", base, base, buf.size());
    FrameDesc* table = dwarf.table();
    EXPECT_EQ(2, dwarf.count());
    EXPECT_FALSE(hasLoc(table, dwarf.count(), SKIP_TEST_RANGE_START));
    EXPECT_FALSE(hasLoc(table, dwarf.count(), SKIP_TEST_RANGE_START + 100));
    EXPECT_TRUE(hasLoc(table, dwarf.count(), valid_start));
    EXPECT_EQ(&FrameDesc::default_clang_frame, &dwarf.detectedDefaultFrame());
    free(table);
}

// A discarded record whose first row coalesced into the previous FDE's closing
// sentinel must not leak its rule into that row: addRecord() rewrites the row
// at the rollback watermark in place when the previous sentinel's location
// equals this record's range_start, so the discard restores its contents.
TEST(DwarfEhFrame, TruncatedRecordCoalescedIntoPreviousSentinelRestoresIt) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);
    // FDE1 at pcrel 21: rows at 21 and 61, closing sentinel at 21 + 100 = 121.
    appendFdeWithAdvances(buf, 0, 100, 10, 5);
    // FDE2: its range_start (pcrel field offset + 78) is exactly FDE1's
    // sentinel location, so FDE2's first staged row coalesces into (rewrites)
    // that sentinel row. The trailing truncated def_cfa_offset then discards
    // every row staged for FDE2.
    uint32_t fde2_pcrel_offset = static_cast<uint32_t>(buf.size()) + 8;
    uint32_t cie_id_field_offset = fde2_pcrel_offset - 4;
    put32(buf, 15);
    put32(buf, cie_id_field_offset);        // CIE starts at offset 0
    put32(buf, 121 - fde2_pcrel_offset);    // pcrel: range_start = 121
    put32(buf, 100);
    put8(buf, 0x02);                        // DW_CFA_advance_loc1
    put8(buf, 10);                          // stages a row at 121
    put8(buf, 0x0e);                        // DW_CFA_def_cfa_offset, operand cut off
    uint32_t fde3_offset = static_cast<uint32_t>(buf.size());
    appendFdeWithAdvances(buf, 0, 100, 10, 5);
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    // The sentinel FDE1 published at its range end (= FDE2's range_start) must
    // survive FDE2's discard with FDE1's own CFA, not FDE2's rule.
    ASSERT_TRUE(hasLoc(dwarf->table(), dwarf->count(), 121));
    for (int i = 0; i < dwarf->count(); i++) {
        if (dwarf->table()[i].loc == 121) {
            EXPECT_EQ(dwarf->table()[i].cfa & 0xff, static_cast<uint32_t>(DW_REG_FP))
                << "FDE1's sentinel row must keep FDE1's CFA after FDE2 is discarded";
        }
    }
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), fde3_offset + 8 + 40))
        << "the FDE after the truncated one must still be parsed";
    free(dwarf->table());
    delete dwarf;
}

// The register branches of offset_extended and offset_extended_sf read their
// value operand per register, and def_cfa_register has an operand of its own:
// each truncation point discards the FDE's rows like the single-opcode ones.
TEST(DwarfEhFrame, TruncatedRegisterBranchOperandDiscardsStagedRows) {
    const std::vector<std::vector<uint8_t>> cases = {
        {0x05, 6},                // offset_extended, FP register, value cut off
        {0x05, 16},               // offset_extended, PC register, value cut off
        {0x05, 3},                // offset_extended, other register, skipped value cut off
        {0x0d},                   // def_cfa_register, register operand cut off
        {0x11, 6},                // offset_extended_sf, FP register, value cut off
        {0x11, 16},               // offset_extended_sf, PC register, value cut off
        {0x11, 3},                // offset_extended_sf, other register, skipped value cut off
    };
    for (const std::vector<uint8_t>& instrs : cases) {
        SCOPED_TRACE(testing::Message() << "instrs " << static_cast<int>(instrs[0]) << ","
                                        << static_cast<int>(instrs[instrs.size() - 1]));
        std::vector<uint8_t> buf;
        appendCieWithCodeAlign(buf, 4);
        appendFdeEndingIn(buf, instrs);
        uint32_t fde2_offset = static_cast<uint32_t>(buf.size());
        appendFdeWithAdvances(buf, 0, 100, 10, 5);
        appendTerminator(buf);
        DwarfParser* dwarf = parseBuf(buf);
        EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START))
            << "a record cut off inside an instruction must publish no rows";
        EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), fde2_offset + 8 + 40))
            << "the FDE after the truncated one must still be parsed";
        free(dwarf->table());
        delete dwarf;
    }
}

// The register operand of DW_CFA_expression is bounded by the record like the
// val_expression register: an LEB continuing into the next record's bytes is a
// framing failure, not a register value.
TEST(DwarfEhFrame, TruncatedExpressionRegisterDiscardsRows) {
    std::vector<uint8_t> buf;
    appendCieWithCodeAlign(buf, 4);
    // FDE body: [4-len=14][4-cie_offset][4-pcrel=0][4-range_len=100]
    //            [0x10][register LEB first byte 0x83]
    // The register LEB's first byte is the record's last byte; the next
    // record's length byte (0x12) has no continuation bit and would terminate
    // an unbounded read at register 18.
    uint32_t cie_id_field_offset = static_cast<uint32_t>(buf.size()) + 4;
    put32(buf, 14);
    put32(buf, cie_id_field_offset);
    put32(buf, 0);
    put32(buf, 100);
    put8(buf, 0x10);                                 // DW_CFA_expression
    put8(buf, static_cast<uint8_t>((3 & 0x7f) | 0x80));  // register LEB, unterminated in-record
    uint32_t fde2_offset = static_cast<uint32_t>(buf.size());
    appendFdeWithAdvances(buf, 0, 100, 10, 5);
    appendTerminator(buf);
    DwarfParser* dwarf = parseBuf(buf);
    EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), SKIP_TEST_RANGE_START))
        << "a register LEB crossing the record end must not decode";
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), fde2_offset + 8 + 40))
        << "the FDE after the truncated one must still be parsed";
    free(dwarf->table());
    delete dwarf;
}

// ---------------------------------------------------------------------------
// Cut-off LEB fields in CIEs and FDE augmentation data: an alignment factor or
// augmentation-data length that never terminates is rejected on both paths,
// not read as its accumulated bits.
// ---------------------------------------------------------------------------

// A version-1 CIE without augmentation whose two alignment fields are the given
// raw LEB bytes. Returns the CIE's offset within buf.
static uint32_t appendCieWithLebs(std::vector<uint8_t>& buf, const std::vector<uint8_t>& code_align,
                                  const std::vector<uint8_t>& data_align) {
    uint32_t offset = static_cast<uint32_t>(buf.size());
    put32(buf, static_cast<uint32_t>(4 + 1 + 1 + code_align.size() + data_align.size() + 1));
    put32(buf, 0);   // cie_id
    put8(buf, 1);    // version
    put8(buf, 0);    // empty augmentation string
    buf.insert(buf.end(), code_align.begin(), code_align.end());
    buf.insert(buf.end(), data_align.begin(), data_align.end());
    put8(buf, static_cast<uint8_t>(DW_REG_PC));  // return address column
    return offset;
}

// Rows produced for one FDE after the CIE built from the given LEBs, through the
// linear (__eh_frame) path (hdr == false) or the .eh_frame_hdr path.
static bool fdeAfterCieLebsProducesRows(const std::vector<uint8_t>& code_align,
                                        const std::vector<uint8_t>& data_align, bool hdr) {
    std::vector<uint8_t> body;
    uint32_t cie_offset = appendCieWithLebs(body, code_align, data_align);
    uint32_t fde_offset = static_cast<uint32_t>(body.size());
    appendFdeWithInstructions(body, cie_offset, 100, ADVANCE_THEN_STATE_CHANGE);
    bool rows;
    if (hdr) {
        std::vector<uint8_t> buf = buildEhFrameHdrImage(body, {fde_offset});
        uint32_t range_start = hdrSizeFor(1) + fde_offset + 8;
        const char* base = reinterpret_cast<const char*>(buf.data());
        DwarfParser dwarf("test", base, base, buf.size(), DwarfParser::EhFrameHdrTag{},
                          base + buf.size());
        rows = dwarf.table() != nullptr && hasLoc(dwarf.table(), dwarf.count(), range_start);
        free(dwarf.table());
    } else {
        appendTerminator(body);
        DwarfParser* dwarf = parseBuf(body);
        rows = dwarf->table() != nullptr && hasLoc(dwarf->table(), dwarf->count(), fde_offset + 8);
        free(dwarf->table());
        delete dwarf;
    }
    return rows;
}

TEST(DwarfEhFrame, CieAlignmentLebsAreRejectedWhenCutOff) {
    for (bool hdr : {false, true}) {
        SCOPED_TRACE(hdr ? "eh_frame_hdr path" : "linear path");
        EXPECT_TRUE(fdeAfterCieLebsProducesRows({4}, {0x78}, hdr)) << "control: well-formed factors";
        // each of these reads as 4 / -8 under an accumulate-and-continue reader
        EXPECT_FALSE(fdeAfterCieLebsProducesRows({0x84, 0x80, 0x80, 0x80, 0x80}, {0x78}, hdr))
            << "unterminated code_alignment_factor";
        EXPECT_FALSE(fdeAfterCieLebsProducesRows({0x84, 0x80, 0x80, 0x80, 0x10}, {0x78}, hdr))
            << "code_alignment_factor wider than 32 bits";
        EXPECT_FALSE(fdeAfterCieLebsProducesRows({4}, {0xf8, 0xff, 0xff, 0xff, 0xff}, hdr))
            << "unterminated data_alignment_factor";
    }
}

// A z-augmented FDE whose augmentation-data length never terminates is skipped
// on both paths: read as its accumulated value (0) it would let the bytes after
// it decode as CFI.
TEST(DwarfEhFrame, FdeAugDataLengthLebIsRejectedWhenCutOff) {
    for (bool hdr : {false, true}) {
        SCOPED_TRACE(hdr ? "eh_frame_hdr path" : "linear path");
        std::vector<uint8_t> body;
        CieSpec spec;
        spec.z_augmentation = true;
        spec.code_align = 4;
        uint32_t cie_offset = appendCie(body, spec);
        uint32_t fde_offset = static_cast<uint32_t>(body.size());
        uint32_t cie_id_field_offset = fde_offset + 4;
        const std::vector<uint8_t> aug_len = {0x80, 0x80, 0x80, 0x80, 0x80};  // reads as 0
        put32(body, static_cast<uint32_t>(12 + aug_len.size() + ADVANCE_THEN_STATE_CHANGE.size()));
        put32(body, cie_id_field_offset - cie_offset);
        put32(body, 0);
        put32(body, 100);
        body.insert(body.end(), aug_len.begin(), aug_len.end());
        body.insert(body.end(), ADVANCE_THEN_STATE_CHANGE.begin(), ADVANCE_THEN_STATE_CHANGE.end());
        bool rows;
        if (hdr) {
            std::vector<uint8_t> buf = buildEhFrameHdrImage(body, {fde_offset});
            const char* base = reinterpret_cast<const char*>(buf.data());
            DwarfParser dwarf("test", base, base, buf.size(), DwarfParser::EhFrameHdrTag{},
                              base + buf.size());
            rows = dwarf.table() != nullptr &&
                   hasLoc(dwarf.table(), dwarf.count(), hdrSizeFor(1) + fde_offset + 8);
            free(dwarf.table());
        } else {
            appendTerminator(body);
            DwarfParser* dwarf = parseBuf(body);
            rows = dwarf->table() != nullptr && hasLoc(dwarf->table(), dwarf->count(), fde_offset + 8);
            free(dwarf->table());
            delete dwarf;
        }
        EXPECT_FALSE(rows);
    }
}

// A cut-off augmentation-data length in the linear __eh_frame scan is skipped
// with the cursor left at the record end: the scan must resume at the next
// record so later valid FDEs keep their rows instead of losing them to an
// abandoned section scan.
TEST(DwarfEhFrame, FdeAugDataLengthLebCutOffKeepsLaterRecords) {
    std::vector<uint8_t> body;
    CieSpec spec;
    spec.z_augmentation = true;
    spec.code_align = 4;
    uint32_t cie_offset = appendCie(body, spec);
    uint32_t fde_offset = static_cast<uint32_t>(body.size());
    uint32_t cie_id_field_offset = fde_offset + 4;
    const std::vector<uint8_t> aug_len = {0x80, 0x80, 0x80, 0x80, 0x80};  // never terminates
    put32(body, static_cast<uint32_t>(12 + aug_len.size() + ADVANCE_THEN_STATE_CHANGE.size()));
    put32(body, cie_id_field_offset - cie_offset);
    put32(body, 0);
    put32(body, 100);
    body.insert(body.end(), aug_len.begin(), aug_len.end());
    body.insert(body.end(), ADVANCE_THEN_STATE_CHANGE.begin(), ADVANCE_THEN_STATE_CHANGE.end());
    uint32_t fde2_offset = static_cast<uint32_t>(body.size());
    uint32_t fde2_cie_id_field_offset = fde2_offset + 4;
    // A valid z-augmented FDE: body = cie_offset(4) + range_start(4) +
    // range_len(4) + aug_len(1) + ADVANCE_THEN_STATE_CHANGE = 19.
    put32(body, 19);
    put32(body, fde2_cie_id_field_offset - cie_offset);
    put32(body, 0);  // range_start pcrel = 0
    put32(body, 100);
    put8(body, 0);   // augmentation data length = 0
    body.insert(body.end(), ADVANCE_THEN_STATE_CHANGE.begin(), ADVANCE_THEN_STATE_CHANGE.end());
    appendTerminator(body);
    DwarfParser* dwarf = parseBuf(body);
    EXPECT_FALSE(hasLoc(dwarf->table(), dwarf->count(), fde_offset + 8))
        << "the FDE with a cut-off augmentation length must publish no rows";
    EXPECT_TRUE(hasLoc(dwarf->table(), dwarf->count(), fde2_offset + 8 + 40))
        << "the FDE after the cut-off one must still be parsed";
    free(dwarf->table());
    delete dwarf;
}

#endif  // DWARF_SUPPORTED
