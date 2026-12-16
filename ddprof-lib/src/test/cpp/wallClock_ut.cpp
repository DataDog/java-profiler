/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <gtest/gtest-spi.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>
#include "arguments.h"
#include "counters.h"
#include "wallClock.h"

TEST(WallClockTimerTest, WorkAndWakeLatenessDoNotAccumulate) {
    WallClockTimer timer(1000000);
    EXPECT_EQ(900000ULL, timer.nextSleep(1100000, 1000000));
    // Wake 200us late and do another 100us of work. The next opportunity
    // remains at 3ms, not 3.3ms as with a new relative sleep.
    EXPECT_EQ(700000ULL, timer.nextSleep(2300000, 1000000));
    EXPECT_EQ(850000ULL, timer.nextSleep(3150000, 1000000));
}

TEST(WallClockTimerTest, TickLessThanAPeriodLateFiresAtOnceAndKeepsTheSchedule) {
    WallClockTimer timer(1000000);
    EXPECT_EQ(0ULL, timer.nextSleep(2000000, 1000000));
    EXPECT_EQ(0ULL, timer.nextSleep(3999999, 1000000));
    EXPECT_EQ(0ULL, timer.nextSleep(4000000, 1000000));
    EXPECT_EQ(900000ULL, timer.nextSleep(4100000, 1000000));
}

TEST(WallClockTimerTest, MissedDeadlineRestartsWithoutCatchUpBurst) {
    WallClockTimer timer(1000000);
    EXPECT_EQ(1000000ULL, timer.nextSleep(9000000, 1000000));
    // The schedule restarted at now + interval: no zero-length sleeps follow.
    EXPECT_EQ(900000ULL, timer.nextSleep(10100000, 1000000));
    EXPECT_EQ(900000ULL, timer.nextSleep(11100000, 1000000));
}

TEST(WallClockTimerTest, DitheredPeriodsStayOnTheSameSchedule) {
    WallClockTimer timer(1000000);
    EXPECT_EQ(800000ULL, timer.nextSleep(1100000, 900000));
    EXPECT_EQ(950000ULL, timer.nextSleep(2050000, 1100000));
    EXPECT_EQ(750000ULL, timer.nextSleep(3050000, 800000));
}

// Exercise the production phase probes, not a second implementation of the
// ledger. All expected totals are produced by the callbacks on the timer thread
// and read only after stop() joins it.
class PhaseLedgerWallClock : public BaseWallClock {
public:
    explicit PhaseLedgerWallClock(bool precheck) : precheck(precheck) {}
    const char* name() override { return "Phase ledger test timer"; }
    bool precheck;
    u64 iterations = 0, empty = 0, single = 0, large = 0;
    u64 selected = 0, sent = 0, failed = 0, rejected = 0;
    std::atomic<int> completed{0};

    bool awaitPasses(int passes) const {
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (completed.load(std::memory_order_acquire) < passes) {
            if (std::chrono::steady_clock::now() >= deadline) return false;
            std::this_thread::yield();
        }
        return true;
    }

private:
    void observeEpochForTest(const WallClockEpochEvent& epoch) override {
        EXPECT_EQ(epoch._start_time, WallClockCounters::samplingEpochStart());
        EXPECT_NE(0ULL, epoch._start_time);
    }

    void timerLoop() override {
        iterations = empty = single = large = selected = sent = failed = rejected = 0;
        completed.store(0, std::memory_order_release);
        auto collect = [&](std::vector<ThreadEntry>& entries) {
            size_t count = iterations % 4 == 0 ? 0 : iterations % 4 == 1 ? 1 :
                           iterations % 4 == 2 ? 17 : 2;
            ++iterations;
            empty += count == 0;
            single += count == 1;
            large += count > 16;
            for (size_t tid = 1; tid <= count; ++tid) {
                entries.push_back(ThreadEntry{static_cast<int>(tid), -1, nullptr, 0, 0});
            }
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        };
        auto sample = [&](ThreadEntry entry, int& failures, int&, int&, int&, bool) {
            ++selected;
            std::this_thread::sleep_for(std::chrono::microseconds(100));
            if (precheck && entry.tid % 3 == 0) {
                ++rejected;
                return WallClockCandidateOutcome::PRECHECK_REJECTED;
            }
            if (entry.tid % 2 == 0) {
                ++failures;
                ++failed;
                return WallClockCandidateOutcome::SIGNAL_FAILED;
            }
            ++sent;
            return WallClockCandidateOutcome::SIGNAL_SENT;
        };
        auto clean = [&] {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
            completed.store(static_cast<int>(iterations), std::memory_order_release);
        };
        timerLoopCommon<ThreadEntry>(collect, sample, clean, 16, 1000000, precheck);
    }
};

class WallClockPhaseLedgerTest : public ::testing::Test {
protected:
    void SetUp() override {
        const char* value = std::getenv("DDPROF_WALL_TIMER_DIAGNOSTICS");
        had_environment = value != nullptr;
        if (value != nullptr) saved_environment = value;
        previous_handler = std::signal(WAKEUP_SIGNAL, +[](int) {});
        args._wall = 1000000;
    }

    void TearDown() override {
        if (had_environment) {
            setenv("DDPROF_WALL_TIMER_DIAGNOSTICS", saved_environment.c_str(), 1);
        } else {
            unsetenv("DDPROF_WALL_TIMER_DIAGNOSTICS");
        }
        std::signal(WAKEUP_SIGNAL, previous_handler);
    }

    void run(PhaseLedgerWallClock& clock) {
        clock.enableEvents(true);
        clock.completed.store(0, std::memory_order_release);
        bool started = !clock.start(args);
        bool completed = started && clock.awaitPasses(16);
        clock.stop();
        clock.enableEvents(false);
        ASSERT_TRUE(started);
        ASSERT_TRUE(completed);
    }

