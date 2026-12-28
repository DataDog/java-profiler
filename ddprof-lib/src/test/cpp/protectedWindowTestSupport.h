/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _PROTECTED_WINDOW_TEST_SUPPORT_H
#define _PROTECTED_WINDOW_TEST_SUPPORT_H

#include <setjmp.h>
#include <signal.h>
#include <gtest/gtest.h>

#include "../../main/cpp/guards.h"
#include "../../main/cpp/profiler.h"
#include "../../main/cpp/threadLocalData.h"

// Runs `fn` inside a sigsetjmp window on `pt`, as walkVM() runs the DIRECT_ACCESS
// VMStructs accessors. False if a fault in `fn` was recovered, which needs
// Profiler::segvHandler installed (see HotspotResolveCrashProtectionTest).
template <typename Fn>
bool runInProtectedWindow(ProfiledThread* pt, Fn fn) {
    sigjmp_buf ctx;
    JmpCtxScope scope(pt);
    if (sigsetjmp(ctx, ::CRASH_PROTECTION_SAVEMASK) != 0) {
        SIGNAL_HANDLER_UNWIND_AFTER_LONGJMP();
        scope.restore();
        return false;
    }
    scope.install(&ctx);
    fn();
    return true;
}

// Installs Profiler's SIGSEGV/SIGBUS handlers with SA_SIGINFO | SA_RESTART | SA_NODEFER and an
// empty mask, then restores the full previous actions. SafeAccess faults resume in place; any
// other walk fault siglongjmps to the walker's landing pad.
class ProfilerFaultHandlersScope {
    struct sigaction _segv{};
    struct sigaction _bus{};
    static void install(int signo, SigAction handler, struct sigaction* old) {
        struct sigaction action{};
        action.sa_sigaction = handler;
        action.sa_flags = SA_SIGINFO | SA_RESTART | SA_NODEFER;
        sigemptyset(&action.sa_mask);
        EXPECT_EQ(0, sigaction(signo, &action, old));
    }
public:
    ProfilerFaultHandlersScope() {
        install(SIGSEGV, Profiler::segvHandler, &_segv);
        install(SIGBUS, Profiler::busHandler, &_bus);
    }
    ~ProfilerFaultHandlersScope() {
        EXPECT_EQ(0, sigaction(SIGSEGV, &_segv, nullptr));
        EXPECT_EQ(0, sigaction(SIGBUS, &_bus, nullptr));
    }
    ProfilerFaultHandlersScope(const ProfilerFaultHandlersScope&) = delete;
    ProfilerFaultHandlersScope& operator=(const ProfilerFaultHandlersScope&) = delete;
};

#endif // _PROTECTED_WINDOW_TEST_SUPPORT_H
