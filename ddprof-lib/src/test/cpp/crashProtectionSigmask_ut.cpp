/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 *
 * A recovered crash-protection fault must not change which threads the process-wide
 * ITIMER_PROF engine samples. On macOS, a siglongjmp from a savemask-1 buffer calls
 * sigprocmask, which pins every later process-directed SIGPROF to the calling thread.
 * macOS only: Linux does not exhibit the pinning, and its SIGPROF routing makes the
 * faulting thread's first sample unpredictable.
 */

#include <gtest/gtest.h>

#ifdef __APPLE__

#include <atomic>
#include <pthread.h>
#include <signal.h>
#include <sys/time.h>
#include <unistd.h>

#include "guards.h"
#include "profiler.h"
#include "threadLocalData.inline.h"

namespace {

std::atomic<int> g_faulter_hits{0};
std::atomic<int> g_observer_hits{0};
// The handler tells the threads apart by pthread_self(): a first thread_local access can
// allocate the thread's TLS on macOS, which a signal handler must not do.
std::atomic<pthread_t> g_faulter_thread{nullptr};
std::atomic<pthread_t> g_observer_thread{nullptr};
std::atomic<bool> g_segv_handled{false};
std::atomic<bool> g_fault_started{false};

__attribute__((noinline)) void faultOnNull();

struct Phase {
    std::atomic<int> stage{0};  // 1 = fault recovered, 2 = may exit
    std::atomic<bool> recovered_ok{false};
    std::atomic<bool> segv_unblocked{false};
};
Phase g_phase;

// Faults inside the faulter's first SIGPROF delivery, like a walkVM recovery does: the
// kernel-delivered handler context is what makes the mask restore pin the timer on macOS.
void faultInsideHandler() {
    ProfiledThread* pt = ProfiledThread::current();
    volatile bool recovered = false;
    sigjmp_buf ctx;
    JmpCtxScope scope(pt);
    if (sigsetjmp(ctx, CRASH_PROTECTION_SAVEMASK) != 0) {
        scope.restore();
        recovered = true;
    } else {
        scope.install(&ctx);
        faultOnNull();
    }
    sigset_t cur;
    pthread_sigmask(SIG_BLOCK, nullptr, &cur);
    g_phase.segv_unblocked.store(sigismember(&cur, SIGSEGV) == 0);
    g_phase.recovered_ok.store(recovered);
    // On a timed-out test, keeps the stop (stage 2) its cleanup published during recovery.
    int expected_stage = 0;
    g_phase.stage.compare_exchange_strong(expected_stage, 1);
}

bool isThread(const std::atomic<pthread_t>& thread) {
    pthread_t t = thread.load();
    return t != nullptr && pthread_equal(t, pthread_self());
}

void sigprofHandler(int) {
    if (isThread(g_faulter_thread)) {
        g_faulter_hits.fetch_add(1, std::memory_order_relaxed);
        if (g_phase.stage.load() == 0 && !g_fault_started.exchange(true)) {
            faultInsideHandler();
        }
    } else if (isThread(g_observer_thread)) {
        g_observer_hits.fetch_add(1, std::memory_order_relaxed);
    }
}

// Mirrors Profiler::segvHandler's recovery step; a unit-test binary has no profiler range,
// so checkFault() recovers unconditionally while a landing pad is installed.
void segvHandler(int, siginfo_t* si, void* uc) {
    g_segv_handled.store(true, std::memory_order_relaxed);
    Profiler::checkFault(ProfiledThread::current(), si, uc);
}

void faultOnNull() {
    *static_cast<volatile int*>(nullptr) = 1;
}

// Spins on the calling thread until `hits` has grown by `delta`, or ~3 s of wall time pass.
bool observerGetsSamples(int delta) {
    int start = g_observer_hits.load();
    timespec t0;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    volatile unsigned long sink = 0;
    while (g_observer_hits.load() - start < delta) {
        sink = sink + 1;
        timespec t1;
        clock_gettime(CLOCK_MONOTONIC, &t1);
        if (t1.tv_sec - t0.tv_sec >= 3) {
            return false;
        }
    }
    return true;
}

void* faulterMain(void*) {
    ProfiledThread::initCurrentThread();
    g_faulter_thread.store(pthread_self());  // after init: the handler needs this thread's ProfiledThread
    // The creator blocked SIGPROF before pthread_create; unblock only now that this
    // thread's ProfiledThread and role exist, which the handler reads.
    sigset_t prof;
    sigemptyset(&prof);
    sigaddset(&prof, SIGPROF);
    pthread_sigmask(SIG_UNBLOCK, &prof, nullptr);
    // Keep burning CPU so a pinned timer has this thread as its target.
    while (g_phase.stage.load() < 2) {
    }
    ProfiledThread::release();
    return nullptr;
}

// Undoes the test's process-wide state on every exit path, including a failed ASSERT.
struct TestState {
    struct sigaction old_prof = {}, old_segv = {}, old_bus = {};
    bool saved_prof = false, saved_segv = false, saved_bus = false;
    pthread_t faulter;
    bool faulter_started = false;

