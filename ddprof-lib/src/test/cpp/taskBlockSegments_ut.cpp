/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <thread>
#include <vector>

#include "counters.h"
#include "event.h"
#include "profiler.h"
#include "taskBlockRecorder.h"
#include "taskBlockSegments.h"
#include "threadFilter.h"
#include "threadLocalData.inline.h"
#include "wallClockBlockTracker.h"
#include "../../main/cpp/gtest_crash_handler.h"

class ProfilerTestAccessor {
 public:
  static bool exchangeTaskBlockEnabled(bool enabled) {
    return Profiler::instance()->_task_block_enabled.exchange(enabled, std::memory_order_acq_rel);
  }
};

namespace {

constexpr char kTestName[] = "TaskBlockSegmentsTest";
// With a 1 GHz source, one tick is one nanosecond and the threshold is 1e6 ticks.
constexpr u64 kMs = 1000000;
constexpr int kTid = 31001;

u64 nanosecondFrequency() { return 1000000000ULL; }

struct RecordedSegment {
  int tid;
  TaskBlockEvent event;
};

class RecordingSink : public TaskBlockSegmentSink {
 public:
  std::vector<RecordedSegment> segments;
  bool fail_trace = false;
  int trace_calls = 0;
  bool storeTrace(int tid, const jvmtiFrameInfo* frames, int num_frames, u64& id) override {
    trace_calls++;
    id = fail_trace ? 0 : 77;
    return !fail_trace;
  }
  bool record(int tid, TaskBlockEvent* event) override {
    segments.push_back({tid, *event});
    return true;
  }
};

std::atomic<int> g_exit_records{0};
TaskBlockEvent g_exit_event{};

Profiler::TaskBlockRecordResult captureExitEvent(int, jthread, int, TaskBlockEvent* event) {
  g_exit_event = *event;
  g_exit_records.fetch_add(1, std::memory_order_relaxed);
  return Profiler::TaskBlockRecordResult::RECORDED;
}

class TaskBlockSegmentsTest : public ::testing::Test {
 protected:
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  ThreadFilter::SlotID slot = -1;
  bool previous_enabled = false;

  void SetUp() override {
    installGtestCrashHandler<kTestName>();
    setTaskBlockFrequencySourceForTest(nanosecondFrequency);
    resetTaskBlockDurationThresholdForTest();
    filter.setBlockTracker(&tracker);
    filter.init("", true);
    slot = filter.registerThread(kTid);
    ASSERT_GE(slot, 0);
    Counters::reset();
  }

  void TearDown() override {
    Profiler::setTaskBlockRecordOverrideForTest(nullptr);
    ProfilerTestAccessor::exchangeTaskBlockEnabled(previous_enabled);
    setTaskBlockFrequencySourceForTest(nullptr);
    initializeTaskBlockDurationThreshold();
    restoreDefaultSignalHandlers();
  }

  u64 enter(u64 start_ticks, BlockRunOwner owner = BlockRunOwner::TASK_BLOCK) {
    u64 token = tracker.enterBlockedRun(&filter, slot, OSThreadState::SLEEPING, owner, start_ticks);
    EXPECT_NE(0ULL, token);
    return token;
  }

  int dump(RecordingSink& sink, u64 dump_ticks, bool final_dump = false) {
    OpenTaskBlockSegments segments(64);
    segments.collectWithoutStacksForTest(&filter, &tracker, dump_ticks);
    return segments.emit(&sink, &filter, &tracker, dump_ticks, final_dump);
  }

  BlockRunSnapshot exitRun(u64 token) {
    BlockRunSnapshot snapshot;
    EXPECT_TRUE(tracker.snapshotAndExitBlockedRun(
        &filter, slot, WallClockBlockTracker::tokenGeneration(token), &snapshot));
    return snapshot;
  }
};

}  // namespace

TEST_F(TaskBlockSegmentsTest, DumpReportsElapsedPartAndExitClaimsTheRest) {
  const u64 start = 10 * kMs;
  u64 token = enter(start);
  RecordingSink sink;

  ASSERT_EQ(1, dump(sink, start + 3 * kMs));
  ASSERT_EQ(1u, sink.segments.size());
  EXPECT_EQ(kTid, sink.segments[0].tid);
  EXPECT_EQ(start, sink.segments[0].event._start);
  EXPECT_EQ(start + 3 * kMs, sink.segments[0].event._end);
  EXPECT_TRUE(sink.segments[0].event._continued);
  EXPECT_EQ(77ULL, sink.segments[0].event._callTraceId);
  EXPECT_EQ(OSThreadState::SLEEPING, sink.segments[0].event._observedBlockingState);
  EXPECT_EQ(0ULL, sink.segments[0].event._unblockingSpanId);
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EMITTED));

  BlockRunSnapshot snapshot = exitRun(token);
  EXPECT_TRUE(snapshot.segment_claimed);
  EXPECT_TRUE(snapshot.segment_advanced);
  EXPECT_EQ(start + 3 * kMs, snapshot.segment_start);
}

