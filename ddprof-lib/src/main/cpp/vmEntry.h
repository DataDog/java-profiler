/*
 * Copyright The async-profiler authors
 * Copyright 2021, 2026 Datadog, Inc
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _VMENTRY_H
#define _VMENTRY_H

#include <jvmti.h>
#include "arch.h"
#include "arguments.h"
#include "codeCache.h"

#include <atomic>

#ifdef __clang__
#define DLLEXPORT __attribute__((visibility("default")))
#else
#define DLLEXPORT __attribute__((visibility("default"), externally_visible))
#endif

// Denotes ASGCT_CallFrame where method_id has special meaning (not jmethodID)
enum ASGCT_CallFrameType {
  BCI_CPU = 0,                  // cpu time
  BCI_WALL = -10,               // wall time
  BCI_NATIVE_FRAME = -11,       // native function name (char*)
  BCI_ALLOC = -12,              // name of the allocated class
  BCI_ALLOC_OUTSIDE_TLAB = -13, // name of the class allocated outside TLAB
  BCI_LIVENESS = -14,           // name of the allocated class
  BCI_LOCK = -15,               // class name of the locked object
  BCI_PARK = -16,               // class name of the park() blocker
  BCI_THREAD_ID = -17,          // method_id designates a thread
  BCI_ERROR = -18,              // method_id is an error string
  BCI_NATIVE_FRAME_REMOTE = -19, // method_id points to RemoteFrameInfo for remote symbolication
  BCI_NATIVE_MALLOC = -20,       // native malloc/free sample (size stored in counter)
  // method_id holds a VMSymbol* (the receiver class's name Symbol),
  // NOT a jmethodID. The pointer is captured in the signal handler
  // (hotspotSupport.cpp:walkVM) and resolved at dump time via SafeAccess
  // in Lookup::resolveVTableReceiver. Same precedent as BCI_NATIVE_FRAME
  // (const char* in method_id) and BCI_NATIVE_FRAME_REMOTE (packed
  // 64-bit blob). Any reader iterating frames must check bci BEFORE
  // dereferencing method_id as a jmethodID.
  //
  // Limitation: CallTraceHashTable::calcHash mixes the raw bytes of the
  // frames array (including method_id) into the trace id. Two samples
  // of the same logical class whose Symbol* address differs (class
  // unload + reload within a chunk) produce distinct trace ids; this
  // is accepted because normalising at sample time would require an
  // in-signal-handler Symbol read, which the redesign explicitly
  // avoids. The dump-time MethodMap key is class_id-based (see
  // MethodMap::makeKey(u32)), so the synthetic <vtable_receiver>
  // MethodInfo collapses across distinct Symbol* addresses even though
  // the CallTrace itself does not.
  BCI_VTABLE_RECEIVER = -21,          // hidden status unknown (11-14 with unreadable misc, 24+, or unreadable hidden flags)
  BCI_NATIVE_SOCKET = -22,            // native socket I/O sample (bytes stored in counter)
  BCI_VTABLE_RECEIVER_ORDINARY = -23, // VMStructs confirmed non-hidden (incl. arrays); VMSymbol* in method_id
  BCI_VTABLE_RECEIVER_HIDDEN = -24,   // VMStructs confirmed hidden receiver (JDK 15-23)
};

// All three carry a VMSymbol* in method_id and differ only in what the signal
// handler could learn about the receiver's hidden status.
static inline bool isVTableReceiverBci(jint bci) {
  return bci == BCI_VTABLE_RECEIVER ||
         bci == BCI_VTABLE_RECEIVER_ORDINARY ||
         bci == BCI_VTABLE_RECEIVER_HIDDEN;
}

// See hotspot/src/share/vm/prims/forte.cpp
enum ASGCT_Failure {
  ticks_no_Java_frame = 0,
  ticks_no_class_load = -1,
  ticks_GC_active = -2,
  ticks_unknown_not_Java = -3,
  ticks_not_walkable_not_Java = -4,
  ticks_unknown_Java = -5,
  ticks_not_walkable_Java = -6,
  ticks_unknown_state = -7,
  ticks_thread_exit = -8,
  ticks_deopt = -9,
  ticks_safepoint = -10,
  ticks_skipped = -11,
  ASGCT_FAILURE_TYPES = 12
};

/**
 * Information for native frames requiring remote symbolication.
 * Used when bci == BCI_NATIVE_FRAME_REMOTE.
 */