    ~TestState() {
        // The timer stops before SIGPROF is reset, so no new signal can arrive after it.
        itimerval off = {};
        setitimer(ITIMER_PROF, &off, nullptr);
        g_phase.stage.store(2);
        if (faulter_started) {
            pthread_join(faulter, nullptr);
        }
        g_faulter_thread.store(nullptr);
        g_observer_thread.store(nullptr);
        // SIG_IGN first: it discards a SIGPROF that is still pending, which the restored
        // default action would otherwise turn into a process kill.
        signal(SIGPROF, SIG_IGN);
        if (saved_prof) sigaction(SIGPROF, &old_prof, nullptr);
        if (saved_segv) sigaction(SIGSEGV, &old_segv, nullptr);
        if (saved_bus) sigaction(SIGBUS, &old_bus, nullptr);
    }
};

// ProfiledThread::release() runs freeValue(), which blocks the profiling signals on this
// thread for good; keep the mask so a later test on the gtest main thread still gets SIGPROF.
void releaseKeepingMask() {
    sigset_t before_release;
    pthread_sigmask(SIG_BLOCK, nullptr, &before_release);
    ProfiledThread::release();
    pthread_sigmask(SIG_SETMASK, &before_release, nullptr);
}

// The previous run's teardown leaves stage 2 and the fault latch set, which would keep
// sigprofHandler() from faulting again under --gtest_repeat.
void resetRunState() {
    g_faulter_hits.store(0);
    g_observer_hits.store(0);
    g_segv_handled.store(false);
    g_fault_started.store(false);
    g_phase.stage.store(0);
    g_phase.recovered_ok.store(false);
    g_phase.segv_unblocked.store(false);
}

}  // namespace

TEST(CrashProtectionSigmask, RecoveredFaultKeepsCpuSamplingOnOtherThreads) {
    resetRunState();  // before the handler and the timer, so no SIGPROF sees the old state
    TestState state;
    struct sigaction prof_sa = {}, segv_sa = {};
    prof_sa.sa_handler = sigprofHandler;
    sigemptyset(&prof_sa.sa_mask);
    ASSERT_EQ(0, sigaction(SIGPROF, &prof_sa, &state.old_prof));
    state.saved_prof = true;
    segv_sa.sa_sigaction = segvHandler;
    segv_sa.sa_flags = SA_SIGINFO;
    sigemptyset(&segv_sa.sa_mask);
    ASSERT_EQ(0, sigaction(SIGSEGV, &segv_sa, &state.old_segv));
    state.saved_segv = true;
    ASSERT_EQ(0, sigaction(SIGBUS, &segv_sa, &state.old_bus));
    state.saved_bus = true;

    itimerval tv = {{0, 1000}, {0, 1000}};
    g_observer_thread.store(pthread_self());  // the test thread is the observer
    ASSERT_EQ(0, setitimer(ITIMER_PROF, &tv, nullptr));

    // Precondition: the observer is sampled before any fault.
    EXPECT_TRUE(observerGetsSamples(5)) << "observer received no SIGPROF before the fault";

    sigset_t prof, prev;
    sigemptyset(&prof);
    sigaddset(&prof, SIGPROF);
    pthread_sigmask(SIG_BLOCK, &prof, &prev);
    int create_rc = pthread_create(&state.faulter, nullptr, faulterMain, nullptr);
    pthread_sigmask(SIG_SETMASK, &prev, nullptr);
    ASSERT_EQ(0, create_rc);
    state.faulter_started = true;
    timespec t0;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    while (g_phase.stage.load() < 1) {
        timespec t1;
        clock_gettime(CLOCK_MONOTONIC, &t1);
        if (t1.tv_sec - t0.tv_sec >= 3) {
            break;
        }
    }
    ASSERT_EQ(1, g_phase.stage.load()) << "the faulting thread never took a SIGPROF";
    EXPECT_TRUE(g_segv_handled.load()) << "the fault never reached the SIGSEGV handler";
    EXPECT_TRUE(g_phase.recovered_ok.load()) << "landing pad was not taken";
    EXPECT_TRUE(g_phase.segv_unblocked.load()) << "SIGSEGV is still blocked after recovery";

    // The faulter is alive and busy: the observer must still be sampled.
    EXPECT_TRUE(observerGetsSamples(5)) << "observer starved while the faulting thread was alive";

    g_phase.stage.store(2);
    pthread_join(state.faulter, nullptr);
    state.faulter_started = false;

    // After the faulter exits, sampling must still reach the observer.
    EXPECT_TRUE(observerGetsSamples(5)) << "observer starved after the faulting thread exited";
}

