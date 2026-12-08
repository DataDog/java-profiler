/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <cstdio>
#include <memory>
#include "event.h"
#include "flightRecorder.h"
#include "jfrMetadata.h"

namespace {

u64 readVar64(const Buffer &buffer, int &offset) {
  u64 value = 0;
  int shift = 0;
  unsigned char byte;
  do {
    byte = static_cast<unsigned char>(buffer.data()[offset++]);
    value |= static_cast<u64>(byte & 0x7f) << shift;
    shift += 7;
  } while (byte & 0x80);
  return value;
}

struct DecodedEdge {
  int size;
  u64 type;
  u64 time;
  u64 root;
  u64 from;
  u64 to;
  u8 kind;
  u64 completer;
};

DecodedEdge writeEdge(const LogicalEdgeEvent &event) {
  std::unique_ptr<FILE, int (*)(FILE *)> output(tmpfile(), fclose);
  EXPECT_NE(nullptr, output);
  Recording recording(fileno(output.get()));
  std::unique_ptr<RecordingBuffer> storage = std::make_unique<RecordingBuffer>();
  RecordingBuffer &buffer = *storage;
  LogicalEdgeEvent copy = event;
  recording.recordLogicalEdge(&buffer, &copy);
  int offset = 0;
  DecodedEdge decoded;
  decoded.size = static_cast<unsigned char>(buffer.data()[offset++]);
  decoded.type = readVar64(buffer, offset);
  decoded.time = readVar64(buffer, offset);
  decoded.root = readVar64(buffer, offset);
  decoded.from = readVar64(buffer, offset);
  decoded.to = readVar64(buffer, offset);
  decoded.kind = static_cast<u8>(buffer.data()[offset++]);
  decoded.completer = readVar64(buffer, offset);
  EXPECT_EQ(buffer.offset(), offset) << "the event has no trailing bytes";
  EXPECT_EQ(buffer.offset(), decoded.size) << "the size prefix covers the whole event";
  return decoded;
}

} // namespace

// An edge that reports an earlier moment (a deferred FORK at the call's start) keeps its
// caller-supplied time; serialization must never re-stamp it with the write time.
TEST(CpaLogicalEdgeTest, EdgeKeepsTheTimeItWasGiven) {
  LogicalEdgeEvent event{};
  event._time = 123456789012345ULL;
  event._local_root_span_id = 0x10;
  event._from_task_id = 1;
  event._to_task_id = 7;
  event._kind = EDGE_FORK;

  DecodedEdge edge = writeEdge(event);

  EXPECT_EQ(static_cast<u64>(T_LOGICAL_EDGE), edge.type);
  EXPECT_EQ(event._time, edge.time);
  EXPECT_EQ(0x10u, edge.root);
  EXPECT_EQ(1u, edge.from);
  EXPECT_EQ(7u, edge.to);
  EXPECT_EQ(static_cast<u8>(EDGE_FORK), edge.kind);
}

TEST(CpaLogicalEdgeTest, EdgesOfDifferentTimesStayDistinct) {
  LogicalEdgeEvent early{};
  early._time = 1000;
  early._kind = EDGE_FORK;
  LogicalEdgeEvent late = early;
  late._time = 1000000;

  EXPECT_EQ(1000u, writeEdge(early).time);
  EXPECT_EQ(1000000u, writeEdge(late).time);
}

// The completer thread is the last field, a cpool reference to the thread table.
TEST(CpaLogicalEdgeTest, CompleterThreadIsWrittenAfterTheKind) {
  LogicalEdgeEvent event{};
  event._kind = EDGE_COMPLETE;
  event._completer_tid = 70000;  // two varint bytes, so a truncated write shows

  DecodedEdge edge = writeEdge(event);

  EXPECT_EQ(static_cast<u8>(EDGE_COMPLETE), edge.kind);
  EXPECT_EQ(70000u, edge.completer);
}

// 0 is the null reference: an edge that no thread completed carries no completer.
TEST(CpaLogicalEdgeTest, EdgeWithoutCompleterWritesTheNullReference) {
  LogicalEdgeEvent event{};
  event._kind = EDGE_COMPLETE;

  EXPECT_EQ(0u, writeEdge(event).completer);
}
