/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include <algorithm>
#include <cstring>
#include <thread>

#include "guards.h"
#include "nativeMem.h"
#include "javaApi.h"
#include "profiler.h"
#include "taskBlockRecorder.h"
#include "threadLocalData.inline.h"

class ProfilerTestAccessor {
public:
    static void setProducerState(Profiler* profiler, bool enabled) {
        profiler->_task_block_enabled.store(enabled, std::memory_order_release);
        profiler->_task_block_monitor_events_enabled.store(enabled, std::memory_order_release);
    }
    static State exchangeState(Profiler* profiler, State state) {
        return profiler->_state.exchange(state, std::memory_order_acq_rel);
    }
    static void setCpaMonitorWaits(Profiler* profiler, bool enabled) {
        profiler->_cpa_monitor_waits_enabled.store(enabled, std::memory_order_release);
    }
    static void setTaskBlockEnabled(Profiler* profiler, bool enabled, bool cpa_waits) {
        profiler->setTaskBlockEnabled(enabled, cpa_waits);
    }
};

class VMTestAccessor {
public:
    static jvmtiEnv* exchangeJvmti(jvmtiEnv* jvmti) {
        jvmtiEnv* previous = VM::_jvmti;
        VM::_jvmti = jvmti;
        return previous;
    }
    static bool exchangeHotspot(bool hotspot) {
        bool previous = VM::_hotspot;
        VM::_hotspot = hotspot;
        return previous;
    }
    static bool exchangeMonitorEventsAvailable(bool available) {
        return VM::_native_monitor_events_available.exchange(available);
    }
    static bool exchangeWaitDelegation(bool delegated) {
        bool previous = VM::_monitor_wait_events_delegated.value();
        VM::_monitor_wait_events_delegated.set(delegated);
        return previous;
    }
};

class WaitDelegationOverride {
public:
    explicit WaitDelegationOverride(bool delegated)
        : _saved(VMTestAccessor::exchangeWaitDelegation(delegated)) {}
    ~WaitDelegationOverride() { VMTestAccessor::exchangeWaitDelegation(_saved); }
    WaitDelegationOverride(const WaitDelegationOverride&) = delete;
    WaitDelegationOverride& operator=(const WaitDelegationOverride&) = delete;
private:
    bool _saved;
};

class HotspotOverride {
public:
    explicit HotspotOverride(bool hotspot) : _saved(VMTestAccessor::exchangeHotspot(hotspot)) {}
    ~HotspotOverride() { VMTestAccessor::exchangeHotspot(_saved); }
    HotspotOverride(const HotspotOverride&) = delete;
    HotspotOverride& operator=(const HotspotOverride&) = delete;
private:
    bool _saved;
};

// Exercise the real producer lifecycle and registry with a minimal JNI thread
// identity. JFR stack capture is covered by the Java integration suites.
class TaskBlockProducersTest : public ::testing::Test {
protected:
    void SetUp() override {
        jni_functions.GetVersion = [](JNIEnv*) -> jint { return JNI_VERSION_1_8; };
        jni_functions.IsSameObject = [](JNIEnv*, jobject a, jobject b) -> jboolean {
            return a == b ? JNI_TRUE : JNI_FALSE;
        };
        jni_functions.DeleteLocalRef = [](JNIEnv*, jobject) {};
        jni.functions = &jni_functions;
        jvmti_functions.GetCurrentThread = [](jvmtiEnv*, jthread* thread) -> jvmtiError {
            *thread = testThread();
            return JVMTI_ERROR_NONE;
        };
        jvmti.functions = &jvmti_functions;
        previous_jvmti = VMTestAccessor::exchangeJvmti(&jvmti);
        previous_state = ProfilerTestAccessor::exchangeState(profiler, RUNNING);
        ProfilerTestAccessor::setProducerState(profiler, true);
        Profiler::setTaskBlockRecordOverrideForTest(
            [](int, jthread, int, TaskBlockEvent*) {
                return Profiler::TaskBlockRecordResult::RECORDED;
            });
        registry->init("", true);
        current = ProfiledThread::initCurrentThreadSignalSafe();
        ASSERT_NE(nullptr, current);
        current->setJvmInternalThread(false);
        current->setFilterSlotId(-1);
    }

    void TearDown() override {
        ProfilerTestAccessor::setProducerState(profiler, false);
        ProfilerTestAccessor::exchangeState(profiler, previous_state);
        Profiler::setTaskBlockRecordOverrideForTest(nullptr);
        VMTestAccessor::exchangeJvmti(previous_jvmti);
        registry->deactivateRecording();
        ProfiledThread::release();
    }

    static jthread testThread() {
        static int identity;
        return reinterpret_cast<jthread>(&identity);
    }

    u64 begin() {
        return Java_com_datadoghq_profiler_JavaProfiler_beginTaskBlock0(
            &jni, nullptr, testThread());
    }

    void end(u64 token) {
        Java_com_datadoghq_profiler_JavaProfiler_endTaskBlock0(
            &jni, nullptr, testThread(), token, 0, 0);
    }

    WallClockBlockTracker::BlockState* block() {
        return tracker->slotForId(current->filterSlotId());
    }

    SignalBlocker signal_blocker;
    Profiler* profiler = Profiler::instance();
    ThreadFilter* registry = profiler->threadFilter();
    WallClockBlockTracker* tracker = profiler->blockTracker();
    ProfiledThread* current = nullptr;
    JNINativeInterface_ jni_functions{};
    JNIEnv jni{};
    jvmtiInterface_1_ jvmti_functions{};
    jvmtiEnv jvmti{};
    jvmtiEnv* previous_jvmti = nullptr;
    State previous_state = NEW;
};

