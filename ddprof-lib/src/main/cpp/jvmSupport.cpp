/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "jvmSupport.inline.h"

#include "asyncSampleMutex.h"
#include "common.h"
#include "counters.h"
#include "frames.h"
#include "jniHelper.h"
#include "log.h"
#include "os.h"
#include "profiler.h"
#include "signalSafety.h"
#include "threadLocalData.inline.h"
#include "threadLocalDataPool.h"
#include "vmEntry.h"

#include "hotspot/hotspotSupport.h"

#include <cctype>
#include <cstring>
#include <jni.h>

#include <atomic>

using JniFunction = void (JNICALL*)();
using IsVirtualThreadFunction = jboolean (JNICALL*)(JNIEnv*, jobject);

static constexpr jint JNI_VERSION_19_VALUE = 0x00130000;
static constexpr int IS_VIRTUAL_THREAD_INDEX = 234;

static_assert(sizeof(JniFunction) == sizeof(void*),
              "JNI function table entries must be pointer-sized");

volatile JVMSupport::JMethodIDLoadStats JVMSupport::jmethodID_load_state = JVMSupport::No_loaded;
Mutex JVMSupport::_initialization_lock;
volatile jlong JVMSupport::_max_heap_bytes = -1;

// This method must be called after JVM has been properly initialized, e.g. after JVMTI::VMinit()
// callback.
// Currently, there are two paths lead to this call
// - JVMTI::VMInit() callback (vmEntry.cpp)
// - JavaProfiler.getInstance() via JNI down call - JVM must have been initialized
bool JVMSupport::isPlatformThread(JNIEnv* jni, jthread thread) {
    if (jni == nullptr || thread == nullptr || jni->functions == nullptr) return false;
    jint jni_version = jni->GetVersion();
    if (jni_version <= 0) return false;
    if (jni_version < JNI_VERSION_19_VALUE) return true;
    // Slot 234 is verified only on HotSpot; other VMs at JNI >= 19 fail closed
    // without reading it, which keeps every JNI-classified producer inert there.
    if (!VM::isHotspot()) return false;

    const JniFunction* functions =
        reinterpret_cast<const JniFunction*>(jni->functions);
    IsVirtualThreadFunction is_virtual_thread =
        reinterpret_cast<IsVirtualThreadFunction>(
            functions[IS_VIRTUAL_THREAD_INDEX]);
    if (is_virtual_thread == nullptr) {
        Counters::increment(TASK_BLOCK_VIRTUAL_THREAD_DETECTION_FAILED);
        static std::atomic<bool> warning_emitted{false};
        bool expected = false;
        if (warning_emitted.compare_exchange_strong(expected, true,
                                                     std::memory_order_relaxed)) {
            LOG_WARN("Failed to resolve IsVirtualThread from the JNI function table "
                     "even though JNI version is 19 or later; JVM producer callbacks "
                     "will be ignored");
        }
        return false;
    }
    return is_virtual_thread(jni, thread) == JNI_FALSE;
}

bool JVMSupport::isJvmInternalThread(ProfiledThread* current, JNIEnv* jni,
                                     jthread thread) {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    if (current->isJvmInternalClassified()) return current->isJvmInternalThread();
    if (jni == nullptr) jni = VM::jni();
    jvmtiEnv* jvmti = VM::jvmti();
    if (jni == nullptr || jvmti == nullptr) return true;

    bool owns_thread = thread == nullptr;
    if (owns_thread && (jvmti->GetCurrentThread(&thread) != JVMTI_ERROR_NONE ||
                        thread == nullptr)) {
        if (thread != nullptr) jni->DeleteLocalRef(thread);
        return true;
    }
    jclass cls = jni->GetObjectClass(thread);
    bool internal = true;
    if (cls != nullptr) {
        char* signature = nullptr;
        if (jvmti->GetClassSignature(cls, &signature, nullptr) == JVMTI_ERROR_NONE &&
            signature != nullptr) {
            // InnocuousThread marks JDK pollers/cleaners, not application tasks.
            internal = strcmp(signature, "Ljdk/internal/misc/InnocuousThread;") == 0;
            current->setJvmInternalThread(internal);
        }
        if (signature != nullptr) jvmti->Deallocate(reinterpret_cast<unsigned char*>(signature));
        jni->DeleteLocalRef(cls);
    } else if (jni->ExceptionCheck()) {
        jni->ExceptionClear();
    }
    if (owns_thread) jni->DeleteLocalRef(thread);
    return internal;
}

