/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <atomic>
#include <memory>
#include <thread>
#include <unordered_set>
#include <vector>
#include "counters.h"
#include "event.h"
#include "flightRecorder.h"
#include "jfrMetadata.h"
#include "os.h"
#include "profiler.h"
#include "recordingWriteFailureFixture.h"
#include "spinLock.h"
#include "threadIdTable.h"

// Logical events wait out the locks that dump() and stop() hold. This binary
// never starts the profiler, so a write that gets through the locks finds no
// recording and is counted as dropped: every attempt stays visible.

class ProfilerTestAccessor {
public:
  static void lockAll() { Profiler::instance()->lockAll(); }
  static void unlockAll() { Profiler::instance()->unlockAll(); }
  static FlightRecorder *jfr() { return &Profiler::instance()->_jfr; }
  static u64 waitNs() { return Profiler::LOGICAL_EVENT_WAIT_NS; }
  static int lockIndex(int tid) { return static_cast<int>(Profiler::instance()->getLockIndex(tid)); }
};

class FlightRecorderTestAccessor {
public:
  static SpinLock *recLock(FlightRecorder *jfr) { return &jfr->_rec_lock; }
  static void setRecording(FlightRecorder *jfr, Recording *recording) { jfr->_rec = recording; }
};

class RecordingTestAccessor {
public:
  static bool hasThread(Recording *recording, int stripe, int tid) {
    std::unordered_set<int> tids;
    recording->_thread_ids[stripe][recording->_active_index.load()].collect(tids);
    return tids.count(tid) != 0;
  }
};

namespace {

// Which locks the holder thread takes: dump() and stop() take both, start()
// takes only _rec_lock, and the stripes alone isolate the stripe retry.
enum class Held { STRIPES, REC_LOCK, BOTH };

// Holds the locks of `held` from construction until release(), like a rotation.
class RotationSimulator {
  Held _held;
  bool _holding = true;

public:
  explicit RotationSimulator(Held held) : _held(held) {
    if (_held != Held::REC_LOCK) {
      ProfilerTestAccessor::lockAll();
    }
    if (_held != Held::STRIPES) {
      FlightRecorderTestAccessor::recLock(ProfilerTestAccessor::jfr())->lock();
    }
  }
  // Returns the time just before the locks were released.
  u64 release() {
    u64 released_at = OS::nanotime();
    if (_held != Held::STRIPES) {
      FlightRecorderTestAccessor::recLock(ProfilerTestAccessor::jfr())->unlock();
    }
    if (_held != Held::REC_LOCK) {
      ProfilerTestAccessor::unlockAll();
    }
    _holding = false;
    return released_at;
  }
  ~RotationSimulator() {
    if (_holding) {
      release();
    }
  }
  RotationSimulator(const RotationSimulator &) = delete;
  RotationSimulator &operator=(const RotationSimulator &) = delete;
};

bool recordEdge(int tid) {
  LogicalEdgeEvent edge{};
  edge._local_root_span_id = 0x10;
  edge._to_task_id = 2;
  edge._kind = EDGE_FORK;
  return Profiler::instance()->recordLogicalEdge(tid, &edge);
}

bool recordEdgeCompletedBy(int tid, int completer_tid) {
  LogicalEdgeEvent edge{};
  edge._local_root_span_id = 0x10;
  edge._to_task_id = 2;
  edge._kind = EDGE_COMPLETE;
  edge._completer_tid = static_cast<u32>(completer_tid);
  return Profiler::instance()->recordLogicalEdge(tid, &edge);
}

bool recordTask(int tid) {
  LogicalTaskEvent task{};
  task._local_root_span_id = 0x10;
  task._task_id = 2;
  return Profiler::instance()->recordLogicalTask(tid, &task);
}

constexpr u64 HOLD_NS = 200 * 1000 * 1000;

void expectWaitsOutRotation(Held held) {
  const long long delayed = Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED);
  const long long dropped = Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED);
  constexpr int THREADS = 4;
  std::atomic<int> unwritten{0};
  std::vector<u64> returned_at(THREADS, 0);

  RotationSimulator rotation(held);
  std::vector<std::thread> writers;
  for (int t = 0; t < THREADS; t++) {
    writers.emplace_back([&, t] {
      // Distinct tids spread the writers over different stripes.
      int tid = 1000 + t * 37;
      unwritten += recordEdge(tid) ? 0 : 1;
      unwritten += recordTask(tid) ? 0 : 1;
      returned_at[t] = OS::nanotime();
    });
  }
  OS::sleep(HOLD_NS);
  u64 released_at = rotation.release();
  for (std::thread &w : writers) {
    w.join();
  }

  const int attempts = 2 * THREADS;
  for (int t = 0; t < THREADS; t++) {
    EXPECT_GE(returned_at[t], released_at) << "writer " << t << " returned before the locks were released";
  }
  EXPECT_EQ(attempts, unwritten.load());
  // Every attempt is accounted for: written (none, no recording is open) plus dropped.
  EXPECT_EQ(dropped + attempts, Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED));
  // Each writer's first event found the locks held; its second may not have.
  EXPECT_GE(Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED), delayed + THREADS);
}

} // namespace

