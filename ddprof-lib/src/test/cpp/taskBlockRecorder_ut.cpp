/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include "context_api.h"
#include "counters.h"
#include "profiler.h"
#include "taskBlockRecorder.h"
#include "taskBlockDiagnostics.h"

#include "tsc.h"
#include "vmEntry.h"

#include <atomic>
#include <chrono>
#include <climits>
#include <condition_variable>
#include <cstdio>
#include <future>
#include <memory>
#include <mutex>
#include <thread>
#include <type_traits>

static_assert(!std::is_copy_constructible<TaskBlockActivity>::value,
              "TaskBlockActivity must not duplicate its inflight decrement");
static_assert(!std::is_copy_assignable<TaskBlockActivity>::value,
              "TaskBlockActivity must not overwrite activity ownership");

class ProfilerTestAccessor {
public:
  class TaskBlockActivityStateScope {
    Profiler* _profiler;
    u64 _previous;

  public:
    TaskBlockActivityStateScope(Profiler* profiler, u64 count, bool closed)
        : _profiler(profiler),
          _previous(profiler->_task_block_activity_state.exchange(
              count | (closed ? Profiler::TASK_BLOCK_CLOSED : 0), std::memory_order_acq_rel)) {}
    ~TaskBlockActivityStateScope() {
      _profiler->_task_block_activity_state.store(_previous, std::memory_order_release);
    }
    TaskBlockActivityStateScope(const TaskBlockActivityStateScope&) = delete;
    TaskBlockActivityStateScope& operator=(const TaskBlockActivityStateScope&) = delete;
  };

  static bool omit(Profiler* p) { return p->_omit_stacktraces; }
  static void setOmit(Profiler* p, bool omit) { p->_omit_stacktraces = omit; }
  static int depth(Profiler* p) { return p->_max_stack_depth; }
  static void setDepth(Profiler* p, int depth) { p->_max_stack_depth = depth; }
  static int stripe(Profiler* p, int tid) { return p->getLockIndex(tid); }
  static CallTraceBuffer* exchangeBuffer(Profiler* p, int stripe, CallTraceBuffer* buffer) {
    CallTraceBuffer* previous = p->_calltrace_buffer[stripe];
    p->_calltrace_buffer[stripe] = buffer;
    return previous;
  }
  static SpinLock& lock(Profiler* p, int stripe) { return p->_locks[stripe]; }
  static u64 stripeWaitNs() { return Profiler::TASK_BLOCK_STRIPE_WAIT_NS; }
  static void setAfterStripeWaitCounted(void (*hook)()) {
    Profiler::RecordingStripe::afterWaitCountedForTest = hook;
  }
  static FlightRecorder& recorder(Profiler* p) { return p->_jfr; }
  static bool exchangeTaskBlockEnabled(bool enabled) {
    return Profiler::instance()->_task_block_enabled.exchange(enabled, std::memory_order_acq_rel);
  }
  static bool exchangeOmitStacktraces(bool omit) {
    Profiler* profiler = Profiler::instance();
    bool previous = profiler->_omit_stacktraces;
    profiler->_omit_stacktraces = omit;
    return previous;
  }
  static void reserveCompetingTaskBlockActivity() {
    Profiler::instance()->_task_block_activity_state.fetch_add(1, std::memory_order_acq_rel);
  }
  static int exchangeDepth(int depth) {
    int previous = Profiler::instance()->_max_stack_depth;
    Profiler::instance()->_max_stack_depth = depth;
    return previous;
  }
  static CallTraceBuffer* exchangeBuffer(int stripe, CallTraceBuffer* buffer) {
    auto*& value = Profiler::instance()->_calltrace_buffer[stripe];
    auto* previous = value;
    value = buffer;
    return previous;
  }
  static FlightRecorder& recorder() { return Profiler::instance()->_jfr; }
  static SpinLock& lock(int stripe) { return Profiler::instance()->_locks[stripe]; }
};

class FlightRecorderTestAccessor {
public:
  static SpinLock& lock(FlightRecorder& recorder) { return recorder._rec_lock; }
  static Recording* exchangeRecording(FlightRecorder& recorder, Recording* recording) {
    Recording* previous = recorder._rec;
    recorder._rec = recording;
    return previous;
  }
};

namespace {
TaskBlockDiagnosticRecord diagnosticSince(u64 cursor, TaskBlockStage stage);

std::atomic<Profiler::TaskBlockRecordResult> g_record_result{
    Profiler::TaskBlockRecordResult::RECORDED};
std::atomic<int> g_record_calls{0};

Profiler::TaskBlockRecordResult recordTaskBlockForTest(
    int tid, jthread thread, int start_depth, TaskBlockEvent* event) {
  g_record_calls.fetch_add(1, std::memory_order_relaxed);
  return g_record_result.load(std::memory_order_acquire);
}

bool isEligibleDuration(u64 start_ticks, u64 end_ticks) {
  return checkTaskBlockDuration(start_ticks, end_ticks) ==
         TaskBlockDurationCheck::ELIGIBLE;
}

u64 minEligibleEndTicks(u64 start_ticks) {
  u64 low = start_ticks + 1;
  u64 high = low;
  while (!isEligibleDuration(start_ticks, high)) {
    high = start_ticks + ((high - start_ticks) * 2);
  }
  while (low < high) {
    u64 mid = low + ((high - low) / 2);
    if (isEligibleDuration(start_ticks, mid)) {
      high = mid;
    } else {
      low = mid + 1;
    }
  }
  return low;
}

class TaskBlockRecorderTest : public ::testing::Test {
protected:
  bool previous_enabled;
  u64 diagnostic_cursor = 0;

  void SetUp() override {
    previous_enabled = ProfilerTestAccessor::exchangeTaskBlockEnabled(false);
    Counters::reset();
    diagnostic_cursor = TaskBlockDiagnostics::instance().cursor();
    initializeTaskBlockDurationThreshold();
    g_record_result.store(Profiler::TaskBlockRecordResult::RECORDED,
                          std::memory_order_release);
    g_record_calls.store(0, std::memory_order_relaxed);
    Profiler::setTaskBlockRecordOverrideForTest(recordTaskBlockForTest);
  }

  void TearDown() override {
    Profiler::setTaskBlockActivityHookForTest(nullptr);
    Profiler::setTaskBlockRecordOverrideForTest(nullptr);
    setTaskBlockFrequencySourceForTest(nullptr);
    initializeTaskBlockDurationThreshold();
    ProfilerTestAccessor::exchangeTaskBlockEnabled(previous_enabled);
    EXPECT_EQ(0, Profiler::instance()->taskBlockInflightForTest());
    Counters::reset();
  }
};

u64 uncalibratedFrequency() { return 0; }

} // namespace

TEST_F(TaskBlockRecorderTest, TraceContextIsRejectedBeforeDuration) {
  Context context{};
  context.spanId = 123;

  EXPECT_FALSE(taskBlockPassesBasicEligibility(100, 100, context));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_SKIPPED_TRACE_CONTEXT));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_SKIPPED_TOO_SHORT));
  diagnosticSince(diagnostic_cursor, TaskBlockStage::REJECT_TRACE_CONTEXT);
}

TEST_F(TaskBlockRecorderTest, DurationThresholdIncludesExactBoundary) {
  Context context{};
  u64 start_ticks = TSC::ticks();
  u64 passing_end = minEligibleEndTicks(start_ticks);

  EXPECT_TRUE(taskBlockPassesBasicEligibility(
      start_ticks, passing_end, context));
  EXPECT_FALSE(taskBlockPassesBasicEligibility(
      start_ticks, passing_end - 1, context));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_SKIPPED_TOO_SHORT));
  diagnosticSince(diagnostic_cursor, TaskBlockStage::BASIC_ELIGIBLE);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::REJECT_DURATION_BELOW_MINIMUM);
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_THRESHOLD_INVALID));
}

TEST_F(TaskBlockRecorderTest, UninitializedThresholdIsRecomputedFromTscFrequency) {
  resetTaskBlockDurationThresholdForTest();
  u64 expected_ticks = (TSC::frequency() * 1000000ULL) / NANOTIME_FREQ;
  ASSERT_GT(expected_ticks, 0ULL);
  u64 start_ticks = TSC::ticks();

  EXPECT_TRUE(isEligibleDuration(start_ticks, start_ticks + expected_ticks));
  EXPECT_FALSE(isEligibleDuration(start_ticks, start_ticks + expected_ticks - 1))
      << "the lazy fallback must enforce the 1 ms threshold, not accept every block";
}

TEST_F(TaskBlockRecorderTest, UncalibratedTscFailsClosed) {
  setTaskBlockFrequencySourceForTest(uncalibratedFrequency);
  initializeTaskBlockDurationThreshold();
  Context context{};
  u64 start_ticks = TSC::ticks();

  EXPECT_FALSE(isEligibleDuration(start_ticks, start_ticks + 1));
  EXPECT_FALSE(isEligibleDuration(start_ticks, start_ticks + NANOTIME_FREQ))
      << "an uncalibrated TSC must reject blocks of any length";
  EXPECT_EQ(TaskBlockDurationCheck::THRESHOLD_INVALID,
            checkTaskBlockDuration(start_ticks, start_ticks + NANOTIME_FREQ));
  EXPECT_FALSE(taskBlockPassesBasicEligibility(
      start_ticks, start_ticks + NANOTIME_FREQ, context));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_THRESHOLD_INVALID))
      << "an uncalibrated TSC must be visible as a disabled threshold";
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_SKIPPED_TOO_SHORT))
      << "each rejection must be counted under exactly one counter";
}

TEST_F(TaskBlockRecorderTest, ShortContentionIsNotRecordedAndDoesNotSuppressNextEvent) {
  Context context{};
  u64 start_ticks = TSC::ticks();
  u64 one_millisecond = TSC::frequency() / 1000;
  ASSERT_GT(one_millisecond, 1ULL);
  u64 passing_end = start_ticks + one_millisecond;

  EXPECT_FALSE(recordTaskBlockIfEligible(
      12345, nullptr, 0, start_ticks, passing_end - 1, context, 0, 0,
      OSThreadState::MONITOR_WAIT));
  EXPECT_EQ(0, g_record_calls.load(std::memory_order_acquire));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_SKIPPED_TOO_SHORT));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EMITTED));

  EXPECT_TRUE(recordTaskBlockIfEligible(
      12345, nullptr, 0, start_ticks, passing_end, context, 0, 0,
      OSThreadState::MONITOR_WAIT));
  EXPECT_EQ(1, g_record_calls.load(std::memory_order_acquire));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EMITTED));
}

namespace {
// Use the signal-handler shared-lock budget as the admission retry contract.
constexpr int ADMISSION_RETRY_BUDGET = SpinLock::DEFAULT_SHARED_SPIN_BUDGET;
int admission_attempts = 0;
int competing_reservations = 0;
int forced_admission_failures = 0;

void contendAdmission(Profiler::TaskBlockActivityStage stage) {
  if (stage != Profiler::TaskBlockActivityStage::BEFORE_RESERVATION_CAS) return;
  ++admission_attempts;
  if (competing_reservations < forced_admission_failures) {
    // Change the real atomic after the caller loads its expected state, exactly
    // as another exit's admission would. Each following CAS must fail. Stop
    // injecting after a finite number so the unbounded baseline also returns.
    ProfilerTestAccessor::reserveCompetingTaskBlockActivity();
    ++competing_reservations;
  }
}

void startAdmissionContention(int failures) {
  admission_attempts = 0;
  competing_reservations = 0;
  forced_admission_failures = failures;
  Profiler::setTaskBlockActivityHookForTest(contendAdmission);
}

void finishAdmissionContention() {
  Profiler::setTaskBlockActivityHookForTest(nullptr);
  for (int i = 0; i < competing_reservations; ++i) {
    Profiler::instance()->leaveTaskBlockActivity();
  }
}
} // namespace

TEST_F(TaskBlockRecorderTest, AdmissionContentionDropsWithinSharedSpinBudget) {
  startAdmissionContention(ADMISSION_RETRY_BUDGET + 1);
  bool admitted = Profiler::instance()->tryEnterTaskBlockActivity();
  if (admitted) Profiler::instance()->leaveTaskBlockActivity();
  finishAdmissionContention();

  EXPECT_FALSE(admitted);
  EXPECT_EQ(ADMISSION_RETRY_BUDGET, competing_reservations)
      << "the test must reach actual CAS contention through the entire budget";
  EXPECT_EQ(ADMISSION_RETRY_BUDGET, admission_attempts);
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_DROPPED_ADMISSION));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
  EXPECT_EQ(0, Profiler::instance()->taskBlockInflightForTest());
  EXPECT_TRUE(Profiler::instance()->beginTaskBlockRotationForTest());
  Profiler::instance()->endTaskBlockRotationForTest();
  diagnosticSince(diagnostic_cursor, TaskBlockStage::ACTIVITY_CAS_BUDGET_EXHAUSTED);
}