    void expectEnabled(const PhaseLedgerWallClock& clock) {
        const auto& phases = clock.timerPhasesForTest();
        EXPECT_EQ(clock.iterations, phases.iterations);
        EXPECT_EQ(clock.empty, phases.empty);
        EXPECT_EQ(clock.single, phases.single);
        EXPECT_EQ(clock.large, phases.large);
        EXPECT_EQ(clock.selected, phases.selected);
        EXPECT_EQ(clock.sent, phases.sent);
        EXPECT_EQ(clock.failed, phases.failed);
        EXPECT_EQ(clock.selected, clock.sent + clock.failed + clock.rejected);
        EXPECT_GT(phases.empty, 0ULL);
        EXPECT_GT(phases.single, 0ULL);
        EXPECT_GT(phases.large, 0ULL);
        EXPECT_GT(phases.collect_ns, 0ULL);
        EXPECT_GT(phases.select_ns, 0ULL);
        EXPECT_GT(phases.send_ns, 0ULL);
        EXPECT_GT(phases.finish_ns, 0ULL);
        EXPECT_GT(phases.requested_sleep_ns, 0ULL);
        EXPECT_GT(phases.actual_sleep_ns, 0ULL);
        EXPECT_GT(phases.first_eligible, 0ULL);
        EXPECT_LE(phases.first_eligible, phases.first_send);
        EXPECT_LE(phases.first_send, phases.last_send);
        EXPECT_LE(phases.first_eligible, phases.last_eligible);
        EXPECT_LE(phases.last_eligible, phases.last_send);
    }

    Arguments args;
    bool had_environment = false;
    std::string saved_environment;
    using SignalHandler = void (*)(int);
    SignalHandler previous_handler = SIG_DFL;
};

TEST_F(WallClockPhaseLedgerTest, OrdinaryPhasesCountCallbacksAndPoolSizes) {
    setenv("DDPROF_WALL_TIMER_DIAGNOSTICS", "1", 1);
    PhaseLedgerWallClock clock(false);
    run(clock);
    expectEnabled(clock);
    EXPECT_EQ(0ULL, clock.rejected);
}

TEST_F(WallClockPhaseLedgerTest, PrecheckPhasesIncludeRejectedCandidatesButNotAsSends) {
    setenv("DDPROF_WALL_TIMER_DIAGNOSTICS", "1", 1);
    PhaseLedgerWallClock clock(true);
    run(clock);
    expectEnabled(clock);
    EXPECT_GT(clock.rejected, 0ULL);
}

TEST_F(WallClockPhaseLedgerTest, DisabledRecordingClearsPreviousSnapshot) {
    setenv("DDPROF_WALL_TIMER_DIAGNOSTICS", "1", 1);
    PhaseLedgerWallClock clock(false);
    run(clock);
    expectEnabled(clock);
    setenv("DDPROF_WALL_TIMER_DIAGNOSTICS", "0", 1);
    run(clock);
    const auto& phases = clock.timerPhasesForTest();
    EXPECT_GT(clock.iterations, 0ULL);
    EXPECT_EQ(0ULL, phases.iterations);
    EXPECT_EQ(0ULL, phases.empty + phases.single + phases.large);
    EXPECT_EQ(0ULL, phases.selected + phases.sent + phases.failed);
    EXPECT_EQ(0ULL, phases.first_eligible + phases.last_eligible +
                    phases.first_send + phases.last_send);
    EXPECT_EQ(0ULL, phases.collect_ns + phases.select_ns + phases.send_ns + phases.finish_ns);
    EXPECT_EQ(0ULL, phases.requested_sleep_ns + phases.actual_sleep_ns);
}

// profiler.cpp's Profiler::start() falls back to ThreadFilter::deactivateRecording()
// when the wall engine fails to start. This proves BaseWallClock::start() can
// genuinely return a non-OK Error, i.e. that the fallback's trigger condition
// is reachable in production.
TEST(WallClockStartTest, StartReturnsErrorWhenForced) {
    WallClockASGCT wall_clock;
    Arguments args;

    BaseWallClock::setForceStartFailureForTest(true);
    Error error = wall_clock.start(args);
    BaseWallClock::setForceStartFailureForTest(false);

    EXPECT_TRUE(error);
}

// Drive the real timer loop without sending profiling signals or starting a JVM.
// Each phase changes the vector's capacity once; cleanThreads publishes after
// the production loop has accounted for that iteration's backing allocation.
class AccountingWallClock : public BaseWallClock {
public:
    const char* name() override { return "Accounting test timer"; }
    using BaseWallClock::sampleThreadCommon;

    bool awaitPhase(int phase) const {
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (completed_phase.load(std::memory_order_acquire) < phase) {
            if (std::chrono::steady_clock::now() >= deadline) return false;
            std::this_thread::yield();
        }
        return true;
    }

    std::atomic<int> requested_phase{1};
    std::atomic<int> completed_phase{0};
    std::atomic<long long> buffer_bytes{0};

private:
    void timerLoop() override {
        int applied_phase = 0;
        auto collect = [&](std::vector<ThreadEntry>& entries) {
            int phase = requested_phase.load(std::memory_order_acquire);
            if (phase != applied_phase) {
                if (phase == 2) {
                    entries.reserve(512);
                } else if (phase == 3) {
                    std::vector<ThreadEntry>().swap(entries);
                }
                applied_phase = phase;
            }
            buffer_bytes.store(static_cast<long long>(entries.capacity() * sizeof(ThreadEntry)),
                               std::memory_order_relaxed);
        };
        auto sample = [](ThreadEntry, int&, int&, int&, int&, bool) {
            return WallClockCandidateOutcome::SIGNAL_SENT;
        };
        auto clean = [&] {
            completed_phase.store(applied_phase, std::memory_order_release);
        };
        timerLoopCommon<ThreadEntry>(collect, sample, clean, 16, 1000000);
    }
};