TEST_F(TaskBlockSegmentsTest, ExitWithoutDumpClaimsEntrySegmentUnadvanced) {
  u64 token = enter(5 * kMs);
  BlockRunSnapshot snapshot = exitRun(token);
  EXPECT_TRUE(snapshot.segment_claimed);
  EXPECT_FALSE(snapshot.segment_advanced);
  EXPECT_EQ(5 * kMs, snapshot.segment_start);
  WallClockBlockTracker::OpenSegment segment;
  EXPECT_FALSE(tracker.readOpenSegment(slot, segment)) << "the exit closes the segment";
}

TEST_F(TaskBlockSegmentsTest, SubMillisecondSegmentIsCarriedToTheNextDump) {
  const u64 start = 10 * kMs;
  u64 token = enter(start);
  RecordingSink sink;

  EXPECT_EQ(0, dump(sink, start + kMs - 1)) << "an interval under 1 ms emits nothing";
  ASSERT_EQ(1, dump(sink, start + 2 * kMs));
  EXPECT_EQ(0, dump(sink, start + 2 * kMs + kMs / 2)) << "a 0.5 ms segment is carried";
  ASSERT_EQ(1, dump(sink, start + 4 * kMs));
  ASSERT_EQ(2u, sink.segments.size());
  EXPECT_EQ(start, sink.segments[0].event._start);
  EXPECT_EQ(start + 2 * kMs, sink.segments[1].event._start)
      << "the carried part starts where the previous segment ended";
  EXPECT_EQ(start + 4 * kMs, sink.segments[1].event._end);
  EXPECT_EQ(start + 4 * kMs, exitRun(token).segment_start);
}

TEST_F(TaskBlockSegmentsTest, ChangedTokenBetweenCollectAndEmitIsSkipped) {
  const u64 start = 10 * kMs;
  u64 token = enter(start);
  OpenTaskBlockSegments segments(64);
  segments.collectWithoutStacksForTest(&filter, &tracker, start + 2 * kMs);
  exitRun(token);
  u64 next = enter(start + 3 * kMs);
  RecordingSink sink;
  EXPECT_EQ(0, segments.emit(&sink, &filter, &tracker, start + 6 * kMs, false));
  EXPECT_TRUE(sink.segments.empty());
  BlockRunSnapshot snapshot = exitRun(next);
  EXPECT_FALSE(snapshot.segment_advanced) << "the new run must not inherit the old candidate";
  EXPECT_EQ(start + 3 * kMs, snapshot.segment_start);
}

TEST_F(TaskBlockSegmentsTest, FailedTraceStoreLeavesSegmentOpen) {
  const u64 start = 10 * kMs;
  u64 token = enter(start);
  RecordingSink sink;
  sink.fail_trace = true;
  EXPECT_EQ(0, dump(sink, start + 2 * kMs));
  EXPECT_EQ(1, sink.trace_calls);
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_STACK_CAPTURE_FAILED));
  BlockRunSnapshot snapshot = exitRun(token);
  EXPECT_FALSE(snapshot.segment_advanced);
  EXPECT_EQ(start, snapshot.segment_start);
}

TEST_F(TaskBlockSegmentsTest, ContextWindowCrossingIsNotReportedAtDump) {
  const u64 start = 10 * kMs;
  u64 token = enter(start);
  ThreadFilter::Slot* identity = filter.slotForId(slot);
  ASSERT_TRUE(identity->enterContextWindow());
  ASSERT_TRUE(identity->exitContextWindow());
  RecordingSink sink;
  EXPECT_EQ(0, dump(sink, start + 2 * kMs));
  EXPECT_FALSE(exitRun(token).segment_advanced);
}

TEST_F(TaskBlockSegmentsTest, FinalDumpReportsAndClosesEveryOpenSegment) {
  const u64 start = 10 * kMs;
  u64 token = enter(start);
  RecordingSink sink;
  ASSERT_EQ(1, dump(sink, start + 2 * kMs, true));
  EXPECT_TRUE(sink.segments[0].event._continued);
  WallClockBlockTracker::OpenSegment segment;
  EXPECT_FALSE(tracker.readOpenSegment(slot, segment));
  EXPECT_FALSE(exitRun(token).segment_claimed) << "stop already reported the open part";
}

TEST_F(TaskBlockSegmentsTest, FinalDumpEndsAtTheCollectionTickNotTheLaterEmitTick) {
  const u64 start = 10 * kMs;
  u64 token = enter(start);
  OpenTaskBlockSegments segments(64);
  segments.collectWithoutStacksForTest(&filter, &tracker, start + 2 * kMs);
  RecordingSink sink;
  ASSERT_EQ(1, segments.emit(&sink, &filter, &tracker, start + 500 * kMs, true));
  EXPECT_EQ(start + 2 * kMs, sink.segments[0].event._end)
      << "time after the capture is not known to be blocked";
  EXPECT_FALSE(exitRun(token).segment_claimed);
}

TEST_F(TaskBlockSegmentsTest, NonFinalDumpEndsAtTheEmitTick) {
  const u64 start = 10 * kMs;
  enter(start);
  OpenTaskBlockSegments segments(64);
  segments.collectWithoutStacksForTest(&filter, &tracker, start + 2 * kMs);
  RecordingSink sink;
  ASSERT_EQ(1, segments.emit(&sink, &filter, &tracker, start + 5 * kMs, false));
  EXPECT_EQ(start + 5 * kMs, sink.segments[0].event._end);
}