// A handler that interrupts a protected region and faults before installing its own scope
// jumps to the outer landing pad. The pad must get back the mask of the protected region, not
// the faulting handler's mask, which has the handler's own signal blocked.
void nestedFaultingHandler(int) {
    faultOnNull();
}

TEST(CrashProtectionSigmask, NestedHandlerFaultRestoresLandingPadMask) {
    struct sigaction usr_sa = {}, segv_sa = {}, old_usr, old_segv, old_bus;
    usr_sa.sa_handler = nestedFaultingHandler;
    sigemptyset(&usr_sa.sa_mask);
    ASSERT_EQ(0, sigaction(SIGUSR1, &usr_sa, &old_usr));
    segv_sa.sa_sigaction = segvHandler;
    segv_sa.sa_flags = SA_SIGINFO;
    sigemptyset(&segv_sa.sa_mask);
    ASSERT_EQ(0, sigaction(SIGSEGV, &segv_sa, &old_segv));
    ASSERT_EQ(0, sigaction(SIGBUS, &segv_sa, &old_bus));
    ProfiledThread::initCurrentThread();

    volatile bool recovered = false;
    {
        sigjmp_buf ctx;
        JmpCtxScope scope(ProfiledThread::current());
        if (sigsetjmp(ctx, CRASH_PROTECTION_SAVEMASK) != 0) {
            scope.restore();
            recovered = true;
        } else {
            scope.install(&ctx);
            raise(SIGUSR1);
        }
    }
    sigset_t cur;
    pthread_sigmask(SIG_BLOCK, nullptr, &cur);
    bool usr1_blocked = sigismember(&cur, SIGUSR1) == 1;
    bool segv_blocked = sigismember(&cur, SIGSEGV) == 1;

    releaseKeepingMask();
    sigaction(SIGUSR1, &old_usr, nullptr);
    sigaction(SIGSEGV, &old_segv, nullptr);
    sigaction(SIGBUS, &old_bus, nullptr);

    EXPECT_TRUE(recovered) << "landing pad was not taken";
    EXPECT_FALSE(usr1_blocked) << "the handler's own signal stays blocked at the landing pad";
    EXPECT_FALSE(segv_blocked) << "SIGSEGV stays blocked at the landing pad";
}

