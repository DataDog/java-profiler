/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <algorithm>
#include <array>
#include <vector>
#include "counters.h"
#include "hotspot/vmStructs.inline.h"
#include "jvmThread.h"
#include "profiler.h"
#include "threadLocalData.inline.h"

class VMTestAccessor {
public:
    struct State { JavaVM* vm; jvmtiEnv* jvmti; bool hotspot; int java_version; int hotspot_version; };
    static State state() { return {VM::_vm, VM::_jvmti, VM::_hotspot, VM::_java_version, VM::_hotspot_version}; }
    static void state(State s) {
        VM::_vm = s.vm; VM::_jvmti = s.jvmti; VM::_hotspot = s.hotspot;
        VM::_java_version = s.java_version; VM::_hotspot_version = s.hotspot_version;
    }
};

class JVMThreadTestAccessor {
public:
    static jfieldID tid() { return JVMThread::_tid; }
    static void install(pthread_key_t key, jfieldID tid) {
        JVMThread::_tid = tid; JVMThread::_jvm_thread._key = key;
    }
};

class ProfilerTestAccessor {
public:
    // The bump dump() makes on every chunk.
    static void bumpEpochAsDump() {
        __atomic_add_fetch(&Profiler::instance()->_epoch, 1, __ATOMIC_SEQ_CST);
    }
    struct State {
        int depth;
        AllocStack mode;
        bool omit;
        std::array<CallTraceBuffer*, CONCURRENCY_LEVEL> buffers;
        std::array<size_t, CONCURRENCY_LEVEL> capacity;
    };
    static State state() {
        Profiler* p = Profiler::instance();
        State s{p->_max_stack_depth, p->_alloc_stack, p->_omit_stacktraces, {}, {}};
        for (int i = 0; i < CONCURRENCY_LEVEL; i++) {
            s.buffers[i] = p->_calltrace_buffer[i]; s.capacity[i] = p->_calltrace_buffer_capacity[i];
        }
        return s;
    }
    static void state(const State& s) {
        Profiler* p = Profiler::instance();
        p->_max_stack_depth = s.depth; p->_alloc_stack = s.mode; p->_omit_stacktraces = s.omit;
        for (int i = 0; i < CONCURRENCY_LEVEL; i++) {
            p->_calltrace_buffer[i] = s.buffers[i]; p->_calltrace_buffer_capacity[i] = s.capacity[i];
        }
    }
    static void processTraces(std::function<void(const CallTraceSet&)> processor) {
        Profiler::instance()->_call_trace_storage.processTraces(processor);
    }
    // The storage holds no tables until a recording starts (acquire()); these
    // tests record samples without starting the profiler.
    static void acquireStorage() { Profiler::instance()->_call_trace_storage.acquire(); }
    static void releaseStorage() { Profiler::instance()->_call_trace_storage.release(); }
    static bool verify(const ASGCT_CallFrame* frames, int count, int max_depth) {
        std::vector<jvmtiFrameInfo> scratch(CallTraceBuffer::verificationDepth(max_depth));
        return Profiler::verifyAllocStack(frames, count, reinterpret_cast<jthread>(1), max_depth, scratch.data());
    }
};

namespace {
std::vector<jvmtiFrameInfo> expected;
jvmtiError stack_error = JVMTI_ERROR_NONE;
int stack_calls = 0;
jint last_start = -1;
jint last_limit = -1;
JNINativeInterface_ jni_table{};
JNIEnv jni_env{&jni_table};

jint JNICALL getEnv(JavaVM*, void** out, jint) { *out = &jni_env; return JNI_OK; }
jvmtiError JNICALL getStackTrace(jvmtiEnv*, jthread, jint start, jint limit,
                                 jvmtiFrameInfo* out, jint* count) {
    stack_calls++;
    last_start = start;
    last_limit = limit;
    if (stack_error != JVMTI_ERROR_NONE) return stack_error;
    *count = std::min(limit, std::max(0, static_cast<jint>(expected.size()) - start));
    for (int i = 0; i < *count; i++) out[i] = expected[start + i];
    return JVMTI_ERROR_NONE;
}

ASGCT_CallFrame frame(int method = 1, int bci = 7) {
    ASGCT_CallFrame f{};
    f.method_id = reinterpret_cast<jmethodID>(method);
    f.bci = FrameType::encode(FRAME_JIT_COMPILED, bci);
    return f;
}
}