TEST_F(TaskBlockRecorderTest, AdmissionRetriesTransientContentionWithoutDropping) {
  for (int failures : {0, 1, ADMISSION_RETRY_BUDGET / 2}) {
    SCOPED_TRACE(failures);
    startAdmissionContention(failures);
    bool admitted = Profiler::instance()->tryEnterTaskBlockActivity();
    EXPECT_EQ(competing_reservations + (admitted ? 1 : 0),
              Profiler::instance()->taskBlockInflightForTest());
    if (admitted) Profiler::instance()->leaveTaskBlockActivity();
    finishAdmissionContention();

    EXPECT_TRUE(admitted);
    EXPECT_EQ(failures, competing_reservations);
    EXPECT_GT(admission_attempts, failures);
    EXPECT_LE(admission_attempts, ADMISSION_RETRY_BUDGET);
    EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_DROPPED_ADMISSION));
    EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
    EXPECT_EQ(0, Profiler::instance()->taskBlockInflightForTest());
  }
  diagnosticSince(diagnostic_cursor, TaskBlockStage::ACTIVITY_ADMITTED);
}

TEST_F(TaskBlockRecorderTest, AdmissionBudgetDropStillCompletesExitLifecycle) {
  constexpr int tid = 12345;
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  filter.setBlockTracker(&tracker);
  filter.init("", true);
  ThreadFilter::SlotID slot_id = filter.registerThread(tid);
  ASSERT_GE(slot_id, 0);
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(tid), ProfiledThread::deleteForTest);
  current->setFilterSlotId(slot_id);
  Context context{};
  ASSERT_EQ(TaskBlockDurationCheck::ELIGIBLE, checkTaskBlockDuration(1, TSC::ticks()));
  ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
  u64 token = tracker.enterBlockedRun(
      &filter, slot_id, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK);
  ASSERT_NE(0ULL, token);
  ASSERT_TRUE(current->taskBlockEnter(token, 1, context));

  startAdmissionContention(ADMISSION_RETRY_BUDGET + 1);
  bool recorded = recordTaskBlockAtExit(
      current.get(), &filter, &tracker, nullptr, 0, token, 0, 0);
  finishAdmissionContention();

  EXPECT_FALSE(recorded);
  EXPECT_EQ(ADMISSION_RETRY_BUDGET, admission_attempts);
  EXPECT_EQ(ADMISSION_RETRY_BUDGET, competing_reservations);
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_DROPPED_ADMISSION));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
  EXPECT_EQ(0, g_record_calls.load(std::memory_order_acquire));
  EXPECT_EQ(0, Profiler::instance()->taskBlockInflightForTest());
  EXPECT_EQ(BlockRunOwner::NONE, tracker.slotForId(slot_id)->activeBlockOwner());
  EXPECT_EQ(OSThreadState::UNKNOWN, tracker.slotForId(slot_id)->activeBlockState());

  token = tracker.enterBlockedRun(
      &filter, slot_id, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK);
  ASSERT_NE(0ULL, token);
  ASSERT_TRUE(current->taskBlockEnter(token, 1, context));
  EXPECT_TRUE(recordTaskBlockAtExit(
      current.get(), &filter, &tracker, nullptr, 0, token, 0, 0));
  EXPECT_EQ(1, g_record_calls.load(std::memory_order_acquire));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EMITTED));
  EXPECT_EQ(0, Profiler::instance()->taskBlockInflightForTest());
  diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_ACTIVITY_REJECTED);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_MATCHED_AND_CLEARED);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::ACTIVITY_REUSED);
}

TEST_F(TaskBlockRecorderTest, RotationRejectsNewActivity) {
  Profiler* profiler = Profiler::instance();
  profiler->beginTaskBlockRotationForTest();

  EXPECT_FALSE(profiler->tryEnterTaskBlockActivity());
  TaskBlockActivity activity;
  EXPECT_FALSE(activity.active());
  EXPECT_EQ(2, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_DROPPED_ADMISSION));

  profiler->endTaskBlockRotationForTest();
  ASSERT_TRUE(profiler->tryEnterTaskBlockActivity());
  profiler->leaveTaskBlockActivity();
  diagnosticSince(diagnostic_cursor, TaskBlockStage::ACTIVITY_CLOSED_INITIAL);
}

class AbandonedTaskBlockTest : public TaskBlockRecorderTest {
protected:
  static constexpr int kTid = 22201;
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  ThreadFilter::SlotID slot_id = -1;
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current{
      nullptr, ProfiledThread::deleteForTest};

  void SetUp() override {
    TaskBlockRecorderTest::SetUp();
    filter.setBlockTracker(&tracker);
    filter.init("", true);
    slot_id = filter.registerThread(kTid);
    ASSERT_GE(slot_id, 0);
    current.reset(ProfiledThread::forTid(kTid));
    current->setFilterSlotId(slot_id);
  }

  // Arms a TASK_BLOCK run and its TLS interval, as beginTaskBlock0 does.
  u64 beginTaskBlock() {
    u64 token = tracker.enterBlockedRun(
        &filter, slot_id, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK);
    Context context{};
    if (token == 0 || !current->taskBlockEnter(token, TSC::ticks(), context)) {
      return 0;
    }
    return token;
  }

  BlockRunOwner owner() {
    return tracker.slotForId(slot_id)->activeBlockOwner();
  }
};

TEST_F(AbandonedTaskBlockTest, AbandonedIntervalIsClearedAndItsRunClosed) {
  u64 abandoned = beginTaskBlock();
  ASSERT_NE(0ULL, abandoned);
  ASSERT_EQ(0ULL, beginTaskBlock())
      << "precondition: a pending interval blocks the next begin";

  EXPECT_TRUE(recoverAbandonedTaskBlock(current.get(), &tracker, slot_id));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_RECOVERED_ABANDONED));
  EXPECT_EQ(BlockRunOwner::NONE, owner())
      << "the abandoned TASK_BLOCK run must stop suppressing wall-clock signals";
  u64 ignored_ticks = 0;
  Context ignored_context{};
  EXPECT_FALSE(current->taskBlockExit(abandoned, ignored_ticks, ignored_context))
      << "the abandoned token must no longer close an interval";

  u64 next = beginTaskBlock();
  EXPECT_NE(0ULL, next) << "recovery must let the thread arm a new interval";
  EXPECT_NE(abandoned, next);
  EXPECT_EQ(BlockRunOwner::TASK_BLOCK, owner());
}

TEST_F(AbandonedTaskBlockTest, NothingPendingIsNotCounted) {
  EXPECT_FALSE(recoverAbandonedTaskBlock(current.get(), &tracker, slot_id));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_RECOVERED_ABANDONED));
}

TEST_F(AbandonedTaskBlockTest, NonDecodableTokenIsDroppedWithoutClosingARun) {
  // decodeBlockRunToken() rejects a non-zero token whose generation is 0.
  // Its slot bits must be non-zero for the token itself to be non-zero, so
  // use a non-zero slot that holds a live TASK_BLOCK run.
  ThreadFilter::SlotID other_slot = filter.registerThread(kTid + 1);
  ASSERT_GE(other_slot, 0);
  ThreadFilter::SlotID target = slot_id != 0 ? slot_id : other_slot;
  u64 live = tracker.enterBlockedRun(
      &filter, target, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK);
  ASSERT_NE(0ULL, live);
  u64 corrupt = WallClockBlockTracker::encodeBlockRunToken(target, 0);
  ASSERT_NE(0ULL, corrupt);
  ThreadFilter::SlotID ignored_slot = -1;
  u64 ignored_generation = 0;
  ASSERT_FALSE(WallClockBlockTracker::decodeBlockRunToken(
      corrupt, ignored_slot, ignored_generation));
  Context context{};
  ASSERT_TRUE(current->taskBlockEnter(corrupt, TSC::ticks(), context));

  EXPECT_TRUE(recoverAbandonedTaskBlock(current.get(), &tracker, target));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_RECOVERED_ABANDONED));
  EXPECT_EQ(BlockRunOwner::TASK_BLOCK, tracker.slotForId(target)->activeBlockOwner())
      << "a non-decodable token must not close any run";
  u64 ignored_ticks = 0;
  Context ignored_context{};
  EXPECT_FALSE(current->taskBlockExit(corrupt, ignored_ticks, ignored_context))
      << "the non-decodable token must be dropped from TLS";
  EXPECT_TRUE(tracker.exitBlockedRun(
      target, WallClockBlockTracker::tokenGeneration(live)));
}

TEST_F(AbandonedTaskBlockTest, NewerRunOnSlotIsNotClosed) {
  u64 abandoned = beginTaskBlock();
  ASSERT_NE(0ULL, abandoned);
  // A registry reset clears the run but not the TLS token; a later run on
  // the same slot then gets a newer generation.
  tracker.resetSlot(slot_id);
  u64 newer = tracker.enterBlockedRun(
      &filter, slot_id, OSThreadState::SLEEPING, BlockRunOwner::JAVA);
  ASSERT_NE(0ULL, newer);

  EXPECT_TRUE(recoverAbandonedTaskBlock(current.get(), &tracker, slot_id));
  EXPECT_EQ(BlockRunOwner::JAVA, owner())
      << "the generation check must leave a newer run untouched";
  EXPECT_TRUE(tracker.exitBlockedRun(
      slot_id, WallClockBlockTracker::tokenGeneration(newer)));
}

TEST_F(AbandonedTaskBlockTest, RunOnAnotherSlotIsNotClosed) {
  u64 abandoned = beginTaskBlock();
  ASSERT_NE(0ULL, abandoned);
  ThreadFilter::SlotID other_slot = filter.registerThread(kTid + 1);
  ASSERT_GE(other_slot, 0);
  ASSERT_NE(slot_id, other_slot);

  // The thread now resolves to other_slot, so slot_id may belong to another
  // thread and must not be touched.
  EXPECT_TRUE(recoverAbandonedTaskBlock(current.get(), &tracker, other_slot));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_RECOVERED_ABANDONED));
  EXPECT_EQ(BlockRunOwner::TASK_BLOCK, owner());
  u64 ignored_ticks = 0;
  Context ignored_context{};
  EXPECT_FALSE(current->taskBlockExit(abandoned, ignored_ticks, ignored_context))
      << "the TLS interval is cleared even when its run is not closed";
  EXPECT_TRUE(tracker.exitBlockedRun(
      slot_id, WallClockBlockTracker::tokenGeneration(abandoned)));
}

TEST_F(TaskBlockRecorderTest, InflightAccessorPreservesWideCountsAndMasksClosure) {
  Profiler* profiler = Profiler::instance();
  const u64 counts[] = {0, INT_MAX, static_cast<u64>(INT_MAX) + 1, (1ULL << 32) + 7,
                        (1ULL << 62) + 9};
  for (u64 count : counts) {
    for (bool closed : {false, true}) {
      ProfilerTestAccessor::TaskBlockActivityStateScope state(profiler, count, closed);
      EXPECT_EQ(closed, profiler->taskBlockRotationActiveForTest());
      EXPECT_EQ(count, profiler->taskBlockInflightForTest());
    }
  }
}

TEST_F(TaskBlockRecorderTest, RotationWaitsForInflightActivity) {
  Profiler* profiler = Profiler::instance();
  ASSERT_TRUE(profiler->tryEnterTaskBlockActivity());
  ASSERT_EQ(1, profiler->taskBlockInflightForTest());

  std::atomic<bool> rotation_returned{false};
  std::thread rotation([&]() {
    profiler->beginTaskBlockRotationForTest();
    rotation_returned.store(true, std::memory_order_release);
    profiler->endTaskBlockRotationForTest();
  });

  auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
  while (!profiler->taskBlockRotationActiveForTest() &&
         std::chrono::steady_clock::now() < deadline) {
    std::this_thread::yield();
  }

  bool rotation_active = profiler->taskBlockRotationActiveForTest();
  EXPECT_TRUE(rotation_active);
  EXPECT_EQ(1, profiler->taskBlockInflightForTest());
  EXPECT_FALSE(rotation_returned.load(std::memory_order_acquire));
  if (rotation_active) {
    bool entered = profiler->tryEnterTaskBlockActivity();
    EXPECT_FALSE(entered);
    if (entered) profiler->leaveTaskBlockActivity();
  }

  profiler->leaveTaskBlockActivity();
  rotation.join();

  EXPECT_TRUE(rotation_returned.load(std::memory_order_acquire));
  EXPECT_FALSE(profiler->taskBlockRotationActiveForTest());
  EXPECT_EQ(0, profiler->taskBlockInflightForTest());
  ASSERT_TRUE(profiler->tryEnterTaskBlockActivity());
  profiler->leaveTaskBlockActivity();
}

