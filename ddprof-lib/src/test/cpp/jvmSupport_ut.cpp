/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <cstring>
#include "counters.h"
#include "jvmSupport.h"
#include "jvmThread.h"
#include "vmEntry.h"
#include "profiler.h"
#include "threadLocalData.inline.h"
#include "gtest_crash_handler.h"

// Regression/contract tests for JVMSupport::initialize() and its callers.
//
// Profiler::checkState() (shared by Profiler::start() and Profiler::check())
// lazily calls JVMSupport::initialize() the first time the profiler leaves
// the NEW state, because the JVMTI VMInit callback that would normally do it
// arrives too late (see profiler.cpp). If JVMSupport::initialize() fails —
// e.g. JVMThread::initialize() cannot resolve the current JVMTI thread —
// checkState() must latch the profiler into the ERROR state and return an
// Error, so start()/check() never proceed to touch JVM structures that were
// never set up.
//
// This gtest binary has no live JVM attached, so JVMThread::initialize()
// naturally fails here the same way it would against an unsupported/degraded
// JVM: VM::jvmti()->GetCurrentThread() has nothing real to answer. Rather
// than leaving VM::_jvmti as the process default (nullptr, which would
// crash on the first indirect call through it), a minimal mock JVMTI table
// is installed so the failure is deterministic and doesn't depend on
// dereferencing a null environment pointer.

static constexpr char JVM_SUPPORT_TEST_NAME[] = "JvmSupportInitTest";
class JvmSupportGlobalSetup {
public:
  JvmSupportGlobalSetup()  { installGtestCrashHandler<JVM_SUPPORT_TEST_NAME>(); }
  ~JvmSupportGlobalSetup() { restoreDefaultSignalHandlers(); }
};
static JvmSupportGlobalSetup jvm_support_global_setup;

// ---------------------------------------------------------------------------
// VMTestAccessor — friend of VM, lets tests swap VM::_jvmti for a mock so
// JVMThread::currentThreadSlow() can be exercised without a live JVM. Also
// lets tests force VM::isHotspot() so JVMSupport::initExecution()'s HotSpot
// branch can be exercised deterministically.
// ---------------------------------------------------------------------------
class VMTestAccessor {
public:
    static JavaVM* getVm() { return VM::_vm; }
    static void setVm(JavaVM* vm) { VM::_vm = vm; }
    static jvmtiEnv* getJvmti() { return VM::_jvmti; }
    static void setJvmti(jvmtiEnv* env) { VM::_jvmti = env; }
    struct Runtime {
        bool openj9;
        bool hotspot;
        int version;
        int update;
        jvmtiEnv* jvmti;
    };
    static Runtime runtime() {
        return {VM::_openj9, VM::_hotspot, VM::_java_version, VM::_java_update_version, VM::_jvmti};
    }
    static void runtime(const Runtime& runtime) {
        VM::_openj9 = runtime.openj9;
        VM::_hotspot = runtime.hotspot;
        VM::_java_version = runtime.version;
        VM::_java_update_version = runtime.update;
        VM::_jvmti = runtime.jvmti;
    }
    static bool getHotspot() { return VM::_hotspot; }
    static void setHotspot(bool v) { VM::_hotspot = v; }
    static bool getOpenJ9() { return VM::_openj9; }
    static void setOpenJ9(bool v) { VM::_openj9 = v; }
    static int getJavaVersion() { return VM::_java_version; }
    static void setJavaVersion(int v) { VM::_java_version = v; }
};

// ---------------------------------------------------------------------------
// JVMSupportTestAccessor — friend of JVMSupport, lets tests read/reset the
// private jmethodID_load_state directly instead of only observing its
// effects through initExecution()'s side effects.
// ---------------------------------------------------------------------------
class JVMSupportTestAccessor {
public:
    using LoadState = JVMSupport::JMethodIDLoadStats;
    static LoadState getLoadState() { return JVMSupport::getLoadState(); }
    static void setLoadState(LoadState s) { JVMSupport::setLoadState(s); }
    static constexpr LoadState NoLoaded()      { return JVMSupport::No_loaded; }
    static constexpr LoadState PartialLoaded() { return JVMSupport::Partial_loaded; }
    static constexpr LoadState FullyLoaded()   { return JVMSupport::Fully_loaded; }
    static constexpr LoadState LazyLoaded()    { return JVMSupport::Lazy_loaded; }
    static void resetMaxHeapBytes() { __atomic_store_n(&JVMSupport::_max_heap_bytes, (jlong)-1, __ATOMIC_RELEASE); }
    static void resolveMaxHeapBytes(JNIEnv* jni) { JVMSupport::resolveMaxHeapBytes(jni); }
};

// Run the JNI classification contract with VM::isHotspot() both false and true.
class JvmSupportThreadClassificationTest : public ::testing::TestWithParam<bool> {
protected:
    using JniFunction = void (JNICALL*)();

    static constexpr int GET_VERSION_INDEX = 4;
    static constexpr int IS_VIRTUAL_THREAD_INDEX = 234;
    static constexpr int FUNCTION_TABLE_SIZE = IS_VIRTUAL_THREAD_INDEX + 1;

    inline static jint jni_version;
    inline static jboolean virtual_thread;
    inline static int is_virtual_thread_calls;
    inline static jobject last_thread;

    JniFunction function_table[FUNCTION_TABLE_SIZE]{};
    JNIEnv jni{};
    _jobject thread_object;
    jthread thread = &thread_object;
    bool _orig_hotspot = false;

    static jint JNICALL getVersion(JNIEnv*) { return jni_version; }

    static jboolean JNICALL isVirtualThread(JNIEnv*, jobject candidate) {
        is_virtual_thread_calls++;
        last_thread = candidate;
        return virtual_thread;
    }

    void initializeClassification(bool hotspot) {
        _orig_hotspot = VMTestAccessor::getHotspot();
        VMTestAccessor::setHotspot(hotspot);
        jni_version = 0x00150000;
        virtual_thread = JNI_FALSE;
        is_virtual_thread_calls = 0;
        last_thread = nullptr;
        function_table[GET_VERSION_INDEX] =
            reinterpret_cast<JniFunction>(&getVersion);
        function_table[IS_VIRTUAL_THREAD_INDEX] =
            reinterpret_cast<JniFunction>(&isVirtualThread);
        jni.functions =
            reinterpret_cast<const JNINativeInterface_*>(function_table);
    }