TEST_F(TaskBlockSegmentsTest, FinalDumpClosesShortSegmentWithoutReportingIt) {
  const u64 start = 10 * kMs;
  u64 token = enter(start);
  RecordingSink sink;
  EXPECT_EQ(0, dump(sink, start + kMs / 2, true));
  EXPECT_TRUE(sink.segments.empty());
  EXPECT_FALSE(exitRun(token).segment_claimed);
}

TEST_F(TaskBlockSegmentsTest, RunEndingPathsCloseTheSegment) {
  RecordingSink sink;
  u64 token = enter(10 * kMs);
  ASSERT_TRUE(tracker.exitBlockedRun(slot, WallClockBlockTracker::tokenGeneration(token)));
  EXPECT_EQ(0, dump(sink, 20 * kMs)) << "exitBlockedRun";
  enter(30 * kMs, BlockRunOwner::JAVA);
  tracker.clearActiveBlockRun(slot);
  EXPECT_EQ(0, dump(sink, 40 * kMs)) << "clearActiveBlockRun";
  enter(50 * kMs);
  tracker.resetSlot(slot);
  EXPECT_EQ(0, dump(sink, 60 * kMs)) << "resetSlot";
  enter(70 * kMs);
  tracker.resetAll();
  EXPECT_EQ(0, dump(sink, 80 * kMs)) << "resetAll";
  EXPECT_TRUE(sink.segments.empty());
}

TEST_F(TaskBlockSegmentsTest, ContextClearKeepsPairedTaskBlockSegmentOpen) {
  enter(10 * kMs);
  tracker.clearActiveBlockRun(slot);
  RecordingSink sink;
  EXPECT_EQ(1, dump(sink, 20 * kMs));
}

// The exit reports the last segment from the claimed start, with continued=false
// even when that segment is under 1 ms, because the whole interval passed it.
TEST_F(TaskBlockSegmentsTest, ExitEmitsShortLastSegmentOfLongInterval) {
  previous_enabled = ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
  Profiler::setTaskBlockRecordOverrideForTest(captureExitEvent);
  g_exit_records.store(0);
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(kTid), ProfiledThread::deleteForTest);
  current->setFilterSlotId(slot);
  const u64 start = 10 * kMs;
  u64 token = enter(start);
  RecordingSink sink;
  ASSERT_EQ(1, dump(sink, start + 2 * kMs));

  Context context{};
  const u64 end = start + 2 * kMs + kMs / 4;
  EXPECT_TRUE(finishTaskBlockAtExit(current.get(), &filter, &tracker, nullptr, 0, token, start,
                                    context, 0x11, 0x22, end));
  ASSERT_EQ(1, g_exit_records.load());
  EXPECT_EQ(start + 2 * kMs, g_exit_event._start);
  EXPECT_EQ(end, g_exit_event._end);
  EXPECT_FALSE(g_exit_event._continued);
  EXPECT_EQ(0x22ULL, g_exit_event._unblockingSpanId);
}

TEST_F(TaskBlockSegmentsTest, ExitAfterFinalDumpEmitsNothing) {
  previous_enabled = ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
  Profiler::setTaskBlockRecordOverrideForTest(captureExitEvent);
  g_exit_records.store(0);
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(kTid), ProfiledThread::deleteForTest);
  current->setFilterSlotId(slot);
  const u64 start = 10 * kMs;
  u64 token = enter(start);
  RecordingSink sink;
  ASSERT_EQ(1, dump(sink, start + 2 * kMs, true));
  Context context{};
  EXPECT_FALSE(finishTaskBlockAtExit(current.get(), &filter, &tracker, nullptr, 0, token, start,
                                     context, 0, 0, start + 5 * kMs));
  EXPECT_EQ(0, g_exit_records.load());
  EXPECT_EQ(BlockRunOwner::NONE, tracker.slotForId(slot)->activeBlockOwner());
}

// A caller-supplied end that a dump already passed still closes the chain with a one-tick
// segment, so the continued=false event keeps its blocker.
TEST_F(TaskBlockSegmentsTest, ExitEndBeforeRacingDumpStillEmitsClosingEvent) {
  previous_enabled = ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
  Profiler::setTaskBlockRecordOverrideForTest(captureExitEvent);
  g_exit_records.store(0);
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(kTid), ProfiledThread::deleteForTest);
  current->setFilterSlotId(slot);
  const u64 start = 10 * kMs;
  u64 token = enter(start);
  RecordingSink sink;
  ASSERT_EQ(1, dump(sink, start + 3 * kMs));
  Context context{};
  EXPECT_TRUE(finishTaskBlockAtExit(current.get(), &filter, &tracker, nullptr, 0, token, start,
                                    context, 0x11, 0, start + 3 * kMs));
  ASSERT_EQ(1, g_exit_records.load());
  EXPECT_EQ(start + 3 * kMs, g_exit_event._start);
  EXPECT_EQ(start + 3 * kMs + 1, g_exit_event._end);
  EXPECT_FALSE(g_exit_event._continued);
  EXPECT_EQ(0x11ULL, g_exit_event._blocker);
}

