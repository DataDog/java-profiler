/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <pthread.h>

#include "mallocTracer.h"
#include "threadLocalData.h"
#include "profiler.h"
#include "gtest_crash_handler.h"
#include "os.h"
#include "xorshift.h"

static constexpr char MALLOC_TRACER_SAMPLING_TEST_NAME[] = "MallocTracerSamplingTest";
class MallocTracerSamplingGlobalSetup {
public:
  MallocTracerSamplingGlobalSetup()  { installGtestCrashHandler<MALLOC_TRACER_SAMPLING_TEST_NAME>(); }
  ~MallocTracerSamplingGlobalSetup() { restoreDefaultSignalHandlers(); }
};
static MallocTracerSamplingGlobalSetup malloc_tracer_sampling_global_setup;

// Every test drives MallocTracer's per-thread Poisson sampler through
// MallocTracerTestAccessor, without the GOT hooks: the sampler state is
// process-global for the binary, so the fixture snapshots and restores it.
class MallocTracerSamplingTest : public ::testing::Test {
protected:
  u64 _interval;
  u64 _epoch;
  bool _running;
  u64 _sample_count;
  u64 _last_config_update_ts;

  void SetUp() override {
    _interval = MallocTracerTestAccessor::interval();
    _epoch = MallocTracerTestAccessor::epoch();
    _running = MallocTracer::running();
    _sample_count = MallocTracerTestAccessor::sampleCount();
    _last_config_update_ts = MallocTracerTestAccessor::lastConfigUpdateTs();
    MallocTracerTestAccessor::setInterval(1ULL << 20);
    MallocTracerTestAccessor::setEpoch(1);
    MallocTracerTestAccessor::setRunning(true);
    MallocTracerTestAccessor::setSampleCount(0);
  }

  void TearDown() override {
    MallocTracerTestAccessor::setInterval(_interval);
    MallocTracerTestAccessor::setEpoch(_epoch);
    MallocTracerTestAccessor::setRunning(_running);
    MallocTracerTestAccessor::setSampleCount(_sample_count);
    MallocTracerTestAccessor::setLastConfigUpdateTs(_last_config_update_ts);
  }
};

// The read-mostly group (_interval, _running) and the sampled-path write group
// (_sample_count, _last_config_update_ts) must sit on different cache lines, or
// every unsampled allocation false-shares with the PID bookkeeping.
TEST_F(MallocTracerSamplingTest, GlobalGroupsDoNotShareCacheLines) {
  u64 line_interval = MallocTracerTestAccessor::intervalAddr() / DEFAULT_CACHE_LINE_SIZE;
  u64 line_running = MallocTracerTestAccessor::runningAddr() / DEFAULT_CACHE_LINE_SIZE;
  u64 line_sample_count = MallocTracerTestAccessor::sampleCountAddr() / DEFAULT_CACHE_LINE_SIZE;
  u64 line_last_ts = MallocTracerTestAccessor::lastConfigUpdateTsAddr() / DEFAULT_CACHE_LINE_SIZE;
  EXPECT_NE(line_interval, line_sample_count);
  EXPECT_NE(line_running, line_last_ts);
  EXPECT_NE(line_interval, line_last_ts);
}

// interval == 0 and interval == 1 sample every allocation, and the reported
// sampled interval drives a unit weight in recordMalloc().
TEST_F(MallocTracerSamplingTest, IntervalAtOrBelowOneSamplesEverythingWithUnitWeight) {
  ProfiledThread* pt = ProfiledThread::forTid(1);
  u64 sampled_interval = 0;
  MallocTracerTestAccessor::setInterval(0);
  for (int i = 0; i < 100; i++) {
    EXPECT_TRUE(MallocTracerTestAccessor::shouldSample(pt, 64, 1, sampled_interval));
  }
  EXPECT_EQ(sampled_interval, 0u);
  MallocTracerTestAccessor::setInterval(1);
  for (int i = 0; i < 100; i++) {
    EXPECT_TRUE(MallocTracerTestAccessor::shouldSample(pt, 64, 1, sampled_interval));
  }
  EXPECT_EQ(sampled_interval, 1u);
  EXPECT_EQ(MallocTracerTestAccessor::computeWeight(64, 0), 1.0);
  EXPECT_EQ(MallocTracerTestAccessor::computeWeight(64, 1), 1.0);
  EXPECT_EQ(MallocTracerTestAccessor::computeWeight(0, 1000), 1.0);
  ProfiledThread::deleteForTest(pt);
}