TEST_F(TaskBlockRecorderTest, RotationTimesOutOnStuckInflightActivity) {
  Profiler* profiler = Profiler::instance();
  ASSERT_TRUE(profiler->tryEnterTaskBlockActivity()); // leaked on purpose: simulates a stuck recorder
  ASSERT_EQ(1, profiler->taskBlockInflightForTest());

  auto start = std::chrono::steady_clock::now();
  bool result = profiler->beginTaskBlockRotationForTest();
  auto elapsed = std::chrono::steady_clock::now() - start;

  EXPECT_FALSE(result);
  // Lower bound is deliberately looser than the 200ms timeout to avoid flakiness
  // from clock/scheduling jitter around the deadline boundary.
  EXPECT_GE(elapsed, std::chrono::milliseconds(150));
  EXPECT_LT(elapsed, std::chrono::milliseconds(2000)); // sanity bound, not a tight timing assertion
  EXPECT_FALSE(profiler->taskBlockRotationActiveForTest());
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_ROTATION_TIMEOUT));

  profiler->leaveTaskBlockActivity(); // clean up the leaked inflight count for later tests
  ASSERT_EQ(0, profiler->taskBlockInflightForTest());
}

TEST_F(TaskBlockRecorderTest, RotationRejectsEndWithoutStrandingLifecycle) {
  constexpr int tid = 12345;
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  filter.setBlockTracker(&tracker);
  filter.init("", true);
  ThreadFilter::SlotID slot_id = filter.registerThread(tid);
  ASSERT_GE(slot_id, 0);

  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(tid), ProfiledThread::deleteForTest);
  current->setFilterSlotId(slot_id);
  u64 token = tracker.enterBlockedRun(
      &filter, slot_id, OSThreadState::SLEEPING, BlockRunOwner::JAVA);
  ASSERT_NE(0ULL, token);
  Context context{};
  ASSERT_TRUE(current->taskBlockEnter(token, TSC::ticks(), context));

  Profiler* profiler = Profiler::instance();
  profiler->beginTaskBlockRotationForTest();
  std::future<bool> result = std::async(std::launch::async, [&]() {
    return recordTaskBlockAtExit(
        current.get(), &filter, &tracker, nullptr, 1, token, 0, 0);
  });

  std::future_status status = result.wait_for(std::chrono::seconds(1));
  bool returned_during_rotation = status == std::future_status::ready;
  EXPECT_TRUE(returned_during_rotation);
  if (returned_during_rotation) {
    WallClockBlockTracker::BlockState* slot = tracker.slotForId(slot_id);
    EXPECT_NE(nullptr, slot);
    if (slot != nullptr) {
      EXPECT_EQ(BlockRunOwner::NONE, slot->activeBlockOwner());
      EXPECT_EQ(OSThreadState::UNKNOWN, slot->activeBlockState());
    }

    u64 next_token = tracker.enterBlockedRun(
        &filter, slot_id, OSThreadState::SLEEPING, BlockRunOwner::JAVA);
    EXPECT_NE(0ULL, next_token);
    EXPECT_TRUE(current->taskBlockEnter(next_token, TSC::ticks(), context));
    u64 ignored_ticks = 0;
    Context ignored_context{};
    EXPECT_TRUE(current->taskBlockExit(
        next_token, ignored_ticks, ignored_context));
    EXPECT_TRUE(tracker.exitBlockedRun(
        slot_id, WallClockBlockTracker::tokenGeneration(next_token)));
  }

  profiler->endTaskBlockRotationForTest();
  EXPECT_FALSE(result.get());
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
  diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_ACTIVITY_REJECTED);
}

TEST_F(TaskBlockRecorderTest, SpanActivatedBeforeExitRejectsTheInterval) {
  ProfiledThread* current = ProfiledThread::initCurrentThreadSignalSafe();
  ASSERT_NE(nullptr, current);
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  filter.setBlockTracker(&tracker);
  filter.init("", true);
  ThreadFilter::SlotID slot_id = filter.registerThread(current->tid());
  ASSERT_GE(slot_id, 0);
  current->setFilterSlotId(slot_id);
  ContextApi::initializeContextTLS(current);
  ASSERT_TRUE(isEligibleDuration(1, TSC::ticks()));
  ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
  u64 token = tracker.enterBlockedRun(
      &filter, slot_id, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK);
  ASSERT_NE(0ULL, token);
  Context untraced{};
  ASSERT_TRUE(current->taskBlockEnter(token, 1, untraced));

  auto* record = current->getOtelContextRecord();
  record->span_id[7] = 0x77;
  __atomic_store_n(&record->valid, 1, __ATOMIC_RELEASE);
  bool recorded = recordTaskBlockAtExit(current, &filter, &tracker, nullptr, 0, token, 0, 0);
  __atomic_store_n(&record->valid, 0, __ATOMIC_RELEASE);
  record->span_id[7] = 0;
  ProfiledThread::release();

  EXPECT_FALSE(recorded);
  EXPECT_EQ(0, g_record_calls.load(std::memory_order_acquire));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_SKIPPED_TRACE_CONTEXT));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EMITTED));
  EXPECT_EQ(BlockRunOwner::NONE, tracker.slotForId(slot_id)->activeBlockOwner());
  diagnosticSince(diagnostic_cursor, TaskBlockStage::REJECT_TRACE_CONTEXT);
}

TEST_F(TaskBlockRecorderTest, StaleCachedFilterSlotIsSelfHealedBeforeExit) {
  constexpr int tid1 = 22101;
  constexpr int tid2 = 22102;
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  filter.setBlockTracker(&tracker);
  filter.init("", true);
  ThreadFilter::SlotID slot1 = filter.registerThread(tid1);
  ThreadFilter::SlotID slot2 = filter.registerThread(tid2);
  ASSERT_GE(slot1, 0);
  ASSERT_GE(slot2, 0);
  ASSERT_NE(slot1, slot2);

  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(tid1), ProfiledThread::deleteForTest);
  current->setFilterSlotId(slot1);

  u64 token = tracker.enterBlockedRun(
      &filter, slot1, OSThreadState::SLEEPING, BlockRunOwner::JAVA);
  ASSERT_NE(0ULL, token);

  // Simulate a TLS cache that drifted away from the slot that actually holds
  // this tid's live block run, e.g. another code path re-registered tid1's
  // central registry entry without updating this thread's own TLS cache.
  current->setFilterSlotId(slot2);

  Context context{};
  u64 start_ticks = TSC::ticks();
  finishTaskBlockAtExit(current.get(), &filter, &tracker, nullptr, 0, token,
                        start_ticks, context, 0, 0);

  EXPECT_EQ(slot1, current->filterSlotId())
      << "a stale cached slot must be self-healed back to the registry's "
         "actual slot for this tid before being compared against the token";
  WallClockBlockTracker::BlockState* slot = tracker.slotForId(slot1);
  ASSERT_NE(nullptr, slot);
  EXPECT_EQ(BlockRunOwner::NONE, slot->activeBlockOwner())
      << "the live block run must still be cleared once the stale slot is "
         "healed, instead of being stranded by a spurious slot mismatch";
  diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_VALIDATION_BEGIN);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_MATCHED_AND_CLEARED);
}

TEST_F(TaskBlockRecorderTest, RotationRejectsParkExitWithoutBlockingOrStranding) {
  constexpr int tid = 12346;
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  filter.setBlockTracker(&tracker);
  filter.init("", true);
  ThreadFilter::SlotID slot_id = filter.registerThread(tid);
  ASSERT_GE(slot_id, 0);

  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(tid), ProfiledThread::deleteForTest);
  current->setFilterSlotId(slot_id);
  Context context{};
  ASSERT_TRUE(current->parkEnter(TSC::ticks(), context));
  u64 token = tracker.enterBlockedRun(
      &filter, slot_id, OSThreadState::CONDVAR_WAIT, BlockRunOwner::JAVA);
  ASSERT_NE(0ULL, token);
  current->setParkBlockToken(token);

  Profiler* profiler = Profiler::instance();
  profiler->beginTaskBlockRotationForTest();
  std::future<bool> result = std::async(std::launch::async, [&]() {
    u64 start_ticks = 0;
    u64 exit_token = 0;
    Context exit_context{};
    if (!current->parkExit(start_ticks, exit_context, exit_token)) return true;
    return finishTaskBlockAtExit(
        current.get(), &filter, &tracker, nullptr, 1, exit_token, start_ticks,
        exit_context, 0, 0);
  });

  EXPECT_EQ(std::future_status::ready,
            result.wait_for(std::chrono::seconds(1)));
  WallClockBlockTracker::BlockState* slot = tracker.slotForId(slot_id);
  ASSERT_NE(nullptr, slot);
  EXPECT_EQ(BlockRunOwner::NONE, slot->activeBlockOwner());
  EXPECT_EQ(OSThreadState::UNKNOWN, slot->activeBlockState());
  EXPECT_TRUE(current->parkEnter(TSC::ticks(), context));
  u64 ignored_ticks = 0;
  u64 ignored_token = 0;
  Context ignored_context{};
  EXPECT_TRUE(current->parkExit(
      ignored_ticks, ignored_context, ignored_token));

  profiler->endTaskBlockRotationForTest();
  EXPECT_FALSE(result.get());
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
}

TEST_F(TaskBlockRecorderTest,
       RotationRejectsMonitorExitWithoutBlockingOrStranding) {
  constexpr int tid = 12347;
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  filter.setBlockTracker(&tracker);
  filter.init("", true);
  ThreadFilter::SlotID slot_id = filter.registerThread(tid);
  ASSERT_GE(slot_id, 0);

  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(tid), ProfiledThread::deleteForTest);
  current->setFilterSlotId(slot_id);
  Context context{};
  ASSERT_TRUE(current->monitorEnter(
      TSC::ticks(), context, 7, OSThreadState::OBJECT_WAIT));
  u64 token = tracker.enterBlockedRun(
      &filter, slot_id, OSThreadState::OBJECT_WAIT, BlockRunOwner::JVMTI);
  ASSERT_NE(0ULL, token);
  current->setMonitorBlockToken(token);

  Profiler* profiler = Profiler::instance();
  profiler->beginTaskBlockRotationForTest();
  std::future<bool> result = std::async(std::launch::async, [&]() {
    u64 start_ticks = 0;
    u64 blocker = 0;
    u64 exit_token = 0;
    Context exit_context{};
    if (!current->monitorExit(OSThreadState::OBJECT_WAIT, start_ticks,
                              exit_context, blocker, exit_token)) {
      return true;
    }
    return finishTaskBlockAtExit(
        current.get(), &filter, &tracker, nullptr, 0, exit_token, start_ticks,
        exit_context, blocker, 0);
  });

  EXPECT_EQ(std::future_status::ready,
            result.wait_for(std::chrono::seconds(1)));
  WallClockBlockTracker::BlockState* slot = tracker.slotForId(slot_id);
  ASSERT_NE(nullptr, slot);
  EXPECT_EQ(BlockRunOwner::NONE, slot->activeBlockOwner());
  EXPECT_EQ(OSThreadState::UNKNOWN, slot->activeBlockState());
  EXPECT_TRUE(current->monitorEnter(
      TSC::ticks(), context, 8, OSThreadState::MONITOR_WAIT));
  current->clearMonitorBlock();

  profiler->endTaskBlockRotationForTest();
  EXPECT_FALSE(result.get());
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
}

TEST_F(TaskBlockRecorderTest, StackCaptureFailureIsCountedAndActivityReleased) {
  g_record_result.store(Profiler::TaskBlockRecordResult::STACK_CAPTURE_FAILED,
                        std::memory_order_release);
  Context context{};
  u64 start_ticks = TSC::ticks();
  u64 end_ticks = minEligibleEndTicks(start_ticks);

  EXPECT_FALSE(recordTaskBlockIfEligible(
      123, nullptr, 0, start_ticks, end_ticks, context, 0, 0,
      OSThreadState::SLEEPING));

  EXPECT_EQ(1, g_record_calls.load(std::memory_order_relaxed));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EMITTED));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_STACK_CAPTURE_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_SKIPPED_TRACE_CONTEXT));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_SKIPPED_TOO_SHORT));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
  EXPECT_EQ(0, Profiler::instance()->taskBlockInflightForTest());
  ASSERT_TRUE(Profiler::instance()->tryEnterTaskBlockActivity());
  Profiler::instance()->leaveTaskBlockActivity();
  diagnosticSince(diagnostic_cursor, TaskBlockStage::TERMINAL_STACK_CAPTURE_FAILED);
}

TEST_F(TaskBlockRecorderTest, RecordFailureIsCountedAndActivityReleased) {
  g_record_result.store(Profiler::TaskBlockRecordResult::RECORD_FAILED,
                        std::memory_order_release);
  Context context{};
  u64 start_ticks = TSC::ticks();
  u64 end_ticks = minEligibleEndTicks(start_ticks);

  EXPECT_FALSE(recordTaskBlockIfEligible(
      123, nullptr, 0, start_ticks, end_ticks, context, 0, 0,
      OSThreadState::SLEEPING));

  EXPECT_EQ(1, g_record_calls.load(std::memory_order_relaxed));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EMITTED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_STACK_CAPTURE_FAILED));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_SKIPPED_TRACE_CONTEXT));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_SKIPPED_TOO_SHORT));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
  EXPECT_EQ(0, Profiler::instance()->taskBlockInflightForTest());
  ASSERT_TRUE(Profiler::instance()->tryEnterTaskBlockActivity());
  Profiler::instance()->leaveTaskBlockActivity();
}