TEST_F(TaskBlockProducersTest, PairedApiRecoversAbandonedIntervalAfterRestart) {
    u64 old_token = begin();
    ASSERT_NE(0u, old_token);
    int slot_id = current->filterSlotId();
    auto* identity = registry->slotForId(slot_id);
    u64 lifecycle = identity->lifecycleGeneration();

    registry->deactivateRecording();
    registry->init("", true);
    // Another hook may refresh the registry first, independently of producer TLS.
    ASSERT_EQ(slot_id, registry->ensureOwnerSlot(*current));
    u64 new_token = begin();
    ASSERT_NE(0u, new_token);
    EXPECT_NE(old_token, new_token);
    EXPECT_EQ(identity, registry->activeSlotForId(slot_id, current->tid()));
    EXPECT_EQ(lifecycle, identity->lifecycleGeneration());

    end(old_token);
    EXPECT_EQ(new_token, current->taskBlockToken());
    EXPECT_EQ(BlockRunOwner::TASK_BLOCK, block()->activeBlockOwner());
    end(new_token);
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());
}

TEST_F(TaskBlockProducersTest, PairedApiRecoversAbandonedGenericHookAfterContextEntry) {
    u64 old_token = Java_com_datadoghq_profiler_JavaProfiler_blockEnter0(
        &jni, nullptr, JNI_FALSE, static_cast<jint>(OSThreadState::SLEEPING));
    ASSERT_NE(0u, old_token);
    registry->onContextWindowEnter(*current);
    registry->onContextWindowExit(*current);
    ASSERT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());

    u64 token = begin();
    ASSERT_NE(0u, token) << "paired API must recover the abandoned generic-hook payload";
    EXPECT_NE(old_token, token);
    end(old_token);
    EXPECT_EQ(token, current->taskBlockToken());
    u64 replacement = begin();
    ASSERT_NE(0u, replacement) << "a nested begin must supersede the current owner";
    EXPECT_NE(token, replacement);
    end(token);
    EXPECT_EQ(replacement, current->taskBlockToken());
    EXPECT_EQ(BlockRunOwner::TASK_BLOCK, block()->activeBlockOwner());
    end(replacement);
    EXPECT_EQ(0u, current->taskBlockToken());
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());
}

TEST_F(TaskBlockProducersTest, GenericExitAfterRestartClearsAbandonedTls) {
    u64 token = Java_com_datadoghq_profiler_JavaProfiler_blockEnter0(
        &jni, nullptr, JNI_FALSE, static_cast<jint>(OSThreadState::SLEEPING));
    ASSERT_NE(0u, token);
    registry->deactivateRecording();
    registry->init("", true);
    Java_com_datadoghq_profiler_JavaProfiler_blockExit0(
        &jni, nullptr, JNI_FALSE, token, 0, 0);
    EXPECT_EQ(0u, current->taskBlockToken());
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());
    u64 next = begin();
    ASSERT_NE(0u, next);
    end(next);
}

TEST_F(TaskBlockProducersTest, MonitorRestartPreservesIdentityAndRejectsOldWaitExit) {
    EXPECT_EQ(-1, current->filterSlotId()) << "Thread start must not reserve a slot";
    MonitorWait(&jvmti, &jni, testThread(), nullptr, 100);
    u64 old_token = current->monitorBlockToken();
    ASSERT_NE(0u, old_token);
    int slot_id = current->filterSlotId();
    auto* identity = registry->slotForId(slot_id);
    u64 lifecycle = identity->lifecycleGeneration();

    registry->deactivateRecording();
    registry->init("", true);
    MonitorContendedEnter(&jvmti, &jni, testThread(), nullptr);
    u64 new_token = current->monitorBlockToken();
    ASSERT_NE(0u, new_token);
    EXPECT_NE(old_token, new_token);
    EXPECT_EQ(slot_id, current->filterSlotId());
    EXPECT_EQ(lifecycle, identity->lifecycleGeneration());
    EXPECT_EQ(OSThreadState::MONITOR_WAIT, block()->activeBlockState());
    MonitorWaited(&jvmti, &jni, testThread(), nullptr, JNI_FALSE);
    EXPECT_EQ(new_token, current->monitorBlockToken());
    MonitorContendedEntered(&jvmti, &jni, testThread(), nullptr);
    EXPECT_EQ(0u, current->monitorBlockToken());
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());
}

TEST_F(TaskBlockProducersTest, MonitorContextWindowRejectionDoesNotCountAsTraceContext) {
    registry->onContextWindowEnter(*current);
    long long window_before = Counters::getCounter(TASK_BLOCK_SKIPPED_CONTEXT_WINDOW);
    long long trace_before = Counters::getCounter(TASK_BLOCK_SKIPPED_TRACE_CONTEXT);
    MonitorContendedEnter(&jvmti, &jni, testThread(), nullptr);
    EXPECT_EQ(0u, current->monitorBlockToken());
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());
    EXPECT_EQ(window_before + 1, Counters::getCounter(TASK_BLOCK_SKIPPED_CONTEXT_WINDOW));
    EXPECT_EQ(trace_before, Counters::getCounter(TASK_BLOCK_SKIPPED_TRACE_CONTEXT));
    registry->onContextWindowExit(*current);
    MonitorContendedEnter(&jvmti, &jni, testThread(), nullptr);
    EXPECT_NE(0u, current->monitorBlockToken());
    MonitorContendedEntered(&jvmti, &jni, testThread(), nullptr);
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());
}

TEST_F(TaskBlockProducersTest, InflightMonitorExitCleansUpAfterAdmissionCloses) {
    MonitorWait(&jvmti, &jni, testThread(), nullptr, 100);
    ASSERT_NE(0u, current->monitorBlockToken());
    ProfilerTestAccessor::setProducerState(profiler, false);
    registry->deactivateRecording();
    MonitorWaited(&jvmti, &jni, testThread(), nullptr, JNI_FALSE);
    EXPECT_EQ(0u, current->monitorBlockToken());
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());
}

static int g_is_virtual_thread_calls;