// The one-tick rewrite must not make an interval eligible whose real duration is too short.
TEST_F(TaskBlockSegmentsTest, ShortRealEndBeforeRacingDumpEmitsNothing) {
  previous_enabled = ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
  Profiler::setTaskBlockRecordOverrideForTest(captureExitEvent);
  g_exit_records.store(0);
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(kTid), ProfiledThread::deleteForTest);
  current->setFilterSlotId(slot);
  const u64 start = 10 * kMs;
  u64 token = enter(start);
  RecordingSink sink;
  ASSERT_EQ(1, dump(sink, start + 3 * kMs));
  Context context{};
  EXPECT_FALSE(finishTaskBlockAtExit(current.get(), &filter, &tracker, nullptr, 0, token, start,
                                     context, 0x11, 0, start + kMs / 2));
  EXPECT_EQ(0, g_exit_records.load());
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_SKIPPED_TOO_SHORT));
}

TEST(TaskBlockSegmentsCapTest, OnlyNonFinalDumpsAreCapped) {
  EXPECT_EQ(OpenTaskBlockSegments::kCaptureCap, OpenTaskBlockSegments::captureLimit(false));
  EXPECT_EQ(7u, OpenTaskBlockSegments::captureLimit(false, 7));
  EXPECT_EQ(SIZE_MAX, OpenTaskBlockSegments::captureLimit(true)) << "stop captures all";
  EXPECT_EQ(SIZE_MAX, OpenTaskBlockSegments::captureLimit(true, 7));
}

// More candidates than the cap: the oldest `cap` advance, the rest keep their open
// segment untouched, and later dumps and exits report every tick exactly once.
TEST_F(TaskBlockSegmentsTest, CandidatesBeyondTheCapKeepTheirSegmentOpen) {
  constexpr int kThreads = 5;
  constexpr size_t kCap = 2;
  ThreadFilter::SlotID slots[kThreads];
  u64 tokens[kThreads];
  const u64 base = 10 * kMs;
  for (int i = 0; i < kThreads; i++) {
    slots[i] = filter.registerThread(kTid + 100 + i);
    ASSERT_GE(slots[i], 0);
    // Entry order is the reverse of the slot order: slot kThreads-1 is the oldest.
    tokens[i] = tracker.enterBlockedRun(&filter, slots[i], OSThreadState::SLEEPING,
                                        BlockRunOwner::TASK_BLOCK, base + (kThreads - i) * kMs);
    ASSERT_NE(0ULL, tokens[i]);
  }
  const u64 first_dump = base + 20 * kMs;
  RecordingSink sink;
  {
    OpenTaskBlockSegments segments(64);
    segments.collectWithoutStacksForTest(&filter, &tracker, first_dump, false, kCap);
    EXPECT_EQ(static_cast<int>(kCap), segments.emit(&sink, &filter, &tracker, first_dump, false));
  }
  ASSERT_EQ(kCap, sink.segments.size());
  EXPECT_EQ(kThreads - kCap, static_cast<size_t>(Counters::getCounter(TASK_BLOCK_SEGMENTS_DEFERRED)));
  EXPECT_EQ(kTid + 100 + kThreads - 1, sink.segments[0].tid) << "oldest first";
  EXPECT_EQ(kTid + 100 + kThreads - 2, sink.segments[1].tid);

  const u64 second_dump = base + 40 * kMs;
  {
    OpenTaskBlockSegments segments(64);
    segments.collectWithoutStacksForTest(&filter, &tracker, second_dump, false, kCap);
    // The two advanced segments are now the newest: the deferred ones go next.
    EXPECT_EQ(static_cast<int>(kCap), segments.emit(&sink, &filter, &tracker, second_dump, false));
  }
  ASSERT_EQ(2 * kCap, sink.segments.size());
  EXPECT_EQ(kTid + 100 + kThreads - 3, sink.segments[2].tid);
  EXPECT_EQ(kTid + 100 + kThreads - 4, sink.segments[3].tid);
  EXPECT_EQ(base + 3 * kMs, sink.segments[2].event._start)
      << "a deferred segment is reported from its entry, not lost";
  EXPECT_EQ(second_dump, sink.segments[2].event._end);

  // Exits: reported-once threads resume from the dump, the never-captured one from entry.
  for (int i = 0; i < kThreads; i++) {
    BlockRunSnapshot snapshot;
    ASSERT_TRUE(tracker.snapshotAndExitBlockedRun(
        &filter, slots[i], WallClockBlockTracker::tokenGeneration(tokens[i]), &snapshot));
    u64 entry = base + (kThreads - i) * kMs;
    if (i == 0) {
      EXPECT_FALSE(snapshot.segment_advanced) << "slot 0 was deferred by both dumps";
      EXPECT_EQ(entry, snapshot.segment_start);
    } else {
      EXPECT_TRUE(snapshot.segment_advanced) << "slot " << i;
    }
  }
}