class WallClockAccountingTest : public ::testing::Test {
protected:
    void SetUp() override {
        ASSERT_TRUE(tracker.ensureAllocated(0));
        tracker_bytes = NativeMem::live(NM_WALL_BLOCK_TRACKER);
        ASSERT_GT(tracker_bytes, 0);
        original = NativeMem::live(NM_WALLCLOCK);
        // A foreign contributor: delta accounting keeps it, a gauge overwrite would drop it.
        NativeMem::record(NM_WALLCLOCK, kForeignBytes);
        baseline = original + kForeignBytes;
        previous_handler = std::signal(WAKEUP_SIGNAL, +[](int) {});
        first.enableEvents(true);
    }

    void TearDown() override {
        first.stop();
        second.stop();
        first.enableEvents(false);
        std::signal(WAKEUP_SIGNAL, previous_handler);
        // Restore the process-global gauge whatever the test left in it.
        NativeMem::setLive(NM_WALLCLOCK, original);
    }

    static constexpr long long kForeignBytes = 4096;
    Arguments args;
    WallClockBlockTracker tracker;
    AccountingWallClock first;
    AccountingWallClock second;
    long long original = 0;
    long long tracker_bytes = 0;
    long long baseline = 0;
    using SignalHandler = void (*)(int);
    SignalHandler previous_handler = SIG_DFL;
};