TEST(CpaLogicalEventWaitTest, NoRecordingIsCountedWithoutWaiting) {
  const long long delayed = Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED);
  const long long dropped = Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED);
  ASSERT_FALSE(ProfilerTestAccessor::jfr()->active());

  EXPECT_FALSE(recordEdge(1));
  EXPECT_FALSE(recordTask(1));

  EXPECT_EQ(dropped + 2, Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED));
  EXPECT_EQ(delayed, Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED));
}

TEST(CpaLogicalEventWaitTest, WaitsOutHeldStripes) {
  expectWaitsOutRotation(Held::STRIPES);
}

TEST(CpaLogicalEventWaitTest, WaitsOutHeldRecordingLock) {
  expectWaitsOutRotation(Held::REC_LOCK);
}

TEST(CpaLogicalEventWaitTest, WaitsOutDumpLocks) {
  expectWaitsOutRotation(Held::BOTH);
}

TEST(CpaLogicalEventWaitTest, DropsAndCountsPastWaitBudget) {
  const long long delayed = Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED);
  const long long dropped = Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED);
  RotationSimulator rotation(Held::BOTH);

  u64 start = OS::nanotime();
  bool written = recordEdge(7);
  u64 elapsed = OS::nanotime() - start;
  // The writer gave up while the locks were still held.
  rotation.release();

  EXPECT_FALSE(written);
  EXPECT_GE(elapsed, ProfilerTestAccessor::waitNs());
  EXPECT_EQ(dropped + 1, Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED));
  EXPECT_EQ(delayed + 1, Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED));
}

namespace {

bool recordTaskBetween(u64 start, u64 end, LogicalTaskEvent *event) {
  *event = LogicalTaskEvent{};
  event->_local_root_span_id = 0x10;
  event->_task_id = 2;
  event->_start = start;
  event->_end = end;
  return Profiler::instance()->recordLogicalTask(1, event);
}

} // namespace

TEST(CpaLogicalEventWaitTest, InvertedTaskEndIsClampedAndCounted) {
  const long long clamped = Counters::getCounter(CPA_LOGICAL_TASK_CLAMPED);
  LogicalTaskEvent event;

  // No recording is open, so nothing is written; the clamp happens before the write.
  EXPECT_FALSE(recordTaskBetween(1000, 400, &event));
  EXPECT_EQ(1000u, event._end);
  EXPECT_EQ(clamped + 1, Counters::getCounter(CPA_LOGICAL_TASK_CLAMPED));
}

TEST(CpaLogicalEventWaitTest, OrderedTaskEndIsLeftAlone) {
  const long long clamped = Counters::getCounter(CPA_LOGICAL_TASK_CLAMPED);
  LogicalTaskEvent event;

  EXPECT_FALSE(recordTaskBetween(1000, 1000, &event));
  EXPECT_EQ(1000u, event._end);
  EXPECT_FALSE(recordTaskBetween(1000, 1500, &event));
  EXPECT_EQ(1500u, event._end);
  EXPECT_EQ(clamped, Counters::getCounter(CPA_LOGICAL_TASK_CLAMPED));
}