bool JVMSupport::initialize() {
    MutexLocker locker(_initialization_lock);

    if (isInitialized()) {
        return true;
    }

    // Check if JVMThread key is valid, the key is critical to access JVM `current` thread.
    if (!JVMThread::initialize()) {
        return false;
    }

    // Check ProfiledThread key, it is critical for storing per-thread metadata
    bool validKey = ProfiledThread::isThreadKeyValid();
    if (validKey && ProfiledThread::supportPriming()) {
        ThreadLocalDataPool::initialize();
    } else {
        if (!validKey) {
            LOG_WARN("ProfiledThread TLS key creation failed");
        } else {
            LOG_WARN("Thread TLS priming is not supported");
        }
    }

    return validKey;
}

bool JVMSupport::isInitialized() {
    return JVMThread::isInitialized() && ProfiledThread::isThreadKeyValid();
}

JVMSupport::JMethodIDLoadStats JVMSupport::getLoadState() {
    // Volatile read
    return __atomic_load_n(&jmethodID_load_state, __ATOMIC_ACQUIRE);
}

void JVMSupport::setLoadState(JMethodIDLoadStats state) {
    // Volatile store
    __atomic_store(&jmethodID_load_state, &state, __ATOMIC_RELEASE);
}

jlong JVMSupport::maxHeapBytes() {
    return __atomic_load_n(&_max_heap_bytes, __ATOMIC_ACQUIRE);
}

void JVMSupport::resolveMaxHeapBytes(JNIEnv* jni) {
    if (jni == nullptr || maxHeapBytes() >= 0) {
        return;
    }

    jclass runtime_class = jni->FindClass("java/lang/Runtime");
    if (runtime_class == nullptr) {
        jniExceptionCheck(jni);
        return;
    }
    jmethodID get_runtime = jni->GetStaticMethodID(runtime_class, "getRuntime", "()Ljava/lang/Runtime;");
    jmethodID max_memory = jni->GetMethodID(runtime_class, "maxMemory", "()J");
    if (get_runtime == nullptr || max_memory == nullptr || jniExceptionCheck(jni)) {
        jniExceptionCheck(jni);
        jni->DeleteLocalRef(runtime_class);
        return;
    }
    jobject runtime = jni->CallStaticObjectMethod(runtime_class, get_runtime);
    // Check and clear unconditionally: a throwing call leaves a null result.
    if (!jniExceptionCheck(jni) && runtime != nullptr) {
        jlong value = jni->CallLongMethod(runtime, max_memory);
        if (!jniExceptionCheck(jni) && value >= 0) {
            __atomic_store_n(&_max_heap_bytes, value, __ATOMIC_RELEASE);
        }
    }
    if (runtime != nullptr) {
        jni->DeleteLocalRef(runtime);
    }
    jni->DeleteLocalRef(runtime_class);
}

void JVMSupport::initExecution(Arguments& args, jvmtiEnv* jvmti, JNIEnv* jni) {
    // Before the early return below, so that a start after an unsuccessful resolution retries it.
    resolveMaxHeapBytes(jni);

    JMethodIDLoadStats current_state = getLoadState();

    JMethodIDLoadStats state = Fully_loaded;
    // The stack walker mode as Profiler::start() resolved it from args.
    CStack cstack = Profiler::instance()->cstackMode();
    if (VM::isHotspot() && !HotspotSupport::shouldPreloadJmethodIDs(args, cstack)) {
        if (!args._lazy_jmethodID) {
            state = Partial_loaded;
        } else if (!HotspotSupport::canResolveLazily()) {
            Log::warn("fjmethodid=lazy: this JVM does not expose the class and method structures it needs; "
                      "preloading jmethodIDs as with fjmethodid=false");
            state = Partial_loaded;
        } else if (HotspotSupport::initLazyResolution(jni)) {
            state = Lazy_loaded;
        } else {
            // initLazyResolution() has logged why.
            state = Partial_loaded;
        }
        if (state == Partial_loaded) {
            HotspotSupport::initClassloaderInfo(jni);
        }
    } else if (args._lazy_jmethodID) {
        Log::warn(VM::isHotspot() ? "fjmethodid=lazy needs cstack=vm; preloading all jmethodIDs"
                                  : "fjmethodid=lazy is only supported on HotSpot; preloading all jmethodIDs");
    }

    if (state == current_state) {
        return;
    }

    setLoadState(state);

    loadAllMethodIDsIfNeeded(jvmti, jni);
}