class AllocStackDiagnosticsTest : public ::testing::Test, protected VMStructs {
protected:
    VMTestAccessor::State old_vm{};
    ProfilerTestAccessor::State old_profiler{};
    JNIInvokeInterface_ vm_table{};
    JavaVM vm{&vm_table};
    jvmtiInterface_1_ jvmti_table{};
    jvmtiEnv jvmti{&jvmti_table};
    pthread_key_t old_key = INVALID_KEY, key = INVALID_KEY;
    jfieldID old_tid = nullptr;
    uint64_t old_thread_size = 0, old_anchor_size = 0;
    offset old_anchor_offset = -1, old_sp_offset = -1, old_cont_offset = -1;
    uintptr_t anchor_sp = 0;
    std::vector<CallTraceBuffer> buffer;

    void SetUp() override {
        old_vm = VMTestAccessor::state();
        old_profiler = ProfilerTestAccessor::state();
        vm_table.GetEnv = getEnv;
        jvmti_table.GetStackTrace = getStackTrace;
        VMTestAccessor::state({&vm, &jvmti, true, 17, 17});
        ProfiledThread::initCurrentThread();
        ASSERT_NE(nullptr, ProfiledThread::current());
        ProfiledThread::current()->setJavaThread(true);
        old_key = JVMThread::key(); old_tid = JVMThreadTestAccessor::tid();
        ASSERT_EQ(0, pthread_key_create(&key, nullptr));
        ASSERT_EQ(0, pthread_setspecific(key, &anchor_sp));
        JVMThreadTestAccessor::install(key, reinterpret_cast<jfieldID>(1));
        old_thread_size = TYPE_SIZE_NAME(VMThread); old_anchor_size = TYPE_SIZE_NAME(VMJavaFrameAnchor);
        old_anchor_offset = _thread_anchor_offset; old_sp_offset = _anchor_sp_offset;
        old_cont_offset = _cont_entry_offset;
        TYPE_SIZE_NAME(VMThread) = sizeof(anchor_sp); TYPE_SIZE_NAME(VMJavaFrameAnchor) = sizeof(anchor_sp);
        _thread_anchor_offset = 0; _anchor_sp_offset = 0;
        buffer.resize(CallTraceBuffer::capacity(8, ALLOCSTACK_VM));
        auto state = old_profiler;
        state.depth = 8; state.mode = ALLOCSTACK_VM; state.omit = false;
        state.buffers.fill(buffer.data()); state.capacity.fill(buffer.size());
        ProfilerTestAccessor::state(state);
        ProfilerTestAccessor::acquireStorage();
        Counters::set(ALLOC_STACK_VERIFIED, 0); Counters::set(ALLOC_STACK_MISMATCH, 0);
        Counters::set(ALLOC_STACK_VM_FALLBACK, 0); Counters::set(ALLOC_STACK_VM, 0);
        stack_error = JVMTI_ERROR_NONE; stack_calls = 0;
        last_start = -1; last_limit = -1;
        expected = {{reinterpret_cast<jmethodID>(1), 7}};
    }

    void TearDown() override {
        ProfilerTestAccessor::releaseStorage();
        ProfilerTestAccessor::state(old_profiler);
        _thread_anchor_offset = old_anchor_offset; _anchor_sp_offset = old_sp_offset;
        _cont_entry_offset = old_cont_offset;
        TYPE_SIZE_NAME(VMThread) = old_thread_size; TYPE_SIZE_NAME(VMJavaFrameAnchor) = old_anchor_size;
        JVMThreadTestAccessor::install(old_key, old_tid);
        if (key != INVALID_KEY) pthread_key_delete(key);
        ProfiledThread::release();
        VMTestAccessor::state(old_vm);
    }

    u64 recordAllocationTrace() {
        auto state = ProfilerTestAccessor::state();
        state.mode = ALLOCSTACK_JVMTI;
        ProfilerTestAccessor::state(state);
        return Profiler::instance()->recordJVMTISample(
            7, 1, reinterpret_cast<jthread>(1), BCI_ALLOC, nullptr, true,
            Profiler::instance()->recordingSession());
    }

    static StackStart anchoredStart(int depth, jmethodID anchor) {
        StackStart start(depth);
        start.anchors[0] = anchor;
        return start;
    }