    void SetUp() override { initializeClassification(GetParam()); }

    // At JNI >= 19 only HotSpot calls slot 234; other VMs fail closed first.
    void expectJni19Classification(bool platform_on_hotspot) {
        const bool hotspot = GetParam();
        EXPECT_EQ(hotspot && platform_on_hotspot, JVMSupport::isPlatformThread(&jni, thread));
        EXPECT_EQ(hotspot ? 1 : 0, is_virtual_thread_calls);
        EXPECT_EQ(hotspot ? thread : nullptr, last_thread);
    }

    // A null slot is counted only when read, so an unchanged counter proves no read.
    void expectMissingJni19FunctionFailsClosed() {
        function_table[IS_VIRTUAL_THREAD_INDEX] = nullptr;
        long long before = Counters::getCounter(TASK_BLOCK_VIRTUAL_THREAD_DETECTION_FAILED);
        EXPECT_FALSE(JVMSupport::isPlatformThread(&jni, thread));
        EXPECT_EQ(0, is_virtual_thread_calls);
        EXPECT_EQ(before + (GetParam() ? 1 : 0),
                  Counters::getCounter(TASK_BLOCK_VIRTUAL_THREAD_DETECTION_FAILED));
    }

    void TearDown() override {
        VMTestAccessor::setHotspot(_orig_hotspot);
    }
};

INSTANTIATE_TEST_SUITE_P(JvmImplementations, JvmSupportThreadClassificationTest,
                        ::testing::Bool());

class TaskBlockRuntimeSupportTest : public JvmSupportThreadClassificationTest {
protected:
    VMTestAccessor::Runtime original{};
    inline static bool jvmti_sampler = false;
    jvmtiInterface_1_ jvmti_functions{};
    jvmtiEnv jvmti{};
    static jvmtiError JNICALL getSystemProperty(jvmtiEnv*, const char*, char** value) {
        static char sampler[] = "jvmti";
        *value = jvmti_sampler ? sampler : nullptr;
        return jvmti_sampler ? JVMTI_ERROR_NONE : JVMTI_ERROR_NOT_AVAILABLE;
    }
    static jvmtiError JNICALL deallocate(jvmtiEnv*, unsigned char*) { return JVMTI_ERROR_NONE; }
    void SetUp() override {
        original = VMTestAccessor::runtime();
        initializeClassification(true);
        jni_version = JNI_VERSION_1_8;
        jvmti_sampler = false;
        jvmti_functions.GetSystemProperty = getSystemProperty;
        jvmti_functions.Deallocate = deallocate;
        jvmti.functions = &jvmti_functions;
    }
    void TearDown() override {
        JvmSupportThreadClassificationTest::TearDown();
        VMTestAccessor::runtime(original);
    }
};

TEST_F(TaskBlockRuntimeSupportTest, OpenJ917BeforeSafeAsgctIsGatedRegardlessOfJniVersion) {
    VMTestAccessor::runtime({true, false, 17, 14, &jvmti});
    EXPECT_FALSE(Profiler::instance()->taskBlockSupportedForTest(&jni, thread));
    EXPECT_EQ(0, is_virtual_thread_calls);
}

TEST_F(TaskBlockRuntimeSupportTest, OpenJ917WithSafeAsgctIsSupported) {
    VMTestAccessor::runtime({true, false, 17, 15, &jvmti});
    EXPECT_TRUE(Profiler::instance()->taskBlockSupportedForTest(&jni, thread));
}

TEST_F(TaskBlockRuntimeSupportTest, OpenJ9JvmtiSelectionIsGatedEvenWithSafeAsgct) {
    VMTestAccessor::runtime({true, false, 17, 15, &jvmti});
    jvmti_sampler = true;
    EXPECT_FALSE(Profiler::instance()->taskBlockSupportedForTest(&jni, thread));
}

TEST_F(TaskBlockRuntimeSupportTest, HotspotCapabilityStillRequiresPlatformThread) {
    VMTestAccessor::runtime({false, true, 21, 0, &jvmti});
    jni_version = 0x00150000;
    virtual_thread = JNI_TRUE;
    EXPECT_FALSE(Profiler::instance()->taskBlockSupportedForTest(&jni, thread));
    virtual_thread = JNI_FALSE;
    EXPECT_TRUE(Profiler::instance()->taskBlockSupportedForTest(&jni, thread));
}

TEST_F(TaskBlockRuntimeSupportTest, ParkEngineProbeSkipsClassificationOnNonHotspotJdk21) {
    VMTestAccessor::runtime({true, false, 21, 7, &jvmti});
    jni_version = 0x00150000;
    EXPECT_TRUE(Profiler::instance()->wallRegistryTrackingSupportedForTest());
    EXPECT_FALSE(Profiler::instance()->taskBlockSupportedForTest(&jni, thread));
    EXPECT_EQ(0, is_virtual_thread_calls);
}

TEST_F(TaskBlockRuntimeSupportTest, ParkEngineProbeRejectsEnginesWithoutOwnerTracking) {
    VMTestAccessor::runtime({true, false, 17, 14, &jvmti});
    EXPECT_FALSE(Profiler::instance()->wallRegistryTrackingSupportedForTest());
    VMTestAccessor::runtime({true, false, 17, 15, &jvmti});
    jvmti_sampler = true;
    EXPECT_FALSE(Profiler::instance()->wallRegistryTrackingSupportedForTest());
}

TEST_P(JvmSupportThreadClassificationTest, NullInputsFailClosed) {
    EXPECT_FALSE(JVMSupport::isPlatformThread(nullptr, thread));
    EXPECT_FALSE(JVMSupport::isPlatformThread(&jni, nullptr));
}

TEST_P(JvmSupportThreadClassificationTest, MissingJniFunctionTableFailsClosed) {
    EXPECT_EXIT({
        JNIEnv missing_functions{};
        _exit(JVMSupport::isPlatformThread(&missing_functions, thread) ? 1 : 0);
    }, ::testing::ExitedWithCode(0), "");
}