TEST_F(TaskBlockProducersTest, MonitorProducersAreInertOnNonHotspotJni21) {
    using JniFunction = void (JNICALL*)();
    constexpr size_t GET_VERSION_INDEX = 4;
    constexpr size_t IS_VIRTUAL_THREAD_INDEX = 234;
    JniFunction table[IS_VIRTUAL_THREAD_INDEX + 1]{};
    std::memcpy(table, &jni_functions, std::min(sizeof(table), sizeof(jni_functions)));
    table[GET_VERSION_INDEX] = reinterpret_cast<JniFunction>(
        +[](JNIEnv*) -> jint { return 0x00150000; });
    table[IS_VIRTUAL_THREAD_INDEX] = reinterpret_cast<JniFunction>(
        +[](JNIEnv*, jobject) -> jboolean { g_is_virtual_thread_calls++; return JNI_FALSE; });
    JNIEnv jni21{};
    jni21.functions = reinterpret_cast<const JNINativeInterface_*>(table);
    g_is_virtual_thread_calls = 0;
    {
        HotspotOverride non_hotspot(false);
        MonitorContendedEnter(&jvmti, &jni21, testThread(), nullptr);
        EXPECT_EQ(0u, current->monitorBlockToken());
        MonitorWait(&jvmti, &jni21, testThread(), nullptr, 100);
        EXPECT_EQ(0u, current->monitorBlockToken());
        EXPECT_EQ(0, g_is_virtual_thread_calls) << "non-HotSpot must not call JNI slot 234";
    }
    // Positive control: the same JNI 21 table arms the interval on HotSpot.
    HotspotOverride hotspot(true);
    MonitorContendedEnter(&jvmti, &jni21, testThread(), nullptr);
    EXPECT_NE(0u, current->monitorBlockToken());
    EXPECT_EQ(1, g_is_virtual_thread_calls);
    MonitorContendedEntered(&jvmti, &jni21, testThread(), nullptr);
    EXPECT_EQ(0u, current->monitorBlockToken());
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());
}

static int g_get_version_calls;
static bool g_profiled_thread_at_get_version;

TEST_F(TaskBlockProducersTest, MonitorCallbacksAttachProfiledThreadBeforeJni) {
    JNINativeInterface_ functions = jni_functions;
    // An invalid version stops classification after the probe records the TLS state.
    functions.GetVersion = [](JNIEnv*) -> jint {
        g_get_version_calls++;
        g_profiled_thread_at_get_version = ProfiledThread::current() != nullptr;
        return 0;
    };
    JNIEnv probe_jni{};
    probe_jni.functions = &functions;
    g_get_version_calls = 0;
    g_profiled_thread_at_get_version = false;
    bool exit_had_thread = true;
    bool enter_left_thread = false;
    std::thread fresh([&] {
        MonitorContendedEntered(&jvmti, &probe_jni, testThread(), nullptr);
        exit_had_thread = ProfiledThread::current() != nullptr;
        MonitorContendedEnter(&jvmti, &probe_jni, testThread(), nullptr);
        enter_left_thread = ProfiledThread::current() != nullptr;
        ProfiledThread::release();
    });
    fresh.join();
    EXPECT_FALSE(exit_had_thread) << "an exit must not attach a ProfiledThread";
    EXPECT_TRUE(enter_left_thread);
    EXPECT_EQ(1, g_get_version_calls) << "only the entry may reach JNI on a fresh thread";
    EXPECT_TRUE(g_profiled_thread_at_get_version)
        << "entry must attach the ProfiledThread before any JNI call";
}

class MonitorTaskBlockRecordTest : public TaskBlockProducersTest {
protected:
    inline static int hash_calls;
    inline static jobject hashed_object;
    inline static int record_calls;
    inline static TaskBlockEvent recorded_event;
    static constexpr jint MONITOR_HASH = -12345;
    _jobject monitor;

    void SetUp() override {
        TaskBlockProducersTest::SetUp();
        Counters::reset();
        initializeTaskBlockDurationThreshold();
        hash_calls = 0;
        hashed_object = nullptr;
        record_calls = 0;
        recorded_event = {};
        jvmti_functions.GetObjectHashCode = [](jvmtiEnv*, jobject object, jint* hash) -> jvmtiError {
            hash_calls++;
            hashed_object = object;
            *hash = MONITOR_HASH;
            return JVMTI_ERROR_NONE;
        };
        Profiler::setTaskBlockRecordOverrideForTest(
            [](int, jthread, int, TaskBlockEvent* event) {
                record_calls++;
                recorded_event = *event;
                return Profiler::TaskBlockRecordResult::RECORDED;
            });
    }

    void TearDown() override {
        setMonitorTaskBlockTicksForTest(0);
        TaskBlockProducersTest::TearDown();
        Counters::reset();
    }
};

// A contended re-entry after Object.wait() returns belongs to the wait interval.
TEST_F(MonitorTaskBlockRecordTest, NestedContentionKeepsObjectWaitInterval) {
    u64 min_ticks = TSC::frequency() / 1000;
    ASSERT_GT(min_ticks, 1u);
    constexpr u64 start_ticks = 100;
    setMonitorTaskBlockTicksForTest(start_ticks);
    MonitorWait(&jvmti, &jni, testThread(), &monitor, 100);
    u64 token = current->monitorBlockToken();
    ASSERT_NE(0u, token);

    MonitorContendedEnter(&jvmti, &jni, testThread(), &monitor);
    EXPECT_EQ(token, current->monitorBlockToken()) << "the live wait owner must be retained";
    EXPECT_EQ(OSThreadState::OBJECT_WAIT, block()->activeBlockState());
    setMonitorTaskBlockTicksForTest(start_ticks + min_ticks);
    MonitorContendedEntered(&jvmti, &jni, testThread(), &monitor);
    EXPECT_EQ(token, current->monitorBlockToken()) << "the nested exit must not end the wait";
    EXPECT_EQ(0, record_calls);

    MonitorWaited(&jvmti, &jni, testThread(), &monitor, JNI_FALSE);
    EXPECT_EQ(1, record_calls);
    EXPECT_EQ(OSThreadState::OBJECT_WAIT, recorded_event._observedBlockingState);
    EXPECT_EQ(start_ticks, recorded_event._start);
    EXPECT_EQ(0u, current->monitorBlockToken());
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());
}