// A thread's first touch in a session must draw a fresh randomized countdown,
// not use a sentinel that samples the first allocation of every short-lived
// thread. With interval = 1 MiB, P(first 64-byte allocation is sampled) is
// 64 / 2^20, so a fresh-draw implementation samples about one thread in 16k,
// while a 0 sentinel would sample all of them.
TEST_F(MallocTracerSamplingTest, FirstTouchDrawsRandomizedCountdown) {
  MallocTracerTestAccessor::setInterval(1ULL << 20);
  const int threads = 20000;
  int sampled = 0;
  for (int i = 0; i < threads; i++) {
    ProfiledThread* pt = ProfiledThread::forTid(i);
    u64 sampled_interval = 0;
    if (MallocTracerTestAccessor::shouldSample(pt, 64, 1, sampled_interval)) {
      sampled++;
    } else {
      // The countdown is bytes remaining; it must never reach 0 while clean.
      EXPECT_GE(pt->mallocBytesUntilSampleForTest(), 1u);
    }
    ProfiledThread::deleteForTest(pt);
  }
  EXPECT_LE(sampled, 100);
}

// Unsampled allocations touch only the thread's own countdown: no write to
// _sample_count or _last_config_update_ts (and none to the read-mostly group).
TEST_F(MallocTracerSamplingTest, UnsampledPathWritesNoSamplerGlobals) {
  MallocTracerTestAccessor::setLastConfigUpdateTs(12345);
  ProfiledThread* pt = ProfiledThread::forTid(1);
  // Known countdown and epoch: every draw below is an unsampled subtract.
  pt->setMallocSamplerStateForTest(1ULL << 20, 0x9e3779b97f4a7c15ULL, 1, 1ULL << 20);
  u64 sampled_interval = 0;
  for (int i = 0; i < 1000; i++) {
    ASSERT_FALSE(MallocTracerTestAccessor::shouldSample(pt, 1, 1, sampled_interval));
  }
  EXPECT_EQ(pt->mallocBytesUntilSampleForTest(), (1ULL << 20) - 1000);
  EXPECT_EQ(MallocTracerTestAccessor::sampleCount(), 0u);
  EXPECT_EQ(MallocTracerTestAccessor::lastConfigUpdateTs(), 12345u);
  ProfiledThread::deleteForTest(pt);
}

TEST_F(MallocTracerSamplingTest, RetuneDiscardsCountdownBeforeSampling) {
  ProfiledThread* pt = ProfiledThread::forTid(1);
  constexpr u64 epoch = 1;
  for (u64 interval : {512ULL, 2048ULL}) {
    const u64 previous = 1024;
    MallocTracerTestAccessor::setInterval(previous);
    pt->setMallocSamplerStateForTest(2, 1, epoch, previous);
    u64 sampled_interval = 0;
    EXPECT_FALSE(MallocTracerTestAccessor::shouldSample(pt, 1, epoch, sampled_interval));
    EXPECT_EQ(pt->mallocBytesUntilSampleForTest(), 1u);

    MallocTracerTestAccessor::setInterval(interval);
    u64 rng = 1;
    const u64 fresh_countdown = MallocTracerTestAccessor::poissonCountdown(rng, interval);
    EXPECT_GT(fresh_countdown, 1u);
    EXPECT_FALSE(MallocTracerTestAccessor::shouldSample(pt, 1, epoch, sampled_interval));
    const auto state = pt->snapshotForTest();
    EXPECT_EQ(state.malloc_sampler.bytes_until_sample, fresh_countdown - 1);
    EXPECT_EQ(state.malloc_sampler.rng, rng);
    EXPECT_EQ(state.malloc_sampler.generating_interval, interval);
    EXPECT_TRUE(MallocTracerTestAccessor::shouldSample(pt, fresh_countdown - 1, epoch, sampled_interval));
    EXPECT_EQ(sampled_interval, interval);
  }
  ProfiledThread::deleteForTest(pt);
}