TEST_P(JvmSupportThreadClassificationTest, InvalidJniVersionFailsClosed) {
    jni_version = 0;
    EXPECT_FALSE(JVMSupport::isPlatformThread(&jni, thread));
    EXPECT_EQ(0, is_virtual_thread_calls);
}

TEST_P(JvmSupportThreadClassificationTest, NegativeJniVersionsFailBeforeVirtualLookup) {
    for (jint version : {-1, static_cast<jint>(0x80000000u)}) {
        jni_version = version;
        EXPECT_FALSE(JVMSupport::isPlatformThread(&jni, thread));
        EXPECT_EQ(0, is_virtual_thread_calls);
    }
}

TEST_P(JvmSupportThreadClassificationTest, PreJni19ThreadIsPlatform) {
    jni_version = 0x000a0000;
    function_table[IS_VIRTUAL_THREAD_INDEX] = nullptr;
    EXPECT_TRUE(JVMSupport::isPlatformThread(&jni, thread));
    EXPECT_EQ(0, is_virtual_thread_calls);
}

TEST_P(JvmSupportThreadClassificationTest, Jni19PlatformThreadIsAccepted) {
    jni_version = 0x00130000;
    expectJni19Classification(true);
}

TEST_P(JvmSupportThreadClassificationTest, Jni19VirtualThreadIsRejected) {
    jni_version = 0x00130000;
    virtual_thread = JNI_TRUE;
    expectJni19Classification(false);
}

TEST_P(JvmSupportThreadClassificationTest, MissingJni19FunctionFailsClosed) {
    jni_version = 0x00130000;
    expectMissingJni19FunctionFailsClosed();
}

TEST_P(JvmSupportThreadClassificationTest, Jni20PlatformThreadIsAccepted) {
    jni_version = 0x00140000;
    expectJni19Classification(true);
}

TEST_P(JvmSupportThreadClassificationTest, Jni20VirtualThreadIsRejected) {
    jni_version = 0x00140000;
    virtual_thread = JNI_TRUE;
    expectJni19Classification(false);
}

TEST_P(JvmSupportThreadClassificationTest, MissingJni20FunctionFailsClosed) {
    jni_version = 0x00140000;
    expectMissingJni19FunctionFailsClosed();
}

TEST_P(JvmSupportThreadClassificationTest, Jni21PlatformThreadIsAccepted) {
    expectJni19Classification(true);
}

TEST_P(JvmSupportThreadClassificationTest, Jni21VirtualThreadIsRejected) {
    virtual_thread = JNI_TRUE;
    expectJni19Classification(false);
}

TEST_P(JvmSupportThreadClassificationTest, MissingJni21FunctionFailsClosed) {
    expectMissingJni19FunctionFailsClosed();
}

namespace {

class JvmInternalThreadClassificationTest : public ::testing::Test {
protected:
    inline static const char* signature;
    inline static jvmtiError current_error;
    inline static jvmtiError signature_error;
    inline static bool class_missing;
    inline static bool current_missing;
    inline static bool exception_pending;
    inline static int current_calls, signature_calls, deleted_refs, deallocated, cleared;
    inline static _jobject thread;
    inline static _jclass klass;
    JNINativeInterface_ jni_functions{};
    jvmtiInterface_1_ jvmti_functions{};
    JNIEnv jni{&jni_functions};
    jvmtiEnv jvmti{&jvmti_functions};
    jvmtiEnv* saved_jvmti;
    JavaVM* saved_vm;
    JNIInvokeInterface_ vm_functions{};
    JavaVM vm{&vm_functions};
    ProfiledThread* current;

    static jvmtiError JNICALL getCurrentThread(jvmtiEnv*, jthread* result) {
        current_calls++;
        *result = current_missing ? nullptr : &thread;
        return current_error;
    }
    static jclass JNICALL getObjectClass(JNIEnv*, jobject) {
        return class_missing ? nullptr : &klass;
    }
    static jvmtiError JNICALL getClassSignature(jvmtiEnv*, jclass, char** result, char**) {
        signature_calls++;
        *result = const_cast<char*>(signature);
        return signature_error;
    }
    static jvmtiError JNICALL deallocate(jvmtiEnv*, unsigned char*) {
        deallocated++;
        return JVMTI_ERROR_NONE;
    }
    static void JNICALL deleteLocalRef(JNIEnv*, jobject) { deleted_refs++; }
    static jboolean JNICALL exceptionCheck(JNIEnv*) { return exception_pending; }
    static void JNICALL exceptionClear(JNIEnv*) { cleared++; }