typedef struct RemoteFrameInfo {
    const char* build_id;      // GNU build-id for library identification (null-terminated hex string)
    uintptr_t pc_offset;       // PC offset within the library/module
    short lib_index;           // Index into CodeCache library table for fast lookup

#ifdef __cplusplus
    // Constructor for C++ convenience
    RemoteFrameInfo(const char* bid, uintptr_t offset, short lib_idx)
        : build_id(bid), pc_offset(offset), lib_index(lib_idx) {}
#endif
} RemoteFrameInfo;

// A Java frame whose VM method metadata could not be resolved.
#define JMETHODID_NOT_WALKABLE reinterpret_cast<jmethodID>(~uintptr_t(0))

typedef struct _asgct_callframe {
    jint bci;
    LP64_ONLY(jint padding;)
    union {
        jmethodID method_id;
        unsigned long packed_remote_frame; // packed RemoteFrameInfo data
        const char* native_function_name;
        const void* method; // Hotspot only, direct pointer to JVM method
    };
} ASGCT_CallFrame;

typedef struct {
  JNIEnv *env;
  jint num_frames;
  ASGCT_CallFrame *frames;
} ASGCT_CallTrace;

typedef void (*AsyncGetCallTrace)(ASGCT_CallTrace *, jint, void *);

typedef struct {
  void *unused[38];
  jstring(JNICALL *ExecuteDiagnosticCommand)(JNIEnv *, jstring);
} VMManagement;

typedef VMManagement *(*JVM_GetManagement)(jint);

typedef struct {
  void *unused1[86];
  jvmtiError(JNICALL *RedefineClasses)(jvmtiEnv *, jint,
                                       const jvmtiClassDefinition *);
  void *unused2[64];
  jvmtiError(JNICALL *RetransformClasses)(jvmtiEnv *, jint, const jclass *);
} JVMTIFunctions;

typedef struct {
  int major;
  int update;
} JavaFullVersion;

class JavaVersionAccess {
 public:
   static JavaFullVersion get_java_version(char* prop_value);
   static int get_hotspot_version(char* prop_value);
};

// The profiler bridge is process-wide and initialized exactly once. Later Java
// API initialization may reuse it only with the same requested Object.wait
// ownership, independently of native monitor-event availability.
enum class ProfilerBridgeInitResult {
  SUCCESS,
  FAILURE,
  MONITOR_EVENTS_DELEGATION_CONFLICT,
};

// Bridge setup fixes this value; later singleton joiners must request the same value.
// JVMTI callbacks read cross-thread without acquiring the setup mutex.
template <typename T>
class NegotiatedSetting {
public:
  void set(T value) { _value.store(value, std::memory_order_release); }
  T value() const { return _value.load(std::memory_order_acquire); }
  // True if 'value' agrees with what the one-time setup path already set.
  bool matches(T value) const {
    return value == _value.load(std::memory_order_acquire);
  }

private:
  std::atomic<T> _value{T{}};
};

class VM {
  friend class VMTestAccessor;

private:
  static JavaVM *_vm;
  static jvmtiEnv *_jvmti;

  static int _java_version;
  static int _java_update_version;
  static int _hotspot_version;
  static bool _openj9;
  static bool _hotspot;
  static bool _zing;
  static bool _can_sample_objects;
  static bool _can_intercept_binding;
  static NegotiatedSetting<bool> _monitor_wait_events_delegated;
  static std::atomic<bool> _native_monitor_events_available;
  static std::atomic<bool> _profiler_bridge_initialized;
  static bool _is_adaptive_gc_boundary_flag_set;
  static CodeCache *_libjvm;

  // Signal handlers read _request_stack_trace through RELEASE/ACQUIRE publication.
  // The bridge probe publishes the plain initializer pointer before profiler starts;
  // bridge setup and serialized opted-in starts read it, including worker restarts.
  static jvmtiExtensionFunction _request_stack_trace;
  static jvmtiExtensionFunction _init_request_stack_trace;

