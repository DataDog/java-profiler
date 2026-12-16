/*
 * Copyright 2023, 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _BUFFERS_H
#define _BUFFERS_H

#include <cassert>
#include <string.h>
#include <new>
#include <unistd.h>

#include <arpa/inet.h>

#include "os.h"
#include "standardUtf8.h"

const int BUFFER_SIZE = 1024;
const int BUFFER_LIMIT = BUFFER_SIZE - 128;
// we use this space, which is larger than the longest string we will store,
// as a temporary defence against overflow. If we ever write into this space
// we may produce a corrupt recording, which is sad, but we can't overwrite
// offsets in the adjacent buffer, which has been a frequent cause of hard to
// diagnose crashes. Ultimately, the entire FlightRecorder implementation needs
// to be reworked for the sake of safety, but this small change derisks the
// legacy implementation at a runtime cost of 16 * 8KiB = 128KiB
const int RECORDING_BUFFER_OVERFLOW = 8192;
const int RECORDING_BUFFER_SIZE = 65536;
const int RECORDING_BUFFER_LIMIT = RECORDING_BUFFER_SIZE - 4096;
const int MAX_STRING_LENGTH = 8191;

typedef ssize_t (*FlushCallback)(char *data, int len);

class Buffer {
private:
  int _offset;
  static const int _limit = BUFFER_SIZE - sizeof(int);
protected:
  // this array is 'extended' by the RecordingBuffer
  // this will confuse sanitizers and most of the sane people but it seems to
  // work
  char _data[_limit];

public:
  Buffer() : _offset(0) { memset(_data, 0, _limit); }

  virtual int limit() const { return _limit; }

  bool flushIfNeeded(FlushCallback callback, int limit = BUFFER_LIMIT) {
    if (_offset > limit) {
      if (callback(_data, _offset) == _offset) {
        reset();
        return true;
      }
    }
    return false;
  }

  const char *data() const { return _data; }

  int offset() const { return _offset; }

  // ! This method returns the position *before* skipping !
  int skip(int delta) {
    assert(_offset + delta < limit());
    int here = _offset;
    _offset = here + delta;
    return here;
  }

  void reset() { _offset = 0; }

  __attribute__((no_sanitize("bounds")))
  void put(const char *v, u32 len) {
    assert(static_cast<int>(_offset + len) < limit());
    memcpy(_data + _offset, v, len);
    _offset += (int)len;
  }

  // RecordingBuffer extends _data[] beyond its declared size via struct layout;
  // suppress bounds sanitizer on all architectures to avoid false positives.
  __attribute__((no_sanitize("bounds")))
  void put8(char v) {
    assert(_offset < limit());
    _data[_offset++] = v;
  }

  __attribute__((no_sanitize("undefined")))
  __attribute__((no_sanitize("bounds")))
  void put16(short v) {
    assert(_offset + 2 < limit());
    *(short *)(_data + _offset) = htons(v);
    _offset += 2;
  }

  //    java-profiler/ddprof-lib/src/main/cpp/buffers.h:92:34: runtime error:
  //    store to misaligned address 0x7f3c446ec81e for type 'int', which
  //    requires 4 byte alignment 0x7f3c446ec81e: note: pointer points here
  __attribute__((no_sanitize("undefined")))
  __attribute__((no_sanitize("bounds")))
  void put32(int v) {
    assert(_offset + 4 < limit());
    *(int *)(_data + _offset) = htonl(v);
    _offset += 4;
  }

  // alignment issue to be looked at
  //    runtime error: store to misaligned address 0x766bb5a1e814 for type
  //    'u64', which requires 8 byte alignment
  //         0x766bb5a1e814: note: pointer points here
  __attribute__((no_sanitize("undefined")))
  __attribute__((no_sanitize("bounds")))
  void put64(u64 v) {
    assert(_offset + 8 < limit());
    *(u64 *)(_data + _offset) = OS::hton64(v);
    _offset += 8;
  }

  // the trickery of RecordingBuffer extending Buffer::_data array may trip off asan
  __attribute__((no_sanitize("bounds")))
  void putFloat(float v) {
    union {
      float f;
      int i;
    } u;

    u.f = v;
    put32(u.i);
  }

  __attribute__((no_sanitize("bounds")))
  void putVar32(u32 v) {
    assert(_offset + 5 < limit());
    while (v > 0x7f) {
      _data[_offset++] = (char)v | 0x80;
      v >>= 7;
    }
    _data[_offset++] = (char)v;
    assert(_offset < limit());
  }

  __attribute__((no_sanitize("bounds")))
  void putVar64(u64 v) {
    assert(_offset + 9 < limit());
    int iter = 0;
    while (v > 0x1fffff) {
      _data[_offset++] = (char)v | 0x80;
      v >>= 7;
      _data[_offset++] = (char)v | 0x80;
      v >>= 7;
      _data[_offset++] = (char)v | 0x80;
      v >>= 7;
      if (++iter == 3)
        return;
    }
    while (v > 0x7f) {
      _data[_offset++] = (char)v | 0x80;
      v >>= 7;
    }
    _data[_offset++] = (char)v;
    assert(_offset < limit());
  }

  // the trickery of RecordingBuffer extending Buffer::_data array may trip off asan
  __attribute__((no_sanitize("bounds")))
  void putUtf8(const char *v) {
    if (v == NULL) {
      put8(0);
    } else {
      size_t len = strlen(v);
      putUtf8(v, len);
    }
  }

  // Writes a JFR UTF-8 string as standard UTF-8 (see toStandardUtf8), capped at MAX_STRING_LENGTH
  // without splitting a character. It is never longer than len, so callers size flushes from len.
  __attribute__((no_sanitize("bounds")))
  void putUtf8(const char *v, u32 len) {
    // Probe only bytes that can be written: Profiler::dump writes constant pools under lockAll().
    const u32 capped = len < MAX_STRING_LENGTH ? len : MAX_STRING_LENGTH;
    const u32 ascii = asciiPrefixLength(v, capped);
    put8(3);
    if (ascii == capped) {
      putVar32(capped);
      put(v, capped);
      return;
    }
    // Decodes in one pass after a length field as wide as capped's varint, patched afterwards.
    // The output is never longer than capped, so the field fits; an output that needs one varint
    // byte less is moved back by one byte, so the length is always a minimal varint.
    static_assert(MAX_STRING_LENGTH < (1 << 14), "the length field holds at most two varint bytes");
    const int length_at = _offset;
    int length_width = capped < 0x80 ? 1 : 2;
    _offset += length_width;
    std::memcpy(_data + _offset, v, ascii);
    u32 out_len = ascii + static_cast<u32>(toStandardUtf8(v + ascii, len - ascii,
                                                          _data + _offset + ascii,
                                                          MAX_STRING_LENGTH - ascii));
    _offset += static_cast<int>(out_len);
    if (length_width == 2 && out_len < 0x80) {
      std::memmove(_data + length_at + 1, _data + length_at + 2, out_len);
      _offset--;
      length_width = 1;
    }
    // Checks the field as written, so the prefix skips put(), which would count both reserved bytes:
    // a shrunk string may fit where its input length would not. If the check passes, the payload
    // before the move back, one byte longer, stayed inside _data.
    assert(_offset < limit());
    if (length_width == 1) {
      _data[length_at] = static_cast<char>(out_len);
    } else {
      _data[length_at] = static_cast<char>(out_len | 0x80);
      _data[length_at + 1] = static_cast<char>(out_len >> 7);
    }
  }

  __attribute__((no_sanitize("bounds")))
  void put8(int offset, char v) { _data[offset] = v; }

  __attribute__((no_sanitize("bounds")))
  void putVar32(int offset, u32 v) {
    assert(offset + 4 < limit());
    _data[offset] = v | 0x80;
    _data[offset + 1] = (v >> 7) | 0x80;
    _data[offset + 2] = (v >> 14) | 0x80;
    _data[offset + 3] = (v >> 21) | 0x80;
    _data[offset + 4] = (v >> 28);
  }
};

class RecordingBuffer : public Buffer {
private:
  static const int _limit = RECORDING_BUFFER_SIZE - sizeof(Buffer);
  // we reserve 8KiB to overflow in to in case event serialisers in
  // the flight recorder are buggy. If we ever use the overflow,
  // which is sized to accommodate the largest possible string, we
  // will truncate and may produce a corrupt recording, but we will
  // not write into arbitrary memory.
  char _buf[_limit + RECORDING_BUFFER_OVERFLOW];

public:
  RecordingBuffer() : Buffer() {
    new (_data + sizeof(_data)) char[sizeof(_buf)];
    memset(_buf, 0, _limit);
  }

  int limit() const override { return _limit; }

  bool flushIfNeeded(FlushCallback callback,
                     int limit = RECORDING_BUFFER_LIMIT) {
    return Buffer::flushIfNeeded(callback, limit);
  }
};

#endif // _BUFFERS_H