    void SetUp() override {
        ProfiledThread::initCurrentThread();
        current = ProfiledThread::current();
        saved_jvmti = VMTestAccessor::getJvmti();
        saved_vm = VMTestAccessor::getVm();
        VMTestAccessor::setJvmti(&jvmti);
        jni_functions.GetObjectClass = getObjectClass;
        jni_functions.DeleteLocalRef = deleteLocalRef;
        jni_functions.ExceptionCheck = exceptionCheck;
        jni_functions.ExceptionClear = exceptionClear;
        jvmti_functions.GetCurrentThread = getCurrentThread;
        jvmti_functions.GetClassSignature = getClassSignature;
        jvmti_functions.Deallocate = deallocate;
        signature = "Ljdk/internal/misc/InnocuousThread;";
        current_error = signature_error = JVMTI_ERROR_NONE;
        class_missing = current_missing = exception_pending = false;
        current_calls = signature_calls = deleted_refs = deallocated = cleared = 0;
    }
    void TearDown() override {
        VMTestAccessor::setJvmti(saved_jvmti);
        VMTestAccessor::setVm(saved_vm);
        ProfiledThread::release();
    }
};

TEST_F(JvmInternalThreadClassificationTest, OwnerLookupCachesInternalAndReleasesBothLocalRefs) {
    EXPECT_TRUE(JVMSupport::isJvmInternalThread(current, &jni));
    EXPECT_TRUE(current->isJvmInternalClassified());
    EXPECT_TRUE(current->isJvmInternalThread());
    EXPECT_EQ(1, current_calls);
    EXPECT_EQ(1, signature_calls);
    EXPECT_EQ(2, deleted_refs);
    EXPECT_EQ(1, deallocated);
    signature = "Ljava/lang/Thread;";
    EXPECT_TRUE(JVMSupport::isJvmInternalThread(current));
    EXPECT_EQ(1, signature_calls);
}

TEST_F(JvmInternalThreadClassificationTest, SuppliedApplicationThreadCachesNegativeWithoutDeletingBorrowedRef) {
    signature = "Ljava/lang/Thread;";
    EXPECT_FALSE(JVMSupport::isJvmInternalThread(current, &jni, &thread));
    EXPECT_TRUE(current->isJvmInternalClassified());
    EXPECT_EQ(0, current_calls);
    EXPECT_EQ(1, deleted_refs);
    EXPECT_EQ(1, deallocated);
    signature = "Ljdk/internal/misc/InnocuousThread;";
    EXPECT_FALSE(JVMSupport::isJvmInternalThread(current));
    EXPECT_EQ(1, signature_calls);
}

TEST_F(JvmInternalThreadClassificationTest, SignatureFailureDoesNotCacheAndReleasesAllocatedResult) {
    signature_error = JVMTI_ERROR_INTERNAL;
    EXPECT_TRUE(JVMSupport::isJvmInternalThread(current, &jni));
    EXPECT_FALSE(current->isJvmInternalClassified());
    EXPECT_EQ(2, deleted_refs);
    EXPECT_EQ(1, deallocated);
    signature_error = JVMTI_ERROR_NONE;
    signature = "Ljava/lang/Thread;";
    EXPECT_FALSE(JVMSupport::isJvmInternalThread(current, &jni));
    EXPECT_EQ(2, signature_calls);
}

TEST_F(JvmInternalThreadClassificationTest, NullSignatureDoesNotCache) {
    signature = nullptr;
    EXPECT_TRUE(JVMSupport::isJvmInternalThread(current, &jni, &thread));
    EXPECT_FALSE(current->isJvmInternalClassified());
    EXPECT_EQ(1, deleted_refs);
    EXPECT_EQ(0, deallocated);
}

TEST_F(JvmInternalThreadClassificationTest, MissingClassClearsItsExceptionAndDoesNotCache) {
    class_missing = exception_pending = true;
    EXPECT_TRUE(JVMSupport::isJvmInternalThread(current, &jni));
    EXPECT_FALSE(current->isJvmInternalClassified());
    EXPECT_EQ(1, cleared);
    EXPECT_EQ(1, deleted_refs);
    EXPECT_EQ(0, signature_calls);
}

TEST_F(JvmInternalThreadClassificationTest, MissingClassWithoutExceptionDoesNotClear) {
    class_missing = true;
    EXPECT_TRUE(JVMSupport::isJvmInternalThread(current, &jni, &thread));
    EXPECT_FALSE(current->isJvmInternalClassified());
    EXPECT_EQ(0, cleared);
    EXPECT_EQ(0, deleted_refs);
}

TEST_F(JvmInternalThreadClassificationTest, FailedCurrentThreadLookupDoesNotCacheOrLeakReturnedRef) {
    current_error = JVMTI_ERROR_INTERNAL;
    EXPECT_TRUE(JVMSupport::isJvmInternalThread(current, &jni));
    EXPECT_FALSE(current->isJvmInternalClassified());
    EXPECT_EQ(1, deleted_refs);
    EXPECT_EQ(0, signature_calls);
}

TEST_F(JvmInternalThreadClassificationTest, NullCurrentThreadDoesNotCacheOrDeleteNullRef) {
    current_missing = true;
    EXPECT_TRUE(JVMSupport::isJvmInternalThread(current, &jni));
    EXPECT_FALSE(current->isJvmInternalClassified());
    EXPECT_EQ(0, deleted_refs);
    EXPECT_EQ(0, signature_calls);
}

TEST_F(JvmInternalThreadClassificationTest, UnavailableJniRejectsWithoutCaching) {
    vm_functions.GetEnv = [](JavaVM*, void**, jint) -> jint { return JNI_EDETACHED; };
    VMTestAccessor::setVm(&vm);
    EXPECT_TRUE(JVMSupport::isJvmInternalThread(current));
    EXPECT_FALSE(current->isJvmInternalClassified());
    EXPECT_EQ(0, current_calls);
}

TEST_F(JvmInternalThreadClassificationTest, UnavailableJvmtiRejectsWithoutCaching) {
    VMTestAccessor::setJvmti(nullptr);
    EXPECT_TRUE(JVMSupport::isJvmInternalThread(current, &jni));
    EXPECT_FALSE(current->isJvmInternalClassified());
}


} // namespace

// ---------------------------------------------------------------------------
// ProfilerTestAccessor — friend of Profiler, lets tests force the internal
// state machine to a known value so checkState()/start()/check() can be
// exercised from a specific branch independently of what earlier tests (or
// gtest_main's own startup) left the process-wide singleton in.
// ---------------------------------------------------------------------------
class ProfilerTestAccessor {
public:
    static void setState(Profiler* p, State s) {
        p->_state.store(s, std::memory_order_release);
    }
    static State getState(Profiler* p) {
        return p->_state.load(std::memory_order_acquire);
    }
    // The stack walker mode as Profiler::start() resolved it from the arguments.
    static void syntheticThreadStart() { Profiler::instance()->onThreadStart(nullptr, nullptr, nullptr); }
    static CStack getCStack(Profiler* p) { return p->_cstack; }
    static void setCStack(Profiler* p, CStack c) { p->_cstack = c; }
};

TEST_F(JvmInternalThreadClassificationTest, SyntheticStartPreservesKnownInternalStatus) {
    current->setJvmInternalThread(true);
    ProfilerTestAccessor::syntheticThreadStart();
    EXPECT_TRUE(current->isJvmInternalClassified());
    EXPECT_TRUE(current->isJvmInternalThread());
    EXPECT_EQ(0, signature_calls);
}

// GetCurrentThread failing is exactly what JVMThread::currentThreadSlow()
// sees against a JVM that hasn't (yet) attached this thread — it early
// returns nullptr before touching JNI or any HotSpot-specific vmStructs, so
// mocking this single entry point is enough to make the whole
// JVMSupport::initialize() chain fail deterministically.
static jvmtiError JNICALL mock_GetCurrentThread_fails(jvmtiEnv*, jthread*) {
    return JVMTI_ERROR_INTERNAL;
}