TEST_F(WallClockAccountingTest, TimerPreservesForeignBytesAcrossStopAndRestart) {
    args._wall = 1000000;
    for (int recording = 0; recording < 2; ++recording) {
        first.completed_phase.store(0, std::memory_order_release);
        ASSERT_FALSE(first.start(args));
        ASSERT_TRUE(first.awaitPhase(1));
        EXPECT_EQ(baseline + first.buffer_bytes.load(), NativeMem::live(NM_WALLCLOCK));
        first.stop();
        EXPECT_EQ(baseline, NativeMem::live(NM_WALLCLOCK));
        EXPECT_EQ(tracker_bytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
    }
}

TEST_F(WallClockAccountingTest, IndependentTimersBalanceGrowthAndShrink) {
    args._wall = 1000000;
    ASSERT_FALSE(first.start(args));
    ASSERT_TRUE(first.awaitPhase(1));
    ASSERT_FALSE(second.start(args));
    ASSERT_TRUE(second.awaitPhase(1));
    EXPECT_EQ(baseline + first.buffer_bytes.load() + second.buffer_bytes.load(),
              NativeMem::live(NM_WALLCLOCK));

    first.requested_phase.store(2, std::memory_order_release);
    ASSERT_TRUE(first.awaitPhase(2));
    EXPECT_EQ(baseline + first.buffer_bytes.load() + second.buffer_bytes.load(),
              NativeMem::live(NM_WALLCLOCK));

    second.requested_phase.store(3, std::memory_order_release);
    ASSERT_TRUE(second.awaitPhase(3));
    EXPECT_EQ(0, second.buffer_bytes.load());
    EXPECT_EQ(baseline + first.buffer_bytes.load(), NativeMem::live(NM_WALLCLOCK));
    first.stop();
    EXPECT_EQ(baseline, NativeMem::live(NM_WALLCLOCK));
    second.stop();
    EXPECT_EQ(baseline, NativeMem::live(NM_WALLCLOCK));
    EXPECT_EQ(tracker_bytes, NativeMem::live(NM_WALL_BLOCK_TRACKER));
}

// Exercises bounded registry visits and candidate coverage through the real
// reservoir loop, including sparse populations of unsuppressed threads.
class ReservoirPrecheckWallClock : public BaseWallClock {
public:
    static constexpr int kPoolSize = 200;
    static constexpr int kReservoir = 16;

    struct Pass {
        int visited = 0;
        int sent = 0;
        int rejected = 0;
    };

    explicit ReservoirPrecheckWallClock(bool (*accept)(int tid)) : _accept(accept) {}
    const char* name() override { return "Reservoir precheck test timer"; }

    bool awaitPasses(int passes, std::chrono::seconds timeout = std::chrono::seconds(20)) const {
        auto deadline = std::chrono::steady_clock::now() + timeout;
        while (completed_passes.load(std::memory_order_acquire) < passes ||
               covered_threads.load(std::memory_order_acquire) < kPoolSize) {
            if (std::chrono::steady_clock::now() >= deadline) return false;
            std::this_thread::yield();
        }
        return true;
    }

    // Call after stop/join: visited_tid is timer-owned. Name rejected tids too.
    ::testing::AssertionResult coverageCompleted(bool completed) const {
        if (completed) return ::testing::AssertionSuccess();
        auto result = ::testing::AssertionFailure();
        result << "passes=" << completed_passes.load(std::memory_order_acquire)
               << ", covered=" << covered_threads.load(std::memory_order_acquire)
               << "/" << kPoolSize << ", missing tids:";
        bool missing = false;
        for (int tid = 1; tid <= kPoolSize; ++tid) {
            if (!visited_tid[tid]) {
                result << " " << tid;
                missing = true;
            }
        }
        if (!missing) result << " none";
        return result;
    }

    // Written only by the timer thread; read after stop() has joined it.
    std::vector<Pass> passes;
    bool visited_tid[kPoolSize + 1] = {};
    std::atomic<int> completed_passes{0};
    std::atomic<int> covered_threads{0};

private:
    void timerLoop() override {
        Pass current;
        int visited_count = 0;
        auto collect = [](std::vector<ThreadEntry>& entries) {
            for (int tid = 1; tid <= kPoolSize; ++tid) {
                entries.push_back(ThreadEntry{tid, -1, nullptr, 0, 0});
            }
        };
        auto sample = [&](ThreadEntry entry, int&, int&, int&, int& lookups, bool) {
            current.visited++;
            lookups++;
            if (!visited_tid[entry.tid]) {
                visited_tid[entry.tid] = true;
                ++visited_count;
            }
            if (!_accept(entry.tid)) {
                current.rejected++;
                return WallClockCandidateOutcome::PRECHECK_REJECTED;
            }
            current.sent++;
            return WallClockCandidateOutcome::SIGNAL_SENT;
        };
        auto clean = [&] {
            passes.push_back(current);
            current = Pass();
            covered_threads.store(visited_count, std::memory_order_release);
            completed_passes.store(static_cast<int>(passes.size()), std::memory_order_release);
        };
        timerLoopCommon<ThreadEntry>(collect, sample, clean, kReservoir, 1000000,
                                     /*lookupRegistrySlot=*/true);
    }

    bool (*_accept)(int tid);
};

class WallClockReservoirPrecheckTest : public ::testing::Test {
protected:
    void SetUp() override {
        previous_handler = std::signal(WAKEUP_SIGNAL, +[](int) {});
        enabler.enableEvents(true);
        args._wall = 1000000;
    }

    void TearDown() override {
        enabler.enableEvents(false);
        std::signal(WAKEUP_SIGNAL, previous_handler);
    }

    struct Totals {
        long long visited = 0;
        long long rejected = 0;
    };

    static Totals totals(const ReservoirPrecheckWallClock& clock) {
        Totals t;
        for (const auto& pass : clock.passes) {
            t.visited += pass.visited;
            t.rejected += pass.rejected;
        }
        return t;
    }

    Arguments args;
    AccountingWallClock enabler;  // only used to toggle the shared _enabled flag
    using SignalHandler = void (*)(int);
    SignalHandler previous_handler = SIG_DFL;
};

// Rejections consume selected slots without additional visits or signals.
TEST_F(WallClockReservoirPrecheckTest, RejectedCandidatesConsumeReservoirSlots) {
    constexpr int kPasses = 300;
    ReservoirPrecheckWallClock clock(+[](int tid) { return tid % 4 != 0; });
#ifdef COUNTERS
    long long rejected_before = Counters::getCounter(WC_PRECHECK_CANDIDATES_REJECTED);
    long long lookups_before = Counters::getCounter(WC_PRECHECK_REGISTRY_LOOKUPS);
#endif
    bool started = !clock.start(args);
    bool completed = started && clock.awaitPasses(kPasses);
    clock.stop();  // joins the timer thread before any assertion reads its state
    ASSERT_TRUE(started);
    ASSERT_TRUE(clock.coverageCompleted(completed));

    for (size_t i = 0; i < clock.passes.size(); ++i) {
        const auto& pass = clock.passes[i];
        EXPECT_EQ(ReservoirPrecheckWallClock::kReservoir, pass.visited) << "pass " << i;
        EXPECT_EQ(ReservoirPrecheckWallClock::kReservoir, pass.sent + pass.rejected)
            << "pass " << i;
        EXPECT_EQ(pass.visited, pass.sent + pass.rejected) << "pass " << i;
    }
    for (int tid = 1; tid <= ReservoirPrecheckWallClock::kPoolSize; ++tid) {
        if (tid % 4 != 0) {
            EXPECT_TRUE(clock.visited_tid[tid]) << "accepted tid " << tid << " never visited";
        }
    }
#ifdef COUNTERS
    Totals t = totals(clock);
    EXPECT_EQ(rejected_before + t.rejected,
              Counters::getCounter(WC_PRECHECK_CANDIDATES_REJECTED));
    EXPECT_EQ(lookups_before + t.visited, Counters::getCounter(WC_PRECHECK_REGISTRY_LOOKUPS));
#endif
}

TEST_F(WallClockReservoirPrecheckTest, PassCountWithoutCoverageDoesNotComplete) {
    ReservoirPrecheckWallClock clock(+[](int) { return true; });
    clock.completed_passes.store(100);
    clock.covered_threads.store(ReservoirPrecheckWallClock::kPoolSize - 1);
    EXPECT_FALSE(clock.awaitPasses(100, std::chrono::seconds(0)));
    clock.covered_threads.store(ReservoirPrecheckWallClock::kPoolSize);
    EXPECT_TRUE(clock.awaitPasses(100, std::chrono::seconds(0)));
    clock.completed_passes.store(99);
    EXPECT_FALSE(clock.awaitPasses(100, std::chrono::seconds(0)));
}

TEST_F(WallClockReservoirPrecheckTest, CoverageTimeoutNamesOmittedRejectedTidAndCounts) {
    ReservoirPrecheckWallClock clock(+[](int tid) { return tid % 4 != 0; });
    // No timer is running, so the omitted rejected tid cannot gain coverage.
    for (int tid = 1; tid <= ReservoirPrecheckWallClock::kPoolSize; ++tid) {
        clock.visited_tid[tid] = tid != 184;
    }
    clock.completed_passes.store(100);
    clock.covered_threads.store(199);
    bool completed = clock.awaitPasses(100, std::chrono::seconds(0));
    ::testing::TestPartResultArray failures;
    {
        ::testing::ScopedFakeTestPartResultReporter reporter(
            ::testing::ScopedFakeTestPartResultReporter::INTERCEPT_ONLY_CURRENT_THREAD, &failures);
        auto require_completion = [&] { ASSERT_TRUE(clock.coverageCompleted(completed)); };
        require_completion();
    }
    ASSERT_EQ(1, failures.size());
    const auto& failure = failures.GetTestPartResult(0);
    EXPECT_TRUE(failure.fatally_failed());
    const std::string message = failure.message();
    EXPECT_NE(std::string::npos, message.find("passes=100")) << message;
    EXPECT_NE(std::string::npos, message.find("covered=199/200")) << message;
    EXPECT_NE(std::string::npos, message.find("missing tids: 184")) << message;
}

// A sparse accepted population cannot expand visits beyond the reservoir.
TEST_F(WallClockReservoirPrecheckTest, SparseAcceptedPoolStillVisitsOnlyReservoir) {
    constexpr int kPasses = 100;
    ReservoirPrecheckWallClock clock(+[](int tid) { return tid % 25 == 0; });
    bool started = !clock.start(args);
    bool completed = started && clock.awaitPasses(kPasses);
    clock.stop();
    ASSERT_TRUE(started);
    ASSERT_TRUE(clock.coverageCompleted(completed));

    for (size_t i = 0; i < clock.passes.size(); ++i) {
        EXPECT_EQ(ReservoirPrecheckWallClock::kReservoir,
                  clock.passes[i].visited) << "pass " << i;
    }
    for (int tid = 1; tid <= ReservoirPrecheckWallClock::kPoolSize; ++tid) {
        EXPECT_TRUE(clock.visited_tid[tid]) << "tid " << tid << " never visited";
    }
}

static volatile sig_atomic_t sampling_signal_received = 0;

class WallClockCapacityTest : public ::testing::Test {
protected:
    void SetUp() override {
        struct sigaction action = {};
        action.sa_handler = +[](int) { sampling_signal_received = 1; };
        sigemptyset(&action.sa_mask);
        ASSERT_EQ(0, sigaction(SIGVTALRM, &action, &previous_action));
        handler_installed = true;
        sigset_t signal;
        sigemptyset(&signal);
        sigaddset(&signal, SIGVTALRM);
        ASSERT_EQ(0, pthread_sigmask(SIG_UNBLOCK, &signal, &previous_mask));
        mask_saved = true;
    }

    void TearDown() override {
        if (handler_installed) sigaction(SIGVTALRM, &previous_action, nullptr);
        if (mask_saved) pthread_sigmask(SIG_SETMASK, &previous_mask, nullptr);
    }

    struct sigaction previous_action = {};
    sigset_t previous_mask;
    bool handler_installed = false;
    bool mask_saved = false;
};

TEST_F(WallClockCapacityTest, ExhaustionKeepsSendingSignalsAcrossRecordings) {
    ThreadFilter registry;
    WallClockBlockTracker tracker;
    registry.setBlockTracker(&tracker);
    registry.init("", true);
    for (int i = 0; i < ThreadFilter::kMaxThreads; ++i) {
        ASSERT_GE(registry.registerThread(1000000 + i), 0);
    }

    AccountingWallClock clock;
    int tid = OS::threadId();
    for (int recording = 0; recording < 2; ++recording) {
        ASSERT_EQ(-1, registry.registerThread(tid));
        sampling_signal_received = 0;
        ThreadEntry entry{tid, -1, nullptr, 0, 0};
        int failures = 0, exited = 0, denied = 0, lookups = 0;
        EXPECT_EQ(WallClockCandidateOutcome::SIGNAL_SENT,
                  clock.sampleThreadCommon(entry, failures, exited, denied, lookups,
                                           true, true, &registry, registry.recordingEpoch()));
        EXPECT_EQ(0, failures);
        EXPECT_EQ(1, lookups);

        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (sampling_signal_received == 0 && std::chrono::steady_clock::now() < deadline) {
            std::this_thread::yield();
        }
        EXPECT_EQ(1, sampling_signal_received)
            << "Unfiltered registry exhaustion must fall back to ordinary signals";
        registry.deactivateRecording();
        registry.init("", true);
    }
}

TEST_F(WallClockCapacityTest, ProbeExhaustionDropsOptimizationNotSignal) {
    ThreadFilter registry;
    registry.init("", true);
    int tid = OS::threadId();
    int base = tid & ThreadFilter::kTidIndexMask;
    for (int i = 0, predecessors = 0; predecessors < 256; ++i) {
        int collider = base + i * ThreadFilter::kTidIndexSize;
        if (collider == tid) continue;
        ASSERT_GE(registry.registerThread(collider), 0);
        ++predecessors;
    }
    int slot_id = registry.registerThread(tid);
    ASSERT_GE(slot_id, 0);
    ASSERT_EQ(registry.slotForId(slot_id), registry.lookupByTid(tid));
    unsigned probes = registry.tidIndexProbesForTest();
    long long exhausted = Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED);
    sampling_signal_received = 0;
    AccountingWallClock clock;
    ThreadEntry entry{tid, -1, nullptr, 0, 0};
    int failures = 0, exited = 0, denied = 0, lookups = 0;
    EXPECT_EQ(WallClockCandidateOutcome::SIGNAL_SENT,
              clock.sampleThreadCommon(entry, failures, exited, denied, lookups,
                                       true, true, &registry, registry.recordingEpoch()));
    EXPECT_EQ(256u, registry.tidIndexProbesForTest() - probes);
    EXPECT_EQ(exhausted + 1, Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED));
    EXPECT_EQ(0, failures);
    EXPECT_EQ(0, exited);
    EXPECT_EQ(0, denied);
    EXPECT_EQ(1, lookups);
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (sampling_signal_received == 0 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
    }
    EXPECT_EQ(1, sampling_signal_received);
}