// Runs that emit() would reject without advancing keep the oldest starts; they must not
// take the cap slots from an eligible run.
TEST_F(TaskBlockSegmentsTest, RejectedRunsDoNotTakeCapSlotsFromEligibleOnes) {
  constexpr size_t kCap = 2;
  constexpr int kCrossed = 5;
  const u64 base = 10 * kMs;
  for (int i = 0; i < kCrossed; i++) {
    ThreadFilter::SlotID crossed = filter.registerThread(kTid + 200 + i);
    ASSERT_GE(crossed, 0);
    ASSERT_NE(0ULL, tracker.enterBlockedRun(&filter, crossed, OSThreadState::SLEEPING,
                                            BlockRunOwner::TASK_BLOCK, base + i * kMs));
    ThreadFilter::Slot* identity = filter.slotForId(crossed);
    ASSERT_TRUE(identity->enterContextWindow());
    ASSERT_TRUE(identity->exitContextWindow());
  }
  const u64 eligible_start = base + 20 * kMs;
  u64 token = enter(eligible_start);
  const u64 dump = eligible_start + 5 * kMs;
  RecordingSink sink;
  OpenTaskBlockSegments segments(64);
  segments.collectWithoutStacksForTest(&filter, &tracker, dump, false, kCap);
  EXPECT_EQ(1, segments.emit(&sink, &filter, &tracker, dump, false));
  ASSERT_EQ(1u, sink.segments.size());
  EXPECT_EQ(kTid, sink.segments[0].tid) << "the eligible run, not an older crossed one";
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_SEGMENTS_DEFERRED))
      << "rejected runs are not candidates, so nothing is deferred";
  EXPECT_TRUE(exitRun(token).segment_advanced);
}

// Runs that only the stack check rejects (an idle abandoned interval) keep the oldest starts.
// Without rotation by last capture they would take every cap slot at every dump.
TEST_F(TaskBlockSegmentsTest, StackRejectedRunsYieldCapSlotsToEligibleOnesAtLaterDumps) {
  constexpr size_t kCap = 2;
  constexpr int kAbandoned = 4;
  constexpr int kEligible = 3;
  const u64 base = 10 * kMs;
  std::vector<int> abandoned_tids;
  for (int i = 0; i < kAbandoned + kEligible; i++) {
    int tid = kTid + 400 + i;
    ThreadFilter::SlotID s = filter.registerThread(tid);
    ASSERT_GE(s, 0);
    ASSERT_NE(0ULL, tracker.enterBlockedRun(&filter, s, OSThreadState::SLEEPING,
                                            BlockRunOwner::TASK_BLOCK, base + i * kMs));
    if (i < kAbandoned) abandoned_tids.push_back(tid);
  }
  constexpr int kDumps = (kAbandoned + kEligible + kCap - 1) / kCap;
  RecordingSink sink;
  std::vector<int> reported;
  for (int dump = 1; dump <= kDumps; dump++) {
    const u64 now = base + 100 * kMs + dump * 10 * kMs;
    OpenTaskBlockSegments segments(64);
    segments.collectWithoutStacksForTest(&filter, &tracker, now, false, kCap, abandoned_tids);
    segments.emit(&sink, &filter, &tracker, now, false);
  }
  for (const RecordedSegment& segment : sink.segments) reported.push_back(segment.tid);
  std::sort(reported.begin(), reported.end());
  for (int i = kAbandoned; i < kAbandoned + kEligible; i++) {
    EXPECT_TRUE(std::binary_search(reported.begin(), reported.end(), kTid + 400 + i))
        << "eligible run " << i << " was starved within " << kDumps << " dumps";
  }
  for (int tid : abandoned_tids) {
    EXPECT_FALSE(std::binary_search(reported.begin(), reported.end(), tid));
  }
}

// Runs that enter after a dump must not overtake a run that dump captured: its unreported
// time starts at that dump, so it is older than theirs.
TEST_F(TaskBlockSegmentsTest, FreshRunsDoNotStarveAPreviouslyCapturedRun) {
  constexpr size_t kCap = 2;
  u64 token = enter(10 * kMs);
  const u64 first_dump = 20 * kMs;
  RecordingSink sink;
  {
    OpenTaskBlockSegments segments(64);
    segments.collectWithoutStacksForTest(&filter, &tracker, first_dump, false, kCap);
    ASSERT_EQ(1, segments.emit(&sink, &filter, &tracker, first_dump, false));
  }
  for (size_t i = 0; i < kCap; i++) {
    ThreadFilter::SlotID s = filter.registerThread(kTid + 500 + static_cast<int>(i));
    ASSERT_GE(s, 0);
    ASSERT_NE(0ULL, tracker.enterBlockedRun(&filter, s, OSThreadState::SLEEPING,
                                            BlockRunOwner::TASK_BLOCK, first_dump + (i + 1) * kMs));
  }
  const u64 second_dump = first_dump + 20 * kMs;
  {
    OpenTaskBlockSegments segments(64);
    segments.collectWithoutStacksForTest(&filter, &tracker, second_dump, false, kCap);
    EXPECT_EQ(static_cast<int>(kCap), segments.emit(&sink, &filter, &tracker, second_dump, false));
  }
  ASSERT_EQ(1 + kCap, sink.segments.size());
  const RecordedSegment* again = nullptr;
  bool oldest_fresh = false;
  bool newest_fresh = false;
  for (size_t i = 1; i < sink.segments.size(); i++) {
    if (sink.segments[i].tid == kTid) again = &sink.segments[i];
    oldest_fresh |= sink.segments[i].tid == kTid + 500;
    newest_fresh |= sink.segments[i].tid == kTid + 501;
  }
  ASSERT_NE(nullptr, again) << "fresh runs took every cap slot from the captured run";
  EXPECT_EQ(first_dump, again->event._start);
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_SEGMENTS_DEFERRED));
  EXPECT_TRUE(oldest_fresh) << "the older fresh run takes the other slot";
  EXPECT_FALSE(newest_fresh) << "the newest fresh run waits";
  EXPECT_TRUE(exitRun(token).segment_advanced);
}