namespace {
struct AdmissionBarrier {
  std::mutex mutex;
  std::condition_variable changed;
  int reached = 0;
  int resumed = 0;

  void pause() {
    std::unique_lock<std::mutex> lock(mutex);
    int stage = ++reached;
    changed.notify_all();
    changed.wait(lock, [&] { return resumed >= stage; });
  }
  bool await(int stage) {
    std::unique_lock<std::mutex> lock(mutex);
    return changed.wait_for(lock, std::chrono::seconds(5), [&] { return reached >= stage; });
  }
  void resume(int stage) {
    std::lock_guard<std::mutex> lock(mutex);
    resumed = stage;
    changed.notify_all();
  }
};
AdmissionBarrier* admission_barrier = nullptr;
void pauseAdmission(Profiler::TaskBlockActivityStage stage) {
  if (stage == Profiler::TaskBlockActivityStage::BEFORE_RESERVATION ||
      stage == Profiler::TaskBlockActivityStage::AFTER_RESERVATION) admission_barrier->pause();
}
void pauseReservationAndClosure(Profiler::TaskBlockActivityStage stage) {
  if (stage == Profiler::TaskBlockActivityStage::AFTER_RESERVATION ||
      stage == Profiler::TaskBlockActivityStage::AFTER_CLOSURE) admission_barrier->pause();
}
void pauseExitAcrossRestart(Profiler::TaskBlockActivityStage stage) {
  if (stage == Profiler::TaskBlockActivityStage::BEFORE_RESERVATION ||
      stage == Profiler::TaskBlockActivityStage::AFTER_EXIT) admission_barrier->pause();
}
} // namespace

TEST_F(TaskBlockRecorderTest, ClosedAndDrainedRotationCannotGainAReservation) {
  Profiler* profiler = Profiler::instance();
  AdmissionBarrier barrier;
  admission_barrier = &barrier;
  Profiler::setTaskBlockActivityHookForTest(pauseAdmission);
  bool entered = true;
  std::thread recorder([&] {
    entered = profiler->tryEnterTaskBlockActivity();
    if (entered) profiler->leaveTaskBlockActivity();
  });
  bool before_reservation = barrier.await(1);
  EXPECT_TRUE(before_reservation);
  bool drained = profiler->beginTaskBlockRotationForTest();
  EXPECT_TRUE(drained);
  barrier.resume(1);
  bool after_reservation = barrier.await(2);
  EXPECT_TRUE(after_reservation);
  EXPECT_TRUE(profiler->taskBlockRotationActiveForTest());
  EXPECT_EQ(0, profiler->taskBlockInflightForTest())
      << "a drained, closed recording must not acquire even a transient reservation";
  barrier.resume(2);
  recorder.join();
  EXPECT_FALSE(entered);
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_DROPPED_ADMISSION));
  profiler->endTaskBlockRotationForTest();
  Profiler::setTaskBlockActivityHookForTest(nullptr);
  admission_barrier = nullptr;
  diagnosticSince(diagnostic_cursor, TaskBlockStage::ACTIVITY_CLOSED_DURING_CAS);
}

// Access only configuration and locks; failure tests execute recordTaskBlock(),
// captureJVMTIFrames(), and FlightRecorder's real rejection paths.
class VMTestAccessor {
public:
  static jvmtiEnv* exchangeJvmti(jvmtiEnv* env) {
    jvmtiEnv* previous = VM::_jvmti;
    VM::_jvmti = env;
    return previous;
  }
};

class TaskBlockRealRecorderTest : public ::testing::Test {
protected:
  static constexpr int kTid = 123;
  Profiler* profiler = Profiler::instance();
  bool previous_omit;
  int previous_depth;
  CallTraceBuffer buffer{};
  CallTraceBuffer* previous_buffer;
  int stripe;

  void SetUp() override {
    Counters::reset();
    initializeTaskBlockDurationThreshold();
    Profiler::setTaskBlockRecordOverrideForTest(nullptr);
    previous_omit = ProfilerTestAccessor::omit(profiler);
    previous_depth = ProfilerTestAccessor::depth(profiler);
    stripe = ProfilerTestAccessor::stripe(profiler, kTid);
    previous_buffer = ProfilerTestAccessor::exchangeBuffer(profiler, stripe, &buffer);
    ProfilerTestAccessor::setDepth(profiler, 1);
    ProfilerTestAccessor::setOmit(profiler, false);
  }

  void TearDown() override {
    ProfilerTestAccessor::setOmit(profiler, previous_omit);
    ProfilerTestAccessor::setDepth(profiler, previous_depth);
    ProfilerTestAccessor::exchangeBuffer(profiler, stripe, previous_buffer);
    EXPECT_EQ(0, profiler->taskBlockInflightForTest());
    // Assert every stripe, including fallback stripes, is released by failure.
    for (int index = 0; index < CONCURRENCY_LEVEL; ++index) {
      bool acquired = ProfilerTestAccessor::lock(profiler, index).tryLock();
      EXPECT_TRUE(acquired) << "leaked stripe " << index;
      if (acquired) ProfilerTestAccessor::lock(profiler, index).unlock();
    }
    Counters::reset();
  }

  bool record() {
    Context context{};
    u64 start = TSC::ticks();
    return recordTaskBlockIfEligible(kTid, nullptr, 0, start, minEligibleEndTicks(start),
                                     context, 0, 0, OSThreadState::SLEEPING);
  }
};

TEST_F(TaskBlockRealRecorderTest, JvmtiStackFailureReleasesStripeAndCountsExactlyOnce) {
  jvmtiInterface_1_ functions{};
  functions.GetStackTrace = [](jvmtiEnv*, jthread, jint, jint, jvmtiFrameInfo*, jint*) -> jvmtiError {
    return JVMTI_ERROR_INTERNAL;
  };
  jvmtiEnv env{&functions};
  jvmtiEnv* previous = VMTestAccessor::exchangeJvmti(&env);
  EXPECT_FALSE(record());
  VMTestAccessor::exchangeJvmti(previous);
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_STACK_CAPTURE_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EMITTED));
}

TEST_F(TaskBlockRealRecorderTest, MissingStackBufferReleasesStripeAndCountsExactlyOnce) {
  ProfilerTestAccessor::exchangeBuffer(profiler, stripe, nullptr);
  EXPECT_FALSE(record());
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_STACK_CAPTURE_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
}

TEST_F(TaskBlockRealRecorderTest, ContendedStripesFailWithoutCapturingStack) {
  for (int index = 0; index < CONCURRENCY_LEVEL; ++index) {
    ProfilerTestAccessor::lock(profiler, index).lock();
  }
  u64 start = OS::nanotime();
  EXPECT_FALSE(record());
  u64 elapsed = OS::nanotime() - start;
  for (int index = 0; index < CONCURRENCY_LEVEL; ++index) {
    ProfilerTestAccessor::lock(profiler, index).unlock();
  }
  EXPECT_GE(elapsed, ProfilerTestAccessor::stripeWaitNs());
  // 50 ms: catches a unit error in the budget, with margin for sanitizer builds.
  EXPECT_LT(elapsed, 50ULL * 1000 * 1000);
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_STRIPE_WAITED));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_STACK_CAPTURE_FAILED));
}

TEST_F(TaskBlockRealRecorderTest, ContendedStripeReleasedWithinBudgetIsRecorded) {
  auto output = std::unique_ptr<FILE, int (*)(FILE*)>(tmpfile(), fclose);
  ASSERT_NE(nullptr, output);
  auto recording = std::make_unique<Recording>(fileno(output.get()));
  FlightRecorder& recorder = ProfilerTestAccessor::recorder(profiler);
  struct RecordingRestorer {
    FlightRecorder& recorder;
    Recording* previous;
    ~RecordingRestorer() { FlightRecorderTestAccessor::exchangeRecording(recorder, previous); }
  } restore{recorder, FlightRecorderTestAccessor::exchangeRecording(recorder, recording.get())};
  ProfilerTestAccessor::setOmit(profiler, true);

  // The candidates are the home stripe, then +1, then +1+2 (see RecordingStripe).
  static SpinLock* released;
  int candidates[] = {stripe, (stripe + 1) % CONCURRENCY_LEVEL, (stripe + 3) % CONCURRENCY_LEVEL};
  for (int index : candidates) ProfilerTestAccessor::lock(profiler, index).lock();
  released = &ProfilerTestAccessor::lock(profiler, candidates[2]);
  // Runs on this thread right after the first pass failed: the retry then finds a free stripe.
  ProfilerTestAccessor::setAfterStripeWaitCounted([] { released->unlock(); });
  bool recorded_in_budget = record();
  ProfilerTestAccessor::setAfterStripeWaitCounted(nullptr);
  ProfilerTestAccessor::lock(profiler, candidates[0]).unlock();
  ProfilerTestAccessor::lock(profiler, candidates[1]).unlock();

  EXPECT_TRUE(recorded_in_budget);
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EMITTED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_STRIPE_WAITED));
}

TEST_F(TaskBlockRealRecorderTest, UncontendedRecordDoesNotCountStripeWait) {
  ProfilerTestAccessor::setOmit(profiler, true);
  EXPECT_FALSE(record()); // no recording installed: fails after taking a free stripe
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_STRIPE_WAITED));
}

TEST_F(TaskBlockRealRecorderTest, ClosedRotationDropsWithoutWaitingForStripes) {
  for (int index = 0; index < CONCURRENCY_LEVEL; ++index) {
    ProfilerTestAccessor::lock(profiler, index).lock();
  }
  {
    ProfilerTestAccessor::TaskBlockActivityStateScope closed(profiler, 0, true);
    EXPECT_FALSE(record());
  }
  for (int index = 0; index < CONCURRENCY_LEVEL; ++index) {
    ProfilerTestAccessor::lock(profiler, index).unlock();
  }
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_STRIPE_WAITED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
}

TEST_F(TaskBlockRealRecorderTest, InactiveRecorderReleasesStripeAndCountsExactlyOnce) {
  ProfilerTestAccessor::setOmit(profiler, true);
  EXPECT_FALSE(record());
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_STACK_CAPTURE_FAILED));
}

TEST_F(TaskBlockRealRecorderTest, ContendedRecorderReleasesStripeAndCountsExactlyOnce) {
  ProfilerTestAccessor::setOmit(profiler, true);
  SpinLock& lock = FlightRecorderTestAccessor::lock(ProfilerTestAccessor::recorder(profiler));
  lock.lock();
  EXPECT_FALSE(record());
  lock.unlock();
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_STACK_CAPTURE_FAILED));
}

TEST_F(TaskBlockRealRecorderTest, ThreadTableOverflowIsCountedBeforeSerialization) {
  auto output = std::unique_ptr<FILE, int (*)(FILE*)>(tmpfile(), fclose);
  ASSERT_NE(nullptr, output);
  auto recording = std::make_unique<Recording>(fileno(output.get()));
  FlightRecorder& recorder = ProfilerTestAccessor::recorder(profiler);
  struct RecordingRestorer {
    FlightRecorder& recorder;
    Recording* previous;
    ~RecordingRestorer() { FlightRecorderTestAccessor::exchangeRecording(recorder, previous); }
  } restore{recorder, FlightRecorderTestAccessor::exchangeRecording(recorder, recording.get())};
  TaskBlockEvent event{};
  event._start = 1;
  event._end = 2;
  for (int tid = 1000; tid < 1256; ++tid) {
    EXPECT_TRUE(recorder.recordTaskBlock(stripe, tid, &event));
  }
  int before = recording->buffer(stripe)->offset();
  ProfilerTestAccessor::setOmit(profiler, true);
  EXPECT_FALSE(record()); // kTid is not one of the 256 represented IDs.
  EXPECT_EQ(before, recording->buffer(stripe)->offset());
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EMITTED));
}

TEST_F(TaskBlockRecorderTest, ReservationBeforeClosureMustDrainBeforeRotationReturns) {
  Profiler* profiler = Profiler::instance();
  AdmissionBarrier barrier;
  admission_barrier = &barrier;
  Profiler::setTaskBlockActivityHookForTest(pauseReservationAndClosure);
  bool entered = false;
  std::thread recorder([&] {
    entered = profiler->tryEnterTaskBlockActivity();
    if (entered) profiler->leaveTaskBlockActivity();
  });
  EXPECT_TRUE(barrier.await(1)); // Reservation is held; recorder has not returned.
  std::atomic<bool> rotation_returned{false};
  bool drained = false;
  std::thread rotation([&] {
    drained = profiler->beginTaskBlockRotationForTest();
    rotation_returned.store(true, std::memory_order_release);
  });
  EXPECT_TRUE(barrier.await(2)); // Closure is published, before the drain check.
  EXPECT_TRUE(profiler->taskBlockRotationActiveForTest());
  EXPECT_EQ(1, profiler->taskBlockInflightForTest());
  EXPECT_FALSE(rotation_returned.load(std::memory_order_acquire));
  barrier.resume(1);
  recorder.join();
  EXPECT_TRUE(entered);
  EXPECT_EQ(0, profiler->taskBlockInflightForTest());
  barrier.resume(2);
  rotation.join();
  EXPECT_TRUE(drained);
  profiler->endTaskBlockRotationForTest();
  Profiler::setTaskBlockActivityHookForTest(nullptr);
  admission_barrier = nullptr;
}