namespace {

// Opens `recording` as the profiler's recording for the scope; the caller owns it.
class InstalledRecording {
public:
  explicit InstalledRecording(Recording *recording) {
    FlightRecorderTestAccessor::setRecording(ProfilerTestAccessor::jfr(), recording);
  }
  ~InstalledRecording() { FlightRecorderTestAccessor::setRecording(ProfilerTestAccessor::jfr(), nullptr); }
  InstalledRecording(const InstalledRecording &) = delete;
  InstalledRecording &operator=(const InstalledRecording &) = delete;
};

// Fills the stripe's thread table with other tids; true once `tid` is refused admission.
bool fillThreadTable(Recording *recording, int stripe, int tid) {
  for (int other = 1, inserted = 0; inserted < ThreadIdTable::capacity(); ++other) {
    if (other == tid) continue;
    if (!recording->addThread(stripe, other)) return false;
    ++inserted;
  }
  return !recording->addThread(stripe, tid);
}

// Far below the 1 s wait budget, far above one write plus a table recovery.
constexpr u64 PROMPT_NS = 50 * 1000 * 1000;
constexpr int FULL_TABLE_TID = 4242;

} // namespace

TEST(CpaLogicalEventWaitTest, FullThreadTableIsRecoveredWithoutWaiting) {
  RecordingWriteFailureFixture output;
  ASSERT_TRUE(output.valid());
  auto recording = std::make_unique<Recording>(output.fd());
  InstalledRecording installed(recording.get());
  const int stripe = ProfilerTestAccessor::lockIndex(FULL_TABLE_TID);
  ASSERT_TRUE(fillThreadTable(recording.get(), stripe, FULL_TABLE_TID));
  const long long delayed = Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED);
  const long long dropped = Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED);
  const long long table_full = Counters::getCounter(CPA_LOGICAL_EVENTS_THREAD_TABLE_FULL);
  const long long recoveries = Counters::getCounter(CPA_THREAD_TABLE_RECOVERIES);
  const int offset = recording->buffer(stripe)->offset();

  u64 start = OS::nanotime();
  bool written = recordTask(FULL_TABLE_TID);
  u64 elapsed = OS::nanotime() - start;

  EXPECT_LT(elapsed, PROMPT_NS) << "the writer waited " << elapsed << " ns on a full thread table";
  EXPECT_TRUE(written);
  EXPECT_GT(recording->buffer(stripe)->offset(), offset);
  // Recovery archived the old tids and admitted the writer, so eventThread resolves.
  EXPECT_TRUE(RecordingTestAccessor::hasThread(recording.get(), stripe, FULL_TABLE_TID));
  EXPECT_EQ(dropped, Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED));
  EXPECT_EQ(table_full, Counters::getCounter(CPA_LOGICAL_EVENTS_THREAD_TABLE_FULL));
  EXPECT_EQ(recoveries + 1, Counters::getCounter(CPA_THREAD_TABLE_RECOVERIES));
  EXPECT_EQ(delayed, Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED));
}

namespace {

struct RefillAfterRecovery {
  Recording *recording;
  int stripe;
  int calls = 0;
  bool refilled = false;
};

// Installs a hook that refills the table after recovery, like concurrent writers would.
// It refills once: a writer that recovers twice is then written, failing the test, not looping.
class RefillHook {
public:
  explicit RefillHook(RefillAfterRecovery *state) {
    Profiler::instance()->logicalTableRecoveryHookArgForTest = state;
    Profiler::instance()->logicalTableRecoveryHookForTest = +[](void *arg) {
      auto *refill = static_cast<RefillAfterRecovery *>(arg);
      if (++refill->calls == 1) {
        refill->refilled = fillThreadTable(refill->recording, refill->stripe, FULL_TABLE_TID);
      }
    };
  }
  ~RefillHook() {
    Profiler::instance()->logicalTableRecoveryHookForTest = nullptr;
    Profiler::instance()->logicalTableRecoveryHookArgForTest = nullptr;
  }
  RefillHook(const RefillHook &) = delete;
  RefillHook &operator=(const RefillHook &) = delete;
};

} // namespace