// A stamp written for run A (a dump that read A before A closed) must not mark the run B that
// then opened on the same slot.
TEST_F(TaskBlockSegmentsTest, StampOfAClosedRunDoesNotMarkTheNextRunOnTheSlot) {
  u64 token_a = enter(10 * kMs);
  WallClockBlockTracker::OpenSegment a;
  ASSERT_TRUE(tracker.readOpenSegment(slot, a));
  const u64 stamp = 15 * kMs;
  exitRun(token_a);
  u64 token_b = enter(20 * kMs);
  WallClockBlockTracker::OpenSegment b;
  ASSERT_TRUE(tracker.readOpenSegment(slot, b));
  ASSERT_NE(a.generation(), b.generation());
  tracker.stampSegmentAttempt(slot, a.generation(), stamp);
  EXPECT_EQ(0u, tracker.segmentAttempt(slot, b.generation())) << "B was never captured";
  tracker.stampSegmentAttempt(slot, b.generation(), stamp + kMs);
  EXPECT_EQ(stamp + kMs, tracker.segmentAttempt(slot, b.generation()));
  exitRun(token_b);
}

// Stop captures every candidate: collect() must not cap a final dump, and emit() reports all.
TEST_F(TaskBlockSegmentsTest, FinalDumpBeyondTheCapEmitsEveryOpenSegment) {
  const int kThreads = static_cast<int>(OpenTaskBlockSegments::kCaptureCap) + 3;
  const u64 base = 10 * kMs;
  std::vector<ThreadFilter::SlotID> slots;
  for (int i = 0; i < kThreads; i++) {
    ThreadFilter::SlotID s = filter.registerThread(kTid + 300 + i);
    ASSERT_GE(s, 0);
    slots.push_back(s);
    ASSERT_NE(0ULL, tracker.enterBlockedRun(&filter, s, OSThreadState::SLEEPING,
                                            BlockRunOwner::TASK_BLOCK, base + i * kMs));
  }
  const u64 dump = base + 1000 * kMs;
  RecordingSink sink;
  {
    OpenTaskBlockSegments segments(64);
    segments.collectWithoutStacksForTest(&filter, &tracker, dump, true);
    EXPECT_EQ(kThreads, segments.emit(&sink, &filter, &tracker, dump, true));
  }
  EXPECT_EQ(static_cast<size_t>(kThreads), sink.segments.size());
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_SEGMENTS_DEFERRED));
  for (ThreadFilter::SlotID s : slots) {
    WallClockBlockTracker::OpenSegment open;
    EXPECT_FALSE(tracker.readOpenSegment(s, open)) << "stop closes every segment";
  }
}

namespace {
struct Segment {
  u64 generation;
  u64 start;
  u64 end;
};
}  // namespace

// One owner opens and exits runs while a dump thread advances their segments
// as fast as it can. Every tick of every run must be reported exactly once.
TEST_F(TaskBlockSegmentsTest, DumpRacingExitReportsEveryTickExactlyOnce) {
  constexpr int kRuns = 100000;
  std::atomic<u64> clock{1};
  std::atomic<bool> done{false};
  std::vector<Segment> dumped;
  std::vector<Segment> exited;
  std::vector<Segment> runs;
  dumped.reserve(1 << 20);

  std::thread dumper([&] {
    while (!done.load(std::memory_order_acquire)) {
      WallClockBlockTracker::OpenSegment segment;
      if (!tracker.readOpenSegment(slot, segment)) continue;
      u64 end = clock.fetch_add(1, std::memory_order_acq_rel);
      if (tracker.advanceOpenSegment(slot, segment, end, false)) {
        dumped.push_back({segment.generation(), segment.start, end});
      }
    }
  });
  for (int i = 0; i < kRuns; i++) {
    u64 start = clock.fetch_add(1, std::memory_order_acq_rel);
    u64 token = tracker.enterBlockedRun(&filter, slot, OSThreadState::SLEEPING,
                                        BlockRunOwner::TASK_BLOCK, start);
    ASSERT_NE(0ULL, token);
    for (int spin = 0; spin < (i % 64); spin++) clock.fetch_add(1, std::memory_order_relaxed);
    BlockRunSnapshot snapshot;
    u64 generation = WallClockBlockTracker::tokenGeneration(token);
    ASSERT_TRUE(tracker.snapshotAndExitBlockedRun(&filter, slot, generation, &snapshot));
    ASSERT_TRUE(snapshot.segment_claimed);
    u64 end = clock.fetch_add(1, std::memory_order_acq_rel);
    ASSERT_LT(snapshot.segment_start, end);
    exited.push_back({generation, snapshot.segment_start, end});
    runs.push_back({generation, start, end});
  }
  done.store(true, std::memory_order_release);
  dumper.join();

  std::vector<Segment> all = dumped;
  all.insert(all.end(), exited.begin(), exited.end());
  std::sort(all.begin(), all.end(), [](const Segment& a, const Segment& b) {
    return a.generation != b.generation ? a.generation < b.generation : a.start < b.start;
  });
  size_t next = 0;
  for (const Segment& run : runs) {
    u64 cursor = run.start;
    while (next < all.size() && all[next].generation == run.generation) {
      ASSERT_EQ(cursor, all[next].start) << "gap or overlap in generation " << run.generation;
      ASSERT_LT(all[next].start, all[next].end);
      cursor = all[next].end;
      next++;
    }
    ASSERT_EQ(run.end, cursor) << "generation " << run.generation << " lost its tail";
  }
  EXPECT_EQ(all.size(), next) << "a segment belongs to no run";
  EXPECT_GT(dumped.size(), 0u) << "the race was never exercised";
}