// With Object.wait delegated to Java, the native wait callbacks own nothing.
TEST_F(MonitorTaskBlockRecordTest, DelegatedWaitCallbacksAreNoOps) {
    {
        WaitDelegationOverride delegated(true);
        MonitorWait(&jvmti, &jni, testThread(), &monitor, 100);
        EXPECT_EQ(0u, current->monitorBlockToken());
        EXPECT_EQ(-1, current->filterSlotId()) << "a delegated wait must not reserve a slot";
    }
    // Positive control: without delegation the same wait arms, and a delegated
    // MonitorWaited leaves that native-owned interval for its own exit.
    MonitorWait(&jvmti, &jni, testThread(), &monitor, 100);
    u64 token = current->monitorBlockToken();
    ASSERT_NE(0u, token);
    {
        WaitDelegationOverride delegated(true);
        MonitorWaited(&jvmti, &jni, testThread(), &monitor, JNI_FALSE);
        EXPECT_EQ(token, current->monitorBlockToken());
    }
    MonitorWaited(&jvmti, &jni, testThread(), &monitor, JNI_FALSE);
    EXPECT_EQ(0u, current->monitorBlockToken());
}

class MonitorTaskBlockHashTest : public MonitorTaskBlockRecordTest,
                                 public ::testing::WithParamInterface<bool> {
protected:
    void enterMonitor() {
        if (GetParam()) {
            MonitorWait(&jvmti, &jni, testThread(), &monitor, 100);
        } else {
            MonitorContendedEnter(&jvmti, &jni, testThread(), &monitor);
        }
    }

    void exitMonitor() {
        if (GetParam()) {
            MonitorWaited(&jvmti, &jni, testThread(), &monitor, JNI_FALSE);
        } else {
            MonitorContendedEntered(&jvmti, &jni, testThread(), &monitor);
        }
    }
};

INSTANTIATE_TEST_SUITE_P(MonitorCallbacks, MonitorTaskBlockHashTest, ::testing::Bool());

TEST_P(MonitorTaskBlockHashTest, ShortBlockSkipsHashAndNextEligibleBlockHashesOnce) {
    u64 min_ticks = TSC::frequency() / 1000;
    ASSERT_GT(min_ticks, 1u);
    u64 start_ticks = 100;
    setMonitorTaskBlockTicksForTest(start_ticks);
    enterMonitor();
    ASSERT_NE(0u, current->monitorBlockToken());
    EXPECT_EQ(0, hash_calls) << "Entry must not resolve the monitor hash";

    setMonitorTaskBlockTicksForTest(start_ticks + min_ticks - 1);
    exitMonitor();
    EXPECT_EQ(0, hash_calls) << "A below-threshold exit must not resolve the monitor hash";
    EXPECT_EQ(0, record_calls);
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_SKIPPED_TOO_SHORT));
    EXPECT_EQ(0u, current->monitorBlockToken());
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());

    start_ticks += min_ticks + 100;
    setMonitorTaskBlockTicksForTest(start_ticks);
    enterMonitor();
    ASSERT_NE(0u, current->monitorBlockToken());
    EXPECT_EQ(0, hash_calls);

    setMonitorTaskBlockTicksForTest(start_ticks + min_ticks);
    exitMonitor();
    EXPECT_EQ(1, hash_calls);
    EXPECT_EQ(&monitor, hashed_object);
    EXPECT_EQ(1, record_calls);
    EXPECT_EQ(static_cast<u64>(static_cast<uint32_t>(MONITOR_HASH)), recorded_event._blocker);
    EXPECT_EQ(start_ticks, recorded_event._start);
    EXPECT_EQ(start_ticks + min_ticks, recorded_event._end);
    EXPECT_EQ(GetParam() ? OSThreadState::OBJECT_WAIT : OSThreadState::MONITOR_WAIT,
              recorded_event._observedBlockingState);
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EMITTED));
    EXPECT_EQ(0u, current->monitorBlockToken());
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());

    exitMonitor();
    EXPECT_EQ(1, hash_calls);
    EXPECT_EQ(1, record_calls);
}

// Each producer drops its interval and releases the run it acquired; the monitor
// hook must not retry and count the failed allocation twice.
TEST_F(TaskBlockProducersTest, BlockSlotsAllocationFailureDropsEveryProducerInterval) {
    long long failed_before = Counters::getCounter(TASK_BLOCK_STATE_ALLOC_FAILED);
    ProfiledThread::failBlockSlotsAllocationForTest = true;
    u64 paired = begin();
    u64 generic = Java_com_datadoghq_profiler_JavaProfiler_blockEnter0(
        &jni, nullptr, JNI_FALSE, static_cast<jint>(OSThreadState::SLEEPING));
    jboolean parked = Java_com_datadoghq_profiler_JavaProfiler_parkEnter0(
        &jni, nullptr, testThread(), JNI_FALSE);
    MonitorContendedEnter(&jvmti, &jni, testThread(), nullptr);
    ProfiledThread::failBlockSlotsAllocationForTest = false;

    EXPECT_EQ(0u, paired);
    EXPECT_EQ(0u, generic);
    EXPECT_EQ(JNI_FALSE, parked);
    EXPECT_EQ(failed_before + 4, Counters::getCounter(TASK_BLOCK_STATE_ALLOC_FAILED));
    EXPECT_FALSE(current->hasBlockSlots());
    ASSERT_NE(nullptr, block());
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());

    u64 token = begin();
    ASSERT_NE(0u, token) << "a later begin must retry the allocation";
    end(token);
}

