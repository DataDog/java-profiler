/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _PROTECTED_WINDOW_TEST_SUPPORT_H
#define _PROTECTED_WINDOW_TEST_SUPPORT_H

#include <setjmp.h>

#include "../../main/cpp/guards.h"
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

#endif // _PROTECTED_WINDOW_TEST_SUPPORT_H