class JvmSupportInitFailureTest : public ::testing::Test {
protected:
    jvmtiInterface_1_ tbl{};
    _jvmtiEnv mock_env{};
    jvmtiEnv* _orig_jvmti = nullptr;

    void SetUp() override {
        _orig_jvmti = VMTestAccessor::getJvmti();
        tbl = jvmtiInterface_1_{};
        tbl.GetCurrentThread = &mock_GetCurrentThread_fails;
        mock_env.functions = &tbl;
        VMTestAccessor::setJvmti(&mock_env);

        // Every test starts the shared Profiler singleton fresh at NEW so
        // the JVMSupport::initialize() branch in checkState() is actually
        // exercised, regardless of what state other tests in this binary
        // left it in.
        ProfilerTestAccessor::setState(Profiler::instance(), NEW);
    }

    void TearDown() override {
        VMTestAccessor::setJvmti(_orig_jvmti);
    }
};

TEST_F(JvmSupportInitFailureTest, JVMThreadInitializeFailsWithoutLiveJvm) {
    EXPECT_FALSE(JVMThread::initialize());
}

TEST_F(JvmSupportInitFailureTest, JVMSupportInitializeFailsWhenJVMThreadFails) {
    EXPECT_FALSE(JVMSupport::initialize());
}

// The core contract: checkState() must not let a NEW profiler proceed past
// a failed JVMSupport::initialize() call, and must latch ERROR so it can
// never retry (and re-attempt initialize()) on a later call.
TEST_F(JvmSupportInitFailureTest, CheckStateBlocksOnInitFailureAndLatchesError) {
    Profiler* p = Profiler::instance();

    // Under -PenableFaultInjection, checkState() checks prewarmUnwinder()
    // before JVMSupport::initialize() (see profiler.cpp), so an injected
    // fault could occasionally surface "Missing libgcc_s.so" here instead of
    // the JVMSupport::initialize() failure this test targets. Retry past any
    // such injected failure. If it persists across retries, libgcc_s is likely
    // genuinely absent on this host and this test cannot exercise the intended path.
    Error error = Error::OK;
    for (int i = 0; i < 100; i++) {
        error = p->checkState();
        if (!error || std::strcmp(error.message(), "Missing libgcc_s.so.1") != 0) {
            break;
        }
        ProfilerTestAccessor::setState(p, NEW);
    }
    if (error && std::strcmp(error.message(), "Missing libgcc_s.so.1") == 0) {
        GTEST_SKIP() << "libgcc_s.so.1 is missing on this host; cannot exercise JVMSupport::initialize() failure path";
    }
    bool has_error = (bool)error;

    EXPECT_TRUE(has_error);
    EXPECT_STREQ("Profiler encountered fatal error", error.message());
    EXPECT_EQ(ERROR, ProfilerTestAccessor::getState(p));
}

// Profiler::start() must surface the same failure and never reach engine
// selection / buffer allocation when JVMSupport can't be initialized.
TEST_F(JvmSupportInitFailureTest, StartReturnsErrorAndLatchesErrorState) {
    Profiler* p = Profiler::instance();
    Arguments args;

    Error error = p->start(args, /*reset=*/false);
    bool has_error = (bool)error;

    EXPECT_TRUE(has_error);
    EXPECT_EQ(ERROR, ProfilerTestAccessor::getState(p));
}

// Profiler::check() (dry-run validation, used by the `check` diagnostic
// command) must bail out the same way start() does.
TEST_F(JvmSupportInitFailureTest, CheckReturnsErrorAndLatchesErrorState) {
    Profiler* p = Profiler::instance();
    Arguments args;

    Error error = p->check(args);
    bool has_error = (bool)error;

    EXPECT_TRUE(has_error);
    EXPECT_EQ(ERROR, ProfilerTestAccessor::getState(p));
}

// Profiler::init() (invoked from JavaProfiler.init0() right after the native
// library loads) shares checkState()'s NEW-state JVMSupport::initialize()
// gate. It must surface the same failure and latch ERROR instead of
// proceeding to ProfiledThread::initCurrentThread().
TEST_F(JvmSupportInitFailureTest, InitReturnsErrorAndLatchesErrorState) {
    Profiler* p = Profiler::instance();

    Error error = p->init();
    bool has_error = (bool)error;

    EXPECT_TRUE(has_error);
    EXPECT_STREQ("Profiler encountered fatal error", error.message());
    EXPECT_EQ(ERROR, ProfilerTestAccessor::getState(p));
}

// Once JVMSupport initialization has failed once, the profiler is
// permanently disabled: checkState() must short-circuit on the ERROR state
// on every later call without retrying JVMSupport::initialize() (no mock
// JVMTI installed here — if it retried, it would dereference a null
// VM::_jvmti and crash, so a pass here also proves it didn't retry).
TEST(JvmSupportErrorLatchTest, CheckStateStaysBlockedOnceInError) {
    Profiler* p = Profiler::instance();
    ProfilerTestAccessor::setState(p, ERROR);

    Error error = p->checkState();
    bool has_error = (bool)error;

    EXPECT_TRUE(has_error);
    EXPECT_STREQ("Profiler encountered fatal error", error.message());
    EXPECT_EQ(ERROR, ProfilerTestAccessor::getState(p));
}

// ---------------------------------------------------------------------------
// Regression tests for JVMSupport::initExecution(): a stale jmethodID_load_state
// left over from a previous execution must not short-circuit before the
// current Arguments are evaluated (otherwise a restart with fjmethodid=false
// after a full-preload session silently keeps full-preload mode).
//
// initExecution() with load_all=false calls HotspotSupport::initClassloaderInfo(jni),
// which calls jni->FindClass("java/lang/ClassLoader") first; mocking FindClass
// to return nullptr makes it take the early-exit path (jni->ExceptionClear(); return;)
// without touching any other JNI/VMStructs machinery.
// ---------------------------------------------------------------------------
static jclass JNICALL mock_FindClass_returns_null(JNIEnv*, const char*) {
    return nullptr;
}
static void JNICALL mock_ExceptionClear_noop(JNIEnv*) {}
// initExecution() resolves the max heap first; with FindClass returning null
// that path asks for pending exceptions (none here).
static jboolean JNICALL mock_ExceptionCheck_false(JNIEnv*) { return JNI_FALSE; }