TEST(CpaLogicalEventWaitTest, ThreadTableStillFullAfterRecoveryIsDroppedAndCounted) {
  RecordingWriteFailureFixture output;
  ASSERT_TRUE(output.valid());
  auto recording = std::make_unique<Recording>(output.fd());
  InstalledRecording installed(recording.get());
  const int stripe = ProfilerTestAccessor::lockIndex(FULL_TABLE_TID);
  ASSERT_TRUE(fillThreadTable(recording.get(), stripe, FULL_TABLE_TID));
  RefillAfterRecovery refill{recording.get(), stripe};
  RefillHook hook(&refill);
  const long long delayed = Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED);
  const long long dropped = Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED);
  const long long table_full = Counters::getCounter(CPA_LOGICAL_EVENTS_THREAD_TABLE_FULL);
  const long long recoveries = Counters::getCounter(CPA_THREAD_TABLE_RECOVERIES);
  const int offset = recording->buffer(stripe)->offset();

  u64 start = OS::nanotime();
  bool written = recordTask(FULL_TABLE_TID);
  u64 elapsed = OS::nanotime() - start;

  // One recovery ran and the refill left the writer's tid without a slot.
  EXPECT_EQ(1, refill.calls);
  EXPECT_TRUE(refill.refilled);
  EXPECT_LT(elapsed, PROMPT_NS) << "the writer waited " << elapsed << " ns on a full thread table";
  EXPECT_FALSE(written);
  EXPECT_EQ(offset, recording->buffer(stripe)->offset());
  EXPECT_EQ(dropped + 1, Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED));
  EXPECT_EQ(table_full + 1, Counters::getCounter(CPA_LOGICAL_EVENTS_THREAD_TABLE_FULL));
  EXPECT_EQ(recoveries + 1, Counters::getCounter(CPA_THREAD_TABLE_RECOVERIES));
  EXPECT_EQ(delayed, Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED));
}

namespace {

// Holds _rec_lock shared until release(), like another stripe's writer: the logical write
// still gets in, but the recovery's exclusive acquire cannot.
class SharedRecLockHolder {
  SpinLock *_lock = FlightRecorderTestAccessor::recLock(ProfilerTestAccessor::jfr());
  bool _holding = true;

public:
  SharedRecLockHolder() { _lock->lockShared(); }
  // Returns the time just before the lock was released.
  u64 release() {
    u64 released_at = OS::nanotime();
    _lock->unlockShared();
    _holding = false;
    return released_at;
  }
  ~SharedRecLockHolder() {
    if (_holding) {
      release();
    }
  }
  SharedRecLockHolder(const SharedRecLockHolder &) = delete;
  SharedRecLockHolder &operator=(const SharedRecLockHolder &) = delete;
};

// Runs recordTask(FULL_TABLE_TID) on its own thread, so a writer that spins does not hang the test.
class TaskWriter {
  std::atomic<bool> _returned{false};
  bool _written = false;
  u64 _returned_at = 0;
  std::thread _thread;

public:
  TaskWriter()
      : _thread([this] {
          _written = recordTask(FULL_TABLE_TID);
          _returned_at = OS::nanotime();
          _returned.store(true, std::memory_order_release);
        }) {}
  ~TaskWriter() { join(); }
  // Polls until the writer returned or `timeout_ns` passed; true if it returned.
  bool awaitReturn(u64 timeout_ns) {
    const u64 limit = OS::nanotime() + timeout_ns;
    while (!_returned.load(std::memory_order_acquire) && OS::nanotime() < limit) {
      OS::sleep(1000 * 1000);
    }
    return _returned.load(std::memory_order_acquire);
  }
  void join() {
    if (_thread.joinable()) {
      _thread.join();
    }
  }
  // Valid after join().
  bool written() const { return _written; }
  u64 returnedAt() const { return _returned_at; }
  TaskWriter(const TaskWriter &) = delete;
  TaskWriter &operator=(const TaskWriter &) = delete;
};

} // namespace