TEST_F(TaskBlockProducersTest, ParkWithoutOwnerSlotAllocatesNoBlockSlots) {
    ProfilerTestAccessor::setProducerState(profiler, false);
    registry->deactivateRecording();
    long long live_before = NativeMem::live(NM_THREAD_LOCAL);
    long long emitted_before = Counters::getCounter(TASK_BLOCK_EMITTED);
    EXPECT_EQ(JNI_TRUE, Java_com_datadoghq_profiler_JavaProfiler_parkEnter0(
        &jni, nullptr, testThread(), JNI_FALSE));
    EXPECT_EQ(JNI_FALSE, Java_com_datadoghq_profiler_JavaProfiler_parkEnter0(
        &jni, nullptr, testThread(), JNI_FALSE));
    EXPECT_FALSE(current->hasBlockSlots());
    Java_com_datadoghq_profiler_JavaProfiler_parkExit0(
        &jni, nullptr, testThread(), JNI_FALSE, 0, 0);
    EXPECT_EQ(0u, current->snapshotForTest().misc_flags & ProfiledThread::FLAG_PARKED);
    EXPECT_FALSE(current->hasBlockSlots());
    EXPECT_EQ(live_before, NativeMem::live(NM_THREAD_LOCAL));
    EXPECT_EQ(emitted_before, Counters::getCounter(TASK_BLOCK_EMITTED));
}

TEST_F(TaskBlockProducersTest, ParkWithOwnerSlotAllocatesAndOpensOwnedRun) {
    long long live_before = NativeMem::live(NM_THREAD_LOCAL);
    ASSERT_EQ(JNI_TRUE, Java_com_datadoghq_profiler_JavaProfiler_parkEnter0(
        &jni, nullptr, testThread(), JNI_FALSE));
    EXPECT_TRUE(current->hasBlockSlots());
    EXPECT_EQ(live_before + static_cast<long long>(ProfiledThread::blockSlotsBytesForTest()),
              NativeMem::live(NM_THREAD_LOCAL));
    EXPECT_NE(0u, current->snapshotForTest().park_slot.block_token);
    ASSERT_NE(nullptr, block());
    EXPECT_EQ(BlockRunOwner::JAVA, block()->activeBlockOwner());
    EXPECT_EQ(OSThreadState::CONDVAR_WAIT, block()->activeBlockState());
    Java_com_datadoghq_profiler_JavaProfiler_parkExit0(
        &jni, nullptr, testThread(), JNI_FALSE, 0, 0);
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());
}

TEST_F(TaskBlockProducersTest, ParkLifecycleDoesNotRequireRegistryAdmission) {
    ProfilerTestAccessor::setProducerState(profiler, false);
    registry->deactivateRecording();
    EXPECT_EQ(JNI_TRUE, Java_com_datadoghq_profiler_JavaProfiler_parkEnter0(
        &jni, nullptr, testThread(), JNI_FALSE));
    EXPECT_EQ(-1, current->filterSlotId());
    EXPECT_EQ(0u, current->snapshotForTest().park_slot.block_token);
    EXPECT_EQ(JNI_FALSE, Java_com_datadoghq_profiler_JavaProfiler_parkEnter0(
        &jni, nullptr, testThread(), JNI_FALSE));
    Java_com_datadoghq_profiler_JavaProfiler_parkExit0(
        &jni, nullptr, testThread(), JNI_FALSE, 0, 0);
    EXPECT_EQ(JNI_TRUE, Java_com_datadoghq_profiler_JavaProfiler_parkEnter0(
        &jni, nullptr, testThread(), JNI_FALSE));
    Java_com_datadoghq_profiler_JavaProfiler_parkExit0(
        &jni, nullptr, testThread(), JNI_FALSE, 0, 0);
}

// Captures producer-side tail flushes; a false result models a failed JFR write.
struct TailFlushCapture {
    static inline int writes;
    static inline u64 trace;
    static inline u64 weight;
    static inline bool accept;

    explicit TailFlushCapture(Profiler* profiler, bool accept_writes) : _profiler(profiler) {
        writes = 0;
        trace = 0;
        weight = 0;
        accept = accept_writes;
        profiler->sampleWriteHookForTest = [](u32, u64 id, Event* event, const Context*, void*) {
            ++writes;
            trace = id;
            weight = static_cast<ExecutionEvent*>(event)->_weight;
            return accept;
        };
    }
    ~TailFlushCapture() { _profiler->sampleWriteHookForTest = nullptr; }
    TailFlushCapture(const TailFlushCapture&) = delete;
    TailFlushCapture& operator=(const TailFlushCapture&) = delete;

private:
    Profiler* _profiler;
};

class OwnedBlockAdmissionTest : public TaskBlockProducersTest {
protected:
    static constexpr u64 kOrigin = 0x1234;
    int slot_id = -1;

    void SetUp() override {
        TaskBlockProducersTest::SetUp();
        tracker->setUnownedContextSnapshotsNeeded(true);
        slot_id = registry->ensureOwnerSlot(*current);
        ASSERT_GE(slot_id, 0);
        // The writer replays the published context once per deferred epoch segment.
        ASSERT_TRUE(tracker->publishUnownedTrace(slot_id, kOrigin, OSThreadState::SLEEPING, Context{}));
        ASSERT_TRUE(tracker->deferUnownedWeight(slot_id, TSC::ticks()));
        ASSERT_EQ(1u, pendingWeight());
    }

    void TearDown() override {
        block()->resetUnownedBlockedSampling();
        tracker->setUnownedContextSnapshotsNeeded(false);
        TaskBlockProducersTest::TearDown();
    }

    u64 pendingWeight() {
        return block()->unowned_blocked_pending_weight.load(std::memory_order_acquire);
    }

    void expectTailRetained() {
        EXPECT_EQ(1u, pendingWeight());
        EXPECT_EQ(kOrigin, block()->unowned_blocked_call_trace_id.load(std::memory_order_acquire));
        EXPECT_TRUE(block()->unownedBlockedFallbackEnabled());
        EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());
    }
};