TEST_F(TaskBlockRecorderTest, ExitPausedBeforeAdmissionCannotRecordIntoNextRecording) {
  constexpr int tid = 12345;
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  filter.setBlockTracker(&tracker);
  filter.init("", true);
  ThreadFilter::SlotID slot_id = filter.registerThread(tid);
  ASSERT_GE(slot_id, 0);
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(tid), ProfiledThread::deleteForTest);
  current->setFilterSlotId(slot_id);
  u64 token = tracker.enterBlockedRun(
      &filter, slot_id, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK);
  ASSERT_NE(0ULL, token);
  Context context{};
  ASSERT_TRUE(isEligibleDuration(1, TSC::ticks()));
  ASSERT_TRUE(current->taskBlockEnter(token, 1, context));

  Profiler* profiler = Profiler::instance();
  ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
  AdmissionBarrier barrier;
  admission_barrier = &barrier;
  Profiler::setTaskBlockActivityHookForTest(pauseExitAcrossRestart);
  bool recorded = true;
  std::thread recorder([&] {
    recorded = recordTaskBlockAtExit(
        current.get(), &filter, &tracker, nullptr, 0, token, 0, 0);
  });
  EXPECT_TRUE(barrier.await(1));
  // Exercise stop's enabled/drain/registry sequence without a live JVM.
  ProfilerTestAccessor::exchangeTaskBlockEnabled(false);
  EXPECT_TRUE(profiler->beginTaskBlockRotationForTest());
  filter.deactivateRecording();
  profiler->endTaskBlockRotationForTest();
  EXPECT_EQ(0, filter.recordingEpoch());
  barrier.resume(1);
  EXPECT_TRUE(barrier.await(2));
  EXPECT_EQ(BlockRunOwner::NONE, tracker.slotForId(slot_id)->activeBlockOwner());
  filter.init("", true);
  ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
  barrier.resume(2);
  recorder.join();
  Profiler::setTaskBlockActivityHookForTest(nullptr);
  admission_barrier = nullptr;

  EXPECT_FALSE(recorded);
  EXPECT_EQ(0, g_record_calls.load(std::memory_order_acquire));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EMITTED));
  EXPECT_EQ(0, profiler->taskBlockInflightForTest());

  slot_id = filter.registerThread(tid);
  current->setFilterSlotId(slot_id);
  token = tracker.enterBlockedRun(
      &filter, slot_id, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK);
  ASSERT_NE(0ULL, token);
  ASSERT_TRUE(current->taskBlockEnter(token, 1, context));
  EXPECT_TRUE(recordTaskBlockAtExit(
      current.get(), &filter, &tracker, nullptr, 0, token, 0, 0));
  EXPECT_EQ(1, g_record_calls.load(std::memory_order_acquire));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EMITTED));
  diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_RECORDING_DISABLED);
}

class TaskBlockRecorderOverflowTest : public TaskBlockRecorderTest {
protected:
  std::unique_ptr<FILE, int (*)(FILE*)> output{nullptr, fclose};
  std::unique_ptr<Recording> recording;
  Recording* previous_recording = nullptr;
  bool previous_omit = false;

  void SetUp() override {
    TaskBlockRecorderTest::SetUp();
    output.reset(tmpfile());
    ASSERT_NE(nullptr, output);
    recording = std::make_unique<Recording>(fileno(output.get()));
    Profiler::setTaskBlockRecordOverrideForTest(nullptr);
    previous_omit = ProfilerTestAccessor::exchangeOmitStacktraces(true);
    previous_recording = FlightRecorderTestAccessor::exchangeRecording(
        ProfilerTestAccessor::recorder(), recording.get());
  }

  void TearDown() override {
    if (recording) {
      FlightRecorderTestAccessor::exchangeRecording(
          ProfilerTestAccessor::recorder(), previous_recording);
      ProfilerTestAccessor::exchangeOmitStacktraces(previous_omit);
      recording.reset();
    }
    for (int stripe = 0; stripe < CONCURRENCY_LEVEL; ++stripe) {
      bool acquired = ProfilerTestAccessor::lock(stripe).tryLock();
      EXPECT_TRUE(acquired) << "leaked stripe " << stripe;
      if (acquired) ProfilerTestAccessor::lock(stripe).unlock();
    }
    TaskBlockRecorderTest::TearDown();
  }
};

TEST_F(TaskBlockRecorderOverflowTest, ThreadTableOverflowIsCountedBeforeSerialization) {
  constexpr int tid = 123;
  constexpr int represented_tid = 1000;
  FlightRecorder& recorder = ProfilerTestAccessor::recorder();
  TaskBlockEvent event{};
  event._start = 1;
  event._end = 2;
  int before[CONCURRENCY_LEVEL];
  int total_before = 0;
  for (int stripe = 0; stripe < CONCURRENCY_LEVEL; ++stripe) {
    for (int existing = represented_tid; existing < represented_tid + 256; ++existing) {
      EXPECT_TRUE(recorder.recordTaskBlock(stripe, existing, &event));
    }
    before[stripe] = recording->buffer(stripe)->offset();
    total_before += before[stripe];
  }
  Context context{};
  u64 end = minEligibleEndTicks(1);
  EXPECT_FALSE(recordTaskBlockIfEligible(
      tid, nullptr, 0, 1, end, context, 0, 0, OSThreadState::SLEEPING));
  for (int stripe = 0; stripe < CONCURRENCY_LEVEL; ++stripe) {
    EXPECT_EQ(before[stripe], recording->buffer(stripe)->offset()) << "stripe " << stripe;
  }
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EMITTED));
  EXPECT_EQ(0, Profiler::instance()->taskBlockInflightForTest());

  EXPECT_TRUE(recordTaskBlockIfEligible(
      represented_tid, nullptr, 0, 1, end, context, 0, 0, OSThreadState::SLEEPING));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EMITTED));
  int total_after = 0;
  int changed_stripes = 0;
  for (int stripe = 0; stripe < CONCURRENCY_LEVEL; ++stripe) {
    int after = recording->buffer(stripe)->offset();
    total_after += after;
    if (after != before[stripe]) ++changed_stripes;
  }
  EXPECT_EQ(1, changed_stripes);
  EXPECT_GT(total_after, total_before);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::REJECT_EVENT_THREAD_ADMISSION);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::BUFFER_SERIALIZATION_BEGIN);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::BUFFER_ACCEPTED);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::TERMINAL_BUFFER_ACCEPTED);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::STACK_OMITTED_INTENTIONALLY);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::RECORD_REQUEST);
}

TEST_F(TaskBlockRecorderTest, InactiveExitRejectsMissingOrForeignCachedIdentity) {
  for (bool missing_identity : {false, true}) {
    SCOPED_TRACE(missing_identity);
    ThreadFilter filter;
    WallClockBlockTracker tracker;
    filter.setBlockTracker(&tracker);
    filter.init("", true);
    const int slot_id = filter.registerThread(54321);
    ASSERT_GE(slot_id, 0);
    const u64 token = tracker.enterBlockedRun(
        &filter, slot_id, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK);
    ASSERT_NE(0ULL, token);
    std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
        ProfiledThread::forTid(12345), ProfiledThread::deleteForTest);
    current->setFilterSlotId(missing_identity ? -1 : slot_id);
    Context context{};
    ASSERT_TRUE(current->taskBlockEnter(token, 1, context));
    filter.deactivateRecording();
    EXPECT_FALSE(recordTaskBlockAtExit(
        current.get(), &filter, &tracker, nullptr, 0, token, 0, 0));
    EXPECT_EQ(BlockRunOwner::TASK_BLOCK, tracker.slotForId(slot_id)->activeBlockOwner());
    EXPECT_EQ(0, g_record_calls.load());
    EXPECT_EQ(nullptr, filter.lookupByTid(current->tid()));
  }
  diagnosticSince(diagnostic_cursor, TaskBlockStage::OWNER_SLOT_UNAVAILABLE);
}

namespace {
TaskBlockDiagnosticRecord diagnosticSince(u64 cursor, TaskBlockStage stage) {
  auto& diagnostics = TaskBlockDiagnostics::instance();
  for (u64 ticket = cursor + 1; ticket <= diagnostics.cursor(); ++ticket) {
    TaskBlockDiagnosticRecord record{};
    if (diagnostics.read(ticket, record) &&
        record.words[TaskBlockDiagnosticRecord::STAGE] == static_cast<u64>(stage)) return record;
  }
  ADD_FAILURE() << "missing stage " << static_cast<u64>(stage);
  return {};
}
}

TEST_F(TaskBlockRecorderTest, GenerationRejectionCarriesExpectedAndObservedIdentity) {
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  filter.setBlockTracker(&tracker);
  filter.init("", true);
  int slot = filter.registerThread(72345);
  ASSERT_GE(slot, 0);
  u64 token = tracker.enterBlockedRun(&filter, slot, OSThreadState::SLEEPING,
                                     BlockRunOwner::TASK_BLOCK);
  ASSERT_NE(0, token);
  u64 cursor = TaskBlockDiagnostics::instance().cursor();
  BlockRunSnapshot snapshot{};
  EXPECT_FALSE(tracker.snapshotAndExitBlockedRun(
      &filter, slot, WallClockBlockTracker::tokenGeneration(token) + 1, &snapshot));
  auto record = diagnosticSince(cursor, TaskBlockStage::EXIT_GENERATION_MISMATCH);
  EXPECT_EQ(72345, record.words[TaskBlockDiagnosticRecord::TID]);
  EXPECT_EQ(WallClockBlockTracker::encodeBlockRunToken(slot,
                WallClockBlockTracker::tokenGeneration(token) + 1),
            record.words[TaskBlockDiagnosticRecord::TOKEN]);
  EXPECT_EQ(WallClockBlockTracker::tokenGeneration(token),
            record.words[TaskBlockDiagnosticRecord::OBSERVED_GENERATION]);
  EXPECT_EQ(filter.recordingEpoch(), record.words[TaskBlockDiagnosticRecord::CURRENT_EPOCH]);
  EXPECT_EQ(BlockRunOwner::TASK_BLOCK, tracker.slotForId(slot)->activeBlockOwner());
}

TEST_F(TaskBlockRecorderOverflowTest, RecorderRefusalAndTerminalShareEventIdentity) {
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  filter.setBlockTracker(&tracker);
  filter.init("", true);
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(12345), ProfiledThread::deleteForTest);
  int slot = filter.ensureOwnerSlot(*current);
  ASSERT_GE(slot, 0);
  TaskBlockDiagnosticRecord identity{};
  const u64 token = tracker.enterBlockedRun(&filter, slot, OSThreadState::SLEEPING,
      BlockRunOwner::TASK_BLOCK, &identity);
  ASSERT_NE(0, token);
  Context context{};
  ASSERT_TRUE(current->taskBlockEnter(token, 1, context));
  current->setTaskBlockDiagnosticOrigin(identity);
  ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
  u64 cursor = TaskBlockDiagnostics::instance().cursor();
  FlightRecorderTestAccessor::exchangeRecording(ProfilerTestAccessor::recorder(), nullptr);
  EXPECT_FALSE(recordTaskBlockAtExit(current.get(), &filter, &tracker, nullptr, 0,
      token, 0x1234, 0));
  auto refused = diagnosticSince(cursor, TaskBlockStage::REJECT_NO_RECORDING);
  auto terminal = diagnosticSince(cursor, TaskBlockStage::TERMINAL_RECORD_FAILED);
  EXPECT_EQ(static_cast<u64>(TaskBlockStage::REJECT_NO_RECORDING),
            terminal.words[TaskBlockDiagnosticRecord::DETAIL]);
  for (auto field : {TaskBlockDiagnosticRecord::TID, TaskBlockDiagnosticRecord::TOKEN,
                     TaskBlockDiagnosticRecord::ORIGIN_EPOCH, TaskBlockDiagnosticRecord::LIFECYCLE}) {
    EXPECT_EQ(identity.words[field], refused.words[field]);
    EXPECT_EQ(identity.words[field], terminal.words[field]);
  }
  EXPECT_EQ(0x1234, terminal.words[TaskBlockDiagnosticRecord::BLOCKER]);
  EXPECT_EQ(1, terminal.words[TaskBlockDiagnosticRecord::START]);
  EXPECT_GT(terminal.words[TaskBlockDiagnosticRecord::END], 1);
  EXPECT_EQ(BlockRunOwner::NONE, tracker.slotForId(slot)->activeBlockOwner());
}