    u64 recordTaskTrace(StackStart start_depth) {
        TaskBlockEvent event{};
        EXPECT_EQ(Profiler::TaskBlockRecordResult::RECORD_FAILED,
                  Profiler::instance()->recordTaskBlock(
                      1, reinterpret_cast<jthread>(1), start_depth, &event));
        return event._callTraceId;
    }

    void assertTrace(u64 id, int count, bool truncated, int start = 0,
                     bool continuation = false) {
        bool found = false;
        ProfilerTestAccessor::processTraces([&](const CallTraceSet& traces) {
            for (const CallTrace* trace : traces) {
                if (trace->trace_id != id) continue;
                found = true;
                EXPECT_EQ(count, trace->num_frames);
                EXPECT_EQ(truncated, trace->truncated);
                if (trace->num_frames != count || count == 0) continue;
                EXPECT_EQ(expected[start].method, trace->frames[0].method_id);
                if (continuation) {
                    EXPECT_EQ(BCI_NATIVE_FRAME, trace->frames[count - 1].bci);
                    EXPECT_STREQ("JVM Continuation",
                                 reinterpret_cast<const char*>(trace->frames[count - 1].method_id));
                } else {
                    EXPECT_EQ(expected[start + count - 1].method, trace->frames[count - 1].method_id);
                }
            }
        });
        EXPECT_TRUE(found);
    }

    void assertCounts(long long checked, long long mismatches) {
        EXPECT_EQ(checked, Counters::getCounter(ALLOC_STACK_VERIFIED));
        EXPECT_EQ(mismatches, Counters::getCounter(ALLOC_STACK_MISMATCH));
    }
};

TEST_F(AllocStackDiagnosticsTest, MatchingFramesCountOneCheckWithoutMismatch) {
    ASGCT_CallFrame f = frame();
    EXPECT_TRUE(ProfilerTestAccessor::verify(&f, 1, 8));
    assertCounts(1, 0);
}

TEST_F(AllocStackDiagnosticsTest, MethodMismatchAloneIsDetected) {
    ASGCT_CallFrame f = frame(2, 7);
    // A mismatch is still a completed comparison.
    EXPECT_TRUE(ProfilerTestAccessor::verify(&f, 1, 8));
    assertCounts(1, 1);
}

TEST_F(AllocStackDiagnosticsTest, BytecodeMismatchAloneIsDetected) {
    ASGCT_CallFrame f = frame(1, 8);
    ProfilerTestAccessor::verify(&f, 1, 8);
    assertCounts(1, 1);
}

TEST_F(AllocStackDiagnosticsTest, CountMismatchBelowTheComparisonLimitIsDetected) {
    ASGCT_CallFrame frames[2] = {frame(), frame()};
    ProfilerTestAccessor::verify(frames, 2, 8);
    assertCounts(1, 1);
    expected.push_back(expected[0]);
    ProfilerTestAccessor::verify(frames, 1, 8);
    assertCounts(2, 2);
}

TEST_F(AllocStackDiagnosticsTest, FilledComparisonWindowChecksOnlyItsPrefix) {
    std::vector<ASGCT_CallFrame> frames(1025, frame());
    expected.resize(1024, expected[0]);
    ProfilerTestAccessor::verify(frames.data(), frames.size(), 2048);
    assertCounts(1, 0);
}

TEST_F(AllocStackDiagnosticsTest, FailedJvmtiCallDoesNotCountAsChecked) {
    stack_error = JVMTI_ERROR_INTERNAL;
    ASGCT_CallFrame f = frame();
    EXPECT_FALSE(ProfilerTestAccessor::verify(&f, 1, 8));
    assertCounts(0, 0);
}

TEST_F(AllocStackDiagnosticsTest, ZeroFramePlatformWalkCountsJvmtiFallback) {
    u64 trace = Profiler::instance()->recordJVMTISample(1, 1, reinterpret_cast<jthread>(1),
                                                     BCI_ALLOC, nullptr, true,
                                                     Profiler::instance()->recordingSession());
    EXPECT_NE(0u, trace);
    EXPECT_EQ(1, stack_calls);
    EXPECT_EQ(1, Counters::getCounter(ALLOC_STACK_VM_FALLBACK));
    EXPECT_EQ(0, Counters::getCounter(ALLOC_STACK_VM));
    EXPECT_FALSE(ProfiledThread::current()->isProtected());
}