TEST_F(OwnedBlockAdmissionTest, FlushesPendingTailThenOwnsRunWithFallbackPaused) {
    TailFlushCapture capture(profiler, true);
    u64 token = enterOwnedBlockRun(current, slot_id, OSThreadState::CONDVAR_WAIT);
    ASSERT_NE(0u, token);
    EXPECT_EQ(1, TailFlushCapture::writes);
    EXPECT_EQ(kOrigin, TailFlushCapture::trace);
    EXPECT_EQ(1u, TailFlushCapture::weight);
    EXPECT_EQ(0u, pendingWeight());
    EXPECT_FALSE(block()->unownedBlockedFallbackEnabled()) << "an owned run pauses the fallback";
    EXPECT_EQ(BlockRunOwner::JAVA, block()->activeBlockOwner());
    u64 generation = 0;
    ASSERT_TRUE(WallClockBlockTracker::decodeBlockRunToken(token, slot_id, generation));
    tracker->exitBlockedRun(slot_id, generation);
}

TEST_F(OwnedBlockAdmissionTest, FailedTailFlushRejectsAdmissionAndRetainsTail) {
    TailFlushCapture capture(profiler, false);
    EXPECT_EQ(0u, enterOwnedBlockRun(current, slot_id, OSThreadState::CONDVAR_WAIT));
    EXPECT_EQ(1, TailFlushCapture::writes);
    expectTailRetained();
}

TEST_F(OwnedBlockAdmissionTest, RotationDefersOwnershipWithoutDiscardingUnownedTail) {
    TailFlushCapture capture(profiler, true);
    long long dropped = Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION);
    profiler->beginTaskBlockRotationForTest();
    u64 token = enterOwnedBlockRun(current, slot_id, OSThreadState::CONDVAR_WAIT);
    profiler->endTaskBlockRotationForTest();

    EXPECT_EQ(0u, token);
    EXPECT_EQ(dropped + 1, Counters::getCounter(TASK_BLOCK_DROPPED_ROTATION));
    EXPECT_EQ(0, TailFlushCapture::writes);
    expectTailRetained();
    // Positive control: the same admission succeeds once rotation ends.
    token = enterOwnedBlockRun(current, slot_id, OSThreadState::CONDVAR_WAIT);
    ASSERT_NE(0u, token);
    EXPECT_EQ(1, TailFlushCapture::writes);
    u64 generation = 0;
    ASSERT_TRUE(WallClockBlockTracker::decodeBlockRunToken(token, slot_id, generation));
    tracker->exitBlockedRun(slot_id, generation);
}

TEST_F(OwnedBlockAdmissionTest, RejectedContextAdmissionRestoresUnownedFallback) {
    TailFlushCapture capture(profiler, true);
    ASSERT_TRUE(registry->add(current->tid(), slot_id));
    EXPECT_EQ(0u, enterOwnedBlockRun(current, slot_id, OSThreadState::CONDVAR_WAIT));
    EXPECT_EQ(1, TailFlushCapture::writes) << "admission must flush before the context check";
    EXPECT_EQ(0u, pendingWeight());
    EXPECT_TRUE(block()->unownedBlockedFallbackEnabled());
    EXPECT_EQ(BlockRunOwner::NONE, block()->activeBlockOwner());
    registry->remove(slot_id);
}

// The CPA wait producer: monitor waits of a sampled CPA task inside a trace context.
class CpaMonitorWaitTest : public MonitorTaskBlockRecordTest,
                           public ::testing::WithParamInterface<bool> {
protected:
    static constexpr u64 SPAN = 0x51;
    static constexpr u64 ROOT = 0x52;
    static constexpr u32 TASK = 3;
    inline static int admission_calls;
    inline static u32 admitted_task;
    inline static bool admit;
    // Static, so the admission callback below can raise monitor events on this thread.
    inline static ProfiledThread* self_thread;
    inline static jvmtiEnv* self_jvmti;
    inline static JNIEnv* self_jni;
    inline static jobject self_monitor;
    u64 min_ticks = 0;

    void SetUp() override {
        MonitorTaskBlockRecordTest::SetUp();
        min_ticks = TSC::frequency() / 1000;
        ASSERT_GT(min_ticks, 1u);
        admission_calls = 0;
        admitted_task = 0;
        admit = true;
        self_thread = current;
        self_jvmti = &jvmti;
        self_jni = &jni;
        self_monitor = &monitor;
        profiler->setTaskBlockStartTicksForTest(0);
        ProfilerTestAccessor::setCpaMonitorWaits(profiler, true);
        setCpaWaitAdmissionForTest([](u32 task_id) {
            admission_calls++;
            admitted_task = task_id;
            return admit;
        });
        current->setContextForTest(SPAN, ROOT);
        current->setCpaTaskId(TASK);
    }

    void TearDown() override {
        setCpaWaitAdmissionForTest(nullptr);
        ProfilerTestAccessor::setCpaMonitorWaits(profiler, false);
        current->clearContextForTest();
        current->setCpaTaskId(0);
        MonitorTaskBlockRecordTest::TearDown();
    }

    bool objectWait() const { return GetParam(); }
    OSThreadState waitState() const {
        return objectWait() ? OSThreadState::OBJECT_WAIT : OSThreadState::MONITOR_WAIT;
    }
    void enterAt(u64 ticks, JNIEnv* env = nullptr) {
        setMonitorTaskBlockTicksForTest(ticks);
        if (objectWait()) {
            MonitorWait(&jvmti, env != nullptr ? env : &jni, testThread(), &monitor, 100);
        } else {
            MonitorContendedEnter(&jvmti, env != nullptr ? env : &jni, testThread(), &monitor);
        }
    }
    void exitAt(u64 ticks, JNIEnv* env = nullptr) {
        setMonitorTaskBlockTicksForTest(ticks);
        if (objectWait()) {
            MonitorWaited(&jvmti, env != nullptr ? env : &jni, testThread(), &monitor, JNI_FALSE);
        } else {
            MonitorContendedEntered(&jvmti, env != nullptr ? env : &jni, testThread(), &monitor);
        }
    }
};