class WallClockPrecheckSignalTest : public WallClockCapacityTest {
protected:
    void SetUp() override {
        WallClockCapacityTest::SetUp();
        ASSERT_FALSE(HasFatalFailure());
        registry->init("", true);
        slot_id = registry->registerThread(OS::threadId());
        ASSERT_GE(slot_id, 0);
    }

    void TearDown() override {
        registry->unregisterThread(slot_id);
        registry->deactivateRecording();
        WallClockCapacityTest::TearDown();
    }

    ThreadFilter* registry = Profiler::instance()->threadFilter();
    WallClockBlockTracker* tracker = Profiler::instance()->blockTracker();
    int slot_id = -1;
};

TEST_F(WallClockPrecheckSignalTest, InBudgetMetadataSuppressesOnlySampledOwnedRun) {
    ASSERT_NE(0u, tracker->enterBlockedRun(registry, slot_id, OSThreadState::SLEEPING));
    ASSERT_NE(nullptr, tracker->slotForId(slot_id));
    AccountingWallClock clock;
    ThreadEntry entry{OS::threadId(), -1, nullptr, 0, 0};
    int failures = 0, exited = 0, denied = 0, lookups = 0;
    unsigned probes = registry->tidIndexProbesForTest();
    long long exhausted = Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED);
    sampling_signal_received = 0;
    EXPECT_EQ(WallClockCandidateOutcome::SIGNAL_SENT,
              clock.sampleThreadCommon(entry, failures, exited, denied, lookups,
                                       true, true, registry, registry->recordingEpoch()));
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (sampling_signal_received == 0 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
    }
    EXPECT_EQ(1, sampling_signal_received);
    EXPECT_EQ(1u, registry->tidIndexProbesForTest() - probes);
    tracker->slotForId(slot_id)->markSampledThisRun(OSThreadState::SLEEPING);
    sampling_signal_received = 0;
    EXPECT_EQ(WallClockCandidateOutcome::PRECHECK_REJECTED,
              clock.sampleThreadCommon(entry, failures, exited, denied, lookups,
                                       true, true, registry, registry->recordingEpoch()));
    EXPECT_EQ(0, sampling_signal_received);
    EXPECT_EQ(2u, registry->tidIndexProbesForTest() - probes);
    EXPECT_EQ(exhausted, Counters::getCounter(WC_PRECHECK_REGISTRY_PROBE_EXHAUSTED));
    EXPECT_EQ(0, failures);
    EXPECT_EQ(0, exited);
    EXPECT_EQ(0, denied);
    EXPECT_EQ(2, lookups);
}

