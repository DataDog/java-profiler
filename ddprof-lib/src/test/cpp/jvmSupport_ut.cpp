/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <cstring>
#include "jvmSupport.h"
#include "jvmThread.h"
#include "vmEntry.h"
#include "profiler.h"
#include "gtest_crash_handler.h"
#include "counters.h"
#include "stdoutCapture.h"
#include <string>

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
    static jvmtiEnv* getJvmti() { return VM::_jvmti; }
    static void setJvmti(jvmtiEnv* env) { VM::_jvmti = env; }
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
    static bool forceJmethodID() { return JVMSupport::forceJmethodID(); }
    static const char* loadStateName(LoadState s) { return JVMSupport::loadStateName(s); }
    static void setForceJmethodID(bool v) { JVMSupport::_force_jmethodID = v; }
    static void resetMaxHeapBytes() { __atomic_store_n(&JVMSupport::_max_heap_bytes, (jlong)-1, __ATOMIC_RELEASE); }
    static void resolveMaxHeapBytes(JNIEnv* jni) { JVMSupport::resolveMaxHeapBytes(jni); }
};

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
    static CStack getCStack(Profiler* p) { return p->_cstack; }
    static void setCStack(Profiler* p, CStack c) { p->_cstack = c; }
};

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
        JVMSupportTestAccessor::setForceJmethodID(true);
        ProfilerTestAccessor::setCStack(Profiler::instance(), _orig_cstack);
    }

    void initExecution(JMethodIDMode mode, CStack cstack) {
        Arguments args;
        args._jmethodid_mode = mode;
        args._cstack = cstack;
        ProfilerTestAccessor::setCStack(Profiler::instance(), cstack);
        JVMSupport::initExecution(args, &mock_jvmti, reinterpret_cast<JNIEnv*>(&mock_jni));
    }
};

TEST_F(JVMSupportRestartTest, SecondStartWithPartialPreloadIsNotBlockedByStaleFullyLoaded) {
    initExecution(JMETHODID_ALL, CSTACK_VM);
    EXPECT_EQ(JVMSupportTestAccessor::FullyLoaded(), JVMSupportTestAccessor::getLoadState());

    initExecution(JMETHODID_PARTIAL, CSTACK_VM);

    // Regression: before the fix, a stale Fully_loaded state short-circuited initExecution()...
    // so the state stayed Fully_loaded instead of downgrading.
    EXPECT_EQ(JVMSupportTestAccessor::PartialLoaded(), JVMSupportTestAccessor::getLoadState());
}

// fjmethodid=lazy needs VMStructs::hasKlassMethods(); without the Klass*/methods
// structs (as in this binary, where no JVM populated VMStructs) it must fall
// back to the partial preload mode, never enter Lazy_loaded with nothing to
// resolve frames against, and keep storing raw Method* frames.
TEST_F(JVMSupportRestartTest, LazyFallsBackToPartialWithoutKlassStructs) {
    StdoutCapture capture;
    initExecution(JMETHODID_LAZY, CSTACK_VM);
    std::string out = capture.finish();

    EXPECT_EQ(JVMSupportTestAccessor::PartialLoaded(), JVMSupportTestAccessor::getLoadState());
    EXPECT_FALSE(JVMSupportTestAccessor::forceJmethodID());
#ifdef DEBUG
    EXPECT_NE(std::string::npos, out.find("fjmethodid=lazy fallback: this JVM does not expose")) << out;
#endif
}

// Lazy mode, like partial mode, relies on walkVM's raw Method* frames; with a
// cstack mode that goes through AsyncGetCallTrace it must preload everything.
// An explicit fjmethodid=lazy warns and keeps its missing-jmethodID handling.
TEST_F(JVMSupportRestartTest, LazyRequiresVmStackWalker) {
    StdoutCapture capture;
    initExecution(JMETHODID_LAZY, CSTACK_NO);
    std::string out = capture.finish();

    EXPECT_EQ(JVMSupportTestAccessor::FullyLoaded(), JVMSupportTestAccessor::getLoadState());
    EXPECT_FALSE(JVMSupportTestAccessor::forceJmethodID());
#ifdef DEBUG
    EXPECT_NE(std::string::npos, out.find("fjmethodid=lazy fallback: needs cstack=vm")) << out;
#endif
}

// What counts is the stack walker mode Profiler::start() resolved, not the
// argument: cstack=default becomes DWARF where the VM walker is unavailable
// (macOS, or a JVM without the stack vmStructs), and then Java frames come from
// AsyncGetCallTrace, which needs every jmethodID preloaded.
TEST_F(JVMSupportRestartTest, DefaultCstackResolvedToDwarfPreloadsEverything) {
    ProfilerTestAccessor::setCStack(Profiler::instance(), CSTACK_DWARF);
    for (JMethodIDMode mode : {JMETHODID_DEFAULT, JMETHODID_PARTIAL, JMETHODID_LAZY}) {
        JVMSupportTestAccessor::setLoadState(JVMSupportTestAccessor::NoLoaded());
        Arguments args;
        args._jmethodid_mode = mode;
        args._cstack = CSTACK_DEFAULT;

        JVMSupport::initExecution(args, &mock_jvmti, reinterpret_cast<JNIEnv*>(&mock_jni));

        EXPECT_EQ(JVMSupportTestAccessor::FullyLoaded(), JVMSupportTestAccessor::getLoadState()) << mode;
    }
}

