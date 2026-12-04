/*
 * Copyright The async-profiler authors
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <jvmti.h>
#include "tsc.h"
#include "vmEntry.h"


bool TSC::_initialized = false;
bool TSC::_available = false;
bool TSC::_enabled = false;
u64 TSC::_offset = 0;
u64 TSC::_jvm_nanotime_offset = 0;
u64 TSC::_nanotime_offset = 0;
u64 TSC::_frequency = NANOTIME_FREQ;

// JVM.getTicksFrequency() is an instance method up to JDK 24 and static from JDK 25. Returns 0
// when neither form exists; leaves no pending exception.
static u64 jfrTicksFrequency(JNIEnv* env, jclass cls) {
    jmethodID instance = env->GetMethodID(cls, "getTicksFrequency", "()J");
    if (instance != NULL) {
        jfieldID jvm = env->GetStaticFieldID(cls, "jvm", "Ljdk/jfr/internal/JVM;");
        if (jvm != NULL) {
            return env->CallLongMethod(env->GetStaticObjectField(cls, jvm), instance);
        }
    } else {
        env->ExceptionClear();
        jmethodID stat = env->GetStaticMethodID(cls, "getTicksFrequency", "()J");
        if (stat != NULL) {
            return env->CallStaticLongMethod(cls, stat);
        }
    }
    env->ExceptionClear();
    return 0;
}

void TSC::enable(Clock clock) {
    if (!TSC_SUPPORTED || clock == CLK_MONOTONIC) {
        _enabled = false;
        _nanotime_offset = 0;
        return;
    }

    if (!_initialized) {
        if (VM::loaded()) {
            JNIEnv* env = VM::jni();

            jclass cls = env->FindClass("jdk/jfr/internal/JVM");
            jmethodID counterTime;
            if (cls != NULL
                    && ((counterTime = env->GetStaticMethodID(cls, "counterTime", "()J")) != NULL)) {
                u64 frequency = jfrTicksFrequency(env, cls);
                if (frequency > NANOTIME_FREQ) {
                    // Default 1GHz frequency might mean that rdtsc is not available
                    u64 jvm_ticks = env->CallStaticLongMethod(cls, counterTime);
                    _offset = rdtsc() - jvm_ticks;
                    _frequency = frequency;
                    _available = true;
                } else if (frequency == NANOTIME_FREQ) {
                    // The JVM counter is its own nanosecond clock (macOS, Linux aarch64), which
                    // starts at JVM start. jdk.jfr converts every chunk of a file with the first
                    // chunk's start ticks, so boot-based nanotime ticks land days off.
                    u64 jvm_ticks = env->CallStaticLongMethod(cls, counterTime);
                    _jvm_nanotime_offset = OS::nanotime() - jvm_ticks;
                }
            }

            env->ExceptionClear();
        } else if (cpuHasGoodTimestampCounter()) {
            _offset = 0;
            _available = true;
        }

        _initialized = true;
    }

    _enabled = _available;
    _nanotime_offset = _jvm_nanotime_offset;
}