// Exercise selection and epoch accounting in the production loop without kernel signals.
class FilteredPrecheckWallClock : public BaseWallClock {
public:
    static constexpr int pool_size = 512;
    static constexpr int reservoir_size = 16;
    bool mixed_outcomes = false;
    std::atomic<bool> observed{false};
    u32 selected = 0;
    u32 successful = 0;
    u32 failures = 0;
    u32 pool = 0;
    u64 suppressed = 0;

    const char* name() override { return "Filtered selection test timer"; }

private:
    u32 visits = 0;
    void observeEpochForTest(const WallClockEpochEvent& epoch) override {
        if (observed.load(std::memory_order_acquire)) return;
        selected = visits;
        successful = epoch._num_successful_samples;
        failures = epoch._num_failed_samples;
        pool = epoch._num_samplable_threads;
        suppressed = epoch._num_suppressed_sampled_run;
        observed.store(true, std::memory_order_release);
    }

    void timerLoop() override {
        auto collect = [&](std::vector<ThreadEntry>& entries) {
            visits = 0;
            Profiler::instance()->threadFilter()->collect(entries);
        };
        auto sample = [&](ThreadEntry entry, int& failed, int&, int&, int&, bool) {
            ++visits;
            if (mixed_outcomes && visits % 4 == 0) {
                ++failed;
                return WallClockCandidateOutcome::SIGNAL_FAILED;
            }
            if (mixed_outcomes && visits % 2 == 0) {
                return WallClockCandidateOutcome::SIGNAL_SENT;
            }
            if (suppressAlreadySampled(entry)) {
                return WallClockCandidateOutcome::PRECHECK_REJECTED;
            }
            return WallClockCandidateOutcome::SIGNAL_SENT;
        };
        timerLoopCommon<ThreadEntry>(collect, sample, [] {}, reservoir_size, 1000000);
    }
};

class WallClockFilteredSelectionTest : public ::testing::Test {
protected:
    FilteredPrecheckWallClock clock;
    std::vector<int> slots;
    using SignalHandler = void (*)(int);
    SignalHandler previous_handler = SIG_DFL;

    void SetUp() override {
        previous_handler = std::signal(WAKEUP_SIGNAL, +[](int) {});
        auto* registry = Profiler::instance()->threadFilter();
        auto* tracker = Profiler::instance()->blockTracker();
        registry->init("0");
        WallClockCounters::drainSuppressedSampledRun();
        for (int i = 0; i < FilteredPrecheckWallClock::pool_size; ++i) {
            int tid = 3000000 + i;
            int id = registry->registerThread(tid);
            ASSERT_GE(id, 0);
            slots.push_back(id);
            ASSERT_TRUE(registry->add(tid, id));
            ASSERT_NE(0u, tracker->enterBlockedRun(registry, id, OSThreadState::SLEEPING));
            tracker->slotForId(id)->markSampledThisRun(OSThreadState::SLEEPING);
        }
        clock.enableEvents(true);
    }

    void TearDown() override {
        clock.stop();
        clock.enableEvents(false);
        auto* registry = Profiler::instance()->threadFilter();
        for (int id : slots) registry->unregisterThread(id);
        registry->deactivateRecording();
        WallClockCounters::drainSuppressedSampledRun();
        std::signal(WAKEUP_SIGNAL, previous_handler);
    }

    void run() {
        Arguments args;
        args._wall = 1000000;
        ASSERT_FALSE(clock.start(args));
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (!clock.observed.load(std::memory_order_acquire) &&
               std::chrono::steady_clock::now() < deadline) {
            std::this_thread::yield();
        }
        ASSERT_TRUE(clock.observed.load(std::memory_order_acquire));
        clock.stop();
    }
};

TEST_F(WallClockFilteredSelectionTest, SuppressedSelectionsConsumeReservoirAndEpochCapacity) {
    run();
    EXPECT_EQ(512u, clock.pool);
    EXPECT_EQ(16u, clock.selected);
    EXPECT_EQ(16u, clock.successful);
    EXPECT_EQ(0u, clock.failures);
    EXPECT_EQ(16u, clock.suppressed);
}

TEST_F(WallClockFilteredSelectionTest, FailedSignalsDoNotCountAsSuccessfulSelections) {
    clock.mixed_outcomes = true;
    run();
    EXPECT_EQ(512u, clock.pool);
    EXPECT_EQ(16u, clock.selected);
    EXPECT_EQ(12u, clock.successful);
    EXPECT_EQ(4u, clock.failures);
    EXPECT_EQ(8u, clock.suppressed);
}