// An allocation callback reads the recording session before it resolves its
// class id. If a stop() moved it meanwhile, recordJVMTISample() must drop the
// sample before capturing a stack or emitting anything, and a sample carrying
// the current session must still be recorded afterwards.
TEST_F(AllocStackDiagnosticsTest, StaleRecordingSessionIsRejected) {
    u32 current = Profiler::instance()->recordingSession();

    u64 stale = Profiler::instance()->recordJVMTISample(
        1, 1, reinterpret_cast<jthread>(1), BCI_ALLOC, nullptr, true, current - 1);
    EXPECT_EQ(0u, stale);
    EXPECT_EQ(0, stack_calls) << "a stale sample must be dropped before the stack walk";

    u64 fresh = Profiler::instance()->recordJVMTISample(
        1, 1, reinterpret_cast<jthread>(1), BCI_ALLOC, nullptr, true, current);
    EXPECT_NE(0u, fresh);
    EXPECT_EQ(1, stack_calls);
}

// A dump rotates the dictionaries but keeps their ids, so a callback whose
// class id straddles one must still be recorded.
TEST_F(AllocStackDiagnosticsTest, DumpEpochBumpDoesNotRejectSample) {
    u32 session = Profiler::instance()->recordingSession();
    ProfilerTestAccessor::bumpEpochAsDump();

    u64 trace = Profiler::instance()->recordJVMTISample(
        1, 1, reinterpret_cast<jthread>(1), BCI_ALLOC, nullptr, true, session);
    EXPECT_NE(0u, trace);
    EXPECT_EQ(1, stack_calls);
}

TEST_F(AllocStackDiagnosticsTest, JvmtiTruncationRequiresAFrameBeyondTheLimit) {
    for (int count : {8, 9}) {
        expected.resize(count, expected[0]);
        auto state = ProfilerTestAccessor::state();
        state.mode = ALLOCSTACK_JVMTI;
        ProfilerTestAccessor::state(state);
        u64 id = Profiler::instance()->recordJVMTISample(1, 1, reinterpret_cast<jthread>(1),
                                                        BCI_ALLOC, nullptr, true,
                                                     Profiler::instance()->recordingSession());
        bool found = false;
        ProfilerTestAccessor::processTraces([&](const CallTraceSet& traces) {
            for (const CallTrace* trace : traces) {
                if (trace->trace_id == id) {
                    found = true;
                    EXPECT_EQ(8, trace->num_frames);
                    EXPECT_EQ(count > 8, trace->truncated);
                }
            }
        });
        EXPECT_TRUE(found);
    }
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockTruncationRequiresAFrameBeyondTheLimit) {
    for (int count : {8, 9}) {
        expected.resize(count + 2);
        for (int i = 0; i < count + 2; i++) {
            expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};
        }
        u64 id = recordTaskTrace(2);
        EXPECT_EQ(2, last_start);
        EXPECT_EQ(9, last_limit);
        assertTrace(id, 8, count > 8, 2);
        EXPECT_FALSE(ProfiledThread::current()->isProtected());
    }
}