int JVMSupport::walkJavaStack(StackWalkRequest& request) {
    if (VM::isHotspot()) {
        return HotspotSupport::walkJavaStack(request);
    } else if (VM::isOpenJ9() || VM::isZing()) {
        assert(request.event_type == BCI_CPU ||
               request.event_type == BCI_WALL ||
               request.event_type == BCI_NATIVE_MALLOC ||
               request.event_type == BCI_NATIVE_SOCKET);
        return asyncGetCallTrace(request.frames, request.max_depth, request.ucontext);
    }
    assert(false && "Unsupported JVM");
    return 0;
}

int JVMSupport::walkCurrentJavaStack(StackWalkRequest& request) {
    if (VM::isHotspot()) {
        return HotspotSupport::walkCurrentJavaStack(request);
    }
    return 0;
}

int JVMSupport::asyncGetCallTrace(ASGCT_CallFrame *frames, int max_depth, void* ucontext) {
    JNIEnv *jni = VM::jni();
    if (jni == nullptr) {
        return 0;
    }

    AsyncSampleMutex mutex(ProfiledThread::current());
    if (!mutex.acquired()) {
        return 0;
    }
  

    JitWriteProtection jit(false);
    // AsyncGetCallTrace writes to ASGCT_CallFrame array
    ASGCT_CallTrace trace = {jni, 0, frames};
    jvmAsyncGetCallTrace(&trace, max_depth, ucontext);
    if (trace.num_frames > 0) {
        return trace.num_frames;
    }

    const char* err_string = Profiler::asgctError(trace.num_frames);
    if (err_string == NULL) {
        // No Java stack, because thread is not in Java context
        return 0;
    }

    Profiler::instance()->incFailure(-trace.num_frames);
    return makeFrame(frames, BCI_ERROR, err_string);
}

void JVMSupport::loadAllMethodIDsIfNeeded(jvmtiEnv *jvmti, JNIEnv *jni) {
    assert(getLoadState() != No_loaded && "Should not call before profiler execution");
    if (getLoadState() == Lazy_loaded) {
        return;  // nothing to preload; each dump pins the classes it needs
    }

    jint class_count = 0;
    jclass *classes = nullptr;
    int loaded_count = 0;

    if (jvmti->GetLoadedClasses(&class_count, &classes) == JVMTI_ERROR_NONE) {
        for (int i = 0; i < class_count; i++) {
            if(loadMethodIDsIfNeeded(jvmti, jni, classes[i])) {
                loaded_count++;
            }
        }
        jvmti->Deallocate((unsigned char *)classes);
    }
    TEST_LOG("Preloaded jmethodIDs for %d/%d classes", loaded_count, class_count);
}

bool JVMSupport::loadMethodIDsIfNeeded(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass) {
    JMethodIDLoadStats state = getLoadState();
    // Callback from JVMTI for class loading - We don't have to deal with it before
    // the first execution - loadAllMethodIDsIfNeeded() will fix it.
    if (state == No_loaded) {
        return false;
    }

    if (state == Lazy_loaded) {
        return HotspotSupport::registerClass(jvmti, jni, klass);
    }
    if (VM::isHotspot()) {
        return HotspotSupport::loadMethodIDsIfNeededImpl(jvmti, jni, klass, state == Fully_loaded /* load all */);
    } else {
        return loadMethodIDsImpl(jvmti, jni, klass);
    }
}

bool JVMSupport::enterRedefinitionCall() {
    return VM::isHotspot() && HotspotSupport::enterRedefinitionCall();
}

void JVMSupport::exitRedefinitionCall(bool token) {
    if (VM::isHotspot()) {
        HotspotSupport::exitRedefinitionCall(token);
    }
}

void JVMSupport::beforeClassRedefinition(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass) {
    if (VM::isHotspot()) {
        HotspotSupport::beforeClassRedefinition(jvmti, jni, klass);
    }
}

void JVMSupport::afterClassRedefinition(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass, bool succeeded) {
    if (VM::isHotspot()) {
        HotspotSupport::afterClassRedefinition(jvmti, jni, klass, succeeded);
    }
    if (succeeded && getLoadState() != Lazy_loaded) {
        loadMethodIDsIfNeeded(jvmti, jni, klass);
    }
}

void JVMSupport::beginDump(JNIEnv *jni, const jclass *classes, int count) {
    if (VM::isHotspot()) {
        HotspotSupport::beginDump(jni, classes, count);
    }
}

void JVMSupport::endDump() {
    if (VM::isHotspot()) {
        HotspotSupport::endDump();
    }
}