// Model a fixed unfiltered population through the production selection/epoch loop.
class UnfilteredWeightWallClock : public BaseWallClock {
public:
    static constexpr int pool_size = 128;
    static constexpr int reservoir_size = 16;
    static constexpr int rounds = 2000;
    int suppressed_population = 112;
    std::atomic<bool> observed{false};
    double effective_weight = 0;
    u32 max_visits = 0;
    u32 max_lookups = 0;
    u64 rejected = 0;
    const char* name() override { return "Unfiltered weighting test timer"; }
private:
    int completed = 0;
    u32 visits = 0;
    u32 signals = 0;
    u32 lookups = 0;
    void observeEpochForTest(const WallClockEpochEvent& epoch) override {
        if (observed.load(std::memory_order_acquire)) return;
        max_visits = std::max(max_visits, visits);
        max_lookups = std::max(max_lookups, lookups);
        if (epoch._num_successful_samples != 0) {
            effective_weight += static_cast<double>(signals) *
                epoch._num_samplable_threads / epoch._num_successful_samples;
        }
        if (++completed == rounds) observed.store(true, std::memory_order_release);
    }
    void timerLoop() override {
        auto collect = [&](std::vector<int>& entries) {
            visits = signals = lookups = 0;
            for (int i = 0; i < pool_size; ++i) entries.push_back(i);
        };
        auto sample = [&](int candidate, int&, int&, int&, int& registry_lookups, bool lookup) {
            ++visits;
            if (lookup) { ++registry_lookups; ++lookups; }
            if (candidate < suppressed_population) {
                if (!observed.load(std::memory_order_acquire)) ++rejected;
                return WallClockCandidateOutcome::PRECHECK_REJECTED;
            }
            ++signals;
            return WallClockCandidateOutcome::SIGNAL_SENT;
        };
        timerLoopCommon<int>(collect, sample, [] {}, reservoir_size, 1000, true);
    }
};

TEST(WallClockUnfilteredSelectionTest, MixedPopulationRetainsEffectiveWeightAndLookupBound) {
    auto previous = std::signal(WAKEUP_SIGNAL, +[](int) {});
    UnfilteredWeightWallClock clock;
    clock.enableEvents(true);
    Arguments args;
    args._wall = 1000;
    ASSERT_FALSE(clock.start(args));
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!clock.observed.load(std::memory_order_acquire) &&
           std::chrono::steady_clock::now() < deadline) std::this_thread::yield();
    clock.stop();
    clock.enableEvents(false);
    std::signal(WAKEUP_SIGNAL, previous);
    ASSERT_TRUE(clock.observed.load(std::memory_order_acquire));
    double expected = (clock.pool_size - clock.suppressed_population) * clock.rounds;
    EXPECT_NEAR(expected, clock.effective_weight, expected * 0.15);
    EXPECT_LE(clock.max_visits, clock.reservoir_size);
    EXPECT_LE(clock.max_lookups, clock.reservoir_size);
    EXPECT_GT(clock.max_lookups, 0u);
    EXPECT_GT(clock.rejected, 0u);
}

class EpochWindowBoundaryWallClock : public BaseWallClock {
public:
    int initial_pool = 16;
    int later_pool = 160;
    u64 origin_epoch = 0;
    std::atomic<bool> completed{false};
    std::vector<WallClockEpochEvent> closed;
    const char* name() override { return "Epoch boundary test timer"; }

private:
    void observeClosedEpochForTest(const WallClockEpochEvent& epoch) override {
        closed.push_back(epoch);
    }
    void timerLoop() override {
        int pass = 0;
        auto collect = [&](std::vector<int>& entries) {
            if (pass == 1) origin_epoch = WallClockCounters::samplingEpochStart();
            int population = pass < 10 ? initial_pool : later_pool;
            for (int tid = 0; tid < population; ++tid) entries.push_back(tid);
        };
        auto sample = [](int, int&, int&, int&, int&, bool) {
            return WallClockCandidateOutcome::SIGNAL_SENT;
        };
        auto clean = [&] {
            if (++pass > 11) completed.store(true, std::memory_order_release);
        };
        timerLoopCommon<int>(collect, sample, clean, 16, 1000000);
    }
};

// Pool sizes stay within the reservoir so every candidate is selected each pass.
class SingleCloseWallClock : public BaseWallClock {
public:
    // Passes on which candidate 0 is suppressed; pass 10 opens the larger-pool epoch.
    std::vector<int> suppressed_passes{10};
    // Passes on which one suppression arrives in collect, before dispatch.
    std::vector<int> collect_suppressed_passes;
    std::atomic<bool> completed{false};
    std::vector<WallClockEpochEvent> closed;
    const char* name() override { return "Single close test timer"; }

private:
    void observeClosedEpochForTest(const WallClockEpochEvent& epoch) override {
        closed.push_back(epoch);
    }
    void timerLoop() override {
        int pass = 0;
        auto collect = [&](std::vector<int>& entries) {
            if (std::find(collect_suppressed_passes.begin(), collect_suppressed_passes.end(), pass) !=
                collect_suppressed_passes.end()) {
                WallClockCounters::incrementSuppressedSampledRun();
            }
            int population = pass < 10 ? 8 : 16;
            for (int tid = 0; tid < population; ++tid) entries.push_back(tid);
        };
        auto sample = [&](int tid, int& failures, int&, int&, int&, bool) {
            if (tid == 0 && std::find(suppressed_passes.begin(), suppressed_passes.end(), pass) !=
                                suppressed_passes.end()) {
                WallClockCounters::incrementSuppressedSampledRun();
            }
            if (pass >= 20 && tid == 0) {
                failures++;
                return WallClockCandidateOutcome::SIGNAL_FAILED;
            }
            return WallClockCandidateOutcome::SIGNAL_SENT;
        };
        auto clean = [&] {
            if (++pass > 30) completed.store(true, std::memory_order_release);
        };
        timerLoopCommon<int>(collect, sample, clean, 16, 1000000);
    }
};

static void runSingleClose(SingleCloseWallClock& clock) {
    auto previous_handler = std::signal(WAKEUP_SIGNAL, +[](int) {});
    WallClockCounters::drainSuppressedSampledRun();
    clock.enableEvents(true);
    Arguments args;
    args._wall = 1000000;
    bool started = !clock.start(args);
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (started && !clock.completed.load(std::memory_order_acquire) &&
           std::chrono::steady_clock::now() < deadline) std::this_thread::yield();
    clock.stop();
    clock.enableEvents(false);
    std::signal(WAKEUP_SIGNAL, previous_handler);
    ASSERT_TRUE(started);
    ASSERT_TRUE(clock.completed.load());
}