TEST_F(AllocStackDiagnosticsTest, AllocationJvmtiErrorsAndZeroFramesRetainDroppedTraceSemantics) {
    for (jvmtiError error : {JVMTI_ERROR_INTERNAL, JVMTI_ERROR_NONE}) {
        stack_error = error;
        expected.clear();
        u64 id = recordAllocationTrace();
        EXPECT_EQ(0, last_start);
        EXPECT_EQ(9, last_limit);
        EXPECT_EQ(CallTraceStorage::DROPPED_TRACE_ID, id);
        EXPECT_FALSE(ProfiledThread::current()->isProtected());
    }
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockJvmtiErrorsAndZeroFramesFailBeforeRecording) {
    for (jvmtiError error : {JVMTI_ERROR_INTERNAL, JVMTI_ERROR_NONE}) {
        stack_error = error;
        stack_calls = 0;
        expected.clear();
        TaskBlockEvent event{};
        EXPECT_EQ(Profiler::TaskBlockRecordResult::STACK_CAPTURE_FAILED,
                  Profiler::instance()->recordTaskBlock(
                      1, reinterpret_cast<jthread>(1), 2, &event));
        EXPECT_EQ(0u, event._callTraceId);
        // The depth-2 capture is empty, so the exit retries once at depth 1.
        EXPECT_EQ(1, last_start);
        EXPECT_EQ(2, stack_calls);
        EXPECT_FALSE(ProfiledThread::current()->isProtected());
    }
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockAnchorMatchDropsTheAnchorFrameInOneCapture) {
    expected.resize(6);
    for (int i = 0; i < 6; i++) expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};
    Counters::set(TASK_BLOCK_EXIT_DEPTH_MISMATCH, 0);
    Counters::set(TASK_BLOCK_EXIT_DEPTH_FALLBACK, 0);
    Counters::set(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND, 0);

    // Calibrated depth 3: the anchor is the frame at index 2.
    u64 id = recordTaskTrace(anchoredStart(3, expected[2].method));

    EXPECT_EQ(1, stack_calls);
    EXPECT_EQ(2, last_start);
    assertTrace(id, 3, false, 3);
    EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EXIT_DEPTH_MISMATCH));
    EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EXIT_DEPTH_FALLBACK));
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockAnchorMismatchRetriesAtDepthOneAndIsCounted) {
    expected.resize(6);
    for (int i = 0; i < 6; i++) expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};
    Counters::set(TASK_BLOCK_EXIT_DEPTH_MISMATCH, 0);
    Counters::set(TASK_BLOCK_EXIT_DEPTH_FALLBACK, 0);
    Counters::set(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND, 0);

    u64 id = recordTaskTrace(anchoredStart(3, reinterpret_cast<jmethodID>(0x9999)));

    EXPECT_EQ(2, stack_calls);
    EXPECT_EQ(1, last_start);
    assertTrace(id, 5, false, 1);
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EXIT_DEPTH_MISMATCH));
    EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EXIT_DEPTH_FALLBACK));
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND));
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockAnchoredCaptureAtTheLimitIsNotMarkedTruncated) {
    // The depth-8 limit leaves exactly 8 frames below the anchor: 2 skipped + anchor + 8.
    expected.resize(11);
    for (int i = 0; i < 11; i++) expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};

    u64 id = recordTaskTrace(anchoredStart(3, expected[2].method));

    assertTrace(id, 8, false, 3);
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockAnchoredCaptureBeyondTheLimitIsTruncated) {
    expected.resize(12);
    for (int i = 0; i < 12; i++) expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};

    u64 id = recordTaskTrace(anchoredStart(3, expected[2].method));

    assertTrace(id, 8, true, 3);
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockAnchorBeyondTheStackCountsAFallbackNotAMismatch) {
    expected.resize(3);
    for (int i = 0; i < 3; i++) expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};
    Counters::set(TASK_BLOCK_EXIT_DEPTH_MISMATCH, 0);
    Counters::set(TASK_BLOCK_EXIT_DEPTH_FALLBACK, 0);
    Counters::set(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND, 0);

    u64 id = recordTaskTrace(anchoredStart(10, expected[1].method));

    // The anchor at index 1 is too far from the calibrated depth to be trusted.
    EXPECT_EQ(2, stack_calls);
    assertTrace(id, 2, false, 1);
    EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EXIT_DEPTH_MISMATCH));
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EXIT_DEPTH_FALLBACK));
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND));
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockAnchorJustBeyondAShallowerStackIsTrimmedAfterTheRetry) {
    expected.resize(3);
    for (int i = 0; i < 3; i++) expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};
    Counters::set(TASK_BLOCK_EXIT_DEPTH_MISMATCH, 0);
    Counters::set(TASK_BLOCK_EXIT_DEPTH_FALLBACK, 0);
    Counters::set(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND, 0);

    // Calibrated with the anchor at index 3; this chain lost two frames and ends above depth 3.
    u64 id = recordTaskTrace(anchoredStart(4, expected[1].method));

    EXPECT_EQ(2, stack_calls);
    assertTrace(id, 1, false, 2);
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EXIT_DEPTH_FALLBACK));
    EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND));
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockAnchorAtTheMaximumShiftIsTrimmedInOneCapture) {
    expected.resize(8);
    for (int i = 0; i < 8; i++) expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};
    Counters::set(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND, 0);

    // kMaxDepthShift frames below the calibrated depth: the last one still trimmed at.
    u64 id = recordTaskTrace(anchoredStart(3, expected[2 + StackStart::kMaxDepthShift].method));

    EXPECT_EQ(1, stack_calls);
    assertTrace(id, 3, false, 5);
    EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND));
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockAnchorFarBelowTheCalibratedDepthIsNotTrimmedAt) {
    expected.resize(8);
    for (int i = 0; i < 8; i++) expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};
    Counters::set(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND, 0);

    // An outer bridge frame 3 frames below the calibrated depth: the caller's frames stay.
    u64 id = recordTaskTrace(anchoredStart(3, expected[5].method));

    EXPECT_EQ(2, stack_calls);
    assertTrace(id, 7, false, 1);
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND));
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockAnchorAboveTheCalibratedDepthIsTrimmedAfterTheRetry) {
    expected.resize(6);
    for (int i = 0; i < 6; i++) expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};
    Counters::set(TASK_BLOCK_EXIT_DEPTH_MISMATCH, 0);
    Counters::set(TASK_BLOCK_EXIT_DEPTH_FALLBACK, 0);
    Counters::set(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND, 0);

    // Calibrated with the anchor at index 3; this chain lost two frames and has it at index 1.
    u64 id = recordTaskTrace(anchoredStart(4, expected[1].method));

    EXPECT_EQ(2, stack_calls);
    EXPECT_EQ(1, last_start);
    assertTrace(id, 4, false, 2);
    EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND));
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EXIT_DEPTH_MISMATCH));
    EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EXIT_DEPTH_FALLBACK));
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockAnchorBelowTheCalibratedDepthIsTrimmedInOneCapture) {
    expected.resize(6);
    for (int i = 0; i < 6; i++) expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};
    Counters::set(TASK_BLOCK_EXIT_DEPTH_MISMATCH, 0);
    Counters::set(TASK_BLOCK_EXIT_DEPTH_FALLBACK, 0);
    Counters::set(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND, 0);

    // Calibrated with the anchor at index 2; this chain gained a frame and has it at index 3.
    u64 id = recordTaskTrace(anchoredStart(3, expected[3].method));

    EXPECT_EQ(1, stack_calls);
    EXPECT_EQ(2, last_start);
    assertTrace(id, 2, false, 4);
    EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EXIT_ANCHOR_NOT_FOUND));
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EXIT_DEPTH_MISMATCH));
    EXPECT_EQ(0, Counters::getCounter(TASK_BLOCK_EXIT_DEPTH_FALLBACK));
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockAnchorBelowTheCalibratedDepthKeepsTruncation) {
    // Limit 8, anchor at index 3: the depth-2 capture stops at 9 frames, so frames are lost.
    expected.resize(14);
    for (int i = 0; i < 14; i++) expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};

    u64 id = recordTaskTrace(anchoredStart(3, expected[3].method));

    assertTrace(id, 7, true, 4);
}