// disarm() is for exits that did not jump: it reinstates the previous landing pad and leaves
// the thread's current mask alone, where restore() would reapply the captured one.
TEST(CrashProtectionSigmask, DisarmKeepsTheCurrentMask) {
    ProfiledThread::initCurrentThread();
    ProfiledThread* pt = ProfiledThread::current();
    ASSERT_NE(nullptr, pt);
    sigjmp_buf* outer = pt->getJmpCtx();
    sigset_t usr2, original, cur;
    sigemptyset(&usr2);
    sigaddset(&usr2, SIGUSR2);
    pthread_sigmask(SIG_BLOCK, nullptr, &original);
    ASSERT_EQ(0, sigismember(&original, SIGUSR2)) << "SIGUSR2 must start unblocked";
    bool usr2_blocked = false;
    {
        sigjmp_buf ctx;
        JmpCtxScope scope(pt);
        scope.install(&ctx);
        pthread_sigmask(SIG_BLOCK, &usr2, nullptr);
        scope.disarm();
        EXPECT_EQ(outer, pt->getJmpCtx()) << "disarm() did not reinstate the previous landing pad";
        pthread_sigmask(SIG_BLOCK, nullptr, &cur);
        usr2_blocked = sigismember(&cur, SIGUSR2) == 1;
    }
    pthread_sigmask(SIG_SETMASK, &original, nullptr);
    releaseKeepingMask();
    EXPECT_TRUE(usr2_blocked) << "disarm() reapplied the mask captured at construction";
}

// A signal that stayed pending while the first fault was handled is delivered when restore()
// unblocks it. If its handler faults before arming a scope of its own, that fault must still
// reach this landing pad rather than find no pad at all.
constexpr int PAD_MISSING_EXIT = 3;
constexpr int USR2_BLOCKED_EXIT = 4;
std::atomic<int> g_pending_handler_runs{0};

void pendingFaultingHandler(int) {
    g_pending_handler_runs.fetch_add(1);
    faultOnNull();
}

// Exits instead of returning when no landing pad is armed: returning would re-run the fault.
void segvRequiringPad(int, siginfo_t* si, void* uc) {
    ProfiledThread* pt = ProfiledThread::current();
    if (pt == nullptr || !pt->isProtected()) {
        _exit(PAD_MISSING_EXIT);
    }
    Profiler::checkFault(pt, si, uc);
}

int faultWithSignalPendingAtLandingPad() {
    struct sigaction usr_sa = {}, segv_sa = {};
    usr_sa.sa_handler = pendingFaultingHandler;
    sigemptyset(&usr_sa.sa_mask);
    segv_sa.sa_sigaction = segvRequiringPad;
    segv_sa.sa_flags = SA_SIGINFO;
    sigemptyset(&segv_sa.sa_mask);
    if (sigaction(SIGUSR2, &usr_sa, nullptr) != 0 || sigaction(SIGSEGV, &segv_sa, nullptr) != 0 ||
        sigaction(SIGBUS, &segv_sa, nullptr) != 0) {
        return 1;
    }
    sigset_t start_mask;
    pthread_sigmask(SIG_BLOCK, nullptr, &start_mask);
    if (sigismember(&start_mask, SIGUSR2) == 1) {
        return USR2_BLOCKED_EXIT;  // restore() could not unblock it, so nothing would be tested
    }
    ProfiledThread::initCurrentThread();
    volatile int landings = 0;
    sigjmp_buf ctx;
    JmpCtxScope scope(ProfiledThread::current());  // SIGUSR2 is unblocked in the captured mask
    if (sigsetjmp(ctx, CRASH_PROTECTION_SAVEMASK) != 0) {
        landings = landings + 1;
        scope.restore();  // the first pass unblocks SIGUSR2, whose handler faults back here
    } else {
        scope.install(&ctx);
        sigset_t usr2;
        sigemptyset(&usr2);
        sigaddset(&usr2, SIGUSR2);
        pthread_sigmask(SIG_BLOCK, &usr2, nullptr);
        raise(SIGUSR2);  // stays pending until restore()
        faultOnNull();
    }
    return landings == 2 && g_pending_handler_runs.load() == 1 ? 0 : 10 + landings;
}

TEST(CrashProtectionSigmask, SignalPendingAtLandingPadFaultsBackToThePad) {
    EXPECT_EXIT(_exit(faultWithSignalPendingAtLandingPad()), ::testing::ExitedWithCode(0), "");
}

#else

// A binary with no test registered leaves libgtest unreferenced, and libgtest_main then
// fails to link on Linux.
TEST(CrashProtectionSigmask, RecoveredFaultKeepsCpuSamplingOnOtherThreads) {
    GTEST_SKIP() << "macOS-only: Linux does not pin SIGPROF after a savemask-1 siglongjmp";
}

#endif  // __APPLE__