TEST(CpaLogicalEventWaitTest, HeldRecordingLockBoundsRecoveryByWaitBudget) {
  RecordingWriteFailureFixture output;
  ASSERT_TRUE(output.valid());
  auto recording = std::make_unique<Recording>(output.fd());
  InstalledRecording installed(recording.get());
  const int stripe = ProfilerTestAccessor::lockIndex(FULL_TABLE_TID);
  ASSERT_TRUE(fillThreadTable(recording.get(), stripe, FULL_TABLE_TID));
  const long long delayed = Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED);
  const long long dropped = Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED);
  const long long table_full = Counters::getCounter(CPA_LOGICAL_EVENTS_THREAD_TABLE_FULL);
  const long long recoveries = Counters::getCounter(CPA_THREAD_TABLE_RECOVERIES);
  const int offset = recording->buffer(stripe)->offset();

  SharedRecLockHolder held;
  const u64 start = OS::nanotime();
  TaskWriter writer;
  // A recovery that spins on the held lock returns only after the release, and is then written.
  const bool returned_while_held = writer.awaitReturn(2 * ProfilerTestAccessor::waitNs());
  held.release();
  writer.join();

  ASSERT_TRUE(returned_while_held) << "the writer spun on the held _rec_lock past the wait budget";
  EXPECT_GE(writer.returnedAt() - start, ProfilerTestAccessor::waitNs());
  EXPECT_FALSE(writer.written());
  EXPECT_EQ(offset, recording->buffer(stripe)->offset());
  EXPECT_EQ(dropped + 1, Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED));
  EXPECT_EQ(delayed + 1, Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED));
  EXPECT_EQ(table_full, Counters::getCounter(CPA_LOGICAL_EVENTS_THREAD_TABLE_FULL));
  EXPECT_EQ(recoveries, Counters::getCounter(CPA_THREAD_TABLE_RECOVERIES));
}

TEST(CpaLogicalEventWaitTest, HeldRecordingLockDelaysRecoveryUntilReleased) {
  RecordingWriteFailureFixture output;
  ASSERT_TRUE(output.valid());
  auto recording = std::make_unique<Recording>(output.fd());
  InstalledRecording installed(recording.get());
  const int stripe = ProfilerTestAccessor::lockIndex(FULL_TABLE_TID);
  ASSERT_TRUE(fillThreadTable(recording.get(), stripe, FULL_TABLE_TID));
  const long long delayed = Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED);
  const long long dropped = Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED);
  const long long recoveries = Counters::getCounter(CPA_THREAD_TABLE_RECOVERIES);
  const int offset = recording->buffer(stripe)->offset();

  SharedRecLockHolder held;
  TaskWriter writer;
  OS::sleep(HOLD_NS);
  const u64 released_at = held.release();
  writer.join();

  // A busy lock is waited out, not taken as a failed recovery.
  EXPECT_TRUE(writer.written());
  EXPECT_GE(writer.returnedAt(), released_at);
  EXPECT_GT(recording->buffer(stripe)->offset(), offset);
  EXPECT_TRUE(RecordingTestAccessor::hasThread(recording.get(), stripe, FULL_TABLE_TID));
  EXPECT_EQ(dropped, Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED));
  EXPECT_EQ(delayed + 1, Counters::getCounter(CPA_LOGICAL_EVENTS_DELAYED));
  EXPECT_EQ(recoveries + 1, Counters::getCounter(CPA_THREAD_TABLE_RECOVERIES));
}

namespace {

// The completer field of the edge event that starts at `offset` of the stripe's buffer.
u64 completerOfEdgeAt(Recording *recording, int stripe, int offset) {
  const Buffer *buffer = recording->buffer(stripe);
  EXPECT_GT(buffer->offset(), offset) << "no event was written";
  int at = offset + 1;  // the size prefix
  auto varint = [&] {
    u64 value = 0;
    int shift = 0;
    unsigned char byte;
    do {
      byte = static_cast<unsigned char>(buffer->data()[at++]);
      value |= static_cast<u64>(byte & 0x7f) << shift;
      shift += 7;
    } while (byte & 0x80);
    return value;
  };
  EXPECT_EQ(static_cast<u64>(T_LOGICAL_EDGE), varint());
  varint();  // startTime
  varint();  // localRootSpanId
  varint();  // fromTaskId
  varint();  // toTaskId
  ++at;      // kind
  return varint();
}

} // namespace