// Offset 7 of chunks 0 and 2 alias each other: a walk that dropped the chunk index
// would report the chunk-2 segment with slot 7's thread, or close only one of them.
TEST_F(TaskBlockSegmentsTest, SegmentsInLaterChunksKeepTheirGlobalSlotAndSkipUnallocatedChunks) {
  constexpr ThreadFilter::SlotID kLow = 7;
  constexpr ThreadFilter::SlotID kUnallocated = ThreadFilter::kChunkSize + 7;
  constexpr ThreadFilter::SlotID kHigh = 2 * ThreadFilter::kChunkSize + 7;
  constexpr ThreadFilter::SlotID kHighShort = kHigh + 1;
  for (ThreadFilter::SlotID expected = slot + 1; expected <= kHighShort; ++expected) {
    // Chunk 1 keeps its registry slots but gets no block chunk.
    tracker.setAllocationFailureForTest(expected >> ThreadFilter::kChunkShift == 1);
    ASSERT_EQ(expected, filter.registerThread(kTid + expected));
  }
  tracker.setAllocationFailureForTest(false);
  ASSERT_EQ(nullptr, tracker.slotForId(kUnallocated));
  ASSERT_NE(nullptr, tracker.slotForId(kHigh));

  const u64 start = 10 * kMs;
  auto enterAt = [&](ThreadFilter::SlotID id, u64 start_ticks) {
    return tracker.enterBlockedRun(&filter, id, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK,
                                   start_ticks);
  };
  ASSERT_NE(0ULL, enterAt(kLow, start));
  ASSERT_NE(0ULL, enterAt(kHigh, start + kMs));
  ASSERT_NE(0ULL, enterAt(kHighShort, start + 3 * kMs + kMs / 2));
  EXPECT_EQ(0ULL, enterAt(kUnallocated, start)) << "no segment without a block chunk";
  WallClockBlockTracker::OpenSegment segment;
  EXPECT_FALSE(tracker.readOpenSegment(kUnallocated, segment));

  RecordingSink sink;
  ASSERT_EQ(2, dump(sink, start + 4 * kMs, true));
  std::sort(sink.segments.begin(), sink.segments.end(),
            [](const RecordedSegment& a, const RecordedSegment& b) { return a.tid < b.tid; });
  EXPECT_EQ(kTid + kLow, sink.segments[0].tid);
  EXPECT_EQ(start, sink.segments[0].event._start);
  EXPECT_EQ(kTid + kHigh, sink.segments[1].tid);
  EXPECT_EQ(start + kMs, sink.segments[1].event._start);
  for (ThreadFilter::SlotID id : {kLow, kHigh, kHighShort}) {
    EXPECT_FALSE(tracker.readOpenSegment(id, segment)) << "stop closes slot " << id;
  }
}

// Offset 7 of chunks 0 and 2 alias each other. kHigh is captured but rejected (idle
// stack), so only its stamp rotates it behind kLow; a stamp that dropped the chunk
// index would land on kLow and the capped rotation would pick kHigh again.
TEST_F(TaskBlockSegmentsTest, AttemptStampsInLaterChunksKeepTheirGlobalSlot) {
  constexpr size_t kCap = 1;
  constexpr ThreadFilter::SlotID kLow = 7;
  constexpr ThreadFilter::SlotID kUnallocated = ThreadFilter::kChunkSize + 7;
  constexpr ThreadFilter::SlotID kHigh = 2 * ThreadFilter::kChunkSize + 7;
  for (ThreadFilter::SlotID expected = slot + 1; expected <= kHigh; ++expected) {
    tracker.setAllocationFailureForTest(expected >> ThreadFilter::kChunkShift == 1);
    ASSERT_EQ(expected, filter.registerThread(kTid + expected));
  }
  tracker.setAllocationFailureForTest(false);
  ASSERT_EQ(nullptr, tracker.slotForId(kUnallocated));
  tracker.stampSegmentAttempt(kUnallocated, 1, 5 * kMs);
  EXPECT_EQ(0u, tracker.segmentAttempt(kUnallocated, 1)) << "an unallocated chunk reads as never captured";

  const u64 start = 10 * kMs;
  for (ThreadFilter::SlotID id : {kLow, kHigh}) {
    ASSERT_NE(0ULL, tracker.enterBlockedRun(&filter, id, OSThreadState::SLEEPING,
                                            BlockRunOwner::TASK_BLOCK,
                                            id == kHigh ? start : start + kMs));
  }
  RecordingSink sink;
  const u64 first_dump = start + 10 * kMs;
  {
    OpenTaskBlockSegments segments(64);
    segments.collectWithoutStacksForTest(&filter, &tracker, first_dump, false, kCap,
                                         {kTid + kHigh});
    ASSERT_EQ(0, segments.emit(&sink, &filter, &tracker, first_dump, false));
  }
  WallClockBlockTracker::OpenSegment high;
  ASSERT_TRUE(tracker.readOpenSegment(kHigh, high));
  ASSERT_EQ(start, high.start) << "the rejected capture did not advance kHigh";
  const u64 second_dump = start + 20 * kMs;
  {
    OpenTaskBlockSegments segments(64);
    segments.collectWithoutStacksForTest(&filter, &tracker, second_dump, false, kCap);
    ASSERT_EQ(1, segments.emit(&sink, &filter, &tracker, second_dump, false));
  }
  ASSERT_EQ(1u, sink.segments.size());
  EXPECT_EQ(kTid + kLow, sink.segments[0].tid) << "kHigh's stamp rotates kLow in";
}