INSTANTIATE_TEST_SUITE_P(MonitorCallbacks, CpaMonitorWaitTest, ::testing::Bool());

TEST_P(CpaMonitorWaitTest, TracedWaitOfACpaTaskIsRecordedWithItsTask) {
    long long trace_skips = Counters::getCounter(TASK_BLOCK_SKIPPED_TRACE_CONTEXT);
    enterAt(100);
    EXPECT_EQ(0u, current->monitorBlockToken()) << "the owned producer must not take a traced wait";
    EXPECT_EQ(waitState(), current->cpaWaitState());
    exitAt(100 + min_ticks);

    ASSERT_EQ(1, record_calls);
    EXPECT_EQ(1, admission_calls);
    EXPECT_EQ(TASK, admitted_task);
    EXPECT_EQ(TASK, recorded_event._blockedTaskId);
    EXPECT_EQ(0u, recorded_event._unblockingTaskId) << "a monitor wait names no unblocking task";
    EXPECT_EQ(0u, recorded_event._unblockingSpanId);
    EXPECT_EQ(waitState(), recorded_event._observedBlockingState);
    EXPECT_EQ(100u, recorded_event._start);
    EXPECT_EQ(100 + min_ticks, recorded_event._end);
    EXPECT_EQ(SPAN, recorded_event._ctx.spanId);
    EXPECT_EQ(ROOT, recorded_event._ctx.rootSpanId);
    EXPECT_EQ(nullptr, recorded_event._virtualThread);
    EXPECT_EQ(static_cast<u64>(static_cast<uint32_t>(MONITOR_HASH)), recorded_event._blocker);
    EXPECT_EQ(trace_skips, Counters::getCounter(TASK_BLOCK_SKIPPED_TRACE_CONTEXT));
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_EMITTED));
    EXPECT_EQ(OSThreadState::UNKNOWN, current->cpaWaitState());
    EXPECT_FALSE(current->inCpaWaitAdmission());
}

TEST_P(CpaMonitorWaitTest, TracedWaitNeedsNoOwnedProducer) {
    ProfilerTestAccessor::setProducerState(profiler, false);
    enterAt(100);
    exitAt(100 + min_ticks);
    ASSERT_EQ(1, record_calls) << "wall precheck and thread filtering must not gate a CPA wait";
    EXPECT_EQ(TASK, recorded_event._blockedTaskId);
    EXPECT_EQ(-1, current->filterSlotId()) << "a CPA wait must not reserve a registry slot";
}

TEST_P(CpaMonitorWaitTest, UntracedWaitStaysWithTheOwnedProducer) {
    current->clearContextForTest();
    enterAt(100);
    EXPECT_NE(0u, current->monitorBlockToken()) << "an untraced wait keeps the owned producer";
    EXPECT_EQ(OSThreadState::UNKNOWN, current->cpaWaitState());
    exitAt(100 + min_ticks);
    ASSERT_EQ(1, record_calls);
    EXPECT_EQ(0, admission_calls);
    EXPECT_EQ(0u, recorded_event._blockedTaskId);
}

TEST_P(CpaMonitorWaitTest, TracedWaitWithCpaOffIsSkippedAsBefore) {
    ProfilerTestAccessor::setCpaMonitorWaits(profiler, false);
    enterAt(100);
    EXPECT_EQ(OSThreadState::UNKNOWN, current->cpaWaitState());
    exitAt(100 + min_ticks);
    EXPECT_EQ(0, record_calls);
    EXPECT_EQ(0, admission_calls);
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_SKIPPED_TRACE_CONTEXT));
}

TEST_P(CpaMonitorWaitTest, TracedWaitWithoutATaskIsSkippedAsBefore) {
    current->setCpaTaskId(0);
    enterAt(100);
    EXPECT_EQ(OSThreadState::UNKNOWN, current->cpaWaitState());
    exitAt(100 + min_ticks);
    EXPECT_EQ(0, record_calls);
    EXPECT_EQ(0, admission_calls);
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_SKIPPED_TRACE_CONTEXT));
}

TEST_P(CpaMonitorWaitTest, RefusedWaitIsCountedNotRecorded) {
    admit = false;
    enterAt(100);
    exitAt(100 + min_ticks);
    EXPECT_EQ(1, admission_calls);
    EXPECT_EQ(0, record_calls);
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_CPA_WAIT_REFUSED));
}

TEST_P(CpaMonitorWaitTest, ShortWaitSpendsNoAdmission) {
    enterAt(100);
    exitAt(100 + min_ticks - 1);
    EXPECT_EQ(0, admission_calls) << "a wait under 1 ms must not spend a budget slot";
    EXPECT_EQ(0, record_calls);
    EXPECT_EQ(0, hash_calls);
    EXPECT_EQ(OSThreadState::UNKNOWN, current->cpaWaitState());
}

TEST_P(CpaMonitorWaitTest, TaskPublishedMidWaitDropsTheWait) {
    enterAt(100);
    Java_com_datadoghq_profiler_JavaProfiler_setCurrentTaskId0(&jni, nullptr, TASK);
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_CPA_WAIT_DROPPED));
    exitAt(100 + min_ticks);
    EXPECT_EQ(0, admission_calls) << "a remounted thread must not end a wait it did not start";
    EXPECT_EQ(0, record_calls);
    Java_com_datadoghq_profiler_JavaProfiler_setCurrentTaskId0(&jni, nullptr, TASK);
    EXPECT_EQ(1, Counters::getCounter(TASK_BLOCK_CPA_WAIT_DROPPED)) << "nothing was pending";
}

TEST_P(CpaMonitorWaitTest, WaitStartedBeforeTheRecordingIsNotRecorded) {
    enterAt(100);
    profiler->setTaskBlockStartTicksForTest(101);
    exitAt(100 + min_ticks);
    EXPECT_EQ(0, record_calls);
    profiler->setTaskBlockStartTicksForTest(100);
    enterAt(100);
    exitAt(100 + min_ticks);
    EXPECT_EQ(1, record_calls) << "a wait starting at the recording start is inside it";
}