TEST_F(TaskBlockRecorderTest, OrderedTrackerExitRejectionsDoNotConsumeRun) {
  for (auto stage : {TaskBlockStage::EXIT_NO_IDENTITY_SLOT, TaskBlockStage::EXIT_NO_BLOCK_SLOT,
      TaskBlockStage::EXIT_ZERO_GENERATION, TaskBlockStage::EXIT_STATE_UNKNOWN,
      TaskBlockStage::EXIT_OWNER_NONE, TaskBlockStage::EXIT_GENERATION_MISMATCH}) {
    SCOPED_TRACE(static_cast<u64>(stage));
    ThreadFilter registry;
    registry.init("", true);
    int slot = registry.registerThread(19765);
    ASSERT_GE(slot, 0);
    WallClockBlockTracker tracker;
    if (stage != TaskBlockStage::EXIT_NO_BLOCK_SLOT) ASSERT_TRUE(tracker.ensureAllocated(slot));
    auto* block = tracker.slotForId(slot);
    if (block != nullptr) {
      block->setBlockGenerationForTest(9);
      block->active_block_owner.store(static_cast<int>(BlockRunOwner::TASK_BLOCK), std::memory_order_release);
      block->setActiveBlockState(OSThreadState::SLEEPING);
      if (stage == TaskBlockStage::EXIT_STATE_UNKNOWN) block->setActiveBlockState(OSThreadState::UNKNOWN);
      if (stage == TaskBlockStage::EXIT_OWNER_NONE) block->active_block_owner.store(0, std::memory_order_release);
    }
    u64 cursor = TaskBlockDiagnostics::instance().cursor();
    BlockRunSnapshot snapshot{};
    EXPECT_FALSE(tracker.snapshotAndExitBlockedRun(&registry,
        stage == TaskBlockStage::EXIT_NO_IDENTITY_SLOT ? -1 : slot,
        stage == TaskBlockStage::EXIT_ZERO_GENERATION ? 0 : 10, &snapshot));
    auto record = diagnosticSince(cursor, stage);
    if (stage != TaskBlockStage::EXIT_NO_IDENTITY_SLOT) {
      EXPECT_EQ(19765, record.words[TaskBlockDiagnosticRecord::TID]);
      EXPECT_GT(record.words[TaskBlockDiagnosticRecord::LIFECYCLE], 0);
      EXPECT_EQ(registry.recordingEpoch(), record.words[TaskBlockDiagnosticRecord::CURRENT_EPOCH]);
    }
    if (block != nullptr) EXPECT_EQ(9, block->blockGeneration());
  }
}

TEST_F(TaskBlockRecorderTest, TrackerEntryRefusalsHaveDistinctReceipts) {
  for (auto stage : {TaskBlockStage::ENTER_UNKNOWN_STATE, TaskBlockStage::ENTER_NO_IDENTITY_SLOT,
      TaskBlockStage::ENTER_NO_BLOCK_SLOT, TaskBlockStage::ENTER_INSIDE_CONTEXT_WINDOW,
      TaskBlockStage::ENTER_OWNER_ALREADY_HELD, TaskBlockStage::ENTER_GENERATION_SATURATED}) {
    SCOPED_TRACE(static_cast<u64>(stage));
    ThreadFilter registry;
    registry.init("", true);
    int slot = registry.registerThread(17432);
    ASSERT_GE(slot, 0);
    WallClockBlockTracker tracker;
    if (stage != TaskBlockStage::ENTER_NO_BLOCK_SLOT) ASSERT_TRUE(tracker.ensureAllocated(slot));
    if (stage == TaskBlockStage::ENTER_INSIDE_CONTEXT_WINDOW) {
      registry.slotForId(slot)->context_window_state.store(1, std::memory_order_release);
    }
    if (stage == TaskBlockStage::ENTER_OWNER_ALREADY_HELD) {
      tracker.slotForId(slot)->active_block_owner.store(static_cast<int>(BlockRunOwner::JAVA), std::memory_order_release);
    }
    if (stage == TaskBlockStage::ENTER_GENERATION_SATURATED) {
      tracker.slotForId(slot)->setBlockGenerationForTest(WallClockBlockTracker::kMaxBlockRunGeneration);
    }
    u64 cursor = TaskBlockDiagnostics::instance().cursor();
    EXPECT_EQ(0, tracker.enterBlockedRun(&registry,
        stage == TaskBlockStage::ENTER_NO_IDENTITY_SLOT ? -1 : slot,
        stage == TaskBlockStage::ENTER_UNKNOWN_STATE ? OSThreadState::UNKNOWN : OSThreadState::SLEEPING,
        BlockRunOwner::TASK_BLOCK));
    auto record = diagnosticSince(cursor, stage);
    if (stage != TaskBlockStage::ENTER_NO_IDENTITY_SLOT) {
      EXPECT_EQ(17432, record.words[TaskBlockDiagnosticRecord::TID]);
      EXPECT_GT(record.words[TaskBlockDiagnosticRecord::LIFECYCLE], 0);
    }
    EXPECT_EQ(0, record.words[TaskBlockDiagnosticRecord::TOKEN]);
    if (stage == TaskBlockStage::ENTER_OWNER_ALREADY_HELD) {
      EXPECT_EQ(BlockRunOwner::JAVA, tracker.slotForId(slot)->activeBlockOwner());
    }
  }
}

TEST_F(TaskBlockRecorderTest, LifecycleInvalidationsRetainClearedTokenWithoutInventingIdentity) {
  for (auto stage : {TaskBlockStage::INVALIDATE_RESET, TaskBlockStage::INVALIDATE_REUSE,
      TaskBlockStage::INVALIDATE_ALL, TaskBlockStage::INVALIDATE_CONTEXT, TaskBlockStage::INVALIDATE_RETIRE}) {
    ThreadFilter registry;
    WallClockBlockTracker tracker;
    registry.setBlockTracker(&tracker);
    registry.init("", true);
    int slot = registry.registerThread(16234);
    ASSERT_GE(slot, 0);
    u64 token = tracker.enterBlockedRun(&registry, slot, OSThreadState::SLEEPING, BlockRunOwner::JAVA);
    ASSERT_NE(0, token);
    u64 cursor = TaskBlockDiagnostics::instance().cursor();
    switch (stage) {
      case TaskBlockStage::INVALIDATE_RESET: tracker.resetSlot(slot); break;
      case TaskBlockStage::INVALIDATE_REUSE: tracker.resetSlotForReuse(slot); break;
      case TaskBlockStage::INVALIDATE_ALL: tracker.resetAll(); break;
      case TaskBlockStage::INVALIDATE_CONTEXT: tracker.clearActiveBlockRun(slot); break;
      case TaskBlockStage::INVALIDATE_RETIRE: EXPECT_TRUE(tracker.retireSlot(slot, 16234)); break;
      default: FAIL();
    }
    auto record = diagnosticSince(cursor, stage);
    EXPECT_EQ(token, record.words[TaskBlockDiagnosticRecord::TOKEN]);
    EXPECT_EQ(0, record.words[TaskBlockDiagnosticRecord::VALID]);
    EXPECT_EQ(0, record.words[TaskBlockDiagnosticRecord::TID]);
    EXPECT_EQ(BlockRunOwner::NONE, tracker.slotForId(slot)->activeBlockOwner());
  }
}

TEST_F(TaskBlockRecorderTest, TlsAndNonpositiveDurationRefusalsAreIdentified) {
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(14532), ProfiledThread::deleteForTest);
  EXPECT_FALSE(recordTaskBlockAtExit(current.get(), &filter, &tracker, nullptr, 0, 0, 1, 0));
  EXPECT_FALSE(recordTaskBlockAtExit(current.get(), &filter, &tracker, nullptr, 0, 123, 1, 0));
  Context context{};
  EXPECT_FALSE(taskBlockPassesBasicEligibility(100, 100, context));
  EXPECT_FALSE(taskBlockPassesBasicEligibility(101, 100, context));
  diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_ZERO_TOKEN);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_TLS_TOKEN_MISMATCH);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::REJECT_DURATION_NOT_POSITIVE);
}

TEST_F(TaskBlockRecorderOverflowTest, RealRecorderLockAndStripeRefusalsReachMappedTerminal) {
  Context context{};
  auto attempt = [&] {
    return recordTaskBlockIfEligible(12765, nullptr, 0, 1, minEligibleEndTicks(1),
        context, 4321, 0, OSThreadState::SLEEPING);
  };
  {
    ExclusiveLockGuard lock(&FlightRecorderTestAccessor::lock(ProfilerTestAccessor::recorder()));
    EXPECT_FALSE(attempt());
  }
  auto refusal = diagnosticSince(diagnostic_cursor, TaskBlockStage::REJECT_RECORDER_SHARED_LOCK);
  auto terminal = diagnosticSince(diagnostic_cursor, TaskBlockStage::TERMINAL_RECORD_FAILED);
  EXPECT_EQ(static_cast<u64>(TaskBlockStage::REJECT_RECORDER_SHARED_LOCK), terminal.words[TaskBlockDiagnosticRecord::DETAIL]);
  EXPECT_EQ(12765, refusal.words[TaskBlockDiagnosticRecord::TID]);
  u64 cursor = TaskBlockDiagnostics::instance().cursor();
  {
    std::vector<std::unique_ptr<ExclusiveLockGuard>> locks;
    for (int i = 0; i < CONCURRENCY_LEVEL; ++i) locks.emplace_back(new ExclusiveLockGuard(&ProfilerTestAccessor::lock(i)));
    EXPECT_FALSE(attempt());
  }
  diagnosticSince(cursor, TaskBlockStage::REJECT_STRIPE_BUSY);
  terminal = diagnosticSince(cursor, TaskBlockStage::TERMINAL_RECORD_FAILED);
  EXPECT_EQ(static_cast<u64>(TaskBlockStage::REJECT_STRIPE_BUSY), terminal.words[TaskBlockDiagnosticRecord::DETAIL]);
}

namespace {
int task_stack_count = 0;
jvmtiError JNICALL taskStackForDiagnostics(jvmtiEnv*, jthread, jint, jint, jvmtiFrameInfo* frames, jint* count) {
  *count = task_stack_count;
  if (*count != 0) frames[0] = {reinterpret_cast<jmethodID>(1), 12};
  return JVMTI_ERROR_NONE;
}
class TaskBlockStackState {
  bool omit;
  int depth;
  std::array<CallTraceBuffer*, CONCURRENCY_LEVEL> previous{};
  jvmtiEnv* jvmti;
public:
  explicit TaskBlockStackState(jvmtiEnv* environment)
      : omit(ProfilerTestAccessor::exchangeOmitStacktraces(false)),
        depth(ProfilerTestAccessor::exchangeDepth(0)),
        jvmti(VMTestAccessor::exchangeJvmti(environment)) {
    for (int i = 0; i < CONCURRENCY_LEVEL; ++i) previous[i] = ProfilerTestAccessor::exchangeBuffer(i, nullptr);
  }
  ~TaskBlockStackState() {
    VMTestAccessor::exchangeJvmti(jvmti);
    for (int i = 0; i < CONCURRENCY_LEVEL; ++i) ProfilerTestAccessor::exchangeBuffer(i, previous[i]);
    ProfilerTestAccessor::exchangeDepth(depth);
    ProfilerTestAccessor::exchangeOmitStacktraces(omit);
    task_stack_count = 0;
  }
  TaskBlockStackState(const TaskBlockStackState&) = delete;
  TaskBlockStackState& operator=(const TaskBlockStackState&) = delete;
};
}

TEST_F(TaskBlockRecorderOverflowTest, RealStackSetupAndEmptyCaptureRefusalsAreIdentified) {
  std::vector<CallTraceBuffer> buffer(CallTraceBuffer::capacity(4, ALLOCSTACK_JVMTI));
  jvmtiInterface_1_ table{};
  table.GetStackTrace = taskStackForDiagnostics;
  jvmtiEnv jvmti{&table};
  TaskBlockStackState state(&jvmti);
  Context context{};
  auto attempt = [&] {
    return recordTaskBlockIfEligible(12345, nullptr, 0, 1, minEligibleEndTicks(1),
        context, 123, 0, OSThreadState::SLEEPING);
  };
  EXPECT_FALSE(attempt());
  diagnosticSince(diagnostic_cursor, TaskBlockStage::REJECT_STACK_DEPTH_NONPOSITIVE);
  ProfilerTestAccessor::exchangeDepth(4);
  EXPECT_FALSE(attempt());
  diagnosticSince(diagnostic_cursor, TaskBlockStage::REJECT_CALLTRACE_BUFFER_MISSING);
  for (int i = 0; i < CONCURRENCY_LEVEL; ++i) ProfilerTestAccessor::exchangeBuffer(i, buffer.data());
  EXPECT_FALSE(attempt());
  diagnosticSince(diagnostic_cursor, TaskBlockStage::REJECT_STACK_CAPTURE_EMPTY_OR_ERROR);
  task_stack_count = 1;
  EXPECT_TRUE(attempt());
  auto ready = diagnosticSince(diagnostic_cursor, TaskBlockStage::STACK_READY);
  EXPECT_GT(ready.words[TaskBlockDiagnosticRecord::DETAIL], 0);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::TERMINAL_BUFFER_ACCEPTED);

}