// The completer must resolve in this chunk's thread pool, so the writer admits it before the bytes.
TEST(CpaLogicalEventWaitTest, EdgeCompleterIsAdmittedToTheThreadTable) {
  RecordingWriteFailureFixture output;
  ASSERT_TRUE(output.valid());
  auto recording = std::make_unique<Recording>(output.fd());
  InstalledRecording installed(recording.get());
  const int stripe = ProfilerTestAccessor::lockIndex(FULL_TABLE_TID);
  const long long dropped = Counters::getCounter(CPA_LOGICAL_EDGE_COMPLETER_DROPPED);
  const int offset = recording->buffer(stripe)->offset();
  ASSERT_FALSE(RecordingTestAccessor::hasThread(recording.get(), stripe, FULL_TABLE_TID));

  ASSERT_TRUE(recordEdgeCompletedBy(FULL_TABLE_TID, FULL_TABLE_TID));

  EXPECT_EQ(static_cast<u64>(FULL_TABLE_TID), completerOfEdgeAt(recording.get(), stripe, offset));
  EXPECT_TRUE(RecordingTestAccessor::hasThread(recording.get(), stripe, FULL_TABLE_TID));
  EXPECT_EQ(dropped, Counters::getCounter(CPA_LOGICAL_EDGE_COMPLETER_DROPPED));
}

// A full table costs the edge only its completer: one lost edge breaks the task graph of its trace.
TEST(CpaLogicalEventWaitTest, EdgeKeepsItselfWhenItsCompleterFindsTheThreadTableFull) {
  RecordingWriteFailureFixture output;
  ASSERT_TRUE(output.valid());
  auto recording = std::make_unique<Recording>(output.fd());
  InstalledRecording installed(recording.get());
  const int stripe = ProfilerTestAccessor::lockIndex(FULL_TABLE_TID);
  ASSERT_TRUE(fillThreadTable(recording.get(), stripe, FULL_TABLE_TID));
  const long long dropped = Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED);
  const long long completer_dropped = Counters::getCounter(CPA_LOGICAL_EDGE_COMPLETER_DROPPED);
  const int offset = recording->buffer(stripe)->offset();

  ASSERT_TRUE(recordEdgeCompletedBy(FULL_TABLE_TID, FULL_TABLE_TID));

  EXPECT_EQ(0u, completerOfEdgeAt(recording.get(), stripe, offset)) << "an unresolvable completer must read null";
  EXPECT_FALSE(RecordingTestAccessor::hasThread(recording.get(), stripe, FULL_TABLE_TID));
  EXPECT_EQ(completer_dropped + 1, Counters::getCounter(CPA_LOGICAL_EDGE_COMPLETER_DROPPED));
  EXPECT_EQ(dropped, Counters::getCounter(CPA_LOGICAL_EVENTS_DROPPED));
}

// An edge without a completer never touches the thread table.
TEST(CpaLogicalEventWaitTest, EdgeWithoutCompleterAdmitsNoThread) {
  RecordingWriteFailureFixture output;
  ASSERT_TRUE(output.valid());
  auto recording = std::make_unique<Recording>(output.fd());
  InstalledRecording installed(recording.get());
  const int stripe = ProfilerTestAccessor::lockIndex(FULL_TABLE_TID);
  const long long completer_dropped = Counters::getCounter(CPA_LOGICAL_EDGE_COMPLETER_DROPPED);
  const int offset = recording->buffer(stripe)->offset();

  ASSERT_TRUE(recordEdgeCompletedBy(FULL_TABLE_TID, 0));

  EXPECT_EQ(0u, completerOfEdgeAt(recording.get(), stripe, offset));
  EXPECT_FALSE(RecordingTestAccessor::hasThread(recording.get(), stripe, FULL_TABLE_TID));
  EXPECT_EQ(completer_dropped, Counters::getCounter(CPA_LOGICAL_EDGE_COMPLETER_DROPPED));
}