static jvmtiError JNICALL mock_GetLoadedClasses_empty(jvmtiEnv*, jint* class_count_ptr, jclass** classes_ptr) {
    *class_count_ptr = 0;
    *classes_ptr = nullptr;
    return JVMTI_ERROR_NONE;
}
static jvmtiError JNICALL mock_GetClassMethods_empty(jvmtiEnv*, jclass, jint* method_count_ptr, jmethodID** methods_ptr) {
    *method_count_ptr = 0;
    *methods_ptr = nullptr;
    return JVMTI_ERROR_NONE;
}
static jvmtiError JNICALL mock_Deallocate_noop(jvmtiEnv*, unsigned char*) {
    return JVMTI_ERROR_NONE;
}

class JVMSupportRestartTest : public ::testing::Test {
protected:
    jvmtiInterface_1_ jvmti_tbl{};
    _jvmtiEnv mock_jvmti{};
    JNINativeInterface_ jni_tbl{};
    JNIEnv_ mock_jni{};
    bool _orig_hotspot;
    JVMSupportTestAccessor::LoadState _orig_load_state;
    CStack _orig_cstack;

    void SetUp() override {
        _orig_hotspot = VMTestAccessor::getHotspot();
        VMTestAccessor::setHotspot(true);
        _orig_load_state = JVMSupportTestAccessor::getLoadState();
        JVMSupportTestAccessor::setLoadState(JVMSupportTestAccessor::NoLoaded());
        // As if Profiler::start() had resolved the arguments to the VM walker.
        _orig_cstack = ProfilerTestAccessor::getCStack(Profiler::instance());
        ProfilerTestAccessor::setCStack(Profiler::instance(), CSTACK_VM);

        jvmti_tbl = jvmtiInterface_1_{};
        jvmti_tbl.GetLoadedClasses = &mock_GetLoadedClasses_empty;
        jvmti_tbl.GetClassMethods = &mock_GetClassMethods_empty;
        jvmti_tbl.Deallocate = &mock_Deallocate_noop;
        mock_jvmti.functions = &jvmti_tbl;

        jni_tbl = JNINativeInterface_{};
        jni_tbl.FindClass = &mock_FindClass_returns_null;
        jni_tbl.ExceptionClear = &mock_ExceptionClear_noop;
        jni_tbl.ExceptionCheck = &mock_ExceptionCheck_false;
        mock_jni.functions = &jni_tbl;
    }

    void TearDown() override {
        VMTestAccessor::setHotspot(_orig_hotspot);
        JVMSupportTestAccessor::setLoadState(_orig_load_state);
        ProfilerTestAccessor::setCStack(Profiler::instance(), _orig_cstack);
    }
};

TEST_F(JVMSupportRestartTest, SecondStartWithPartialPreloadIsNotBlockedByStaleFullyLoaded) {
    Arguments full_args;
    full_args._force_jmethodID = true; // -> shouldPreloadJmethodIDs()==true -> Fully_loaded

    JVMSupport::initExecution(full_args, &mock_jvmti, reinterpret_cast<JNIEnv*>(&mock_jni));
    EXPECT_EQ(JVMSupportTestAccessor::FullyLoaded(), JVMSupportTestAccessor::getLoadState());

    Arguments partial_args;
    partial_args._force_jmethodID = false;
    partial_args._cstack = CSTACK_VM; // -> shouldPreloadJmethodIDs()==false -> Partial_loaded

    JVMSupport::initExecution(partial_args, &mock_jvmti, reinterpret_cast<JNIEnv*>(&mock_jni));

    // Regression: before the fix, a stale Fully_loaded state short-circuited initExecution()...
    // so the state stayed Fully_loaded instead of downgrading.
    EXPECT_EQ(JVMSupportTestAccessor::PartialLoaded(), JVMSupportTestAccessor::getLoadState());
}

// fjmethodid=lazy needs VMStructs::hasKlassMethods(); without the Klass*/methods
// structs (as in this binary, where no JVM populated VMStructs) it must fall
// back to the partial preload mode, never enter Lazy_loaded with nothing to
// resolve frames against.
TEST_F(JVMSupportRestartTest, LazyFallsBackToPartialWithoutKlassStructs) {
    Arguments lazy_args;
    lazy_args._force_jmethodID = false;
    lazy_args._lazy_jmethodID = true;
    lazy_args._cstack = CSTACK_VM;

    JVMSupport::initExecution(lazy_args, &mock_jvmti, reinterpret_cast<JNIEnv*>(&mock_jni));

    EXPECT_NE(JVMSupportTestAccessor::LazyLoaded(), JVMSupportTestAccessor::getLoadState());
    EXPECT_EQ(JVMSupportTestAccessor::PartialLoaded(), JVMSupportTestAccessor::getLoadState());
}

// Lazy mode, like partial mode, relies on walkVM's raw Method* frames; with a
// cstack mode that goes through AsyncGetCallTrace it must preload everything.
TEST_F(JVMSupportRestartTest, LazyRequiresVmStackWalker) {
    Arguments lazy_args;
    lazy_args._force_jmethodID = false;
    lazy_args._lazy_jmethodID = true;
    lazy_args._cstack = CSTACK_NO;
    ProfilerTestAccessor::setCStack(Profiler::instance(), CSTACK_NO);

    JVMSupport::initExecution(lazy_args, &mock_jvmti, reinterpret_cast<JNIEnv*>(&mock_jni));

    EXPECT_EQ(JVMSupportTestAccessor::FullyLoaded(), JVMSupportTestAccessor::getLoadState());
}

// What counts is the stack walker mode Profiler::start() resolved, not the
// argument: cstack=default becomes DWARF where the VM walker is unavailable
// (macOS, or a JVM without the stack vmStructs), and then Java frames come from
// AsyncGetCallTrace, which needs every jmethodID preloaded.
TEST_F(JVMSupportRestartTest, DefaultCstackResolvedToDwarfPreloadsEverything) {
    ProfilerTestAccessor::setCStack(Profiler::instance(), CSTACK_DWARF);
    for (bool lazy : {true, false}) {
        JVMSupportTestAccessor::setLoadState(JVMSupportTestAccessor::NoLoaded());
        Arguments args;
        args._force_jmethodID = false;
        args._lazy_jmethodID = lazy;
        args._cstack = CSTACK_DEFAULT;

        JVMSupport::initExecution(args, &mock_jvmti, reinterpret_cast<JNIEnv*>(&mock_jni));

        EXPECT_EQ(JVMSupportTestAccessor::FullyLoaded(), JVMSupportTestAccessor::getLoadState()) << lazy;
    }
}