// An epoch bump (restart) makes the next touch re-seed the thread's stream and
// redraw the countdown; the stale epoch never matches again.
TEST_F(MallocTracerSamplingTest, RestartEpochReseedsThreadCountdown) {
  ProfiledThread* pt = ProfiledThread::forTid(1);
  u64 sampled_interval = 0;
  MallocTracerTestAccessor::shouldSample(pt, 64, 1, sampled_interval);
  EXPECT_EQ(pt->mallocEpochForTest(), 1u);
  EXPECT_GE(pt->mallocBytesUntilSampleForTest(), 1u);
  u64 countdown_before = pt->mallocBytesUntilSampleForTest();

  MallocTracerTestAccessor::bumpEpoch();
  MallocTracerTestAccessor::shouldSample(pt, 64, 2, sampled_interval);
  EXPECT_EQ(pt->mallocEpochForTest(), 2u);
  EXPECT_GE(pt->mallocBytesUntilSampleForTest(), 1u);
  // Different stream (epoch mixed into the seed) and a fresh draw: the new
  // countdown is not the residue of the old one minus the allocation size.
  EXPECT_NE(pt->mallocBytesUntilSampleForTest(), countdown_before - 64);
  ProfiledThread::deleteForTest(pt);
}

// A callback carrying a finished session's epoch records its sample (dropped by
// recordSample in this binary, which has no recording memory) but must not
// touch _sample_count or _interval; the current session's callback does.
TEST_F(MallocTracerSamplingTest, StaleSessionCallbackLeavesRateControlUntouched) {
  MallocTracerTestAccessor::setSampleCount(0);
  u64 interval_before = MallocTracerTestAccessor::interval();

  MallocTracerTestAccessor::recordMalloc((void*)0x1000, 64, 1, 0, /*epoch=*/0, 1ULL << 20);
  EXPECT_EQ(MallocTracerTestAccessor::sampleCount(), 0u);
  EXPECT_EQ(MallocTracerTestAccessor::interval(), interval_before);

  // Also stale after a restart: the epoch moved on under the callback.
  MallocTracerTestAccessor::bumpEpoch();
  u64 current_epoch = MallocTracerTestAccessor::epoch();
  MallocTracerTestAccessor::recordMalloc((void*)0x1000, 64, 1, 0, current_epoch - 1, 1ULL << 20);
  EXPECT_EQ(MallocTracerTestAccessor::sampleCount(), 0u);

  // Also stale after a stop: the !running() disjunct drops the bookkeeping too.
  MallocTracerTestAccessor::setRunning(false);
  MallocTracerTestAccessor::setSampleCount(7);
  MallocTracerTestAccessor::setLastConfigUpdateTs(OS::nanotime() - 2ULL * 1000000000ULL);
  MallocTracerTestAccessor::recordMalloc((void*)0x1000, 64, 1, 0, current_epoch, 1ULL << 20);
  EXPECT_EQ(MallocTracerTestAccessor::sampleCount(), 7u);

  // Current session: the sample is counted. The window cannot fire (the last
  // update timestamp is set to now), so _interval stays untouched too.
  MallocTracerTestAccessor::setRunning(true);
  MallocTracerTestAccessor::setSampleCount(0);
  MallocTracerTestAccessor::setLastConfigUpdateTs(OS::nanotime());
  MallocTracerTestAccessor::recordMalloc((void*)0x1000, 64, 1, 0, current_epoch, 1ULL << 20);
  EXPECT_EQ(MallocTracerTestAccessor::sampleCount(), 1u);
  EXPECT_EQ(MallocTracerTestAccessor::interval(), interval_before);
}