TEST(WallClockSamplingEpochTest, EachStatisticsChangeClosesOneEpoch) {
    SingleCloseWallClock clock;
    ASSERT_NO_FATAL_FAILURE(runSingleClose(clock));
    auto same_stats = [](const WallClockEpochEvent& a, const WallClockEpochEvent& b) {
        return a._num_samplable_threads == b._num_samplable_threads &&
               a._num_successful_samples == b._num_successful_samples &&
               a._num_failed_samples == b._num_failed_samples;
    };
    ASSERT_GE(clock.closed.size(), 3u) << "Pool and outcome changes must each close an epoch";
    int pool_changes = 0;
    int outcome_changes = 0;
    for (size_t i = 0; i + 1 < clock.closed.size(); ++i) {
        const auto& current = clock.closed[i];
        const auto& next = clock.closed[i + 1];
        if (same_stats(current, next)) {
            // Only the one-second cap may split unchanged statistics.
            EXPECT_GE(current._duration_millis, 1000u) << "Duplicate epoch at index " << i;
        }
        pool_changes += current._num_samplable_threads == 8 && next._num_samplable_threads == 16;
        outcome_changes += current._num_failed_samples == 0 && next._num_failed_samples == 1;
        if (current._num_samplable_threads == 8 && next._num_samplable_threads == 16) {
            EXPECT_EQ(1u, next._num_suppressed_sampled_run) << "The opening pass keeps its suppression";
        }
    }
    EXPECT_EQ(1, pool_changes);
    EXPECT_EQ(1, outcome_changes);
}

TEST(WallClockSamplingEpochTest, SuppressionsAccumulateIntoOpenEpoch) {
    SingleCloseWallClock clock;
    clock.suppressed_passes = {2, 3, 4, 5, 11, 12, 13};
    ASSERT_NO_FATAL_FAILURE(runSingleClose(clock));
    // Only the pool change (pass 10) and the outcome change (pass 20) close epochs.
    ASSERT_GE(clock.closed.size(), 3u);
    const auto& small_pool = clock.closed[0];
    const auto& large_pool = clock.closed[1];
    EXPECT_EQ(8u, small_pool._num_samplable_threads);
    EXPECT_EQ(4u, small_pool._num_suppressed_sampled_run);
    EXPECT_EQ(16u, large_pool._num_samplable_threads);
    EXPECT_EQ(0u, large_pool._num_failed_samples);
    EXPECT_EQ(3u, large_pool._num_suppressed_sampled_run);
    EXPECT_EQ(1u, clock.closed[2]._num_failed_samples);
}

TEST(WallClockSamplingEpochTest, OutcomeChangeAttributesCurrentPassSuppressionToNewEpoch) {
    SingleCloseWallClock clock;
    // Pass 20 changes outcomes under an unchanged 16-thread pool.
    clock.suppressed_passes = {20};
    ASSERT_NO_FATAL_FAILURE(runSingleClose(clock));
    ASSERT_GE(clock.closed.size(), 3u);
    const auto& before_change = clock.closed[1];
    const auto& after_change = clock.closed[2];
    ASSERT_EQ(0u, before_change._num_failed_samples);
    ASSERT_EQ(1u, after_change._num_failed_samples);
    EXPECT_EQ(0u, before_change._num_suppressed_sampled_run);
    EXPECT_EQ(1u, after_change._num_suppressed_sampled_run);
}

// A suppression counted between passes belongs to the epoch open before the
// outcome-change close, not to the successor opened by that pass.
TEST(WallClockSamplingEpochTest, PreDispatchSuppressionStaysWithClosedPredecessorEpoch) {
    SingleCloseWallClock clock;
    clock.collect_suppressed_passes = {20};
    clock.suppressed_passes = {20};
    ASSERT_NO_FATAL_FAILURE(runSingleClose(clock));
    ASSERT_GE(clock.closed.size(), 3u);
    const auto& before_change = clock.closed[1];
    const auto& after_change = clock.closed[2];
    ASSERT_EQ(0u, before_change._num_failed_samples);
    ASSERT_EQ(1u, after_change._num_failed_samples);
    EXPECT_EQ(1u, before_change._num_suppressed_sampled_run);
    EXPECT_EQ(1u, after_change._num_suppressed_sampled_run);
}

TEST(WallClockSamplingEpochTest, PopulationBoundaryClosesWithPriorScaleInBothDirections) {
    auto previous_handler = std::signal(WAKEUP_SIGNAL, +[](int) {});
    for (const auto& pools : {std::pair<int, int>{16, 160}, {160, 16}}) {
        EpochWindowBoundaryWallClock clock;
        clock.initial_pool = pools.first;
        clock.later_pool = pools.second;
        clock.enableEvents(true);
        Arguments args;
        args._wall = 1000000;
        bool started = !clock.start(args);
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (started && !clock.completed.load(std::memory_order_acquire) &&
               std::chrono::steady_clock::now() < deadline) std::this_thread::yield();
        clock.stop();
        clock.enableEvents(false);
        EXPECT_TRUE(started);
        EXPECT_TRUE(clock.completed.load());
        bool found = false;
        for (const auto& epoch : clock.closed) {
            if (epoch._start_time != clock.origin_epoch) continue;
            found = true;
            EXPECT_EQ(static_cast<u32>(pools.first), epoch._num_samplable_threads);
            EXPECT_EQ(16u, epoch._num_successful_samples);
            double effective = 9.0 * epoch._num_samplable_threads / epoch._num_successful_samples;
            EXPECT_DOUBLE_EQ(9.0 * pools.first / 16, effective);
        }
        EXPECT_TRUE(found) << "The original sampling window was not closed";
    }
    std::signal(WAKEUP_SIGNAL, previous_handler);
}