// ---------------------------------------------------------------------------
// JVMSupport::maxHeapBytes() is a cache filled by resolveMaxHeapBytes(); it
// reports -1 until a resolution succeeds. The real value is checked by the
// Java integration tests, where a live JVM answers Runtime.maxMemory().
// ---------------------------------------------------------------------------
TEST(JvmSupportMaxHeapTest, UnresolvedIsMinusOne) {
    JVMSupportTestAccessor::resetMaxHeapBytes();
    EXPECT_EQ(-1, JVMSupport::maxHeapBytes());
}

TEST(JvmSupportMaxHeapTest, ResolveWithNullJniKeepsMinusOne) {
    JVMSupportTestAccessor::resetMaxHeapBytes();
    JVMSupportTestAccessor::resolveMaxHeapBytes(nullptr);
    EXPECT_EQ(-1, JVMSupport::maxHeapBytes());
}

// A throwing Runtime.getRuntime() returns null and leaves an exception
// pending; resolveMaxHeapBytes() must still clear it and keep -1.
static bool g_call_threw = false;
static int g_exception_clears = 0;
static char g_fake_class_tag;
static char g_fake_method_tag;
static jclass JNICALL mock_FindClass_fake(JNIEnv*, const char*) {
    return reinterpret_cast<jclass>(&g_fake_class_tag);
}
static jmethodID JNICALL mock_GetMethodID_fake(JNIEnv*, jclass, const char*, const char*) {
    return reinterpret_cast<jmethodID>(&g_fake_method_tag);
}
static jmethodID JNICALL mock_GetStaticMethodID_fake(JNIEnv*, jclass, const char*, const char*) {
    return reinterpret_cast<jmethodID>(&g_fake_method_tag);
}
static jobject JNICALL mock_CallStaticObjectMethodV_throws(JNIEnv*, jclass, jmethodID, va_list) {
    g_call_threw = true;
    return nullptr;
}
static jobject JNICALL mock_CallStaticObjectMethod_throws(JNIEnv*, jclass, jmethodID, ...) {
    g_call_threw = true;
    return nullptr;
}
static jboolean JNICALL mock_ExceptionCheck_after_call(JNIEnv*) {
    return g_call_threw ? JNI_TRUE : JNI_FALSE;
}
static void JNICALL mock_ExceptionClear_counting(JNIEnv*) {
    g_exception_clears++;
    g_call_threw = false;
}
static void JNICALL mock_DeleteLocalRef_noop(JNIEnv*, jobject) {}

TEST(JvmSupportMaxHeapTest, ThrowingGetRuntimeClearsExceptionAndKeepsMinusOne) {
    JVMSupportTestAccessor::resetMaxHeapBytes();
    g_call_threw = false;
    g_exception_clears = 0;

    JNINativeInterface_ tbl{};
    tbl.FindClass = &mock_FindClass_fake;
    tbl.GetStaticMethodID = &mock_GetStaticMethodID_fake;
    tbl.GetMethodID = &mock_GetMethodID_fake;
    tbl.CallStaticObjectMethod = &mock_CallStaticObjectMethod_throws;
    tbl.CallStaticObjectMethodV = &mock_CallStaticObjectMethodV_throws;
    tbl.ExceptionCheck = &mock_ExceptionCheck_after_call;
    tbl.ExceptionClear = &mock_ExceptionClear_counting;
    tbl.DeleteLocalRef = &mock_DeleteLocalRef_noop;
    JNIEnv_ env{};
    env.functions = &tbl;

    JVMSupportTestAccessor::resolveMaxHeapBytes(reinterpret_cast<JNIEnv*>(&env));

    EXPECT_EQ(-1, JVMSupport::maxHeapBytes());
    EXPECT_GE(g_exception_clears, 1);
}

TEST(JvmSupportHiddenClassNameTest, RecognizesHiddenAndAnonymousClassNames) {
    // The pre-17 decimal-tail cases need an explicit version: VM::_java_version
    // defaults to 0 in the gtest binary and other tests mutate it.
    bool saved_j9 = VMTestAccessor::getOpenJ9();
    int saved_version = VMTestAccessor::getJavaVersion();
    VMTestAccessor::setOpenJ9(false);
    VMTestAccessor::setJavaVersion(11);
    const char* hidden_names[] = {
        "com/example/Foo$$Lambda.0x0000000800c01000",
        "com/example/Foo$$Lambda$12.0x0000000100040000",
        "a/B.0x1",
        "a/B.0xABCDEF0123456789",
        "com/example/Foo$$Lambda$1/1234567890",
        // Klass::external_name() of a JDK 11-16 VM anonymous class: dotted
        // name + "/0x<addr>".
        "com.example.Foo$$Lambda$1/0x0000000012345678",
        "com/example/Foo$$Lambda$1.0x0000000012345678",
        "a/B/0",
        "java/lang/invoke/LambdaForm$MH",
        "java/lang/invoke/LambdaForm$BMH",
        "java/lang/invoke/LambdaForm$DMH",
    };
    for (const char* name : hidden_names) {
        EXPECT_TRUE(JVMSupport::isHiddenClassName(name, strlen(name))) << name;
    }
    // The decimal-tail form is HotSpot pre-17 only: a legal ordinary class
    // name must not be flagged on 17+.
    VMTestAccessor::setJavaVersion(17);
    EXPECT_FALSE(JVMSupport::isHiddenClassName("com/example/Foo/12345",
                                               strlen("com/example/Foo/12345")));
    EXPECT_FALSE(JVMSupport::isHiddenClassName("com/example/Foo/0",
                                               strlen("com/example/Foo/0")));
    // The dot forms stay hidden on 17+.
    EXPECT_TRUE(JVMSupport::isHiddenClassName("com/example/Foo$$Lambda.0x0000000800c01000",
                                              strlen("com/example/Foo$$Lambda.0x0000000800c01000")));
    VMTestAccessor::setOpenJ9(saved_j9);
    VMTestAccessor::setJavaVersion(saved_version);
}