TEST_F(AllocStackDiagnosticsTest, TaskBlockAnchorAsTheOnlyFrameIsAMismatch) {
    expected.resize(3);
    for (int i = 0; i < 3; i++) expected[i] = {reinterpret_cast<jmethodID>(0x1000 + i), 7 + i};
    Counters::set(TASK_BLOCK_EXIT_DEPTH_MISMATCH, 0);

    // Depth 3 captures only frame 2: nothing would remain after dropping the anchor.
    u64 id = recordTaskTrace(anchoredStart(3, expected[2].method));

    assertTrace(id, 2, false, 1);
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EXIT_DEPTH_MISMATCH));
}

TEST_F(AllocStackDiagnosticsTest, BothJvmtiCallersRespectContinuationAndDepthBoundaries) {
    auto vm_state = VMTestAccessor::state();
    vm_state.java_version = 27; vm_state.hotspot_version = 27;
    VMTestAccessor::state(vm_state);
    _cont_entry_offset = 0;
    anchor_sp = 1;
    for (int count : {7, 8, 9}) {
        expected.resize(count);
        for (int i = 0; i < count; i++) {
            expected[i] = {reinterpret_cast<jmethodID>(0x2000 + i), 11 + i};
        }
        u64 allocation = recordAllocationTrace();
        assertTrace(allocation, 8, count > 8, 0, count == 7);
        u64 task = recordTaskTrace(0);
        assertTrace(task, 8, count > 8, 0, count == 7);
    }
}