// The rate-control window: a sampled allocation that finds the check period
// elapsed takes _pid_lock, exchanges _sample_count to 0, stores the timestamp
// and lets the PID controller move _interval. 10001 events in a ~2 s window is
// a ~100x overshoot of the 100-per-window target, so the controller must raise
// the interval (fewer samples); the direction and "strictly moved" are exact.
TEST_F(MallocTracerSamplingTest, RateControlWindowFiresUnderLock) {
  MallocTracerTestAccessor::setInterval(1ULL << 30);
  MallocTracerTestAccessor::setSampleCount(10000);
  MallocTracerTestAccessor::setLastConfigUpdateTs(OS::nanotime() - 2ULL * 1000000000ULL);
  u64 interval_before = MallocTracerTestAccessor::interval();
  u64 ts_before = MallocTracerTestAccessor::lastConfigUpdateTs();

  MallocTracerTestAccessor::recordMalloc((void*)0x1000, 64, 1, 0, 1, 1ULL << 30);

  EXPECT_EQ(MallocTracerTestAccessor::sampleCount(), 0u);
  EXPECT_GT(MallocTracerTestAccessor::lastConfigUpdateTs(), ts_before);
  EXPECT_GT(MallocTracerTestAccessor::interval(), interval_before);
}

// Anti-windup: quiet windows that undersample the target while the interval is
// clamped at the configured floor must not accrue integral debt, and the error
// filter must still track; the burst window after them must still integrate and
// raise the interval.
TEST_F(MallocTracerSamplingTest, RateControlIntegratorFrozenAtFloor) {
  u64 configured = MallocTracerTestAccessor::configuredInterval();
  MallocTracerTestAccessor::setConfiguredInterval(1ULL << 30);
  MallocTracerTestAccessor::setInterval(1ULL << 30);
  MallocTracerTestAccessor::resetPid();

  for (int i = 0; i < 50; i++) {
    MallocTracerTestAccessor::setSampleCount(1);
    MallocTracerTestAccessor::setLastConfigUpdateTs(OS::nanotime() - 2ULL * 1000000000ULL);
    MallocTracerTestAccessor::recordMalloc((void*)0x1000, 64, 1, 0, 1, 1ULL << 30);
    EXPECT_EQ(MallocTracerTestAccessor::pidIntegralValue(), 0.0);
    // compute() must keep running in frozen windows: the error filter the
    // derivative term reads advances even while integration is suppressed.
    EXPECT_GT(MallocTracerTestAccessor::pidAvgError(), 0.0);
  }

  MallocTracerTestAccessor::setSampleCount(10000);
  MallocTracerTestAccessor::setLastConfigUpdateTs(OS::nanotime() - 2ULL * 1000000000ULL);
  u64 interval_before = MallocTracerTestAccessor::interval();
  MallocTracerTestAccessor::recordMalloc((void*)0x1000, 64, 1, 0, 1, 1ULL << 30);
  EXPECT_GT(MallocTracerTestAccessor::interval(), interval_before);
  EXPECT_LT(MallocTracerTestAccessor::pidIntegralValue(), 0.0);

  MallocTracerTestAccessor::setConfiguredInterval(configured);
  MallocTracerTestAccessor::resetPid();
}

// The upper actuator clamp: at MAX_INTERVAL the controller can only lower the
// interval, so an oversampling burst must leave both the interval and the
// integrator untouched (the symmetric lower-clamp case is covered above).
TEST_F(MallocTracerSamplingTest, RateControlUpperClampFreezesIntegrator) {
  u64 configured = MallocTracerTestAccessor::configuredInterval();
  MallocTracerTestAccessor::setConfiguredInterval(MallocTracerTestAccessor::maxInterval());
  MallocTracerTestAccessor::setInterval(MallocTracerTestAccessor::maxInterval());
  MallocTracerTestAccessor::resetPid();

  MallocTracerTestAccessor::setSampleCount(10000);
  MallocTracerTestAccessor::setLastConfigUpdateTs(OS::nanotime() - 2ULL * 1000000000ULL);
  MallocTracerTestAccessor::recordMalloc((void*)0x1000, 64, 1, 0, 1, MallocTracerTestAccessor::maxInterval());
  EXPECT_EQ(MallocTracerTestAccessor::interval(), MallocTracerTestAccessor::maxInterval());
  EXPECT_EQ(MallocTracerTestAccessor::pidIntegralValue(), 0.0);

  MallocTracerTestAccessor::setConfiguredInterval(configured);
  MallocTracerTestAccessor::resetPid();
}