TEST(JvmSupportHiddenClassNameTest, RejectsNonHiddenAndMalformedNames) {
    EXPECT_FALSE(JVMSupport::isHiddenClassName(nullptr, 0));
    EXPECT_FALSE(JVMSupport::isHiddenClassName("", 0));

    // The pre-17 decimal-tail rejections need the same explicit version as
    // the recognition test above.
    bool saved_j9 = VMTestAccessor::getOpenJ9();
    int saved_version = VMTestAccessor::getJavaVersion();
    VMTestAccessor::setOpenJ9(false);
    VMTestAccessor::setJavaVersion(11);

    const char* non_hidden_names[] = {
        "java/lang/String",
        "com/example/Outer$1",
        "com/example/Outer$Inner",
        "com.example.MyQueueTask",
        "[I",
        "[Ljava/lang/String;",
        "[Lcom/example/Foo$$Lambda.0x0000000800c01000;",
        "[Lcom/example/Foo$$Lambda$1/123456;",
        "a/Plain+0x1234",
        "a/Foo.0x",
        "a/Foo/0x",
        "a/Foo/",
        "a/Foo.",
        ".0x1234",
        "/0x1234",
        "/1234",
        "a/Foo.0x12g",
        "a/Foo/0x12g",
        "a/Foo/12a",
        "a/Foo/1stClass",
        "java/lang/invoke/LambdaForm$Holder",
        "java/lang/invoke/LambdaForm$MHExtra",
        "java/lang/invoke/LambdaForm$Name",
        "jdk/internal/reflect/GeneratedMethodAccessor",
        "sun/reflect/GeneratedConstructorAccessor",
    };
    for (const char* name : non_hidden_names) {
        EXPECT_FALSE(JVMSupport::isHiddenClassName(name, strlen(name))) << name;
    }
    VMTestAccessor::setOpenJ9(saved_j9);
    VMTestAccessor::setJavaVersion(saved_version);
}

TEST(JvmSupportHiddenClassNameTest, RespectsExplicitLengthSlice) {
    // Non-NUL-terminated slice pointing inside a longer buffer
    const char buf[] = "a/Foo$$Lambda.0x1234TRAILING";
    EXPECT_TRUE(JVMSupport::isHiddenClassName(buf, strlen("a/Foo$$Lambda.0x1234")));
    EXPECT_FALSE(JVMSupport::isHiddenClassName(buf, strlen(buf)));
}

// OpenJ9 pre-17 JVMTI GetClassSignature() renders VM anonymous classes as
// "<internal name>/0x<ROM address, 8 or 16 hex>" (J9Class::romClass->romAddress);
// the slash form must NOT count as hidden on HotSpot, where a package segment
// named e.g. "Foo$$Lambda$1" with class "0x0000000012345678" is legal.
TEST(JvmSupportHiddenClassNameTest, OpenJ9Pre17SlashHexForm) {
    bool saved_j9 = VMTestAccessor::getOpenJ9();
    int saved_version = VMTestAccessor::getJavaVersion();
    VMTestAccessor::setOpenJ9(true);
    VMTestAccessor::setJavaVersion(11);
    EXPECT_TRUE(JVMSupport::isHiddenClassName("com/example/Foo/0x12345678", strlen("com/example/Foo/0x12345678")));
    EXPECT_TRUE(JVMSupport::isHiddenClassName("com/example/Foo/0x0000000012345678",
                                              strlen("com/example/Foo/0x0000000012345678")));
    // Not the ROM address width, and not the dotted Class.getName() form.
    EXPECT_FALSE(JVMSupport::isHiddenClassName("com/example/Foo/0x123", strlen("com/example/Foo/0x123")));
    EXPECT_TRUE(JVMSupport::isHiddenClassName("com.example.Foo/0x123", strlen("com.example.Foo/0x123")));
    // OpenJ9 17+ emits the same dotted .0x form as HotSpot; the slash form no
    // longer occurs.
    VMTestAccessor::setJavaVersion(17);
    EXPECT_FALSE(JVMSupport::isHiddenClassName("com/example/Foo/0x12345678", strlen("com/example/Foo/0x12345678")));
    VMTestAccessor::setOpenJ9(false);
    EXPECT_FALSE(JVMSupport::isHiddenClassName("com/example/Foo/0x12345678", strlen("com/example/Foo/0x12345678")));
    VMTestAccessor::setOpenJ9(saved_j9);
    VMTestAccessor::setJavaVersion(saved_version);
}

TEST(JvmSupportHiddenClassNameTest, NormalizesRawHiddenClassSuffixInPlace) {
    char valid1[] = "app/Work$$Lambda+0x0000000800c01000";
    JVMSupport::normalizeHiddenClassName(valid1, strlen(valid1));
    EXPECT_STREQ("app/Work$$Lambda.0x0000000800c01000", valid1);
    EXPECT_TRUE(JVMSupport::isHiddenClassName(valid1, strlen(valid1)));

    char minimal[] = "a+0x1";
    JVMSupport::normalizeHiddenClassName(minimal, strlen(minimal));
    EXPECT_STREQ("a.0x1", minimal);

    // Non-NUL-terminated slice inside a longer buffer
    char sliced[] = "app/Work$$Lambda+0x123TRAILING";
    JVMSupport::normalizeHiddenClassName(sliced, strlen("app/Work$$Lambda+0x123"));
    EXPECT_STREQ("app/Work$$Lambda.0x123TRAILING", sliced);

    JVMSupport::normalizeHiddenClassName(nullptr, 0);

    const char* unchanged[] = {
        "+0x123",
        "app/Work+0x",
        "app/Work+0x12g",
        "app/Work+bar",
        "app/a+0x1/Foo",
        "[Lapp/Work+0x123;",
        "app/Work$$Lambda.0x123",
    };
    for (const char* input : unchanged) {
        std::string copy(input);
        JVMSupport::normalizeHiddenClassName(&copy[0], copy.size());
        EXPECT_EQ(input, copy) << input;
    }
}