TEST(JvmtiStateShowsBlockTest, StateMatchingTheOwnedBlockIsAccepted) {
  EXPECT_TRUE(jvmtiStateShowsBlock(JVMTI_THREAD_STATE_SLEEPING, OSThreadState::SLEEPING,
                                   BlockRunOwner::JAVA));
  EXPECT_TRUE(jvmtiStateShowsBlock(JVMTI_THREAD_STATE_IN_OBJECT_WAIT, OSThreadState::OBJECT_WAIT,
                                   BlockRunOwner::JAVA));
  EXPECT_TRUE(jvmtiStateShowsBlock(JVMTI_THREAD_STATE_PARKED, OSThreadState::CONDVAR_WAIT,
                                   BlockRunOwner::TASK_BLOCK));
}

TEST(JvmtiStateShowsBlockTest, JavaObjectWaitReacquiringTheMonitorIsStillBlocked) {
  // A notified waiter sits in Object.wait as BLOCKED_ON_MONITOR_ENTER until it owns the monitor.
  EXPECT_TRUE(jvmtiStateShowsBlock(JVMTI_THREAD_STATE_BLOCKED_ON_MONITOR_ENTER,
                                   OSThreadState::OBJECT_WAIT, BlockRunOwner::JAVA));
}

TEST(JvmtiStateShowsBlockTest, MonitorEntryIsAcceptedOnlyForJavaOwnedObjectWait) {
  const jint blocked = JVMTI_THREAD_STATE_BLOCKED_ON_MONITOR_ENTER;
  EXPECT_FALSE(jvmtiStateShowsBlock(blocked, OSThreadState::OBJECT_WAIT, BlockRunOwner::JVMTI));
  EXPECT_FALSE(jvmtiStateShowsBlock(blocked, OSThreadState::OBJECT_WAIT, BlockRunOwner::NATIVE));
  EXPECT_FALSE(jvmtiStateShowsBlock(blocked, OSThreadState::SLEEPING, BlockRunOwner::JAVA));
  EXPECT_FALSE(jvmtiStateShowsBlock(blocked, OSThreadState::CONDVAR_WAIT, BlockRunOwner::JAVA));
}

TEST(JvmtiStateShowsBlockTest, ThreadThatLeftTheBlockingCallIsRejected) {
  EXPECT_FALSE(jvmtiStateShowsBlock(JVMTI_THREAD_STATE_RUNNABLE, OSThreadState::OBJECT_WAIT,
                                    BlockRunOwner::JAVA));
  EXPECT_FALSE(jvmtiStateShowsBlock(JVMTI_THREAD_STATE_PARKED, OSThreadState::SLEEPING,
                                    BlockRunOwner::JAVA));
}

// Fake stack infos follow the block state, so a parked run passes the JVMTI check.
TEST_F(TaskBlockSegmentsTest, StacklessParkedRunIsReported) {
  const u64 start = 10 * kMs;
  ASSERT_NE(0ULL, tracker.enterBlockedRun(&filter, slot, OSThreadState::CONDVAR_WAIT,
                                          BlockRunOwner::TASK_BLOCK, start));
  RecordingSink sink;
  ASSERT_EQ(1, dump(sink, start + 5 * kMs));
  EXPECT_EQ(OSThreadState::CONDVAR_WAIT, sink.segments[0].event._observedBlockingState);
}

// A notified Object.wait reacquiring its monitor shows BLOCKED_ON_MONITOR_ENTER; emit() keeps
// the Java-owned run and rejects the same state for a JVMTI-owned one.
TEST_F(TaskBlockSegmentsTest, EmitAcceptsMonitorReacquisitionOnlyForJavaOwnedObjectWait) {
  const u64 start = 10 * kMs;
  for (BlockRunOwner owner : {BlockRunOwner::JAVA, BlockRunOwner::JVMTI}) {
    u64 token = tracker.enterBlockedRun(&filter, slot, OSThreadState::OBJECT_WAIT, owner, start);
    ASSERT_NE(0ULL, token);
    const u64 dump_ticks = start + 5 * kMs;
    RecordingSink sink;
    OpenTaskBlockSegments segments(64);
    segments.collectWithoutStacksForTest(&filter, &tracker, dump_ticks);
    ASSERT_TRUE(segments.setJvmtiStateForTest(kTid, JVMTI_THREAD_STATE_BLOCKED_ON_MONITOR_ENTER));
    EXPECT_EQ(owner == BlockRunOwner::JAVA ? 1 : 0,
              segments.emit(&sink, &filter, &tracker, dump_ticks, false))
        << "owner " << static_cast<int>(owner);
    exitRun(token);
  }
}