// The countdown draw is Exp(interval): the sample mean of many draws matches
// the interval, and the floor(raw) + 1 shift keeps every countdown >= 1.
TEST_F(MallocTracerSamplingTest, PoissonCountdownMeanMatchesInterval) {
  const u64 interval = 1ULL << 30;
  u64 rng = xorshift::seed(0xDEADBEEF, 42);
  const int draws = 200000;
  u64 total = 0;
  for (int i = 0; i < draws; i++) {
    u64 countdown = MallocTracerTestAccessor::poissonCountdown(rng, interval);
    ASSERT_GE(countdown, 1u);
    total += countdown;
  }
  double mean = (double)total / draws;
  // sd of the sample mean is interval / sqrt(draws) ~= 0.22% of the interval.
  EXPECT_NEAR(mean, (double)interval, 0.02 * (double)interval);
}

// A draw far beyond the u64 range must saturate at UINT64_MAX before the
// narrowing cast, not wrap into a small countdown. With interval = UINT64_MAX/2
// a draw saturates whenever -log(u) >= 2 (P ~= 13.5% per draw); a missing guard
// wraps those draws to values below UINT64_MAX, and clamping by interval alone
// would saturate every draw.
TEST_F(MallocTracerSamplingTest, PoissonCountdownSaturatesBeforeNarrowing) {
  const u64 interval = UINT64_MAX / 2;
  u64 rng = xorshift::seed(0x5eed, 99);
  bool saturated = false;
  bool unsaturated = false;
  for (int i = 0; i < 1000 && !(saturated && unsaturated); i++) {
    u64 countdown = MallocTracerTestAccessor::poissonCountdown(rng, interval);
    ASSERT_GE(countdown, 1u);
    saturated |= countdown == UINT64_MAX;
    unsaturated |= countdown != UINT64_MAX;
  }
  EXPECT_TRUE(saturated);
  EXPECT_TRUE(unsaturated);
}

// Sparse weight: for size 64 at a 1 GiB interval the sampling probability is
// ~5.96e-8. double resolves it exactly; a float computation underflows
// 1 - exp(-size / interval) to 0 and would report weight 1.0.
TEST_F(MallocTracerSamplingTest, SparseWeightsStayExactInDouble) {
  const u64 interval = 1ULL << 30;
  double weight = MallocTracerTestAccessor::computeWeight(64, interval);
  EXPECT_GT(weight, 1e6);
  EXPECT_NEAR(weight, (double)interval / 64.0, 0.01 * (double)interval / 64.0);
}

namespace {
struct WeightThreadArg {
  u64 accumulated;
  int tid;
};

// Each thread allocates a known byte volume in a fixed mixed-size pattern and
// accumulates weight * size over the sampled allocations.
void* weightThreadBody(void* raw) {
  WeightThreadArg* arg = (WeightThreadArg*)raw;
  ProfiledThread* pt = ProfiledThread::forTid(arg->tid);
  static const size_t sizes[3] = {64, 512, 4096};
  const int cycles = 60000;
  u64 epoch = MallocTracerTestAccessor::epoch();
  arg->accumulated = 0;
  u64 sampled_interval = 0;
  for (int c = 0; c < cycles; c++) {
    for (int s = 0; s < 3; s++) {
      size_t size = sizes[s];
      if (MallocTracerTestAccessor::shouldSample(pt, size, epoch, sampled_interval)) {
        arg->accumulated += (u64)(MallocTracerTestAccessor::computeWeight(size, sampled_interval) * (double)size);
      }
    }
  }
  ProfiledThread::deleteForTest(pt);
  return nullptr;
}
} // namespace