static bool isHexDigits(const char* s, size_t len) {
    if (len == 0) {
        return false;
    }
    for (size_t i = 0; i < len; i++) {
        if (!isxdigit(static_cast<unsigned char>(s[i]))) {
            return false;
        }
    }
    return true;
}

static bool isDecimalDigits(const char* s, size_t len) {
    if (len == 0) {
        return false;
    }
    for (size_t i = 0; i < len; i++) {
        if (!isdigit(static_cast<unsigned char>(s[i]))) {
            return false;
        }
    }
    return true;
}

bool JVMSupport::tryIsHiddenClass(JNIEnv* jni, jclass cls, bool* out) {
    if (VM::isHotspot()) {
        return HotspotSupport::tryIsHiddenClass(jni, cls, out);
    }
    return false;
}

bool JVMSupport::isHiddenClassName(const char* name, size_t len) {
    if (name == nullptr || len == 0 || name[0] == '[') {
        return false;
    }
    int version = VM::java_version();
    bool is_j9 = VM::isOpenJ9();
    for (size_t i = len; i > 0; i--) {
        char c = name[i - 1];
        if (c == '.') {
            if (i > 1 && len - i >= 3 && name[i] == '0' && name[i + 1] == 'x' &&
                isHexDigits(name + i + 2, len - i - 2)) {
                return true;
            }
            break;
        }
        if (c == '/') {
            if (i > 1) {
                const char* tail = name + i;
                size_t tail_len = len - i;
                if (tail_len >= 3 && tail[0] == '0' && tail[1] == 'x' &&
                    isHexDigits(tail + 2, tail_len - 2)) {
                    size_t hex_len = tail_len - 2;
                    // Packaged Class.getName() strings have '.' before '/'; internal
                    // names never do. OpenJ9 < 17 uses /0x<ROM_ADDRESS_LENGTH>.
                    bool has_dot_before = memchr(name, '.', i - 1) != nullptr;
                    if (has_dot_before ||
                        (is_j9 && version < 17 && (hex_len == 8 || hex_len == 16))) {
                        return true;
                    }
                } else if (!is_j9 && version < 17 && isDecimalDigits(tail, tail_len)) {
                    return true;
                }
            }
            break;
        }
    }
    static constexpr char kLambdaFormPrefix[] = "java/lang/invoke/LambdaForm$";
    static constexpr size_t kLambdaFormPrefixLen = sizeof(kLambdaFormPrefix) - 1;
    if (len > kLambdaFormPrefixLen && memcmp(name, kLambdaFormPrefix, kLambdaFormPrefixLen) == 0) {
        const char* suffix = name + kLambdaFormPrefixLen;
        size_t suffix_len = len - kLambdaFormPrefixLen;
        if ((suffix_len == 2 && memcmp(suffix, "MH", 2) == 0) ||
            (suffix_len == 3 && (memcmp(suffix, "BMH", 3) == 0 || memcmp(suffix, "DMH", 3) == 0))) {
            return true;
        }
    }
    return false;
}

void JVMSupport::normalizeHiddenClassName(char* name, size_t len) {
    if (name == nullptr || len < 5 || name[0] == '[') {
        return;
    }
    for (size_t i = len; i > 1; i--) {
        if (name[i - 1] == '+') {
            if (len - i >= 3 && name[i] == '0' && name[i + 1] == 'x' &&
                isHexDigits(name + i + 2, len - i - 2)) {
                name[i - 1] = '.';
            }
            return;
        }
        if (name[i - 1] == '/') {
            return;
        }
    }
}

bool JVMSupport::loadMethodIDsImpl(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass) {
  // CRITICAL: GetClassMethods must be called to preallocate jmethodIDs for AsyncGetCallTrace.
  // AGCT operates in signal handlers where lock acquisition is forbidden, so jmethodIDs must
  // exist before profiling encounters them. Without preallocation, AGCT cannot identify methods
  // in stack traces, breaking profiling functionality.
  //
  // JVM-internal allocation: This triggers JVM to allocate jmethodIDs internally, which persist
  // until class unload. High class churn causes significant memory growth, but this is inherent
  // to AGCT architecture and necessary for signal-safe profiling.
  //
  // See: https://mostlynerdless.de/blog/2023/07/17/jmethodids-in-profiling-a-tale-of-nightmares/
  jint method_count;
  jmethodID *methods;
  if (jvmti->GetClassMethods(klass, &method_count, &methods) == JVMTI_ERROR_NONE) {
    jvmti->Deallocate((unsigned char *)methods);
    return true;
  }
  return false;
}