// The labels of the "jmethodID mode:" debug log line, one per mode.
TEST(JVMSupportLoadStateName, NamesEveryMode) {
    EXPECT_STREQ("none", JVMSupportTestAccessor::loadStateName(JVMSupportTestAccessor::NoLoaded()));
    EXPECT_STREQ("partial preload", JVMSupportTestAccessor::loadStateName(JVMSupportTestAccessor::PartialLoaded()));
    EXPECT_STREQ("full preload", JVMSupportTestAccessor::loadStateName(JVMSupportTestAccessor::FullyLoaded()));
    EXPECT_STREQ("lazy", JVMSupportTestAccessor::loadStateName(JVMSupportTestAccessor::LazyLoaded()));
}

// The option unset, where lazy mode cannot run: full preload, with its
// missing-jmethodID handling and no fallback warning.
// The selected mode is published in the counter and the debug log.
TEST_F(JVMSupportRestartTest, UnsetFallsBackToFullPreloadSilently) {
    for (CStack cstack : {CSTACK_VM, CSTACK_NO, CSTACK_DWARF}) {
        JVMSupportTestAccessor::setLoadState(JVMSupportTestAccessor::NoLoaded());
        JVMSupportTestAccessor::setForceJmethodID(false);
        Counters::set(JMETHODID_MODE, 0);
        StdoutCapture capture;
        initExecution(JMETHODID_DEFAULT, cstack);
        std::string out = capture.finish();

        EXPECT_EQ(JVMSupportTestAccessor::FullyLoaded(), JVMSupportTestAccessor::getLoadState()) << cstack;
        EXPECT_TRUE(JVMSupportTestAccessor::forceJmethodID()) << cstack;
#ifdef COUNTERS
        EXPECT_EQ(2, Counters::getCounter(JMETHODID_MODE)) << cstack;
#endif
#ifdef DEBUG
        EXPECT_EQ(std::string::npos, out.find("fallback")) << out;
        EXPECT_NE(std::string::npos, out.find("jmethodID mode: full preload")) << out;
#endif
    }
}

// J9 and Zing preload every jmethodID: the option unset selects full preload
// without a warning, and explicit fjmethodid=lazy warns that it needs HotSpot.
TEST_F(JVMSupportRestartTest, NonHotspotPreloadsEverything) {
    VMTestAccessor::setHotspot(false);
    for (JMethodIDMode mode : {JMETHODID_DEFAULT, JMETHODID_LAZY}) {
        JVMSupportTestAccessor::setLoadState(JVMSupportTestAccessor::NoLoaded());
        JVMSupportTestAccessor::setForceJmethodID(mode != JMETHODID_DEFAULT);
        Counters::set(JMETHODID_MODE, 0);
        StdoutCapture capture;
        initExecution(mode, CSTACK_VM);
        std::string out = capture.finish();

        EXPECT_EQ(JVMSupportTestAccessor::FullyLoaded(), JVMSupportTestAccessor::getLoadState()) << mode;
        EXPECT_EQ(mode == JMETHODID_DEFAULT, JVMSupportTestAccessor::forceJmethodID()) << mode;
#ifdef COUNTERS
        EXPECT_EQ(2, Counters::getCounter(JMETHODID_MODE)) << mode;
#endif
#ifdef DEBUG
        bool warned = out.find("fjmethodid=lazy fallback: only supported on HotSpot") != std::string::npos;
        EXPECT_EQ(mode == JMETHODID_LAZY, warned) << out;
        EXPECT_EQ(mode == JMETHODID_LAZY, out.find("fallback") != std::string::npos) << out;
#endif
    }
}

// Explicit modes keep their missing-jmethodID handling: only fjmethodid=true
// stores the not-walkable sentinel. A restart in the same mode (the early
// return in initExecution()) republishes the handling and the counter.
TEST_F(JVMSupportRestartTest, ExplicitModesKeepMissingIdHandling) {
    initExecution(JMETHODID_ALL, CSTACK_VM);
    EXPECT_TRUE(JVMSupportTestAccessor::forceJmethodID());

    initExecution(JMETHODID_PARTIAL, CSTACK_VM);
    EXPECT_FALSE(JVMSupportTestAccessor::forceJmethodID());
#ifdef COUNTERS
    EXPECT_EQ(1, Counters::getCounter(JMETHODID_MODE));
#endif

    JVMSupportTestAccessor::setForceJmethodID(true);
    Counters::set(JMETHODID_MODE, 0);
    initExecution(JMETHODID_PARTIAL, CSTACK_VM);
    EXPECT_FALSE(JVMSupportTestAccessor::forceJmethodID());
#ifdef COUNTERS
    EXPECT_EQ(1, Counters::getCounter(JMETHODID_MODE));
#endif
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