// AC: multi-threaded statistical weight check. 8 threads allocate a total of
// 8 * 60000 * (64 + 512 + 4096) = 2,242,560,000 bytes (~2.09 GiB) at a 1 MiB
// interval, including sparse 64-byte allocations in the mix. The
// Horvitz-Thompson estimate sum(weight * size) is unbiased for the allocated
// volume; its relative sd is sqrt(interval / total) ~= 2.2%, so the 10% band is
// a >4 sigma check that also absorbs the sample-weight approximation for the
// largest size.
TEST_F(MallocTracerSamplingTest, MultiThreadedWeightEstimateMatchesVolume) {
  const int num_threads = 8;
  const u64 per_thread_volume = 60000ULL * (64 + 512 + 4096);
  const u64 total_volume = per_thread_volume * num_threads;

  WeightThreadArg args[num_threads];
  pthread_t threads[num_threads];
  int started = 0;
  for (int i = 0; i < num_threads; i++) {
    args[i].accumulated = 0;
    args[i].tid = i + 1;
    if (pthread_create(&threads[i], nullptr, weightThreadBody, &args[i]) != 0) {
      // Join the workers already running: they read the stack-backed args.
      while (started > 0) pthread_join(threads[--started], nullptr);
      FAIL() << "pthread_create failed";
    }
    started++;
  }
  u64 estimate = 0;
  for (int i = 0; i < num_threads; i++) {
    pthread_join(threads[i], nullptr);
    estimate += args[i].accumulated;
  }

  double relative_error = (double)(estimate > total_volume ? estimate - total_volume
                                                           : total_volume - estimate) / (double)total_volume;
  EXPECT_LT(relative_error, 0.10);
}

namespace {
// Sparse variant of the volume check: size-64 allocations at a 1 GiB interval.
// lambda ~= 15 samples over 8 * 2 GiB, so the bounds are Poisson-wide (4 sigma)
// rather than tight; the point is unbiasedness, not precision.
struct SparseThreadArg {
  u64 accumulated;
  int sampled;
  int tid;
};

void* sparseThreadBody(void* raw) {
  SparseThreadArg* arg = (SparseThreadArg*)raw;
  ProfiledThread* pt = ProfiledThread::forTid(arg->tid);
  const int iterations = 32 * 1000 * 1000;
  u64 epoch = MallocTracerTestAccessor::epoch();
  arg->accumulated = 0;
  arg->sampled = 0;
  u64 sampled_interval = 0;
  for (int i = 0; i < iterations; i++) {
    if (MallocTracerTestAccessor::shouldSample(pt, 64, epoch, sampled_interval)) {
      arg->sampled++;
      arg->accumulated += (u64)(MallocTracerTestAccessor::computeWeight(64, sampled_interval) * 64.0);
    }
  }
  ProfiledThread::deleteForTest(pt);
  return nullptr;
}
} // namespace

TEST_F(MallocTracerSamplingTest, SparseIntervalVolumeEstimateMatchesVolume) {
  MallocTracerTestAccessor::setInterval(1ULL << 30);
  const int num_threads = 8;
  const u64 total_volume = 8ULL * 32 * 1000 * 1000 * 64;
  const double lambda = (double)total_volume / (double)(1ULL << 30);

  SparseThreadArg args[num_threads];
  pthread_t threads[num_threads];
  int started = 0;
  for (int i = 0; i < num_threads; i++) {
    args[i].accumulated = 0;
    args[i].sampled = 0;
    args[i].tid = i + 1;
    if (pthread_create(&threads[i], nullptr, sparseThreadBody, &args[i]) != 0) {
      // Join the workers already running: they read the stack-backed args.
      while (started > 0) pthread_join(threads[--started], nullptr);
      FAIL() << "pthread_create failed";
    }
    started++;
  }
  u64 estimate = 0;
  int sampled = 0;
  for (int i = 0; i < num_threads; i++) {
    pthread_join(threads[i], nullptr);
    estimate += args[i].accumulated;
    sampled += args[i].sampled;
  }

  // Poisson(15) with ~6-sigma tails: deterministic seeds are mixed with
  // TSC::ticks(), so a correct sampler must pass on every CI run.
  EXPECT_GE(sampled, 2);
  EXPECT_LE(sampled, 40);
  // Every sampled weight resolves the sparse probability in double.
  EXPECT_GE(estimate / (sampled > 0 ? sampled : 1), (u64)1e6);
  // Each sample contributes weight * 64 ~= interval = 1 GiB (the exact weight
  // differs from interval / 64 by ~3e-8), so the estimate is pinned to the
  // observed sample count; a 1000x-off weight fails here and above.
  double expected = (double)sampled * (double)(1ULL << 30);
  EXPECT_NEAR(estimate, expected, 0.01 * expected);
}
