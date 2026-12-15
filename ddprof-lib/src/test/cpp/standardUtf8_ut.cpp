/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <array>
#include <cstddef>
#include <cstring>
#include <memory>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include "buffers.h"
#include "standardUtf8.h"

namespace {

const std::string FFFD = "\xEF\xBF\xBD";

std::string convert(const std::string &in, size_t cap = 64) {
    std::array<char, 64> out{};
    EXPECT_LE(cap, out.size());
    size_t length = toStandardUtf8(in.data(), in.size(), out.data(), cap);
    EXPECT_EQ(length, toStandardUtf8(in.data(), in.size(), nullptr, cap));  // measuring agrees
    EXPECT_LE(length, in.size());
    return std::string(out.data(), length);
}

TEST(ToStandardUtf8Test, StandardUtf8IsCopied) {
    EXPECT_EQ("", convert(""));
    EXPECT_EQ("http-exec-1 [w_2]", convert("http-exec-1 [w_2]"));
    EXPECT_EQ("\xC2\x80\xDF\xBF", convert("\xC2\x80\xDF\xBF"));                  // U+0080, U+07FF
    EXPECT_EQ("\xE0\xA0\x80\xEF\xBF\xBF", convert("\xE0\xA0\x80\xEF\xBF\xBF"));  // U+0800, U+FFFF
    EXPECT_EQ("a\xED\x9F\xBF", convert("a\xED\x9F\xBF"));  // U+D7FF: ED-led, not a surrogate
    EXPECT_EQ("\xF0\x9F\x98\x80", convert("\xF0\x9F\x98\x80"));  // U+1F600 in its 4-byte form
    EXPECT_EQ("\xF0\x90\x80\x80\xF4\x8F\xBF\xBF", convert("\xF0\x90\x80\x80\xF4\x8F\xBF\xBF"));
    EXPECT_EQ(std::string("a\0b", 3), convert(std::string("a\0b", 3)));
}

TEST(ToStandardUtf8Test, ModifiedUtf8IsConverted) {
    EXPECT_EQ(std::string("a\0b", 3), convert("a\xC0\x80" "b"));
    EXPECT_EQ("vt-\xF0\x9F\x98\x80", convert("vt-\xED\xA0\xBD\xED\xB8\x80"));  // U+1F600
    EXPECT_EQ("\xF4\x8F\xBF\xBF", convert("\xED\xAF\xBF\xED\xBF\xBF"));        // U+10FFFF
    EXPECT_EQ("\xF0\x90\x80\x80", convert("\xED\xA0\x80\xED\xB0\x80"));        // U+10000
    EXPECT_EQ(std::string("worker-\xF0\x9F\x98\x80-\xC3\xA9\xE4\xB8\xAD-a\0b", 21),
              convert("worker-\xED\xA0\xBD\xED\xB8\x80-\xC3\xA9\xE4\xB8\xAD-a\xC0\x80" "b"));
}

TEST(ToStandardUtf8Test, ConversionIsIdempotent) {
    const std::string once = convert("a\xC0\x80" "\xED\xA0\xBD\xED\xB8\x80\xED\xB8\x80\x80");
    EXPECT_EQ(once, convert(once));
}

TEST(ToStandardUtf8Test, LoneSurrogatesBecomeReplacementChar) {
    EXPECT_EQ(FFFD + "a", convert("\xED\xA0\xBD" "a"));               // high without low
    EXPECT_EQ(FFFD + "a", convert("\xED\xB8\x80" "a"));               // low without high
    EXPECT_EQ(FFFD + FFFD + "a", convert("\xED\xA0\xBD\xED\xA0\xBD" "a"));  // two highs
    EXPECT_EQ(FFFD + FFFD, convert("\xED\xB8\x80\xED\xB8\x80"));            // two lows
    // ED and a byte above BF after a high half: not a low half, so no pair.
    EXPECT_EQ(FFFD + "?" + std::string("\0", 1), convert("\xED\xA0\xBD\xED\xC0\x80"));
    // ED B0 then a non-continuation byte: a malformed low half.
    EXPECT_EQ(FFFD + "??a", convert("\xED\xA0\xBD\xED\xB0" "a"));
}

TEST(ToStandardUtf8Test, MalformedBytesBecomeQuestionMark) {
    EXPECT_EQ("?a", convert("\x80" "a"));               // stray continuation
    EXPECT_EQ("??", convert("\xC0\x81"));               // C0 not followed by 80
    EXPECT_EQ("??", convert("\xC1\x81"));               // overlong 2-byte
    EXPECT_EQ("???", convert("\xE0\x9F\xBF"));          // overlong 3-byte: below U+0800
    EXPECT_EQ("????", convert("\xF0\x8F\xBF\xBF"));     // overlong 4-byte: below U+10000
    EXPECT_EQ("????", convert("\xF4\x90\x80\x80"));     // above U+10FFFF
    EXPECT_EQ("?a", convert("\xF5" "a"));               // invalid lead
    EXPECT_EQ("??a", convert("\xE4\xB8" "a"));          // 3-byte lead, one continuation, then 'a'
}

TEST(ToStandardUtf8Test, SequenceCutByEndOfInputIsDropped) {
    EXPECT_EQ("native-\xC3\xA9", convert("native-\xC3\xA9\xE4\xB8"));  // 中 cut after 2 bytes
    EXPECT_EQ("a", convert("a\xE4"));
    EXPECT_EQ("a", convert("a\xC0"));
    EXPECT_EQ("a", convert("a\xF0\x9F\x98"));
    EXPECT_EQ("a", convert("a\xED\xA0\xBD"));          // high half at the end
    EXPECT_EQ("a", convert("a\xED\xA0\xBD\xED"));      // pair cut after 4 bytes
    EXPECT_EQ("a", convert("a\xED\xA0\xBD\xED\xB8"));  // pair cut after 5 bytes
    EXPECT_EQ("a", convert("a\xED\xA0\xBD\xED\xB0"));  // same, B0: the lowest low-half byte
    EXPECT_EQ("a", convert("a\xED\xA0\xBD\xED\xBF"));  // same, BF: the highest low-half byte
    EXPECT_EQ("a", convert("a\xED\xAF\xBF"));          // AF: the highest high-half byte
    // Cut by len, not by a NUL: the continuation byte after len is not copied.
    const std::array<char, 4> untouched{'#', '#', '#', '#'};
    std::array<char, 4> out = untouched;
    EXPECT_EQ(0u, toStandardUtf8("\xE4\xB8\xAD", 2, nullptr, 64));
    EXPECT_EQ(0u, toStandardUtf8("\xE4\xB8\xAD", 2, out.data(), 4));
    EXPECT_EQ(untouched, out);
    // Exactly len bytes on the heap, so the ASan build flags any read past len.
    std::unique_ptr<char[]> cut(new char[2]{'\xE4', '\xB8'});
    EXPECT_EQ(0u, toStandardUtf8(cut.get(), 2, out.data(), 4));
    EXPECT_EQ(untouched, out);
    // Not cut pairs: ED then a byte that cannot start a low half, and a low half at the end.
    EXPECT_EQ("a" + FFFD + "?A", convert("a\xED\xA0\xBD\xED" "A"));
    EXPECT_EQ("a" + FFFD + "?", convert("a\xED\xA0\xBD\xED\xC0"));  // C0 is above a low half
    EXPECT_EQ("a" + FFFD, convert("a\xED\xA0\xBD\xED\xAF"));  // AF: no low half; ED AF is cut
    EXPECT_EQ("a" + FFFD, convert("a\xED\xB8\x80"));
}

TEST(ToStandardUtf8Test, CapNeverSplitsACharacter) {
    EXPECT_EQ("abc", convert("abcd", 3));
    EXPECT_EQ("", convert("abcd", 0));
    EXPECT_EQ("a", convert("a\xC3\xA9", 2));
    EXPECT_EQ("a", convert("a\xED\xA0\xBD\xED\xB8\x80", 4));         // pair needs 4 bytes
    EXPECT_EQ("a\xF0\x9F\x98\x80", convert("a\xED\xA0\xBD\xED\xB8\x80", 5));
    EXPECT_EQ("a", convert("a" + FFFD, 3));
}

std::string readJfrString(const RecordingBuffer &buf) {
    const unsigned char *p = reinterpret_cast<const unsigned char *>(buf.data());
    EXPECT_EQ(3, p[0]);  // JFR string encoding 3: UTF-8 byte array
    u32 length = 0;
    int shift = 0;
    int i = 1;
    do {
        length |= static_cast<u32>(p[i] & 0x7F) << shift;
        shift += 7;
    } while (p[i++] & 0x80);
    EXPECT_EQ(static_cast<int>(i + length), buf.offset());
    return std::string(buf.data() + i, length);
}

TEST(PutUtf8Test, AsciiIsWrittenUnchanged) {
    auto buf = std::make_unique<RecordingBuffer>();
    buf->putUtf8("worker-1");
    EXPECT_EQ("worker-1", readJfrString(*buf));
}

TEST(PutUtf8Test, StrayContinuationByteLeavesAsciiPath) {
    auto buf = std::make_unique<RecordingBuffer>();
    buf->putUtf8("a\x80");
    EXPECT_EQ("a?", readJfrString(*buf));
}

TEST(PutUtf8Test, ModifiedUtf8IsWrittenAsStandard) {
    auto buf = std::make_unique<RecordingBuffer>();
    buf->putUtf8("a\xC0\x80" "b\xED\xA0\xBD\xED\xB8\x80");
    EXPECT_EQ(std::string("a\0b\xF0\x9F\x98\x80", 7), readJfrString(*buf));
}

TEST(PutUtf8Test, CapAtMaxStringLengthKeepsWholeCharacters) {
    std::string ascii(MAX_STRING_LENGTH + 10, 'a');
    auto buf = std::make_unique<RecordingBuffer>();
    buf->putUtf8(ascii.c_str());
    EXPECT_EQ(std::string(MAX_STRING_LENGTH, 'a'), readJfrString(*buf));

    // 8190 bytes of 'a' then a 2-byte é: the é crosses the 8191-byte cap and is dropped whole.
    std::string name = std::string(MAX_STRING_LENGTH - 1, 'a') + "\xC3\xA9";
    buf = std::make_unique<RecordingBuffer>();
    buf->putUtf8(name.c_str());
    EXPECT_EQ(std::string(MAX_STRING_LENGTH - 1, 'a'), readJfrString(*buf));
}

TEST(PutUtf8Test, AsciiProbeStopsAtCap) {
    // The string ends at a PROT_NONE page and len claims one more byte: a read past the cap faults.
    const size_t page = static_cast<size_t>(sysconf(_SC_PAGESIZE));
    const size_t span = (MAX_STRING_LENGTH + page - 1) / page * page;
    void *addr =
        mmap(nullptr, span + page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    ASSERT_NE(MAP_FAILED, addr);
    auto unmap = [&](char *p) { munmap(p, span + page); };
    std::unique_ptr<char, decltype(unmap)> map(static_cast<char *>(addr), unmap);
    ASSERT_EQ(0, mprotect(map.get() + span, page, PROT_NONE));
    char *v = map.get() + span - MAX_STRING_LENGTH;
    std::memset(v, 'a', MAX_STRING_LENGTH);
    auto buf = std::make_unique<RecordingBuffer>();
    buf->putUtf8(v, MAX_STRING_LENGTH + 1);
    EXPECT_EQ(std::string(MAX_STRING_LENGTH, 'a'), readJfrString(*buf));
}

// Writes name with putUtf8 and checks the length field bytes and the decoded payload.
static void expectLengthField(const std::string &name, const std::string &bytes, const std::string &out) {
    auto buf = std::make_unique<RecordingBuffer>();
    buf->putUtf8(name.c_str());
    EXPECT_EQ(bytes, std::string(buf->data() + 1, bytes.size()));
    EXPECT_EQ(out, readJfrString(*buf));
}

TEST(PutUtf8Test, LengthFieldIsPatchedAfterDecodingAsAMinimalVarint) {
    // 127 input bytes reserve one length byte; it is patched to the 126-byte output.
    expectLengthField(std::string(125, 'a') + "\xC0\x80", "\x7E", std::string(125, 'a') + '\0');
    // 128 input bytes reserve two length bytes; the 127-byte output is moved back to use one.
    expectLengthField(std::string(126, 'a') + "\xC0\x80", "\x7F", std::string(126, 'a') + '\0');
    std::string nuls;
    for (int i = 0; i < 64; i++) {
        nuls += "\xC0\x80";
    }
    expectLengthField(nuls, "\x40", std::string(64, '\0'));
    // A 128-byte output keeps both reserved bytes.
    expectLengthField(std::string(127, 'a') + "\xC0\x80", "\x80\x01", std::string(127, 'a') + '\0');
    // 128 input bytes that stay 128 bytes keep both reserved bytes.
    expectLengthField(std::string(126, 'a') + "\xC3\xA9", "\x80\x01", std::string(126, 'a') + "\xC3\xA9");
    // A low length byte whose bit 7 is clear (300 = 0x12C) still carries the continuation bit.
    expectLengthField(std::string(298, 'a') + "\xC3\xA9", "\xAC\x02", std::string(298, 'a') + "\xC3\xA9");
}

TEST(PutUtf8Test, DecodesPastTheCapWhenTheOutputShrinks) {
    // C0 80 decodes to one byte, so the input past the cap still fills the capped output.
    std::string name = std::string("\xC0\x80") + std::string(8200, 'a');
    auto buf = std::make_unique<RecordingBuffer>();
    buf->putUtf8(name.c_str(), name.size());
    EXPECT_EQ(std::string(1, '\0') + std::string(MAX_STRING_LENGTH - 1, 'a'), readJfrString(*buf));
}

TEST(PutUtf8Test, FieldThatFitsOnlyAfterTheMoveBackIsAccepted) {
    // 128 input bytes reserve two length bytes; the 129-byte field ends below limit() only once
    // the 127-byte output has moved back, also after a 127-byte ASCII prefix and a cut character.
    for (const std::string &name : {std::string("\xC0\x80") + std::string(126, 'a'),
                                   std::string(127, 'a') + "\xC3"}) {
        auto buf = std::make_unique<RecordingBuffer>();
        const int start = buf->limit() - 130;
        buf->skip(start);
        buf->putUtf8(name.c_str());
        EXPECT_EQ(buf->limit() - 1, buf->offset());
        EXPECT_EQ('\x7F', buf->data()[start + 1]);
    }
    // One byte later, it no longer fits.
    const std::string name = std::string("\xC0\x80") + std::string(126, 'a');
    EXPECT_DEATH(
        {
            auto full = std::make_unique<RecordingBuffer>();
            full->skip(full->limit() - 129);
            full->putUtf8(name.c_str());
        },
        "Assertion .*");
}

TEST(AsciiPrefixLengthTest, StopsAtTheFirstNonAsciiByteAtEveryPosition) {
    // Lengths and positions around the 16-byte steps, so both the word and the byte loop decide.
    for (uint32_t len = 0; len <= 40; len++) {
        std::string ascii(len, 'a');
        EXPECT_EQ(len, asciiPrefixLength(ascii.data(), len));
        for (uint32_t pos = 0; pos < len; pos++) {
            std::string s = ascii;
            s[pos] = '\x80';
            EXPECT_EQ(pos, asciiPrefixLength(s.data(), len)) << "len " << len << " pos " << pos;
        }
    }
}

TEST(PutUtf8Test, NullIsWrittenAsNullString) {
    auto buf = std::make_unique<RecordingBuffer>();
    buf->putUtf8(nullptr);
    EXPECT_EQ(1, buf->offset());
    EXPECT_EQ(0, buf->data()[0]);
}

} // namespace
