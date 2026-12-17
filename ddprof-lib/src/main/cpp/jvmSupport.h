/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _JVMSUPPORT_H
#define _JVMSUPPORT_H

#include "mutex.h"
#include "stackFrame.h"
#include "stackWalker.h"

// Stack recovery techniques used to workaround AsyncGetCallTrace flaws.
// Can be disabled with 'safemode' option.
enum StackRecovery {
  UNKNOWN_JAVA = (1 << 0),
  POP_STUB = (1 << 1),
  POP_METHOD = (1 << 2),
  LAST_JAVA_PC = (1 << 4),
  GC_TRACES = (1 << 5),
  PROBE_SP = 0x100,
};

class HotspotSupport;
class ResolvedMethod;

class JVMSupport {
    // The selected jmethodID mode. The values are what the jmethodid_mode
    // counter reports, so they must not change.
    enum JMethodIDLoadStats {
        No_loaded = 0,      // Has not yet executed any profiling command, no jmethodIDs are loaded
        Partial_loaded = 1, // Only classes that can be unloaded (fjmethodid=false, or a fallback of fjmethodid=lazy)
        Fully_loaded = 2,   // All jmethodIDs are loaded
        Lazy_loaded = 3     // None preloaded; only classes redefined meanwhile get them, from the redefinition hook
    };

    friend class HotspotSupport;
    friend class JVMSupportTestAccessor;

    static Mutex _initialization_lock;
    static volatile JMethodIDLoadStats jmethodID_load_state;
    // Whether a Java frame without a jmethodID is stored as not walkable
    // instead of as a raw Method*. Written by initExecution() with release
    // before any engine starts; read with acquire on the signal path.
    static volatile bool _force_jmethodID;

    // Runtime.maxMemory() in bytes; -1 until resolveMaxHeapBytes() succeeds.
    // Written with release, read with acquire.
    static volatile jlong _max_heap_bytes;

    // Resolve Runtime.getRuntime().maxMemory() through JNI and cache it. Does
    // nothing if the value is already cached or `jni` is null; on a JNI failure
    // the cache stays -1 so that a later call retries.
    static void resolveMaxHeapBytes(JNIEnv* jni);

    // Call JVM AsyncGetCallTrace implementation
    static inline void jvmAsyncGetCallTrace(ASGCT_CallTrace *frames, int max_depth, void* ucontext);

    static int asyncGetCallTrace(ASGCT_CallFrame *frames, int max_depth, void* ucontext);
    // J9 and Zing shared implementation, load jmethodIDs of the method unconditionally.
    static bool loadMethodIDsImpl(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass);

    static JMethodIDLoadStats getLoadState();
    static void setLoadState(JMethodIDLoadStats state);
    static bool forceJmethodID();
    static const char* loadStateName(JMethodIDLoadStats state);

    // The mode the fjmethodid option and the resolved stack walker `cstack`
    // select. Initializes lazy resolution when it selects Lazy_loaded.
    static JMethodIDLoadStats selectLoadState(const Arguments& args, CStack cstack, JNIEnv* jni);

    static bool isInitialized();
public:
    // Initialize JVM support - check JVM related resources are available.
    // Return false if any critical resource is not available, which should
    // result in disabling profiling.
    static bool initialize();

    // Selects the jmethodID mode for a profiler start and preloads the
    // jmethodIDs it needs. Publishes the mode in the jmethodid_mode counter.
    static void initExecution(Arguments& args, jvmtiEnv* jvmti, JNIEnv* jni);

    // Maximum heap size of the JVM, cached by initExecution(). Makes no JNI
    // calls. Returns -1 if it has not been resolved.
    static jlong maxHeapBytes();

    static int walkJavaStack(StackWalkRequest& request);

    // HotSpot-only capture for JVMTI callbacks on the sampled thread.
    // Returns usable frames without vframe allocations; 0 requests JVMTI capture
    // when unsupported, incomplete, or unsafe to retain.
    static int walkCurrentJavaStack(StackWalkRequest& request);
    static inline bool canUnwind(const StackFrame& frame, const void*& pc);
    static inline bool isJitCode(const void* pc);
    // Live heap usage of the JIT runtime-stubs code cache. HotSpot-only; 0 on
    // other VMs (J9/Zing), which have no such cache.
    static inline long long runtimeStubsMemoryUsage();

    static void loadAllMethodIDsIfNeeded(jvmtiEnv *jvmti, JNIEnv *jni);
    static bool loadMethodIDsIfNeeded(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass);

    // Called around every RedefineClasses/RetransformClasses for each class.
    // Lazy mode must know before the methods are swapped; afterwards the
    // class's jmethodIDs are (re)loaded as each mode requires. `succeeded` is
    // whether the redefinition went through. `klass` is the caller's argument
    // and has not been validated by JVMTI yet.
    static void beforeClassRedefinition(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass);
    static void afterClassRedefinition(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass, bool succeeded);
    // Called once around each whole RedefineClasses/RetransformClasses call,
    // outside the per-class hooks: pass what enterRedefinitionCall() returned
    // to exitRedefinitionCall().
    static bool enterRedefinitionCall();
    static void exitRedefinitionCall(bool token);

    // Around each dump: `classes` are the ones GetLoadedClasses() returned,
    // referenced by the caller until after endDump(). Raw frames of other
    // classes resolve as unknown. endDump() may be called more than once, and
    // without a beginDump().
    static void beginDump(JNIEnv *jni, const jclass *classes, int count);
    static void endDump();

    // Resolve a raw-pointer frame (method field and encoded bci) into names and
    // line number table (HotSpot only); false if it must be treated as unknown
    static inline bool resolve(const void* method, int bci, ResolvedMethod& result);

    // If a class is hidden class
    static inline bool isHidden(jint modifiers);

    // Authoritative hidden/anonymous class check via HotSpot VMStructs (JDK 11-23).
    // Requires a non-array InstanceKlass mirror; not async-signal-safe. Returns
    // false when the status cannot be decided; callers keep the name fallback.
    static bool tryIsHiddenClass(JNIEnv* jni, jclass cls, bool* out);

    // Name-based fallback for hidden/anonymous classes (".0x<hex>", normalized
    // LambdaForm$MH/BMH/DMH, dot-separated Class.getName() "/0x<hex>", plus
    // legacy pre-17 slash suffixes). Returns false for arrays.
    static bool isHiddenClassName(const char* name, size_t len);

    // Rewrites HotSpot's raw JDK 15+ hidden-class suffix ("+0x<hex>") in-place
    // to JVMTI's ".0x<hex>" spelling. No-op for arrays or non-matching names.
    static void normalizeHiddenClassName(char* name, size_t len);
};

#endif // _JVMSUPPORT_H