  static jvmtiError(JNICALL *_orig_RedefineClasses)(
      jvmtiEnv *, jint, const jvmtiClassDefinition *);
  static jvmtiError(JNICALL *_orig_RetransformClasses)(jvmtiEnv *, jint,
                                                       const jclass *classes);

  static void ready(jvmtiEnv *jvmti, JNIEnv *jni);
  static void applyPatch(char *func, const char *patch, const char *end_patch);
  static void *getLibraryHandle(const char *name);

  static bool initShared(JavaVM *vm);
  static void configureMonitorEvents(bool delegateMonitorWaitEvents);
  static void probeJFRRequestStackTrace();

  static CodeCache* openJvmLibrary();

public:
  static inline CodeCache* libjvm() {
    CodeCache* lib = __atomic_load_n(&_libjvm, __ATOMIC_ACQUIRE);
    assert(lib != nullptr && "Out of order initialization sequence");
    return lib;
  }

  static AsyncGetCallTrace _asyncGetCallTrace;
  static JVM_GetManagement _getManagement;

  static bool initLibrary(JavaVM *vm);
  static ProfilerBridgeInitResult initProfilerBridge(
      JavaVM *vm, bool attach, bool delegateMonitorWaitEvents = false);

  static jvmtiEnv *jvmti() { return _jvmti; }

  static bool loaded() { return _jvmti != nullptr; }

  static JNIEnv *jni() {
    JNIEnv *jni;
    return _vm->GetEnv((void **)&jni, JNI_VERSION_1_6) == 0 ? jni : NULL;
  }

  static JNIEnv *attachThread(const char *name) {
    JNIEnv *jni;
    JavaVMAttachArgs args = {JNI_VERSION_1_6, (char *)name, NULL};
    return _vm->AttachCurrentThreadAsDaemon((void **)&jni, &args) == 0 ? jni
                                                                       : NULL;
  }

  static void detachThread() { _vm->DetachCurrentThread(); }

  static VMManagement *management() {
    return _getManagement != NULL ? _getManagement(0x20030000) : NULL;
  }

  static int java_version() { return _java_version; }

  static int hotspot_version() { return isHotspot() ? _hotspot_version : -1; }

  static int java_update_version() { return _java_update_version; }

  static bool isOpenJ9() { return _openj9; }
  static bool isHotspot() { return _hotspot; }

  static bool canSampleObjects() { return _can_sample_objects; }

  static bool monitorWaitEventsDelegated() {
    return _monitor_wait_events_delegated.value();
  }

  static bool nativeMonitorEventsAvailable() {
    return _native_monitor_events_available.load(std::memory_order_acquire);
  }
  static bool setNativeMonitorEventsEnabled(bool enabled);

  static bool isZing() { return _zing; }

  static bool isUseAdaptiveGCBoundarySet() {
    return _is_adaptive_gc_boundary_flag_set;
  }

  static Arguments& arguments();

  static bool canRequestStackTrace() {
    return __atomic_load_n(&_request_stack_trace, __ATOMIC_ACQUIRE) != nullptr;
  }

  // Must not be called from a signal handler — invokes JVMTI which is not async-signal-safe.
  static bool initializeRequestStackTrace();

  static jvmtiError requestStackTrace(void* ucontext, jlong user_data);

  static void JNICALL VMInit(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread);
  static void JNICALL VMDeath(jvmtiEnv *jvmti, JNIEnv *jni);

  static void JNICALL ClassLoad(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread,
                                jclass klass);

  static void JNICALL ClassPrepare(jvmtiEnv* jvmti, JNIEnv* jni, jthread thread,
                                   jclass klass);

  static jvmtiError JNICALL
  RedefineClassesHook(jvmtiEnv *jvmti, jint class_count,
                      const jvmtiClassDefinition *class_definitions);
  static jvmtiError JNICALL RetransformClassesHook(jvmtiEnv *jvmti,
                                                   jint class_count,
                                                   const jclass *classes);
};

#endif // _VMENTRY_H