TEST_F(TaskBlockRecorderTest, ContextChangeAfterOwnerCasReleasesOnlyTemporaryOwnership) {
  ThreadFilter registry;
  WallClockBlockTracker tracker;
  registry.setBlockTracker(&tracker);
  registry.init("", true);
  int slot = registry.registerThread(14567);
  ASSERT_GE(slot, 0);
  struct ContextHook {
    ContextHook() {
      WallClockBlockTracker::BlockState::prepare_context_hook_for_test = [](ThreadFilter::Slot* identity) {
        identity->context_window_state.store(2, std::memory_order_release);
      };
    }
    ~ContextHook() { WallClockBlockTracker::BlockState::prepare_context_hook_for_test = nullptr; }
    ContextHook(const ContextHook&) = delete;
    ContextHook& operator=(const ContextHook&) = delete;
  } hook;
  EXPECT_EQ(0, tracker.enterBlockedRun(&registry, slot, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK));
  auto record = diagnosticSince(diagnostic_cursor, TaskBlockStage::ENTER_CONTEXT_CHANGED_AFTER_OWNER_CAS);
  EXPECT_EQ(2, record.words[TaskBlockDiagnosticRecord::DETAIL]);
  EXPECT_EQ(BlockRunOwner::NONE, tracker.slotForId(slot)->activeBlockOwner());
  EXPECT_EQ(0, tracker.slotForId(slot)->blockGeneration());
}

TEST_F(TaskBlockRecorderTest, SlotMismatchAndContextCrossingRemainDistinctFromRecorderRefusals) {
  ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  filter.setBlockTracker(&tracker);
  filter.init("", true);
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> first(
      ProfiledThread::forTid(17453), ProfiledThread::deleteForTest);
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> second(
      ProfiledThread::forTid(17454), ProfiledThread::deleteForTest);
  const int slot = filter.ensureOwnerSlot(*first);
  ASSERT_GE(slot, 0);
  ASSERT_GE(filter.ensureOwnerSlot(*second), 0);
  const u64 token = tracker.enterBlockedRun(&filter, slot, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK);
  ASSERT_NE(0, token);
  Context context{};
  EXPECT_FALSE(finishTaskBlockAtExit(second.get(), &filter, &tracker, nullptr, 0,
      token, 1, context, 51, 0, minEligibleEndTicks(1)));
  diagnosticSince(diagnostic_cursor, TaskBlockStage::OWNER_SLOT_MISMATCH);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_VALIDATION_REJECTED);
  EXPECT_EQ(BlockRunOwner::TASK_BLOCK, tracker.slotForId(slot)->activeBlockOwner());
  filter.onContextWindowEnter(*first);
  filter.onContextWindowExit(*first);
  EXPECT_FALSE(finishTaskBlockAtExit(first.get(), &filter, &tracker, nullptr, 0,
      token, 1, context, 52, 0, minEligibleEndTicks(1)));
  diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_CONTEXT_WINDOW_INELIGIBLE);
  EXPECT_EQ(BlockRunOwner::NONE, tracker.slotForId(slot)->activeBlockOwner());
  EXPECT_EQ(0, g_record_calls.load());
}

TEST_F(TaskBlockRecorderTest, MatchedPairedExitCarriesOriginAndForeignTokenDoesNotBorrowIt) {
  ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  filter.setBlockTracker(&tracker);
  filter.init("", true);
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(16324), ProfiledThread::deleteForTest);
  int slot = filter.ensureOwnerSlot(*current);
  ASSERT_GE(slot, 0);
  u64 token = tracker.enterBlockedRun(&filter, slot, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK);
  ASSERT_NE(0, token);
  Context context{};
  ASSERT_TRUE(current->taskBlockEnter(token, 1, context));
  auto origin = TaskBlockDiagnostics::identity(&filter, slot, token);
  origin.words[TaskBlockDiagnosticRecord::ORIGIN_EPOCH] = filter.recordingEpoch();
  origin.words[TaskBlockDiagnosticRecord::VALID] |= TaskBlockDiagnosticRecord::HAS_ORIGIN;
  current->setTaskBlockDiagnosticOrigin(origin);
  EXPECT_FALSE(recordTaskBlockAtExit(current.get(), &filter, &tracker, nullptr, 0, token + 1, 61, 0));
  auto rejected = diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_TLS_TOKEN_MISMATCH);
  EXPECT_EQ(0, rejected.words[TaskBlockDiagnosticRecord::ORIGIN_EPOCH]);
  EXPECT_EQ(token, rejected.words[TaskBlockDiagnosticRecord::DETAIL]);
  EXPECT_TRUE(recordTaskBlockAtExit(current.get(), &filter, &tracker, nullptr, 0, token, 62, 0));
  auto armed = diagnosticSince(diagnostic_cursor, TaskBlockStage::TLS_ARMED);
  EXPECT_EQ(token, armed.words[TaskBlockDiagnosticRecord::TOKEN]);
  EXPECT_EQ(1, armed.words[TaskBlockDiagnosticRecord::START]);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_CALLED);
  diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_TLS_EXTRACTED);
  auto eligible = diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_ELIGIBLE);
  EXPECT_EQ(token, eligible.words[TaskBlockDiagnosticRecord::TOKEN]);
  EXPECT_EQ(filter.recordingEpoch(), eligible.words[TaskBlockDiagnosticRecord::ORIGIN_EPOCH]);
  EXPECT_EQ(filter.slotForId(slot)->lifecycleGeneration(), eligible.words[TaskBlockDiagnosticRecord::LIFECYCLE]);
}

TEST_F(TaskBlockRecorderTest, StoppedRegistryFallbackReceiptSurvivesRestart) {
  ThreadFilter filter;
  WallClockBlockTracker tracker;
  filter.setBlockTracker(&tracker);
  filter.init("", true);
  std::unique_ptr<ProfiledThread, void (*)(ProfiledThread*)> current(
      ProfiledThread::forTid(15432), ProfiledThread::deleteForTest);
  int slot = filter.ensureOwnerSlot(*current);
  ASSERT_GE(slot, 0);
  u64 token = tracker.enterBlockedRun(&filter, slot, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK);
  ASSERT_NE(0, token);
  Context context{};
  ASSERT_TRUE(current->taskBlockEnter(token, 1, context));
  filter.deactivateRecording();
  EXPECT_FALSE(recordTaskBlockAtExit(current.get(), &filter, &tracker, nullptr, 0, token, 71, 0));
  auto fallback = diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_CACHED_SLOT_FALLBACK);
  EXPECT_EQ(token, fallback.words[TaskBlockDiagnosticRecord::TOKEN]);
  filter.init("", true);
  auto retained = diagnosticSince(diagnostic_cursor, TaskBlockStage::EXIT_CACHED_SLOT_FALLBACK);
  EXPECT_EQ(fallback.words, retained.words);
  u64 cursor = TaskBlockDiagnostics::instance().cursor();
  int rebound = filter.ensureOwnerSlot(*current);
  ASSERT_EQ(slot, rebound);
  TaskBlockDiagnosticRecord admitted{};
  u64 next = tracker.enterBlockedRun(&filter, rebound, OSThreadState::SLEEPING,
      BlockRunOwner::TASK_BLOCK, &admitted);
  ASSERT_NE(0, next);
  auto fresh = diagnosticSince(cursor, TaskBlockStage::ENTER_TOKEN_PUBLISHED);
  EXPECT_EQ(next, admitted.words[TaskBlockDiagnosticRecord::TOKEN]);
  EXPECT_EQ(next, fresh.words[TaskBlockDiagnosticRecord::TOKEN]);
  EXPECT_NE(token, next);
  EXPECT_EQ(15432, fresh.words[TaskBlockDiagnosticRecord::TID]);
  auto first = diagnosticSince(diagnostic_cursor, TaskBlockStage::ENTER_TOKEN_PUBLISHED);
  EXPECT_NE(first.words[TaskBlockDiagnosticRecord::ORIGIN_EPOCH], fresh.words[TaskBlockDiagnosticRecord::ORIGIN_EPOCH]);
  EXPECT_EQ(first.words[TaskBlockDiagnosticRecord::LIFECYCLE], fresh.words[TaskBlockDiagnosticRecord::LIFECYCLE]);
  filter.retireThreadByTid(15432);
  cursor = TaskBlockDiagnostics::instance().cursor();
  const int reused = filter.registerThread(15432);
  ASSERT_EQ(slot, reused);
  ASSERT_NE(0, tracker.enterBlockedRun(&filter, reused, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK));
  auto replacement = diagnosticSince(cursor, TaskBlockStage::ENTER_TOKEN_PUBLISHED);
  EXPECT_NE(fresh.words[TaskBlockDiagnosticRecord::LIFECYCLE], replacement.words[TaskBlockDiagnosticRecord::LIFECYCLE]);
  EXPECT_EQ(fresh.words[TaskBlockDiagnosticRecord::TID], replacement.words[TaskBlockDiagnosticRecord::TID]);
}

namespace {
std::atomic<int> g_virtual_record_calls{0};
int g_virtual_record_tid = 0;
int g_virtual_record_depth = 0;
TaskBlockEvent g_virtual_record_event{};

Profiler::TaskBlockRecordResult recordVirtualTaskBlockForTest(
    int tid, jthread thread, int start_depth, TaskBlockEvent* event) {
  g_virtual_record_calls.fetch_add(1, std::memory_order_relaxed);
  g_virtual_record_tid = tid;
  g_virtual_record_depth = start_depth;
  g_virtual_record_event = *event;
  return g_record_result.load(std::memory_order_acquire);
}

class VirtualParkExitTest : public TaskBlockRecorderTest {
protected:
  VirtualThreadIdentity identity{77, "vt-77", 5};
  u64 previous_start_ticks = 0;
  static constexpr u64 RECORDING_START = 1000000000ULL;

  void SetUp() override {
    TaskBlockRecorderTest::SetUp();
    previous_start_ticks = Profiler::instance()->taskBlockStartTicks();
    Profiler::instance()->setTaskBlockStartTicksForTest(RECORDING_START);
    ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
    Profiler::instance()->virtualParkLimiter().configure(TaskBlockRateLimiter::DEFAULT_BUDGET, 0);
    g_virtual_record_calls.store(0, std::memory_order_relaxed);
    g_virtual_record_event = TaskBlockEvent{};
    Profiler::setTaskBlockRecordOverrideForTest(recordVirtualTaskBlockForTest);
  }

  void TearDown() override {
    Profiler::instance()->setTaskBlockStartTicksForTest(previous_start_ticks);
    TaskBlockRecorderTest::TearDown();
  }

  // Elapsed nanoseconds of exactly `ticks` at the current TSC frequency, rounded up.
  static u64 nanosFor(u64 ticks) {
    return static_cast<u64>((static_cast<unsigned __int128>(ticks) * NANOTIME_FREQ +
                             TSC::frequency() - 1) / TSC::frequency());
  }

  static u64 tenMillisNanos() { return 10 * 1000 * 1000; }
};
} // namespace

TEST_F(VirtualParkExitTest, EligibleParkIsRecordedUnderTheVirtualIdentity) {
  u64 end = RECORDING_START + TSC::frequency();  // one second into the recording
  EXPECT_TRUE(recordVirtualParkExit(4321, nullptr, identity, tenMillisNanos(), 0x11, 0x22, end));

  ASSERT_EQ(1, g_virtual_record_calls.load());
  EXPECT_EQ(4321, g_virtual_record_tid) << "the carrier tid selects the stripe";
  EXPECT_EQ(1, g_virtual_record_depth) << "the native hook frame is skipped";
  EXPECT_EQ(end, g_virtual_record_event._end);
  u64 expected_ticks = tenMillisNanos() * TSC::frequency() / NANOTIME_FREQ;
  EXPECT_EQ(end - expected_ticks, g_virtual_record_event._start);
  EXPECT_EQ(0x11u, g_virtual_record_event._blocker);
  EXPECT_EQ(0x22u, g_virtual_record_event._unblockingSpanId);
  EXPECT_EQ(OSThreadState::CONDVAR_WAIT, g_virtual_record_event._observedBlockingState);
  EXPECT_EQ(&identity, g_virtual_record_event._virtualThread);
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EMITTED));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_VIRTUAL_EMITTED));
}

TEST_F(VirtualParkExitTest, UnderBudgetEventsCarryWeightOne) {
  Profiler::instance()->virtualParkLimiter().configure(10, 0);
  u64 end = RECORDING_START + TSC::frequency();
  EXPECT_TRUE(recordVirtualParkExit(1, nullptr, identity, tenMillisNanos(), 0, 0, end));
  EXPECT_EQ(1u, g_virtual_record_event._weight);
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_VIRTUAL_RATE_SAMPLED_OUT));
}

TEST_F(VirtualParkExitTest, OverBudgetEventsAreSampledWithWeightAndCounted) {
  Profiler::instance()->virtualParkLimiter().configure(4, 0);
  u64 end = RECORDING_START + TSC::frequency();
  u64 weight_sum = 0;
  int emitted = 0;
  for (int i = 0; i < 12; i++) {
    if (recordVirtualParkExit(1, nullptr, identity, tenMillisNanos(), 0, 0, end)) {
      emitted++;
      weight_sum += g_virtual_record_event._weight;
    }
  }
  // Events 1..4 weigh 1, 5..8 weigh 2 (6 and 8), 9..12 weigh 4 (12 only).
  EXPECT_EQ(4 + 2 + 1, emitted);
  EXPECT_EQ(12u, weight_sum) << "weights must add up to the eligible count";
  EXPECT_EQ(emitted, g_virtual_record_calls.load()) << "sampled-out events must not capture a stack";
  EXPECT_EQ(12 - emitted, Counters::getCounter(TASK_BLOCK_VIRTUAL_RATE_SAMPLED_OUT));
  EXPECT_EQ(emitted, Counters::getCounter(TASK_BLOCK_VIRTUAL_EMITTED));
}