TEST_P(CpaMonitorWaitTest, NonHotspotJni21RecordsNothing) {
    using JniFunction = void (JNICALL*)();
    constexpr size_t GET_VERSION_INDEX = 4;
    constexpr size_t IS_VIRTUAL_THREAD_INDEX = 234;
    JniFunction table[IS_VIRTUAL_THREAD_INDEX + 1]{};
    std::memcpy(table, &jni_functions, std::min(sizeof(table), sizeof(jni_functions)));
    table[GET_VERSION_INDEX] = reinterpret_cast<JniFunction>(
        +[](JNIEnv*) -> jint { return 0x00150000; });
    JNIEnv jni21{};
    jni21.functions = reinterpret_cast<const JNINativeInterface_*>(table);
    HotspotOverride non_hotspot(false);
    enterAt(100, &jni21);
    exitAt(100 + min_ticks, &jni21);
    EXPECT_EQ(0, admission_calls) << "a VM that cannot tell virtual threads apart must record nothing";
    EXPECT_EQ(0, record_calls);
}

// Monitor events raised by the Java the admission runs belong to the profiler, not the task.
TEST_P(CpaMonitorWaitTest, EventsRaisedDuringAdmissionArmNothing) {
    setCpaWaitAdmissionForTest([](u32 task_id) {
        admission_calls++;
        EXPECT_TRUE(self_thread->inCpaWaitAdmission());
        MonitorContendedEnter(self_jvmti, self_jni, testThread(), self_monitor);
        EXPECT_EQ(OSThreadState::UNKNOWN, self_thread->cpaWaitState());
        EXPECT_EQ(0u, self_thread->monitorBlockToken());
        MonitorContendedEntered(self_jvmti, self_jni, testThread(), self_monitor);
        return true;
    });
    enterAt(100);
    exitAt(100 + min_ticks);
    EXPECT_EQ(1, admission_calls);
    ASSERT_EQ(1, record_calls);
    EXPECT_EQ(waitState(), recorded_event._observedBlockingState);
    EXPECT_FALSE(current->inCpaWaitAdmission());
}

TEST_P(CpaMonitorWaitTest, ObjectWaitKeepsItsNestedReentryContention) {
    if (!objectWait()) GTEST_SKIP() << "only Object.wait re-enters its monitor";
    setMonitorTaskBlockTicksForTest(100);
    MonitorWait(&jvmti, &jni, testThread(), &monitor, 100);
    setMonitorTaskBlockTicksForTest(100 + min_ticks);
    MonitorContendedEnter(&jvmti, &jni, testThread(), &monitor);
    EXPECT_EQ(OSThreadState::OBJECT_WAIT, current->cpaWaitState());
    setMonitorTaskBlockTicksForTest(100 + 3 * min_ticks);
    MonitorContendedEntered(&jvmti, &jni, testThread(), &monitor);
    EXPECT_EQ(0, record_calls) << "the re-entry must not end the wait";
    setMonitorTaskBlockTicksForTest(100 + 4 * min_ticks);
    MonitorWaited(&jvmti, &jni, testThread(), &monitor, JNI_FALSE);
    ASSERT_EQ(1, record_calls);
    EXPECT_EQ(OSThreadState::OBJECT_WAIT, recorded_event._observedBlockingState);
    EXPECT_EQ(100u, recorded_event._start);
    EXPECT_EQ(100 + 4 * min_ticks, recorded_event._end);
}

static int enabled_modes;
static int disabled_modes;

static jvmtiError JNICALL countEventMode(jvmtiEnv*, jvmtiEventMode mode, jvmtiEvent, jthread, ...) {
    (mode == JVMTI_ENABLE ? enabled_modes : disabled_modes)++;
    return JVMTI_ERROR_NONE;
}

TEST_F(TaskBlockProducersTest, CpaWaitsEnableTheMonitorEventsWithoutTheOwnedProducers) {
    enabled_modes = 0;
    disabled_modes = 0;
    jvmti_functions.SetEventNotificationMode = countEventMode;
    bool available = VMTestAccessor::exchangeMonitorEventsAvailable(true);
    WaitDelegationOverride not_delegated(false);
    ProfilerTestAccessor::setProducerState(profiler, false);

    ProfilerTestAccessor::setTaskBlockEnabled(profiler, false, true);
    EXPECT_TRUE(profiler->cpaMonitorWaitsEnabled());
    EXPECT_FALSE(profiler->nativeMonitorTaskBlockEnabled());
    EXPECT_FALSE(profiler->taskBlockEnabled());
    EXPECT_EQ(4, enabled_modes);

    ProfilerTestAccessor::setTaskBlockEnabled(profiler, false, false);
    EXPECT_FALSE(profiler->cpaMonitorWaitsEnabled());
    EXPECT_EQ(4, disabled_modes);

    // The tracer admitting waits enables them on a running cpa=true recording only.
    profiler->setCpaWaitsAdmitted(true);
    EXPECT_FALSE(profiler->cpaMonitorWaitsEnabled()) << "cpa is off in this recording";
    ActiveRootTable::setEnabled(true);
    profiler->setCpaWaitsAdmitted(true);
    EXPECT_TRUE(profiler->cpaMonitorWaitsEnabled());
    profiler->setCpaWaitsAdmitted(false);
    EXPECT_FALSE(profiler->cpaMonitorWaitsEnabled());
    ActiveRootTable::setEnabled(false);

    // Without the JVMTI events nothing would end a wait, so none is admitted.
    VMTestAccessor::exchangeMonitorEventsAvailable(false);
    ProfilerTestAccessor::setTaskBlockEnabled(profiler, false, true);
    EXPECT_FALSE(profiler->cpaMonitorWaitsEnabled());
    ProfilerTestAccessor::setTaskBlockEnabled(profiler, false, false);
    VMTestAccessor::exchangeMonitorEventsAvailable(available);
}
