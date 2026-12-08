/*
 * Copyright The async-profiler authors
 * Copyright 2025, 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _TSC_H
#define _TSC_H

#include "arguments.h"
#include "os.h"


const u64 NANOTIME_FREQ = 1000000000;


#if defined(__x86_64__)

#include <cpuid.h>

#define TSC_SUPPORTED true

// The lfences keep the read from executing before earlier loads or after later ones. A plain
// rdtsc can run speculatively ahead of the load that published a handoff from another thread,
// so a timestamp taken after the handoff could read lower than one taken before it.
static inline u64 rdtsc() {
    u32 lo, hi;
    asm volatile("lfence; rdtsc; lfence" : "=a" (lo), "=d" (hi) : : "memory");
    return ((u64)hi << 32) | lo;
}

// Returns true if this CPU has a good ("invariant") timestamp counter
inline bool cpuHasGoodTimestampCounter() {
    unsigned int eax, ebx, ecx, edx;

    // Check if CPUID supports misc feature flags
    __cpuid(0x80000000, eax, ebx, ecx, edx);
    if (eax < 0x80000007) {
        return 0;
    }

    // Get misc feature flags
    __cpuid(0x80000007, eax, ebx, ecx, edx);

    // Bit 8 of EDX indicates invariant TSC
    return (edx & (1 << 8)) != 0;
}

#elif defined(__aarch64__)

#define TSC_SUPPORTED true

static inline u64 rdtsc() {
    u64 value;
    asm volatile("mrs %0, cntvct_el0" : "=r"(value));
    return value;
}

inline bool cpuHasGoodTimestampCounter() {
    // AARCH64 always has a good timestamp counter.
    return true;
}

#else

#define TSC_SUPPORTED false
#define rdtsc() 0

static bool cpuHasGoodTimestampCounter() {
    return false;
}

#endif


class TSC {
  private:
    static bool _initialized;
    static bool _available;
    static bool _enabled;
    static u64 _offset;
    static u64 _frequency;
    // OS::nanotime() minus the JVM's JFR counter, read once at initialisation; 0 without a JVM.
    static u64 _jvm_nanotime_offset;
    // The part of it applied by ticks(): 0 for clock=monotonic, which keeps raw nanotime.
    static u64 _nanotime_offset;

  public:
    static void enable(Clock clock);

    static bool enabled() {
        return TSC_SUPPORTED && _enabled;
    }

    static u64 ticks() {
        return enabled() ? rdtsc() - _offset : OS::nanotime() - _nanotime_offset;
    }

    // Ticks per second.
    // When using the TSC with no JVM, since there is no calibration,
    // this function will return an incorrect value.
    static u64 frequency() {
        return enabled() ? _frequency : NANOTIME_FREQ;
    }

    // Convert ticks to milliseconds
    static u64 ticks_to_millis(u64 ticks) {
        return TSC_SUPPORTED ? 1000 * ticks / frequency() : ticks / 1000 / 1000;
    }
};

#endif // _TSC_H