TEST_F(VirtualParkExitTest, FailedRecordCountsTheWeightItStoodFor) {
  Profiler::instance()->virtualParkLimiter().configure(2, 0);
  g_record_result.store(Profiler::TaskBlockRecordResult::RECORD_FAILED);
  u64 end = RECORDING_START + TSC::frequency();
  // Events 1 and 2 are admitted at weight 1; events 3 and 4 form one block, one admitted at 2.
  for (int i = 0; i < 4; i++) {
    EXPECT_FALSE(recordVirtualParkExit(1, nullptr, identity, tenMillisNanos(), 0, 0, end));
  }
  EXPECT_EQ(3, g_virtual_record_calls.load());
  EXPECT_EQ(3, Counters::getCounter(TASK_BLOCK_VIRTUAL_RATE_FAILED));
  EXPECT_EQ(4, Counters::getCounter(TASK_BLOCK_VIRTUAL_RATE_WEIGHT_LOST));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_VIRTUAL_RATE_SAMPLED_OUT));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_VIRTUAL_EMITTED));
}

TEST_F(VirtualParkExitTest, SuccessfulRecordLosesNoWeight) {
  Profiler::instance()->virtualParkLimiter().configure(1, 0);
  u64 end = RECORDING_START + TSC::frequency();
  EXPECT_TRUE(recordVirtualParkExit(1, nullptr, identity, tenMillisNanos(), 0, 0, end));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_VIRTUAL_RATE_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_VIRTUAL_RATE_WEIGHT_LOST));
}

// Platform TaskBlocks must bypass the virtual-thread limiter even when it is exhausted.
TEST_F(VirtualParkExitTest, PlatformTaskBlocksAreNeverSampled) {
  Profiler::instance()->virtualParkLimiter().configure(1, 0);
  u64 end = RECORDING_START + TSC::frequency();
  EXPECT_TRUE(recordVirtualParkExit(1, nullptr, identity, tenMillisNanos(), 0, 0, end));
  for (int i = 0; i < 8; i++) recordVirtualParkExit(1, nullptr, identity, tenMillisNanos(), 0, 0, end);
  long sampled_out = Counters::getCounter(TASK_BLOCK_VIRTUAL_RATE_SAMPLED_OUT);
  long virtual_emitted = Counters::getCounter(TASK_BLOCK_VIRTUAL_EMITTED);
  ASSERT_GT(sampled_out, 0) << "the limiter must have been exhausted";
  int calls = g_virtual_record_calls.load();
  u64 ticks = TSC::frequency() / 100;
  for (int i = 0; i < 8; i++) {
    EXPECT_TRUE(recordTaskBlockIfEligible(1, nullptr, 1, end - ticks, end, Context{}, 0, 0,
                                          OSThreadState::SLEEPING, true));
    EXPECT_EQ(1u, g_virtual_record_event._weight);
    EXPECT_EQ(nullptr, g_virtual_record_event._virtualThread);
  }
  EXPECT_EQ(calls + 8, g_virtual_record_calls.load());
  EXPECT_EQ(sampled_out, Counters::getCounter(TASK_BLOCK_VIRTUAL_RATE_SAMPLED_OUT));
  EXPECT_EQ(virtual_emitted, Counters::getCounter(TASK_BLOCK_VIRTUAL_EMITTED));
  // A failed platform record is not a lost virtual weight.
  g_record_result.store(Profiler::TaskBlockRecordResult::RECORD_FAILED);
  for (int i = 0; i < 4; i++) {
    EXPECT_FALSE(recordTaskBlockIfEligible(1, nullptr, 1, end - ticks, end, Context{}, 0, 0,
                                           OSThreadState::SLEEPING, true));
  }
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_VIRTUAL_RATE_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_VIRTUAL_RATE_WEIGHT_LOST));
}

TEST_F(VirtualParkExitTest, SamplingIgnoresTheParkDuration) {
  Profiler::instance()->virtualParkLimiter().configure(2, 0);
  u64 end = RECORDING_START + TSC::frequency();
  // Alternating long and short eligible parks: the 1-in-N picks must not favor either.
  int long_emitted = 0, short_emitted = 0;
  for (int i = 0; i < 64; i++) {
    bool is_long = (i % 2) == 0;
    u64 nanos = is_long ? 500ull * 1000 * 1000 : tenMillisNanos();
    if (recordVirtualParkExit(1, nullptr, identity, nanos, 0, 0, end)) {
      (is_long ? long_emitted : short_emitted)++;
    }
  }
  // Counter-based selection keeps picking the same parity; what matters is that the decision
  // is a function of arrival order: replaying with swapped durations yields the same indices.
  int swapped_long = 0, swapped_short = 0;
  Profiler::instance()->virtualParkLimiter().configure(2, 0);
  for (int i = 0; i < 64; i++) {
    bool is_long = (i % 2) != 0;
    u64 nanos = is_long ? 500ull * 1000 * 1000 : tenMillisNanos();
    if (recordVirtualParkExit(1, nullptr, identity, nanos, 0, 0, end)) {
      (is_long ? swapped_long : swapped_short)++;
    }
  }
  EXPECT_EQ(long_emitted, swapped_short);
  EXPECT_EQ(short_emitted, swapped_long);
}

TEST_F(VirtualParkExitTest, IneligibleParksDoNotConsumeTheBudget) {
  Profiler::instance()->virtualParkLimiter().configure(1, 0);
  u64 end = RECORDING_START + TSC::frequency();
  for (int i = 0; i < 5; i++) {
    EXPECT_FALSE(recordVirtualParkExit(1, nullptr, identity, 500 * 1000, 0, 0, end));
  }
  EXPECT_TRUE(recordVirtualParkExit(1, nullptr, identity, tenMillisNanos(), 0, 0, end))
      << "too-short parks are filtered before the limiter";
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_VIRTUAL_RATE_SAMPLED_OUT));
}

TEST_F(VirtualParkExitTest, FailedRecordIsNotCountedAsVirtualEmission) {
  g_record_result.store(Profiler::TaskBlockRecordResult::RECORD_FAILED);
  u64 end = RECORDING_START + TSC::frequency();
  EXPECT_FALSE(recordVirtualParkExit(1, nullptr, identity, tenMillisNanos(), 0, 0, end));
  EXPECT_EQ(1, g_virtual_record_calls.load());
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_RECORD_FAILED));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_VIRTUAL_EMITTED));
}

TEST_F(VirtualParkExitTest, IntervalMayStartExactlyAtTheRecordingStart) {
  u64 ticks = TSC::frequency() / 100;  // 10 ms
  u64 nanos = nanosFor(ticks);
  u64 converted = nanos * TSC::frequency() / NANOTIME_FREQ;
  ASSERT_GE(converted, ticks);
  u64 end = RECORDING_START + converted;
  EXPECT_TRUE(recordVirtualParkExit(1, nullptr, identity, nanos, 0, 0, end));
  EXPECT_EQ(RECORDING_START, g_virtual_record_event._start);
  EXPECT_FALSE(recordVirtualParkExit(1, nullptr, identity, nanos, 0, 0, end - 1))
      << "one tick earlier the interval starts in the previous recording";
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_VIRTUAL_SKIPPED_BEFORE_RECORDING));
  EXPECT_EQ(1, g_virtual_record_calls.load());
}

TEST_F(VirtualParkExitTest, ExitBeforeTheRecordingStartAndHugeElapsedAreRejected) {
  EXPECT_FALSE(recordVirtualParkExit(1, nullptr, identity, 0, 0, 0, RECORDING_START - 1));
  EXPECT_FALSE(recordVirtualParkExit(1, nullptr, identity, ~0ULL, 0, 0,
                                     RECORDING_START + TSC::frequency()))
      << "the duration conversion must not wrap into an eligible start";
  EXPECT_EQ(2, Counters::getCounter(TASK_BLOCK_VIRTUAL_SKIPPED_BEFORE_RECORDING));
  EXPECT_EQ(0, g_virtual_record_calls.load());
}

namespace {
bool failingIdentitySource(void*, VirtualThreadIdentity&) { return false; }
}  // namespace

TEST_F(VirtualParkExitTest, ParkEndSampledBeforeSlowCallerWorkIsRejectedAcrossARestart) {
  Profiler::instance()->setTaskBlockStartTicksForTest(TSC::ticks() - 10 * TSC::frequency());
  struct Source {
    static bool fill(void*, VirtualThreadIdentity& identity) {
      identity = VirtualThreadIdentity{9, "vt-9", 4};
      return true;
    }
  };
  const u64 end_ticks = TSC::ticks();
  // A restart during the caller's TLS initialization, which then outlasts the 2 ms park.
  Profiler::instance()->setTaskBlockStartTicksForTest(TSC::ticks());
  std::this_thread::sleep_for(std::chrono::milliseconds(20));
  EXPECT_FALSE(recordVirtualParkExitFrom(1, nullptr, Source::fill, nullptr, 2 * 1000 * 1000, 0, 0,
                                         end_ticks));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_VIRTUAL_SKIPPED_BEFORE_RECORDING));
  EXPECT_EQ(0, g_virtual_record_calls.load());
}

TEST_F(VirtualParkExitTest, UndisturbedParkIsRecordedAfterTheIdentityCopy) {
  Profiler::instance()->setTaskBlockStartTicksForTest(TSC::ticks() - 10 * TSC::frequency());
  struct Source {
    static bool fill(void*, VirtualThreadIdentity& identity) {
      identity = VirtualThreadIdentity{9, "vt-9", 4};
      return true;
    }
  };
  EXPECT_TRUE(recordVirtualParkExitFrom(5, nullptr, Source::fill, nullptr, tenMillisNanos(), 0, 0,
                                        TSC::ticks()));
  EXPECT_EQ(1, g_virtual_record_calls.load());
  EXPECT_EQ(5, g_virtual_record_tid);
}

TEST_F(VirtualParkExitTest, FailedIdentityCopyDropsThePark) {
  EXPECT_FALSE(recordVirtualParkExitFrom(1, nullptr, failingIdentitySource, nullptr,
                                         tenMillisNanos(), 0, 0, TSC::ticks()));
  EXPECT_EQ(0, g_virtual_record_calls.load());
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_VIRTUAL_SKIPPED_BEFORE_RECORDING));
}

TEST_F(VirtualParkExitTest, ShortParkIsCountedTooShort) {
  u64 end = RECORDING_START + TSC::frequency();
  EXPECT_FALSE(recordVirtualParkExit(1, nullptr, identity, 500 * 1000, 0, 0, end));
  EXPECT_FALSE(recordVirtualParkExit(1, nullptr, identity, 0, 0, 0, end));
  EXPECT_EQ(2, Counters::getCounter(TASK_BLOCK_SKIPPED_TOO_SHORT));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_VIRTUAL_SKIPPED_BEFORE_RECORDING));
  EXPECT_EQ(0, g_virtual_record_calls.load());
}

TEST_F(VirtualParkExitTest, DisabledOrClosedRecordingRecordsNothing) {
  u64 end = RECORDING_START + TSC::frequency();
  ProfilerTestAccessor::exchangeTaskBlockEnabled(false);
  EXPECT_FALSE(recordVirtualParkExit(1, nullptr, identity, tenMillisNanos(), 0, 0, end));
  EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_VIRTUAL_SKIPPED_BEFORE_RECORDING));
  ProfilerTestAccessor::exchangeTaskBlockEnabled(true);
  {
    ProfilerTestAccessor::TaskBlockActivityStateScope closed(Profiler::instance(), 0, true);
    EXPECT_FALSE(recordVirtualParkExit(1, nullptr, identity, tenMillisNanos(), 0, 0, end));
  }
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
  EXPECT_EQ(0, g_virtual_record_calls.load());
}

namespace {
u64 fiveGigahertz() { return 5ULL * NANOTIME_FREQ; }
} // namespace

TEST_F(VirtualParkExitTest, ConversionAboveOneGigahertzSaturatesInsteadOfWrapping) {
  setTaskBlockFrequencySourceForTest(fiveGigahertz);
  initializeTaskBlockDurationThreshold();
  // 2^63 ns at 5 GHz is 2.5 * 2^64 ticks; a wrapped product would land inside the recording.
  u64 elapsed = 1ULL << 63;
  EXPECT_FALSE(recordVirtualParkExit(1, nullptr, identity, elapsed, 0, 0, ~0ULL));
  EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_VIRTUAL_SKIPPED_BEFORE_RECORDING));
  EXPECT_EQ(0, g_virtual_record_calls.load());
}
