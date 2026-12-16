/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _HOTSPOT_FROZENSTACKWALKER_H
#define _HOTSPOT_FROZENSTACKWALKER_H

#include "hotspot/vmStructs.h"

// Declined: a precondition excluded recovery before any chunk was read.
// Failed: a missing carrier, continuation or tail chunk, or traversal stopped early
// (also when the output buffer fills); frames already appended stay.
enum class FrozenRecovery { Declined, Failed, Recovered };

// Reads frozen callers while walkVM's fault recovery is installed. No JNI,
// allocation, heap mutation, or JVM calls are permitted during the walk.
class FrozenStackWalker : private VMStructs {
public:
    // Called under VM::ready's lock. A successful layout is immutable thereafter.
    static void init();
    // Acquires the published layout without allocation or synchronization waits.
    static bool available();
    static FrozenRecovery append(VMThread* thread, const void* sampled_pc, unsigned int continuation_depth,
                                 ASGCT_CallFrame* frames, volatile int& depth, int max_depth,
                                 bool details);
};

#endif // _HOTSPOT_FROZENSTACKWALKER_H
