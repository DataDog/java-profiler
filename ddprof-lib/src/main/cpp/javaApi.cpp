/*
 * Copyright 2016 Andrei Pangin
 * Copyright 2026 Datadog, Inc
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <assert.h>

#include "activeRootTable.h"
#include "jniHelper.h"
#include "arch.h"
#include "context.h"
#include "context_api.h"
#include "cpaNames.h"
#include "guards.h"
#include "counters.h"
#include "common.h"
#include "engine.h"
#include "hotspot/vmStructs.inline.h"
#include "incbin.h"
#include "javaApi.h"
#include "jvmSupport.h"
#include "jvmThread.h"
#include "nativeMem.h"
#include "os.h"
#include "otel_process_ctx.h"
#include "profiler.h"
#include "signalSafety.h"
#include "taskBlockRecorder.h"
#include "threadLocalData.inline.h"
#include "tsc.h"
#include "vmEntry.h"
#include "wallClock.h"
#include <errno.h>
#include <fstream>
#include <sstream>
#include <string.h>

static void throwNew(JNIEnv *env, const char *exception_class,
                     const char *message) {
  jclass cls = env->FindClass(exception_class);
  if (cls != NULL) {
    env->ThrowNew(cls, message);
  }
}

class JniString {
private:
  JNIEnv *_env;
  const char *_c_string;
  jstring _java_string;
  int _length;

public:
  // A null java_string, or a failed copy, gives c_str() == nullptr and
  // length() == 0; the length is only queried after a successful copy.
  JniString(JNIEnv *env, jstring java_string) {
    _env = env;
    _java_string = java_string;
    _c_string = java_string != NULL ? _env->GetStringUTFChars(java_string, NULL) : nullptr;
    _length = _c_string != nullptr ? _env->GetStringUTFLength(java_string) : 0;
  }
  JniString(JniString &jniString) = delete;
  ~JniString() {
    if (_c_string != nullptr) {
      _env->ReleaseStringUTFChars(_java_string, _c_string);
    }
  }
  const char *c_str() const { return _c_string; }
  int length() const { return _length; }
};

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_init0(
    JNIEnv *env, jclass unused, jboolean delegateMonitorWaitEvents) {
  Error error = Profiler::instance()->init();
  if (error) {
    throwNew(env, "java/lang/IllegalStateException", error.message());
    return JNI_FALSE;
  }


  // JavaVM* has already been stored when the native library was loaded so we can pass nullptr here
  ProfilerBridgeInitResult result =
      VM::initProfilerBridge(nullptr, true, delegateMonitorWaitEvents);
  if (result == ProfilerBridgeInitResult::MONITOR_EVENTS_DELEGATION_CONFLICT) {
    // Keep this message identical to the one JavaProfiler.getInstance(String, String,
    // boolean) throws for the analogous Java-singleton conflict; there is no shared
    // constant across the JNI boundary, so both call sites must be updated together.
    throwNew(env, "java/lang/IllegalStateException",
             "Monitor-event ownership conflicts with the profiler's "
             "process-wide initialization");
    return JNI_FALSE;
  }
  if (result != ProfilerBridgeInitResult::SUCCESS) {
    throwNew(env, "java/lang/IllegalStateException",
             "Failed to initialize the profiler bridge");
    return JNI_FALSE;
  }
  // Attach ProfiledThread
  ProfiledThread::initCurrentThreadSignalSafe();
  return JNI_TRUE;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_stop0(JNIEnv *env, jobject unused) {
  // Attach ProfiledThread
  ProfiledThread::initCurrentThreadSignalSafe();
  Error error = Profiler::instance()->stop();

  if (error) {
    throwNew(env, "java/lang/IllegalStateException", error.message());
  }
}

extern "C" DLLEXPORT jint JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getTid0(JNIEnv *env, jclass unused) {
  // Attach ProfiledThread
  ProfiledThread* current =  ProfiledThread::initCurrentThreadSignalSafe();
  if (current != nullptr) {
    return current->tid();
  }

  return OS::threadId();
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_monitorWaitEventsDelegated0(
    JNIEnv *env, jclass unused) {
  return VM::monitorWaitEventsDelegated();
}

extern "C" DLLEXPORT jstring JNICALL
Java_com_datadoghq_profiler_JavaProfiler_execute0(JNIEnv *env, jobject unused,
                                                  jstring command) {
  Arguments args;
  JniString command_str(env, command);
  Error error = args.parse(command_str.c_str());

  Log::open(args);

  if (error) {
    throwNew(env, "java/lang/IllegalArgumentException", error.message());
    return NULL;
  }

  std::ostringstream out;

  // Attach ProfiledThread
  ProfiledThread::initCurrentThreadSignalSafe();

  error = Profiler::instance()->runInternal(args, out);
  if (!error) {
    if (out.tellp() >= 0x3fffffff) {
      throwNew(env, "java/lang/IllegalStateException",
               "Output exceeds string size limit");
      return NULL;
    }
    return env->NewStringUTF(out.str().c_str());
  }

  throwNew(env, "java/lang/IllegalStateException", error.message());
  return NULL;
}

extern "C" DLLEXPORT jstring JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getStatus0(JNIEnv* env,
                                                    jclass unused) {
  char msg[2048];
  // Attach ProfiledThread
  ProfiledThread::initCurrentThreadSignalSafe();

  Profiler::instance()->status((char*)msg, sizeof(msg) - 1);
  return env->NewStringUTF(msg);
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getSamples(JNIEnv *env,
                                                    jclass unused) {
  // Attach ProfiledThread
  ProfiledThread::initCurrentThreadSignalSafe();

  return (jlong)Profiler::instance()->total_samples();
}

// some duplication between add and remove, though we want to avoid having an extra branch in the hot path

// JavaCritical is faster JNI, but more restrictive - parameters and return value have to be
// primitives or arrays of primitive types.
// We direct corresponding JNI calls to JavaCritical to make sure the parameters/return value
// still compatible in the event of signature changes in the future.
extern "C" DLLEXPORT void JNICALL
JavaCritical_com_datadoghq_profiler_JavaProfiler_filterThreadAdd0() {
  // Initialize thread TLS if it has not yet done
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr) {
    return;
  }

  int tid = current->tid();
  if (unlikely(tid < 0)) {
    return;
  }
  ThreadFilter *thread_filter = Profiler::instance()->threadFilter();
  thread_filter->onContextWindowEnter(*current);
}

extern "C" DLLEXPORT void JNICALL
JavaCritical_com_datadoghq_profiler_JavaProfiler_filterThreadRemove0() {
  // Initialize thread TLS if it has not yet done
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr) {
    return;
  }
  int tid = current->tid();
  if (unlikely(tid < 0)) {
    return;
  }
  ThreadFilter *thread_filter = Profiler::instance()->threadFilter();
  thread_filter->onContextWindowExit(*current);
}


extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_filterThreadAdd0(JNIEnv *env,
                                                          jclass unused) {
  JavaCritical_com_datadoghq_profiler_JavaProfiler_filterThreadAdd0();
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_filterThreadRemove0(JNIEnv *env,
                                                             jclass unused) {
  JavaCritical_com_datadoghq_profiler_JavaProfiler_filterThreadRemove0();
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_recordTrace0(
    JNIEnv *env, jclass unused, jlong rootSpanId, jstring endpoint,
    jstring operation, jint sizeLimit) {
  Profiler *profiler = Profiler::instance();
  // Idle: nothing records the event, and interning would re-allocate the
  // dictionary stop() released. Answer as an empty dictionary would.
  const jboolean idle_answer = sizeLimit > 0 ? JNI_TRUE : JNI_FALSE;
  // A null endpoint would intern "": rejected in every state. The copy is JNI
  // work, outside the locked region (it can block for a safepoint), and is
  // skipped while idle.
  if (endpoint == NULL) {
    return JNI_FALSE;
  }
  // Read the session before the JNI copies below: a stop()/start() that
  // completes during them leaves this call belonging to the old recording,
  // and it is dropped under the lock rather than recorded into the new one.
  const u32 session = profiler->recordingSession();
  if (!profiler->internOpen()) {
    return idle_answer;
  }
  JniString endpoint_str(env, endpoint);
  if (endpoint_str.c_str() == nullptr) {
    return JNI_FALSE; // GetStringUTFChars failed; the exception is pending
  }
  JniString operation_str(env, operation);
  if (operation != NULL && operation_str.c_str() == nullptr) {
    return JNI_FALSE; // GetStringUTFChars failed; the exception is pending
  }
  ProfiledThread::initCurrentThreadSignalSafe();
  int tid = ProfiledThread::currentTid();

  // See Profiler::_intern_lock: re-checked under the lock.
  OptionalSharedLockGuard api(profiler->internLock(), SpinLock::NO_SPIN_BUDGET);
  if (!api.ownsLock() || !profiler->internOpen() ||
      profiler->recordingSession() != session) {
    return idle_answer;
  }
  u32 endpointLabel = profiler->stringLabelMap()->bounded_lookup(
      endpoint_str.c_str(), endpoint_str.length(), sizeLimit);
  // StringDictionary reserves 0 as "no entry"; valid IDs start at 1.
  bool acceptValue = endpointLabel != 0;
  if (acceptValue) {
    u32 operationLabel = 0;
    if (operation_str.c_str() != nullptr) {
      operationLabel = profiler->contextValueMap()->bounded_lookup(
          operation_str.c_str(), operation_str.length(), 1 << 16);
    }
    TraceRootEvent event(rootSpanId, endpointLabel, operationLabel);
    profiler->recordTraceRoot(tid, &event);
  }
  return acceptValue;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_dump0(JNIEnv *env, jclass unused,
                                               jstring path) {
  // Initialize thread TLS if it has not yet done
  ProfiledThread::initCurrentThreadSignalSafe();

  JniString path_str(env, path);
  Profiler::instance()->dump(path_str.c_str(), path_str.length());
}

extern "C" DLLEXPORT jobject JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getDebugCounters0(JNIEnv *env,
                                                           jclass unused) {
#ifdef COUNTERS
  return env->NewDirectByteBuffer((void *)Counters::getCounters(),
                                  (jlong)Counters::size());
#else
  return env->NewDirectByteBuffer(nullptr, 0);
#endif // COUNTERS
}

// Test seams: the profiler's live native memory per NativeMem category, read
// directly from the always-on gauges (independent of COUNTERS and of whether a
// recording is running), and the category names in the same order.
extern "C" DLLEXPORT jobjectArray JNICALL
Java_com_datadoghq_profiler_JavaProfiler_describeNativeMemCategories0(
    JNIEnv *env, jclass unused) {
  // Each failure returns with its exception pending, for the Java caller.
  jclass string_class = env->FindClass("java/lang/String");
  if (string_class == nullptr) {
    return nullptr;
  }
  jobjectArray array = env->NewObjectArray(NM_NUM_CATEGORIES, string_class, nullptr);
  if (array == nullptr) {
    return nullptr;
  }
  for (int c = 0; c < NM_NUM_CATEGORIES; c++) {
    jstring name = env->NewStringUTF(NativeMem::categoryName(static_cast<NativeMemCategory>(c)));
    if (name == nullptr) {
      return nullptr;
    }
    env->SetObjectArrayElement(array, c, name);
    env->DeleteLocalRef(name);
  }
  return array;
}

extern "C" DLLEXPORT jlongArray JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getNativeMemLive0(JNIEnv *env,
                                                           jclass unused) {
  jlong values[NM_NUM_CATEGORIES];
  for (int c = 0; c < NM_NUM_CATEGORIES; c++) {
    values[c] = static_cast<jlong>(NativeMem::live(static_cast<NativeMemCategory>(c)));
  }
  jlongArray array = env->NewLongArray(NM_NUM_CATEGORIES);
  if (array != nullptr) {
    env->SetLongArrayRegion(array, 0, NM_NUM_CATEGORIES, values);
  }
  return array;
}

extern "C" DLLEXPORT jobjectArray JNICALL
Java_com_datadoghq_profiler_JavaProfiler_describeDebugCounters0(
    JNIEnv *env, jclass unused) {
#ifdef COUNTERS
  // Initialize thread TLS if it has not yet done
  ProfiledThread::initCurrentThreadSignalSafe();

  std::vector<const char *> counter_names = Counters::describeCounters();
  jobjectArray array = (jobjectArray)env->NewObjectArray(
      counter_names.size(), env->FindClass("java/lang/String"),
      env->NewStringUTF(""));
  for (int i = 0; i < counter_names.size(); i++) {
    env->SetObjectArrayElement(array, i,
                               env->NewStringUTF(counter_names.at(i)));
  }
  return array;
#else
  return nullptr;
#endif // COUNTERS
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setForceWallStartFailureForTest0(
    JNIEnv *env, jclass unused, jboolean force) {
#ifdef DEBUG
  BaseWallClock::setForceStartFailureForTest(force);
#endif // DEBUG
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_isForceWallStartFailureArmedForTest0(
    JNIEnv *env, jclass unused) {
#ifdef DEBUG
  return BaseWallClock::isForceStartFailureForTest() ? JNI_TRUE : JNI_FALSE;
#else
  // The setForceWallStartFailureForTest0 hook above is a no-op outside DEBUG,
  // so the forced-failure toggle can never be armed here. Returning false lets
  // callers (e.g. UnfilteredWallPrecheckFallbackTest) self-skip via
  // Assumptions.assumeTrue rather than fail spuriously in release builds.
  return JNI_FALSE;
#endif // DEBUG
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_isThreadRegistryActiveForTest0(
    JNIEnv *env, jclass unused) {
#ifdef DEBUG
  return Profiler::instance()->threadFilter()->registryActive() ? JNI_TRUE : JNI_FALSE;
#else
  // Release: seam disabled. Callers gate on isForceWallStartFailureArmedForTest0().
  return JNI_FALSE;
#endif // DEBUG
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_recordUnownedWallTailAcrossDumpForTest0(
    JNIEnv *env, jclass unused, jthread thread, jstring snapshot,
    jboolean dump_after_primary, jboolean reset_before_tail) {
#ifdef DEBUG
  JniString path(env, snapshot);
  const char* failure = BaseWallClock::recordUnownedWallTailAcrossDumpForTest(
      thread, path.c_str(), path.length(), dump_after_primary == JNI_TRUE,
      reset_before_tail == JNI_TRUE);
  if (failure != nullptr) {
    throwNew(env, "java/lang/IllegalStateException", failure);
    return JNI_FALSE;
  }
  return JNI_TRUE;
#else
  return JNI_FALSE;
#endif
}

extern "C" DLLEXPORT jint JNICALL
Java_com_datadoghq_profiler_JavaProfilerTestSupport_exchangeUnownedWallTailAcrossDumpDropsForTest0(
    JNIEnv *env, jclass unused, jint step, jint drops) {
#ifdef DEBUG
  return BaseWallClock::exchangeUnownedWallTailAcrossDumpDropsForTest(
      static_cast<BaseWallClock::TailDropStep>(step), drops);
#else
  return 0;
#endif
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfilerTestSupport_withUnownedWallTailForTest0(
    JNIEnv *env, jclass unused, jthread thread, jobject transition) {
#ifdef DEBUG
  SignalBlocker blocker;
  const char* failure = BaseWallClock::seedUnownedWallTailForTest(thread, OSThreadState::CONDVAR_WAIT);
  if (failure != nullptr) {
    throwNew(env, "java/lang/IllegalStateException", failure);
    return JNI_FALSE;
  }
  jclass runnable = env->GetObjectClass(transition);
  if (runnable == nullptr) return JNI_FALSE;
  jmethodID run = env->GetMethodID(runnable, "run", "()V");
  env->DeleteLocalRef(runnable);
  if (run == nullptr) return JNI_FALSE;
  // Seeding released every stripe before Java can wait for a controller's dump.
  env->CallVoidMethod(transition, run);
  return env->ExceptionCheck() ? JNI_FALSE : JNI_TRUE;
#else
  return JNI_FALSE;
#endif
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfilerTestSupport_recordUnownedWallTailBeforeOwnedBlockForTest0(
    JNIEnv *env, jclass unused, jthread thread, jstring snapshot, jint producer) {
#ifdef DEBUG
  SignalBlocker blocker;
  if (BaseWallClock::seedUnownedWallTailForTest(thread) != nullptr) return JNI_FALSE;
  Profiler* profiler = Profiler::instance();
  JniString path(env, snapshot);
  if (profiler->dump(path.c_str(), path.length())) return JNI_FALSE;
  u64 token = 0;
  switch (producer) {
    case 0:
      token = Java_com_datadoghq_profiler_JavaProfiler_beginTaskBlock0(env, nullptr, thread);
      Java_com_datadoghq_profiler_JavaProfiler_endTaskBlock0(env, nullptr, thread, token, 0, 0);
      break;
    case 1:
      token = Java_com_datadoghq_profiler_JavaProfiler_blockEnter0(
          env, nullptr, JNI_FALSE, static_cast<jint>(OSThreadState::SLEEPING));
      Java_com_datadoghq_profiler_JavaProfiler_blockExit0(env, nullptr, JNI_FALSE, token, 0, 0);
      break;
    case 2:
      if (Java_com_datadoghq_profiler_JavaProfiler_parkEnter0(env, nullptr, thread, JNI_FALSE)) {
        token = profiler->blockTracker()->hasActiveBlockRun(
            ProfiledThread::current()->filterSlotId()) ? 1 : 0;
        Java_com_datadoghq_profiler_JavaProfiler_parkExit0(env, nullptr, thread, JNI_FALSE, 0, 0);
      }
      break;
    case 3:
      MonitorContendedEnter(VM::jvmti(), env, thread, nullptr);
      token = ProfiledThread::current()->monitorBlockToken();
      MonitorContendedEntered(VM::jvmti(), env, thread, nullptr);
      break;
    default:
      return JNI_FALSE;
  }
  return token != 0 ? JNI_TRUE : JNI_FALSE;
#else
  return JNI_FALSE;
#endif
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_recordSettingEvent0(
    JNIEnv *env, jclass unused, jstring name, jstring value, jstring unit) {
  // Initialize thread TLS if it has not yet done
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  int tid = current != nullptr ? current->tid() : OS::threadId();

  if (tid < 0) {
    return;
  }
  int length = 0;
  JniString name_str(env, name);
  length += name_str.length();
  JniString value_str(env, value);
  length += value_str.length();
  JniString unit_str(env, unit);
  length += unit_str.length();
  Profiler::instance()->writeDatadogProfilerSetting(
      tid, length, name_str.c_str(), value_str.c_str(), unit_str.c_str());
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_recordQueueEnd0(
    JNIEnv *env, jclass unused, jlong startTime, jlong endTime, jstring task,
    jstring scheduler, jthread origin, jstring queueType, jint queueLength) {
  Profiler *profiler = Profiler::instance();
  // Read before the JNI work below; compared under _intern_lock (see
  // recordTrace0) so a call straddling stop()/start() is dropped.
  const u32 session = profiler->recordingSession();
  // Nothing records the event while idle; interning the names would allocate
  // the class-name dictionary stop() released. Null names would intern "".
  if (!profiler->internOpen() || task == NULL || scheduler == NULL || queueType == NULL) {
    return;
  }

  // Initialize thread TLS if it has not yet done
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();

  int tid = current != nullptr ? current->tid() : OS::threadId();
  if (tid < 0) {
    return;
  }

  int origin_tid = JVMThread::nativeThreadId(env, origin);
  if (origin_tid < 0) {
    return;
  }
  // JNI work stays outside the locked region (it can block for a safepoint).
  // A failed copy leaves an exception pending, which forbids further JNI
  // calls: check each before the next. Names are non-null here.
  JniString task_str(env, task);
  if (task_str.c_str() == nullptr) {
    return;
  }
  JniString scheduler_str(env, scheduler);
  if (scheduler_str.c_str() == nullptr) {
    return;
  }
  JniString queue_type_str(env, queueType);
  if (queue_type_str.c_str() == nullptr) {
    return;
  }

  // See Profiler::_intern_lock: re-checked under the lock.
  OptionalSharedLockGuard api(profiler->internLock(), SpinLock::NO_SPIN_BUDGET);
  if (!api.ownsLock() || !profiler->internOpen() ||
      profiler->recordingSession() != session) {
    return;
  }
  int task_offset = profiler->lookupClass(task_str.c_str(), task_str.length());
  if (task_offset < 0) {
    return;
  }
  int scheduler_offset =
      profiler->lookupClass(scheduler_str.c_str(), scheduler_str.length());
  if (scheduler_offset < 0) {
    return;
  }
  int queue_type_offset =
      profiler->lookupClass(queue_type_str.c_str(), queue_type_str.length());
  if (queue_type_offset < 0) {
    return;
  }
  QueueTimeEvent event;
  event._start = startTime;
  event._end = endTime;
  event._task = task_offset;
  event._scheduler = scheduler_offset;
  event._origin = origin_tid;
  event._queueType = queue_type_offset;
  event._queueLength = queueLength;
  profiler->recordQueueTime(tid, &event);
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_parkEnter0(
    JNIEnv *env, jclass unused, jthread thread, jboolean isVirtual) {
  // Virtuality is resolved once on the Java side; re-deriving it here would cost a
  // GetVersion() plus an IsVirtualThread() JNI round-trip on every park.
  if (isVirtual != JNI_FALSE) {
    return JNI_FALSE;
  }
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr) {
    return JNI_FALSE;
  }
  Profiler *profiler = Profiler::instance();
  if (JVMSupport::isJvmInternalThread(current, env)) {
    Counters::increment(TASK_BLOCK_SKIPPED_JVM_INTERNAL_THREAD);
    return 0;
  }
  ThreadFilter *tf = profiler->threadFilter();
  Context context = ContextApi::snapshot();
  ThreadFilter::SlotID slot_id = tf->registryActive() && context.spanId == 0
      ? tf->ensureOwnerSlot(*current) : -1;
  // Use the owner's epoch rather than a second global epoch read: stop/start
  // may race admission, but only this thread refreshes its retained identity.
  current->refreshBlockState(slot_id >= 0
      ? tf->slotForId(slot_id)->recordingEpoch() : tf->recordingEpoch());
  if (!current->parkEnter(TSC::ticks(), context)) {
    return JNI_FALSE;
  }

  if (slot_id >= 0) {
    current->setParkBlockToken(
        enterOwnedBlockRun(current, slot_id, OSThreadState::CONDVAR_WAIT));
  }
  return JNI_TRUE;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_parkExit0(
    JNIEnv *env, jclass unused, jthread thread, jboolean isVirtual,
    jlong blocker, jlong unblockingSpanId) {
  if (isVirtual != JNI_FALSE) {
    return;
  }
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr) {
    return;
  }
  u64 start_ticks = 0;
  u64 park_block_token = 0;
  Context context{};
  if (!current->parkExit(start_ticks, context, park_block_token) ||
      park_block_token == 0) {
    return;
  }
  finishTaskBlockAtExit(current, Profiler::instance()->threadFilter(),
                        Profiler::instance()->blockTracker(), thread,
                        1, park_block_token, start_ticks, context,
                        static_cast<u64>(blocker),
                        static_cast<u64>(unblockingSpanId));
}

// A virtual thread's name, copied into this frame by GetStringRegion, which does not allocate.
// JFR strings are standard UTF-8, unlike GetStringUTFRegion's modified UTF-8, so the name is
// encoded here (at most 3 bytes per UTF-16 unit) and keeps its first 128 units.
class VirtualThreadName {
  static constexpr jsize CHARS = 128;
  jchar _units[CHARS];
  char _utf8[3 * CHARS];
  size_t _length = 0;

 public:
  // False when a pending exception forbids the JVMTI stack capture that follows.
  bool load(JNIEnv *env, jstring name) {
    if (name == nullptr) return true;
    jsize total = env->GetStringLength(name);
    jsize chars = total < CHARS ? total : CHARS;
    env->GetStringRegion(name, 0, chars, _units);
    if (env->ExceptionCheck()) return false;
    _length = utf16ToUtf8(_units, utf16TruncatedLength(_units, chars, total), _utf8);
    return true;
  }

  VirtualThreadIdentity identity(jlong javaThreadId) const {
    return VirtualThreadIdentity{static_cast<u64>(javaThreadId), _utf8, _length};
  }
};

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_virtualParkExit0(
    JNIEnv *env, jclass unused, jthread thread, jlong javaThreadId, jstring name,
    jlong elapsedNanos, jlong blocker, jlong unblockingSpanId) {
  // The caller verified that thread is the current, virtual thread.
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr || !Profiler::instance()->taskBlockEnabled()) {
    return JNI_FALSE;
  }
  VirtualThreadName thread_name;
  if (!thread_name.load(env, name)) return JNI_FALSE;
  VirtualThreadIdentity identity = thread_name.identity(javaThreadId);
  return recordVirtualParkExit(current->tid(), thread, identity,
                               elapsedNanos > 0 ? static_cast<u64>(elapsedNanos) : 0,
                               static_cast<u64>(blocker),
                               static_cast<u64>(unblockingSpanId))
             ? JNI_TRUE
             : JNI_FALSE;
}

// The wait states a tracer may report for a thread inside a trace context.
static bool decodeTracedBlockState(jint state, OSThreadState &decoded) {
  switch (static_cast<OSThreadState>(state)) {
  case OSThreadState::MONITOR_WAIT:
  case OSThreadState::CONDVAR_WAIT:
  case OSThreadState::OBJECT_WAIT:
  case OSThreadState::SLEEPING:
  case OSThreadState::IO_WAIT:
    decoded = static_cast<OSThreadState>(state);
    return true;
  default:
    decoded = OSThreadState::UNKNOWN;
    return false;
  }
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_recordTracedTaskBlock0(
    JNIEnv *env, jclass unused, jthread thread, jboolean isVirtual, jlong javaThreadId,
    jstring name, jint state, jlong elapsedNanos, jlong blocker, jlong unblockingSpanId,
    jint blockedTaskId, jint unblockingTaskId) {
  OSThreadState decoded;
  if (!decodeTracedBlockState(state, decoded)) return JNI_FALSE;
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr) return JNI_FALSE;
  VirtualThreadName thread_name;
  VirtualThreadIdentity identity{};
  if (isVirtual != JNI_FALSE) {
    if (!thread_name.load(env, name)) return JNI_FALSE;
    identity = thread_name.identity(javaThreadId);
  }
  return recordTracedTaskBlock(current->tid(), thread,
                               isVirtual != JNI_FALSE ? &identity : nullptr, decoded,
                               elapsedNanos > 0 ? static_cast<u64>(elapsedNanos) : 0,
                               static_cast<u64>(blocker), static_cast<u64>(unblockingSpanId),
                               static_cast<u32>(blockedTaskId),
                               static_cast<u32>(unblockingTaskId))
             ? JNI_TRUE
             : JNI_FALSE;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setCurrentTaskId0(JNIEnv *env, jclass unused,
                                                          jint taskId) {
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current != nullptr) {
    current->setCpaTaskId(static_cast<u32>(taskId));
  }
}

// current(), not initCurrentThreadSignalSafe(): a thread without a ProfiledThread is not
// counted, and its unmatched resume is a no-op, so neither call needs to create one.
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_suspendActiveRoot0(JNIEnv *env, jclass unused) {
  ProfiledThread *current = ProfiledThread::current();
  if (current != nullptr) {
    ActiveRootTable::suspend(current->activeRoot());
  }
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_resumeActiveRoot0(JNIEnv *env, jclass unused) {
  ProfiledThread *current = ProfiledThread::current();
  if (current != nullptr) {
    ActiveRootTable::resume(current->activeRoot());
  }
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_recordLogicalTask0(
    JNIEnv *env, jclass unused, jlong localRootSpanId, jlong spanId, jint taskId,
    jstring taskType, jstring poolId, jlong readyTicks, jlong startTicks, jlong endTicks,
    jbyte flags) {
  Profiler *profiler = Profiler::instance();
  // Same session/intern protocol as recordQueueEnd0. Java passes "" for absent names.
  const u32 session = profiler->recordingSession();
  if (!ActiveRootTable::enabled() || !profiler->internOpen() || taskType == NULL ||
      poolId == NULL) {
    return;
  }
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  int tid = current != nullptr ? current->tid() : OS::threadId();
  if (tid < 0) {
    return;
  }
  JniString type_str(env, taskType);
  if (type_str.c_str() == nullptr) {
    return;
  }
  JniString pool_str(env, poolId);
  if (pool_str.c_str() == nullptr) {
    return;
  }

  OptionalSharedLockGuard api(profiler->internLock(), SpinLock::NO_SPIN_BUDGET);
  if (!api.ownsLock() || !profiler->internOpen() ||
      profiler->recordingSession() != session) {
    return;
  }
  LogicalTaskEvent event;
  event._local_root_span_id = static_cast<u64>(localRootSpanId);
  event._span_id = static_cast<u64>(spanId);
  event._ready = static_cast<u64>(readyTicks);
  event._start = static_cast<u64>(startTicks);
  event._end = static_cast<u64>(endTicks);
  event._task_id = static_cast<u32>(taskId);
  event._flags = static_cast<u8>(flags);
  // Inserts run under the intern lock held by `api`.
  event._task_type = internCpaName(profiler->contextValueMap(), type_str.c_str(), type_str.length());
  event._pool_id = internCpaName(profiler->contextValueMap(), pool_str.c_str(), pool_str.length());
  profiler->recordLogicalTask(tid, &event);
}

static void recordEdgeAt(u64 time, jlong localRootSpanId, jint fromTaskId, jint toTaskId, jbyte kind,
                         bool by_completer) {
  // JavaProfiler.recordLogicalEdge has already rejected a kind outside 1..4.
  if (!ActiveRootTable::enabled()) {
    return;
  }
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  int tid = current != nullptr ? current->tid() : OS::threadId();
  if (tid < 0) {
    return;
  }
  LogicalEdgeEvent event;
  event._time = time;
  event._local_root_span_id = static_cast<u64>(localRootSpanId);
  event._from_task_id = static_cast<u32>(fromTaskId);
  event._to_task_id = static_cast<u32>(toTaskId);
  event._kind = static_cast<u8>(kind);
  // The caller completed the input, so its own tid names the completer; a virtual thread reports its carrier.
  event._completer_tid = by_completer ? static_cast<u32>(tid) : 0;
  Profiler::instance()->recordLogicalEdge(tid, &event);
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_recordLogicalEdge0(
    JNIEnv *env, jclass unused, jlong localRootSpanId, jint fromTaskId, jint toTaskId,
    jbyte kind) {
  // Stamped first, so thread initialization in recordEdgeAt does not delay the edge time.
  recordEdgeAt(TSC::ticks(), localRootSpanId, fromTaskId, toTaskId, kind, false);
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_recordLogicalEdgeByCompleter0(
    JNIEnv *env, jclass unused, jlong localRootSpanId, jint fromTaskId, jint toTaskId,
    jbyte kind) {
  recordEdgeAt(TSC::ticks(), localRootSpanId, fromTaskId, toTaskId, kind, true);
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_recordLogicalEdgeAt0(
    JNIEnv *env, jclass unused, jlong localRootSpanId, jint fromTaskId, jint toTaskId,
    jbyte kind, jlong ticks) {
  // Java passes ticks > 0 from the same clock as getCurrentTicks(); the edge keeps them verbatim.
  recordEdgeAt(static_cast<u64>(ticks), localRootSpanId, fromTaskId, toTaskId, kind, false);
}

static bool decodeJavaBlockState(jint state, OSThreadState &decoded) {
  if (state == static_cast<jint>(OSThreadState::SLEEPING)) {
    decoded = OSThreadState::SLEEPING;
    return true;
  }
  if (state == static_cast<jint>(OSThreadState::OBJECT_WAIT)) {
    decoded = OSThreadState::OBJECT_WAIT;
    return true;
  }
  decoded = OSThreadState::UNKNOWN;
  return false;
}

// beginTaskBlock0/endTaskBlock0 accept an explicit jthread for stack-walking and
// classification; verify it actually identifies the calling thread, since the two
// could otherwise diverge (e.g. a stale or mismatched jthread handle).
static bool isCurrentJniThread(JNIEnv* env, jthread thread) {
  if (thread == nullptr) return false;
  jthread current_thread = nullptr;
  if (VM::jvmti()->GetCurrentThread(&current_thread) != JVMTI_ERROR_NONE) {
    return false;
  }
  bool same = env->IsSameObject(thread, current_thread);
  env->DeleteLocalRef(current_thread);
  return same;
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_taskBlockSupportedForTest0(
    JNIEnv* env, jclass unused, jthread thread) {
  return Profiler::instance()->taskBlockSupportedForTest(env, thread) ? JNI_TRUE : JNI_FALSE;
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_wallRegistryTrackingSupportedForTest0(
    JNIEnv* env, jclass unused) {
  return Profiler::instance()->wallRegistryTrackingSupportedForTest() ? JNI_TRUE : JNI_FALSE;
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_platformThreadForTest0(
    JNIEnv* env, jclass unused, jthread thread) {
  return JVMSupport::isPlatformThread(env, thread) ? JNI_TRUE : JNI_FALSE;
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_blockEnter0(
    JNIEnv *env, jclass unused, jboolean isVirtual, jint state) {
  OSThreadState decoded;
  if (!decodeJavaBlockState(state, decoded) || isVirtual != JNI_FALSE) {
    return 0;
  }
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr) {
    return 0;
  }
  if (JVMSupport::isJvmInternalThread(current, env)) {
    Counters::increment(TASK_BLOCK_SKIPPED_JVM_INTERNAL_THREAD);
    return 0;
  }
  Context context = ContextApi::snapshot();
  if (context.spanId != 0) {
    Counters::increment(BLOCK_ENTER_SKIPPED_TRACE_CONTEXT);
    return 0;
  }
  Profiler *profiler = Profiler::instance();
  ThreadFilter *tf = profiler->threadFilter();
  bool task_block_armable = profiler->taskBlockEnabled();
  if (!task_block_armable && !tf->registryActive()) {
    return 0;
  }
  ThreadFilter::SlotID slot_id = tf->ensureOwnerSlot(*current);
  if (slot_id < 0) return 0;
  current->refreshBlockState(tf->slotForId(slot_id)->recordingEpoch());
  WallClockBlockTracker *tracker = profiler->blockTracker();
  u64 token = enterOwnedBlockRun(current, slot_id, decoded);
  if (token == 0) return 0;
  if (task_block_armable) {
    // enterOwnedBlockRun() acquired the slot's sole ownership above. Any older
    // TLS token is therefore abandoned (for example, addThread() cleared its
    // JAVA-owned run) and cannot still own a live interval.
    current->clearTaskBlock();
    if (!current->taskBlockEnter(token, TSC::ticks(), context)) {
      tracker->exitBlockedRun(slot_id, WallClockBlockTracker::tokenGeneration(token));
      return 0;
    }
  }
  return static_cast<jlong>(token);
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_blockExit0(
    JNIEnv *env, jclass unused, jboolean isVirtual, jlong token, jlong blocker,
    jlong unblockingSpanId) {
  u64 block_token = static_cast<u64>(token);
  if (block_token == 0 || isVirtual != JNI_FALSE) {
    return;
  }

  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr) {
    return;
  }
  ThreadFilter *tf = Profiler::instance()->threadFilter();
  ThreadFilter::SlotID slot_id = WallClockBlockTracker::tokenSlotId(block_token);
  u64 start_ticks = 0;
  Context context{};
  if (current->taskBlockExit(block_token, start_ticks, context)) {
    // thread=nullptr: GetStackTrace treats NULL as "the calling thread", which
    // is always correct here since blockExit0 only ever runs on the blocked
    // thread itself.
    finishTaskBlockAtExit(current, tf, Profiler::instance()->blockTracker(),
                          /*thread=*/nullptr, 1, block_token,
                          start_ticks, context, static_cast<u64>(blocker),
                          static_cast<u64>(unblockingSpanId));
    return;
  }

  if (tf->registryActive() && current->filterSlotId() == slot_id &&
      tf->activeSlotForId(slot_id, current->tid()) != nullptr) {
    WallClockBlockTracker *tracker = Profiler::instance()->blockTracker();
    tracker->exitBlockedRun(slot_id, WallClockBlockTracker::tokenGeneration(block_token));
  }
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_beginTaskBlock0(
    JNIEnv *env, jclass unused, jthread thread) {
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  Profiler *profiler = Profiler::instance();
  if (current == nullptr || !profiler->isRunning() ||
      !profiler->taskBlockEnabled()) {
    return 0;
  }
  if (JVMSupport::isJvmInternalThread(current, env)) {
    Counters::increment(TASK_BLOCK_SKIPPED_JVM_INTERNAL_THREAD);
    return 0;
  }
  ThreadFilter *tf = profiler->threadFilter();
  if (!tf->unfilteredWallTrackingActive()) return 0;
  if (!isCurrentJniThread(env, thread)) {
    Counters::increment(TASK_BLOCK_SKIPPED_THREAD_MISMATCH);
    return 0;
  }
  if (!JVMSupport::isPlatformThread(env, thread)) {
    return 0;
  }
  ThreadFilter::SlotID slot_id = tf->ensureOwnerSlot(*current);
  if (slot_id < 0) return 0;

  current->refreshBlockState(tf->slotForId(slot_id)->recordingEpoch());
  Context context = ContextApi::snapshot();
  if (context.spanId != 0) {
    // A traced nested begin must preserve the pending interval for its end.
    // An abandoned interval is indistinguishable here, so recovery also waits.
    Counters::increment(TASK_BLOCK_SKIPPED_TRACE_CONTEXT);
    return 0;
  }

  WallClockBlockTracker *tracker = profiler->blockTracker();
  // Supersede only after admission checks so a rejected traced nested begin
  // preserves its pending interval. Recovery validates the slot and generation.
  recoverAbandonedTaskBlock(current, tracker, slot_id);

#if defined(DEBUG) || defined(UNIT_TEST)
  TaskBlockDiagnosticRecord diagnostic{};
  TaskBlockDiagnosticRecord* diagnostic_ptr = &diagnostic;
#endif
  u64 token = enterOwnedBlockRun(
      current, slot_id, OSThreadState::SLEEPING, BlockRunOwner::TASK_BLOCK TASK_BLOCK_DIAGNOSTIC_ONLY(, diagnostic_ptr));
  if (token == 0) return 0;
  // A successfully acquired run excludes any previous registry owner, even
  // when its TLS payload survived a context-window transition.
  current->clearTaskBlock();
  if (!current->taskBlockEnter(token, TSC::ticks(), context)) {
    tracker->exitBlockedRun(slot_id,
                            WallClockBlockTracker::tokenGeneration(token));
    return 0;
  }
#ifdef DEBUG
  current->setTaskBlockDiagnosticOrigin(diagnostic);
#endif
  return static_cast<jlong>(token);
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_endTaskBlock0(
    JNIEnv *env, jclass unused, jthread thread, jlong token, jlong blocker,
    jlong unblockingSpanId) {
  u64 block_token = static_cast<u64>(token);
  ThreadFilter::SlotID slot_id = -1;
  u64 generation = 0;
  if (!WallClockBlockTracker::decodeBlockRunToken(block_token, slot_id,
                                                  generation)) {
    return JNI_FALSE;
  }
  if (!isCurrentJniThread(env, thread)) {
    Counters::increment(TASK_BLOCK_SKIPPED_THREAD_MISMATCH);
    return JNI_FALSE;
  }
  if (!JVMSupport::isPlatformThread(env, thread)) {
    return JNI_FALSE;
  }
  ProfiledThread *current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr) return JNI_FALSE;

  Profiler *profiler = Profiler::instance();
  bool recorded = recordTaskBlockAtExit(
      current, profiler->threadFilter(), profiler->blockTracker(), thread, 1,
      block_token, static_cast<u64>(blocker),
      static_cast<u64>(unblockingSpanId));
  return recorded ? JNI_TRUE : JNI_FALSE;
}

// Qualification probes use the live VM's JNI table without changing classifier semantics.
// Release builds keep inert stubs; RealVmThreadClassifierTest skips outside DEBUG.
extern "C" DLLEXPORT jint JNICALL
Java_com_datadoghq_profiler_wallclock_RealVmThreadClassifierTest_jniVersion0(
    JNIEnv *env, jclass unused) {
#ifdef DEBUG
  return env->GetVersion();
#else
  return 0;
#endif
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_wallclock_RealVmThreadClassifierTest_isPlatformThread0(
    JNIEnv *env, jclass unused, jthread thread) {
#ifdef DEBUG
  return JVMSupport::isPlatformThread(env, thread) ? JNI_TRUE : JNI_FALSE;
#else
  return JNI_FALSE;
#endif
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_endTaskBlockAtTicksForTest0(
    JNIEnv* env, jclass unused, jthread thread, jlong token, jlong start_ticks,
    jlong end_ticks, jlong blocker, jlong unblocking_span_id) {
#ifdef DEBUG
  if (!isCurrentJniThread(env, thread) ||
      !JVMSupport::isPlatformThread(env, thread)) return JNI_FALSE;
  ProfiledThread* current = ProfiledThread::initCurrentThreadSignalSafe();
  if (current == nullptr) return JNI_FALSE;
  u64 original_start = 0;
  Context context{};
  if (!current->taskBlockExit(static_cast<u64>(token), original_start, context)) {
    return JNI_FALSE;
  }
  Profiler* profiler = Profiler::instance();
  return finishTaskBlockAtExit(
      current, profiler->threadFilter(), profiler->blockTracker(), thread, 1,
      static_cast<u64>(token), static_cast<u64>(start_ticks), context,
      static_cast<u64>(blocker), static_cast<u64>(unblocking_span_id),
      static_cast<u64>(end_ticks)) ? JNI_TRUE : JNI_FALSE;
#else
  return JNI_FALSE;
#endif
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_currentTicks0(JNIEnv *env,
                                                       jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();

  return TSC::ticks();
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_tscFrequency0(JNIEnv *env,
                                                       jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  return TSC::frequency();
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_mallocArenaMax0(JNIEnv *env,
                                                         jclass unused,
                                                         jint maxArenas) {
  ProfiledThread::initCurrentThreadSignalSafe();
  OS::mallocArenaMax(maxArenas);
}

extern "C" DLLEXPORT jstring JNICALL
Java_com_datadoghq_profiler_JVMAccess_findStringJVMFlag0(JNIEnv *env,
                                                         jobject unused,
                                                         jstring flagName) {
  ProfiledThread::initCurrentThreadSignalSafe();

  JniString flag_str(env, flagName);
  VMFlag *f = VMFlag::find(flag_str.c_str(), {VMFlag::Type::String, VMFlag::Type::Stringlist});
  if (f) {
    char** value = static_cast<char**>(f->addr());
    if (value != NULL && *value != NULL) {
      return env->NewStringUTF(*value);
    }
  }
  return NULL;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JVMAccess_setStringJVMFlag0(JNIEnv *env,
                                                         jobject unused,
                                                         jstring flagName,
                                                         jstring flagValue) {
  ProfiledThread::initCurrentThreadSignalSafe();

  JniString flag_str(env, flagName);
  JniString value_str(env, flagValue);
  VMFlag *f = VMFlag::find(flag_str.c_str(), {VMFlag::Type::String, VMFlag::Type::Stringlist});
  if (f) {
    char** value = static_cast<char**>(f->addr());
    if (value != NULL) {
      *value = strdup(value_str.c_str());
    }
  }
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JVMAccess_findBooleanJVMFlag0(JNIEnv *env,
                                                         jobject unused,
                                                         jstring flagName) {
  ProfiledThread::initCurrentThreadSignalSafe();

  JniString flag_str(env, flagName);
  VMFlag *f = VMFlag::find(flag_str.c_str(), {VMFlag::Type::Bool});
  if (f) {
    char* value = static_cast<char*>(f->addr());
    if (value != NULL) {
      return ((*value) & 0xff) == 1;
    }
  }
  return false;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JVMAccess_setBooleanJVMFlag0(JNIEnv *env,
                                                         jobject unused,
                                                         jstring flagName,
                                                         jboolean flagValue) {
  ProfiledThread::initCurrentThreadSignalSafe();

  JniString flag_str(env, flagName);
  VMFlag *f = VMFlag::find(flag_str.c_str(), {VMFlag::Type::Bool});
  if (f) {
    char* value = static_cast<char*>(f->addr());
    if (value != NULL) {
      *value = flagValue ? 1 : 0;
    }
  }
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JVMAccess_findIntJVMFlag0(JNIEnv *env,
                                                         jobject unused,
                                                         jstring flagName) {
  ProfiledThread::initCurrentThreadSignalSafe();

  JniString flag_str(env, flagName);
  VMFlag *f = VMFlag::find(flag_str.c_str(), {VMFlag::Type::Int, VMFlag::Type::Uint, VMFlag::Type::Intx, VMFlag::Type::Uintx, VMFlag::Type::Uint64_t, VMFlag::Type::Size_t});
  if (f) {
    long* value = static_cast<long*>(f->addr());
    if (value != NULL) {
      return *value;
    }
  }
  return 0;
}

extern "C" DLLEXPORT jdouble JNICALL
Java_com_datadoghq_profiler_JVMAccess_findFloatJVMFlag0(JNIEnv *env,
                                                         jobject unused,
                                                         jstring flagName) {
  ProfiledThread::initCurrentThreadSignalSafe();

  JniString flag_str(env, flagName);
  VMFlag *f = VMFlag::find(flag_str.c_str(),{ VMFlag::Type::Double});
  if (f) {
    double* value = static_cast<double*>(f->addr());
    if (value != NULL) {
      return *value;
    }
  }
  return 0.0;
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JVMAccess_healthCheck0(JNIEnv *env,
                                                         jobject unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  return true;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_OTelContext_setProcessCtx0(JNIEnv *env,
                                                         jclass unused,
                                                         jstring env_data,
                                                         jstring hostname,
                                                         jstring runtime_id,
                                                         jstring service,
                                                         jstring version,
                                                         jstring tracer_version,
                                                         jobjectArray attribute_keys
                                                        ) {
  ProfiledThread::initCurrentThreadSignalSafe();

  JniString env_str(env, env_data);
  JniString hostname_str(env, hostname);
  JniString runtime_id_str(env, runtime_id);
  JniString service_str(env, service);
  JniString version_str(env, version);
  JniString tracer_version_str(env, tracer_version);

  const char *host_name_attrs[] = {"host.name", hostname_str.c_str(), NULL};

  // Build the thread context attribute_key_map published alongside the process
  // context: index 0 is the reserved datadog.local_root_span_id slot, followed by
  // the caller-provided keys (clipped to DD_TAGS_CAPACITY)
  int count = (attribute_keys != nullptr) ? env->GetArrayLength(attribute_keys) : 0;
  int n = count < (int)DD_TAGS_CAPACITY ? count : (int)DD_TAGS_CAPACITY;
  if (count > n) {
    Log::warn("setProcessContext: %d attribute keys requested but capacity is %d; extra keys will be ignored",
              count, (int)DD_TAGS_CAPACITY);
  }

  const char *key_ptrs[DD_TAGS_CAPACITY + 2]; // +1 reserved slot, +1 NULL terminator
  JniString *jni_keys[DD_TAGS_CAPACITY];
  int built = 0;
  key_ptrs[0] = "datadog.local_root_span_id";
  for (int i = 0; i < n; i++) {
    jstring jstr = (jstring)env->GetObjectArrayElement(attribute_keys, i);
    if (jstr == nullptr) {
      // A null key would corrupt the index mapping; abort the publish.
      for (int j = 0; j < built; j++) delete jni_keys[j];
      Log::warn("setProcessContext: null attribute key at index %d; skipping publish", i);
      return;
    }
    jni_keys[built] = new JniString(env, jstr);
    if (jni_keys[built]->c_str() == nullptr) {
      // GetStringUTFChars failed (e.g. OOM); a NULL key pointer would truncate
      // the published map mid-array, so abort the publish.
      delete jni_keys[built];
      for (int j = 0; j < built; j++) delete jni_keys[j];
      Log::warn("setProcessContext: failed to read attribute key at index %d; skipping publish", i);
      return;
    }
    key_ptrs[i + 1] = jni_keys[built]->c_str();
    built++;
  }
  key_ptrs[n + 1] = nullptr;

  otel_thread_ctx_config_data thread_ctx_config = {
    .schema_version = "tlsdesc_v1_dev",
    .attribute_key_map = key_ptrs,
  };

  otel_process_ctx_data data = {
    .deployment_environment_name = env_str.c_str(),
    .service_instance_id = runtime_id_str.c_str(),
    .service_name = service_str.c_str(),
    .service_version = version_str.c_str(),
    .telemetry_sdk_language = "java",
    .telemetry_sdk_version = tracer_version_str.c_str(),
    .telemetry_sdk_name = "dd-trace-java",
    .resource_attributes = host_name_attrs,
    .extra_attributes = NULL,
    .thread_ctx_config = &thread_ctx_config
  };

  otel_process_ctx_result result = otel_process_ctx_publish(&data);
  if (!result.success) {
    Log::warn("Failed to publish process context: %s", result.error_message);
  }

  for (int i = 0; i < built; i++) delete jni_keys[i];
}

extern "C" DLLEXPORT jobject JNICALL
Java_com_datadoghq_profiler_OTelContext_readProcessCtx0(JNIEnv *env, jclass unused) {
#ifndef OTEL_PROCESS_CTX_NO_READ
 ProfiledThread::initCurrentThreadSignalSafe();

  otel_process_ctx_read_result result = otel_process_ctx_read();

  if (!result.success) {
    // Return null if reading failed
    return nullptr;
  }

  // Convert C strings to Java strings
  jstring jDeploymentEnvironmentName = result.data.deployment_environment_name ?
    env->NewStringUTF(result.data.deployment_environment_name) : nullptr;
  jstring jServiceInstanceId = result.data.service_instance_id ?
    env->NewStringUTF(result.data.service_instance_id) : nullptr;
  jstring jServiceName = result.data.service_name ?
    env->NewStringUTF(result.data.service_name) : nullptr;
  jstring jServiceVersion = result.data.service_version ?
    env->NewStringUTF(result.data.service_version) : nullptr;
  jstring jTelemetrySdkLanguage = result.data.telemetry_sdk_language ?
    env->NewStringUTF(result.data.telemetry_sdk_language) : nullptr;
  jstring jTelemetrySdkVersion = result.data.telemetry_sdk_version ?
    env->NewStringUTF(result.data.telemetry_sdk_version) : nullptr;
  jstring jTelemetrySdkName = result.data.telemetry_sdk_name ?
    env->NewStringUTF(result.data.telemetry_sdk_name) : nullptr;

  // Extract host.name from resource_attributes
  jstring jHostName = nullptr;
  if (result.data.resource_attributes != NULL) {
    for (int i = 0; result.data.resource_attributes[i] != NULL; i += 2) {
      if (strcmp(result.data.resource_attributes[i], "host.name") == 0 && result.data.resource_attributes[i + 1] != NULL) {
        jHostName = env->NewStringUTF(result.data.resource_attributes[i + 1]);
        break;
      }
    }
  }

  // Extract attribute_key_map from thread_ctx_config (NULL if no config was published)
  jobjectArray jAttributeKeyMap = nullptr;
  if (result.data.thread_ctx_config != NULL && result.data.thread_ctx_config->attribute_key_map != NULL) {
    int n = 0;
    while (result.data.thread_ctx_config->attribute_key_map[n] != NULL) n++;
    jclass stringClass = env->FindClass("java/lang/String");
    if (stringClass != nullptr) {
      jAttributeKeyMap = env->NewObjectArray(n, stringClass, nullptr);
      for (int i = 0; i < n; i++) {
        jstring jKey = env->NewStringUTF(result.data.thread_ctx_config->attribute_key_map[i]);
        env->SetObjectArrayElement(jAttributeKeyMap, i, jKey);
        env->DeleteLocalRef(jKey);
      }
    }
  }

  otel_process_ctx_read_drop(&result);

  // Find the ProcessContext class
  jclass processContextClass = env->FindClass("com/datadoghq/profiler/OTelContext$ProcessContext");
  if (!processContextClass) {
    return nullptr;
  }

  // Find the constructor
  jmethodID constructor = env->GetMethodID(processContextClass, "<init>",
    "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;[Ljava/lang/String;)V");
  if (!constructor) {
    return nullptr;
  }

  // Create the ProcessContext object
  jobject processContext = env->NewObject(processContextClass, constructor,
    jDeploymentEnvironmentName, jHostName, jServiceInstanceId, jServiceName, jServiceVersion, jTelemetrySdkLanguage, jTelemetrySdkVersion, jTelemetrySdkName, jAttributeKeyMap);

  return processContext;
#else
  // If OTEL_PROCESS_CTX_NO_READ is defined, return null
  return nullptr;
#endif
}

// ---------------------------------------------------------------------------
// All-native context write API (OTEP #4947).
//
// Every write resolves the *current* carrier's OtelThreadContextRecord via
// ProfiledThread::current(). Because a JNI native frame pins a mounted virtual thread to its
// carrier for the duration of the call (the continuation cannot freeze across a native frame),
// the record resolved here is guaranteed live and cannot migrate mid-write — there is no cached
// per-thread buffer to dangle, and hence no virtual-thread use-after-free.
//
// Signal-safety / reader coherence: the sampler (ContextApi::get, wallClock.cpp) reads the same
// record on the same carrier, gated on record->valid. Each write follows a detach -> mutate ->
// attach protocol: store valid=0, release fence, mutate, release fence, store valid=1. On x86 the
// release fence is a compiler barrier; on aarch64 it is a real barrier pairing with the sampler's
// acquire load of valid in ContextApi::get.
// ---------------------------------------------------------------------------

static const int OTEL_LRS_ENTRY_SIZE = 18; // fixed attrs_data[0] entry: key(1)+len(1)+16 hex bytes

// Writes the full fixed LRS attrs_data entry: header (key_index=0, length=16) at attrs_data[0..2)
// plus the 16 hex value bytes at attrs_data[2..18). The combined write/clear entry points
// (setTraceContext0 / clearTraceContext0) establish this entry themselves on a record that only
// ever saw the ProfiledThread zero-init.
//
// Note: the single-attribute path (setContextValue0) does NOT write this entry; it assumes a
// preceding setTraceContext0 has already established it (the production order — app tags are set
// after span activation). On a never-activated record it simply appends the attribute at
// attrs_data[0] with no LRS entry, which is harmless: the sampler reads LRS from the sidecar
// (_otel_local_root_span_id), and with no active span the LRS is 0 anyway.
static inline void otelWriteLrsEntry(OtelThreadContextRecord* record, u64 v) {
  static const char HEXD[16] =
      {'0','1','2','3','4','5','6','7','8','9','a','b','c','d','e','f'};
  record->attrs_data[0] = 0;   // OTEP key_index reserved for LRS
  record->attrs_data[1] = 16;  // fixed LRS value length
  uint8_t* hex = record->attrs_data + 2;
  for (int i = 15; i >= 0; i--) {
    hex[i] = (uint8_t)HEXD[v & 0xF];
    v >>= 4;
  }
}

// Compacts out the attrs_data entry with the given OTEP key index; returns the new size.
// Record must be detached.
static int otelCompactAttr(OtelThreadContextRecord* record, int otepKeyIndex) {
  int currentSize = record->attrs_data_size;
  uint8_t* d = record->attrs_data;
  int readPos = 0, writePos = 0;
  bool found = false;
  while (readPos + 2 <= currentSize) {
    int k = d[readPos];
    int len = d[readPos + 1];
    if (readPos + 2 + len > currentSize) { currentSize = writePos; break; }
    if (k == otepKeyIndex) {
      found = true;
      readPos += 2 + len;
    } else {
      if (found && writePos < readPos) {
        memmove(d + writePos, d + readPos, 2 + len);
      }
      writePos += 2 + len;
      readPos += 2 + len;
    }
  }
  return found ? writePos : currentSize;
}

// Replaces/inserts an attribute value in attrs_data (record must be detached). Returns false on
// attrs_data overflow (nothing appended).
static bool otelReplaceAttr(OtelThreadContextRecord* record, int otepKeyIndex,
                            const uint8_t* utf8, int valueLen) {
  int currentSize = otelCompactAttr(record, otepKeyIndex);
  int entrySize = 2 + valueLen;
  if (currentSize + entrySize <= OTEL_MAX_ATTRS_DATA_SIZE) {
    uint8_t* base = record->attrs_data + currentSize;
    base[0] = (uint8_t)otepKeyIndex;
    base[1] = (uint8_t)valueLen;
    memcpy(base + 2, utf8, valueLen);
    record->attrs_data_size = (uint16_t)(currentSize + entrySize);
    return true;
  }
  record->attrs_data_size = (uint16_t)currentSize;
  return false;
}

// Copies at most 255 bytes from a Java byte[] into buf; returns the length copied (0 if arr null).
// Callers (ContextValueCache.resolve) reject values whose UTF-8 exceeds 255 bytes before they
// reach here, so an oversized array is a caller-contract violation, not an expected input. The
// assert documents/enforces that in debug builds; the clamp is release-build defense that also
// bounds the copy to the 256-byte caller stack buffer. Clamping mid-sequence could split a
// multi-byte UTF-8 char, but is unreachable given the caller guard.
static inline int otelReadUtf8(JNIEnv* env, jbyteArray arr, uint8_t* buf) {
  if (arr == nullptr) {
    return 0;
  }
  jint len = env->GetArrayLength(arr);
  assert(len <= 255);
  if (len > 255) {
    len = 255;
  }
  env->GetByteArrayRegion(arr, 0, len, (jbyte*)buf);
  return (int)len;
}

// Writes one pre-resolved attribute slot (sidecar encoding + attrs_data value). Record detached.
static inline void otelWriteSlot(OtelThreadContextRecord* record, u32* enc,
                                 int slot, u32 encoding, const uint8_t* utf8, int len) {
  enc[slot] = encoding;
  if (!otelReplaceAttr(record, slot + 1, utf8, len)) {
    enc[slot] = 0;
  }
}

// Combined per-activation write: scalar trace/span/LRS context plus up to two pre-resolved
// (slot, encoding, utf8) attributes, in one detach/attach window. A negative slot skips that
// attribute (so callers with 0 or 1 activation attribute pass slot < 0). Assumes an active span
// (non-zero); clearing is clearTraceContext0. Encodings are resolved by the Java value cache.
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setTraceContext0(JNIEnv* env, jclass unused,
    jlong localRootSpanId, jlong spanId, jlong traceIdHigh, jlong traceIdLow,
    jint slot0, jint enc0, jbyteArray utf0, jint slot1, jint enc1, jbyteArray utf1) {
  ProfiledThread *thrd = ProfiledThread::initCurrentThreadSignalSafe();
  if (thrd == nullptr) {
    return;
  }

  // Contract: this is the activation path and requires a non-zero span; clearing is
  // clearTraceContext0. The public setTraceContext wrapper enforces this by throwing
  // IllegalArgumentException, so a zero span reaching here is a direct-JNI/contract violation.
  assert(spanId != 0 && "setTraceContext0 requires a non-zero span; use clearTraceContext0 to clear");
  // Publish the OTEP TLS pointer and mark the thread initialized on first native write. Without
  // this a thread that never explicitly initializes context writes a record that ContextApi::get
  // / the wallclock sampler ignore (both gate on isContextInitialized) and that external OTEP
  // readers can't discover.
  if (!thrd->isContextInitialized()) {
    ContextApi::initializeContextTLS(thrd);
  }
  OtelThreadContextRecord* record = thrd->getOtelContextRecord();
  u32* enc = thrd->getOtelTagEncodingsPtr();
  u64* lrs = reinterpret_cast<u64*>(enc + DD_TAGS_CAPACITY);

  // Marshal attribute bytes before detaching, to keep the detached window minimal.
  uint8_t b0[256], b1[256];
  int len0 = 0, len1 = 0;
  bool has0 = slot0 >= 0 && slot0 < (jint)DD_TAGS_CAPACITY;
  bool has1 = slot1 >= 0 && slot1 < (jint)DD_TAGS_CAPACITY;
  if (has0) { len0 = otelReadUtf8(env, utf0, b0); }
  if (has1) { len1 = otelReadUtf8(env, utf1, b1); }

  // detach
  __atomic_store_n(&record->valid, (uint8_t)0, __ATOMIC_RELAXED);
  __atomic_thread_fence(__ATOMIC_RELEASE);

  // Inside the detached window so a sample never pairs the new root's count with the old
  // context. The tracked root always equals the sidecar LRS (*lrs) written below.
  ActiveRootTable::transition(thrd->activeRoot(), static_cast<u64>(localRootSpanId));

  // scalar context: trace_id / span_id are big-endian byte arrays (little-endian hosts only).
  uint64_t beHi = __builtin_bswap64((uint64_t)traceIdHigh);
  uint64_t beLo = __builtin_bswap64((uint64_t)traceIdLow);
  uint64_t beSpan = __builtin_bswap64((uint64_t)spanId);
  memcpy(record->trace_id, &beHi, 8);
  memcpy(record->trace_id + 8, &beLo, 8);
  memcpy(record->span_id, &beSpan, 8);
  memset(enc, 0, DD_TAGS_CAPACITY * sizeof(u32));       // reset per-span custom slots
  record->attrs_data_size = (uint16_t)OTEL_LRS_ENTRY_SIZE;
  *lrs = (u64)localRootSpanId;
  otelWriteLrsEntry(record, (u64)localRootSpanId);

  // activation attributes
  if (has0) { otelWriteSlot(record, enc, slot0, (u32)enc0, b0, len0); }
  if (has1) { otelWriteSlot(record, enc, slot1, (u32)enc1, b1, len1); }

  // attach
  __atomic_thread_fence(__ATOMIC_RELEASE);
  __atomic_store_n(&record->valid, (uint8_t)1, __ATOMIC_RELAXED);
}

// Combined per-deactivation clear: zeros scalar context + custom slots and leaves the record
// detached (valid=0).
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_clearTraceContext0(JNIEnv* env, jclass unused) {
  ProfiledThread* thrd = ProfiledThread::initCurrentThreadSignalSafe();
  if (thrd == nullptr) {
    return;
  }

  OtelThreadContextRecord* record = thrd->getOtelContextRecord();
  u32* enc = thrd->getOtelTagEncodingsPtr();
  u64* lrs = reinterpret_cast<u64*>(enc + DD_TAGS_CAPACITY);

  __atomic_store_n(&record->valid, (uint8_t)0, __ATOMIC_RELAXED);
  __atomic_thread_fence(__ATOMIC_RELEASE);

  thrd->clearCpaState();

  memset(record->trace_id, 0, sizeof(record->trace_id));
  memset(record->span_id, 0, sizeof(record->span_id));
  memset(enc, 0, DD_TAGS_CAPACITY * sizeof(u32));
  *lrs = 0;
  record->attrs_data_size = (uint16_t)OTEL_LRS_ENTRY_SIZE;
  otelWriteLrsEntry(record, 0);
  // clear path leaves valid=0 (no attach) — a cleared context is not "active".
}

// Single pre-resolved attribute write (sidecar encoding + attrs_data value) in one detach/attach
// window. Returns false on attrs_data overflow. Encoding resolved by the Java value cache.
extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setContextValue0(JNIEnv* env, jclass unused,
    jint slot, jint encoding, jbyteArray utf8) {
  ProfiledThread *thrd = ProfiledThread::initCurrentThreadSignalSafe();

  if (thrd == nullptr || slot < 0 || slot >= (jint)DD_TAGS_CAPACITY) {
    return JNI_FALSE;
  }
  // See setTraceContext0: publish the OTEP TLS pointer on first native write so the sampler and
  // external readers observe context written purely through the all-native API.
  if (!thrd->isContextInitialized()) {
    ContextApi::initializeContextTLS(thrd);
  }
  OtelThreadContextRecord* record = thrd->getOtelContextRecord();
  u32* enc = thrd->getOtelTagEncodingsPtr();

  uint8_t buf[256];
  int len = otelReadUtf8(env, utf8, buf);

  // Publish the record (valid=1) after the write: setting a value means "make it visible", so an
  // attribute is observable to the sampler even with no active span (zero trace/span). This is the
  // app-context-independent-of-span model dd-trace-java relies on — app-owned attributes (e.g.
  // http.route) and the reapply-after-deactivation path stay visible between spans.
  // (clearContextValue0, by contrast, preserves the prior valid: removing a value must not
  // resurrect a deactivated record.)
  __atomic_store_n(&record->valid, (uint8_t)0, __ATOMIC_RELAXED);
  __atomic_thread_fence(__ATOMIC_RELEASE);

  enc[slot] = (u32)encoding;
  jboolean ok = JNI_TRUE;
  if (!otelReplaceAttr(record, slot + 1, buf, len)) {
    enc[slot] = 0;
    ok = JNI_FALSE;
  }

  __atomic_thread_fence(__ATOMIC_RELEASE);
  __atomic_store_n(&record->valid, (uint8_t)1, __ATOMIC_RELAXED);
  return ok;
}

// Clears a single attribute slot (zeros the sidecar encoding, compacts it out of attrs_data).
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_clearContextValue0(JNIEnv* env, jclass unused, jint slot) {
  ProfiledThread *thrd = ProfiledThread::initCurrentThreadSignalSafe();

  if (thrd == nullptr || slot < 0 || slot >= (jint)DD_TAGS_CAPACITY) {
    return;
  }

  OtelThreadContextRecord* record = thrd->getOtelContextRecord();
  u32* enc = thrd->getOtelTagEncodingsPtr();

  // Preserve the prior valid state rather than unconditionally re-attaching with valid=1: clearing a
  // single attribute must not resurrect a record that a preceding clearTraceContext0() intentionally
  // left detached (valid=0). Only the owning carrier writes this record, so the read is race-free.
  uint8_t wasValid = __atomic_load_n(&record->valid, __ATOMIC_ACQUIRE);

  __atomic_store_n(&record->valid, (uint8_t)0, __ATOMIC_RELAXED);
  __atomic_thread_fence(__ATOMIC_RELEASE);

  enc[slot] = 0;
  record->attrs_data_size = (uint16_t)otelCompactAttr(record, slot + 1);

  __atomic_thread_fence(__ATOMIC_RELEASE);
  __atomic_store_n(&record->valid, wasValid, __ATOMIC_RELAXED);
}

// Copies the current thread's custom-attribute sidecar tag encodings (enc[]) into out, reading the
// record directly via ProfiledThread::current() without mutating it. Introspection / test use.
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_copyContextTags0(JNIEnv* env, jclass unused, jintArray out) {
  if (out == nullptr) {
    return;
  }

  jint len = env->GetArrayLength(out);
  int n = len < (jint)DD_TAGS_CAPACITY ? (int)len : (int)DD_TAGS_CAPACITY;
  jint tmp[DD_TAGS_CAPACITY];
  for (int i = 0; i < n; i++) {
    tmp[i] = 0;
  }
  ProfiledThread* thrd = ProfiledThread::initCurrentThreadSignalSafe();
  if (thrd != nullptr) {
    u32* enc = thrd->getOtelTagEncodingsPtr();
    for (int i = 0; i < n; i++) {
      tmp[i] = (jint)enc[i];
    }
  }
  if (n > 0) {
    env->SetIntArrayRegion(out, 0, n, tmp);
  }
}

extern "C" DLLEXPORT jint JNICALL
Java_com_datadoghq_profiler_ContextValueCache_registerConstant0(JNIEnv* env, jclass unused, jstring value) {
  ProfiledThread::initCurrentThreadSignalSafe();

  JniString value_str(env, value);
  u32 encoding = Profiler::instance()->contextValueMap()->bounded_lookup(
      value_str.c_str(), value_str.length(), 1 << 16);
  return encoding == 0 ? -1 : (jint)encoding;
}

// Exposes the native custom-attribute slot capacity so Java can assert its mirrored
// MAX_CONTEXT_SLOTS constant has not drifted from DD_TAGS_CAPACITY (see MaxContextSlotsTest).
extern "C" DLLEXPORT jint JNICALL
Java_com_datadoghq_profiler_JavaProfiler_maxContextSlots0(JNIEnv* env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  return (jint)DD_TAGS_CAPACITY;
}

// Atomically reads and clears the "context-value dictionary was reset" flag set by a fresh start
// (Profiler::start -> _context_value_map.clearAll). JavaProfiler.execute calls this right after the
// command runs and drops its ContextValueCache when it returns true, so stale encodings from the
// previous session are not reused. Uses the native (already-parsed) ACTION_START signal — no command
// re-parsing in Java.
extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_consumeContextDictionaryReset0(JNIEnv* env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  return Profiler::instance()->consumeContextValueDictReset() ? JNI_TRUE : JNI_FALSE;
}

// ---- test and debug utilities
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_testlog(JNIEnv* env, jclass unused, jstring msg) {
  ProfiledThread::initCurrentThreadSignalSafe();
  JniString msg_str(env, msg);

  TEST_LOG("%s", msg_str.c_str());
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_dumpContext(JNIEnv* env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  u64 spanId = 0, rootSpanId = 0;
  ContextApi::get(spanId, rootSpanId);
  TEST_LOG("===> Context: tid:%lu, spanId=%lu, rootSpanId=%lu", OS::threadId(), spanId, rootSpanId);
}

// Read-only test observations: no registry allocation, state seeding or admission changes.
// The tid and pending-weight reads are compiled in release too, so release tests can gate
// on the target worker's own slot instead of process-wide counters.
extern "C" DLLEXPORT jint JNICALL
Java_com_datadoghq_profiler_wallclock_WallClockBlockTrackerTestSupport_currentTid0(
    JNIEnv* env, jclass unused) {
  ProfiledThread* current = ProfiledThread::initCurrentThreadSignalSafe();
  return current != nullptr ? current->tid() : -1;
}

static WallClockBlockTracker::PendingUnownedWeight pendingUnownedWeightForTest(jint tid) {
  if (ProfiledThread::initCurrentThreadSignalSafe() == nullptr) return {};
  Profiler* profiler = Profiler::instance();
  return profiler->blockTracker()->pendingUnownedWeightForTest(*profiler->threadFilter(), tid);
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_wallclock_WallClockBlockTrackerTestSupport_pendingUnownedWeight0(
    JNIEnv* env, jclass unused, jint tid) {
  return static_cast<jlong>(pendingUnownedWeightForTest(tid).total);
}

// A deferred wire event contains one epoch segment, not the aggregate pending weight.
extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_wallclock_WallClockBlockTrackerTestSupport_maxPendingUnownedSegmentWeight0(
    JNIEnv* env, jclass unused, jint tid) {
  return static_cast<jlong>(pendingUnownedWeightForTest(tid).max_segment);
}

#ifdef DEBUG
static WallClockBlockTracker::BlockState* existingWallBlockStateForTest(jint tid) {
  if (ProfiledThread::initCurrentThreadSignalSafe() == nullptr) return nullptr;
  Profiler* profiler = Profiler::instance();
  ThreadFilter* registry = profiler->threadFilter();
  ThreadEntry entry{};
  entry.tid = tid;
  if (!registry->lookupThreadEntry(entry, registry->recordingEpoch())) return nullptr;
  return profiler->blockTracker()->slotForId(entry.slot_id);
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_wallclock_WallClockBlockTrackerTestSupport_hasRegistryEntry0(
    JNIEnv* env, jclass unused, jint tid) {
  if (ProfiledThread::initCurrentThreadSignalSafe() == nullptr) return JNI_FALSE;
  ThreadFilter* registry = Profiler::instance()->threadFilter();
  ThreadEntry entry{};
  entry.tid = tid;
  return registry->lookupThreadEntry(entry, registry->recordingEpoch()) ? JNI_TRUE : JNI_FALSE;
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_wallclock_WallClockBlockTrackerTestSupport_hasActiveOwnedBlock0(
    JNIEnv* env, jclass unused, jint tid) {
  WallClockBlockTracker::BlockState* state = existingWallBlockStateForTest(tid);
  return state != nullptr && state->activeBlockOwner() != BlockRunOwner::NONE
      ? JNI_TRUE : JNI_FALSE;
}
extern "C" DLLEXPORT jlongArray JNICALL
Java_com_datadoghq_profiler_wallclock_WallClockBlockTrackerTestSupport_nativeOwnerSnapshot0(
    JNIEnv* env, jclass unused, jint tid) {
  if (ProfiledThread::initCurrentThreadSignalSafe() == nullptr) return nullptr;
  ThreadFilter* registry = Profiler::instance()->threadFilter();
  ThreadFilter::SlotID slot_id = -1;
  // A blocked survivor retains its identity with the preceding recording epoch.
  ThreadFilter::Slot* slot = registry->lookupByTid(tid, &slot_id);
  if (slot == nullptr) return nullptr;
  WallClockBlockTracker::BlockState* state = Profiler::instance()->blockTracker()->slotForId(slot_id);
  // Reset-start clears active ownership, but retains identity and token generations.
  if (state == nullptr) return nullptr;
  jlong values[] = {slot_id, static_cast<jlong>(slot->lifecycleGeneration()),
                    static_cast<jlong>(slot->recordingEpoch()),
                    static_cast<jlong>(state->blockGeneration()),
                    static_cast<jlong>(registry->recordingEpoch())};
  jlongArray result = env->NewLongArray(5);
  if (result != nullptr) env->SetLongArrayRegion(result, 0, 5, values);
  return result;
}
#endif // DEBUG

// LivenessTracker/ReferenceChainTracker test seams. They mutate real tracker
// state, so they are only implemented in DEBUG builds; release builds get the
// no-op stubs below.
#ifdef DEBUG
#include "livenessTracker.h"
#include "objectSampler.h"
#include "referenceChains.h"
#include <vector>

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setGcGenerationsEnabled0(
    JNIEnv *env, jclass unused, jboolean enabled) {
  ProfiledThread::initCurrentThreadSignalSafe();
  LivenessTracker::instance()->setGcGenerationsForTest(enabled);
  return JNI_TRUE;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_seedKlassPopulationSample0(
    JNIEnv *env, jclass unused, jint klassId, jint count, jlong epoch) {
  ProfiledThread::initCurrentThreadSignalSafe();
  jweak evicted[KlassPopulationEntry::MAX_REPRESENTATIVES_PER_KLASS];
  int evicted_count = 0;
  LivenessTracker::instance()->seedKlassPopulationSampleForTest(
      (u32)klassId, (u32)count, (u64)epoch, evicted,
      &evicted_count, KlassPopulationEntry::MAX_REPRESENTATIVES_PER_KLASS);
  for (int i = 0; i < evicted_count; i++) {
    if (evicted[i] != nullptr) {
      env->DeleteWeakGlobalRef(evicted[i]);
    }
  }
}

// See tidTrendRecordForTest() (livenessTracker.h) for the tid requirements.
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_seedTidTrendSample0(
    JNIEnv *env, jclass unused, jint klassId, jint tid, jint count,
    jlong epoch) {
  ProfiledThread::initCurrentThreadSignalSafe();
  jweak evicted[KlassPopulationEntry::MAX_REPRESENTATIVES_PER_KLASS];
  int evicted_count = 0;
  LivenessTracker::instance()->tidTrendRecordForTest(
      (u32)klassId, (jint)tid, (u32)count, (u64)epoch, evicted,
      &evicted_count, KlassPopulationEntry::MAX_REPRESENTATIVES_PER_KLASS);
  for (int i = 0; i < evicted_count; i++) {
    if (evicted[i] != nullptr) {
      env->DeleteWeakGlobalRef(evicted[i]);
    }
  }
}

// Makes `representative` klassId's leak-candidate representative, so a seeded
// population sample and a tagged root can drive pollWatchedTargets() without
// the real sampler or walk. The tracker owns the weak global ref created here.
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setKlassPopulationRepresentativeForTest0(
    JNIEnv *env, jclass unused, jint klassId, jobject representative) {
  ProfiledThread::initCurrentThreadSignalSafe();
  jweak rep = env->NewWeakGlobalRef(representative);
  LivenessTracker::instance()->klassPopulationSetRepresentativeForTest(
      env, (u32)klassId, rep);
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_resetKlassPopulationForTest0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  LivenessTracker::instance()->klassPopulationResetForTest();
  // Re-baseline the class-map generation: selectLeakCandidates() returns
  // nothing while classMap()->generation() differs from the tracker's
  // baseline, and that baseline is only re-synced by cleanup_table()'s
  // GC-driven sweep - but this JVM has typically already run several
  // recordings (each Profiler::start() clearAll() bumps the generation)
  // before this test's seeding, and no GC may land between start() and
  // the seeded selectLeakCandidates() call. After the wipe above there is
  // no stale-namespace population data left to protect, so adopting the
  // current generation is safe.
  LivenessTracker::instance()->classMapGenerationSetForTest(
      Profiler::instance()->classMap()->generation());
}

extern "C" DLLEXPORT jintArray JNICALL
Java_com_datadoghq_profiler_JavaProfiler_selectLeakCandidateKlassIds0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  KlassCandidate candidates[5];
  int n = LivenessTracker::instance()->selectLeakCandidates(candidates, 5);
  jintArray result = env->NewIntArray(n);
  if (result == nullptr || n == 0) {
    return result;
  }
  jint ids[5];
  for (int i = 0; i < n; i++) {
    ids[i] = (jint)candidates[i].klass_id;
  }
  env->SetIntArrayRegion(result, 0, n, ids);
  return result;
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_tagAsReferenceChainRoot0(
    JNIEnv *env, jclass unused, jobject target) {
  ProfiledThread::initCurrentThreadSignalSafe();
  jvmtiEnv *jvmti = VM::jvmti();
  if (jvmti == nullptr) {
    return 0;
  }
  return ReferenceChainTracker::instance()->tagAsRootForTest(jvmti, env,
                                                               target);
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_runReferenceChainPass0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  jvmtiEnv *jvmti = VM::jvmti();
  if (jvmti == nullptr) {
    return JNI_FALSE;
  }
  return ReferenceChainTracker::instance()->runPassSerialized(jvmti, env);
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setRootEnumErrorInjection0(
    JNIEnv *env, jclass unused, jboolean enabled) {
  ReferenceChainTracker::instance()->setRootEnumErrorInjectionForTest(
      enabled == JNI_TRUE);
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_pollReferenceChainTargets0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  jvmtiEnv *jvmti = VM::jvmti();
  if (jvmti == nullptr) {
    return;
  }
  ReferenceChainTracker::instance()->finishLoopIterationSerialized(jvmti, env);
}

// Drains and returns the number of reference-chain events queued by
// pollReferenceChainTargets0() so far (the same queue Profiler::dump() drains in production
// to write datadog.ReferenceChain JFR events) - lets a test assert a chain was actually
// reconstructed without needing a real JFR dump.
extern "C" DLLEXPORT jint JNICALL
Java_com_datadoghq_profiler_JavaProfiler_drainReferenceChainEventCount0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  jvmtiEnv *jvmti = VM::jvmti();
  if (jvmti == nullptr) {
    return 0;
  }
  std::vector<ReferenceChainEvent> events;
  ReferenceChainTracker::instance()->drainPendingChainEvents(&events);
  return (jint)events.size();
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_resetReferenceChainSearchForTest0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  jvmtiEnv *jvmti = VM::jvmti();
  if (jvmti == nullptr) {
    return;
  }
  ReferenceChainTracker::instance()->resetSearchStateForTest(jvmti, env);
}

// Reads target's existing tag without tagging it. Return values are described
// at pendingExpandPositionForTest().
//
// The tag read and the lookup both run under _engine_lock: the BFS thread
// releases and reissues frontier tags (releaseSearchTags()/restartSearch())
// only while holding it, so the tag cannot be reassigned to another object
// between GetTag() and the lookup. The lock is recursive (mutex.cpp), so the
// tracker seam's own nested acquisition is fine. The same applies to the two
// seams below.
extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getReferenceChainPendingPositionForTest0(
    JNIEnv *env, jclass unused, jobject target) {
  ProfiledThread::initCurrentThreadSignalSafe();
  jvmtiEnv *jvmti = VM::jvmti();
  if (jvmti == nullptr || target == nullptr) {
    return -2;
  }
  ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
  MutexLocker engine_guard(tracker->_engine_lock);
  jlong tag = 0;
  jvmtiError err = jvmti->GetTag(target, &tag);
  if (err != JVMTI_ERROR_NONE) {
    return -2;
  }
  return (jlong)tracker->pendingExpandPositionForTest(tag);
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getReferenceChainPendingSizeForTest0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  return (jlong)ReferenceChainTracker::instance()->pendingExpandSizeForTest();
}

// Reads target's existing tag without tagging it, under _engine_lock (see
// getReferenceChainPendingPositionForTest0()); see frontierStateForTest().
extern "C" DLLEXPORT jint JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getReferenceChainFrontierStateForTest0(
    JNIEnv *env, jclass unused, jobject target) {
  ProfiledThread::initCurrentThreadSignalSafe();
  jvmtiEnv *jvmti = VM::jvmti();
  if (jvmti == nullptr || target == nullptr) {
    return -1;
  }
  ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
  MutexLocker engine_guard(tracker->_engine_lock);
  jlong tag = 0;
  if (jvmti->GetTag(target, &tag) != JVMTI_ERROR_NONE) {
    return -1;
  }
  return (jint)tracker->frontierStateForTest(tag);
}

// Reads target's existing tag without tagging it, under _engine_lock (see
// getReferenceChainPendingPositionForTest0()); see
// resolvedChainTargetTagForTest().
extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getReferenceChainResolvedTargetTagForTest0(
    JNIEnv *env, jclass unused, jobject target) {
  ProfiledThread::initCurrentThreadSignalSafe();
  jvmtiEnv *jvmti = VM::jvmti();
  if (jvmti == nullptr || target == nullptr) {
    return 0;
  }
  ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
  MutexLocker engine_guard(tracker->_engine_lock);
  jlong tag = 0;
  if (jvmti->GetTag(target, &tag) != JVMTI_ERROR_NONE) {
    return 0;
  }
  return tracker->resolvedChainTargetTagForTest(tag);
}

// Seeds one heap-floor sample for secondsToOOM() without waiting for a GC.
// Timestamps are only compared with each other, so any increasing sequence works.
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_heapFloorRecordForTest0(
    JNIEnv *env, jclass unused, jlong usedBytes, jlong timestampNs) {
  ProfiledThread::initCurrentThreadSignalSafe();
  LivenessTracker::instance()->heapFloorRecordForTest((u64)usedBytes,
                                                        (u64)timestampNs);
}

// Overrides the max heap size secondsToOOM() projects against.
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setMaxHeapBytesForTest0(
    JNIEnv *env, jclass unused, jlong maxHeapBytes) {
  ProfiledThread::initCurrentThreadSignalSafe();
  LivenessTracker::instance()->setMaxHeapBytesForTest((jlong)maxHeapBytes);
}

// Stops real GCs from recording heap-floor samples while a test seeds them.
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setHeapFloorRecordingForTest0(
    JNIEnv *env, jclass unused, jboolean enabled) {
  ProfiledThread::initCurrentThreadSignalSafe();
  LivenessTracker::instance()->setHeapFloorRecordingForTest(enabled == JNI_TRUE);
}

// Clears the heap-floor rings seeded by heapFloorRecordForTest0() so the
// next test in the same JVM starts from an empty ring.
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_heapFloorResetForTest0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  LivenessTracker::instance()->heapFloorResetForTest();
}

// Reports whether the seeded heap-floor ring currently shows a sustained rise
// (heapFloorRising()) - the direct read over the ring the reset seam clears.
extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_heapFloorRisingForTest0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  return LivenessTracker::instance()->heapFloorRisingForTest() ? JNI_TRUE : JNI_FALSE;
}

// Evaluates the real scheduling gate without executing a BFS pass. This is not read-only: under
// the engine lock it may account completed-search pain and restart/reset terminal search state.
extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_shouldRunPassForTest0(JNIEnv *env,
                                                                jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  return ReferenceChainTracker::instance()->shouldRunPassForTest(
             OS::nanotime())
             ? JNI_TRUE
             : JNI_FALSE;
}

// Lets a test wait for a pass that started after it created an object.
extern "C" DLLEXPORT jint JNICALL
Java_com_datadoghq_profiler_JavaProfiler_referenceChainPassesRunForTest0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  return (jint)ReferenceChainTracker::instance()->passesRun();
}

// Moves the leak-signal burn-in stamp one second past OOM_PROJECTION_BURN_IN_NS so secondsToOOM()
// projects from seeded samples however long this JVM has been profiling. Returns the previous stamp
// (0 = never activated) so setLeakSignalActivatedNsForTest0() can restore it.
extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_backdateLeakSignalActivationForTest0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  LivenessTracker *lt = LivenessTracker::instance();
  u64 previous = lt->leakSignalActivatedNsForTest();
  // One second past the burn-in (modular u64), mirroring the gtest fixtures' backdated stamp.
  // Clamped to 1: on a freshly booted CI VM the clock can be under the burn-in horizon, and the
  // u64 underflow would read back as a negative jlong that setLeakSignalActivatedNsForTest0()
  // rejects, throwing out of a test's finally block.
  u64 now = OS::nanotime();
  u64 stamp = now > (u64)LivenessTracker::OOM_PROJECTION_BURN_IN_NS + 1000000000ULL
                  ? now - LivenessTracker::OOM_PROJECTION_BURN_IN_NS - 1000000000ULL
                  : 1;
  lt->setLeakSignalActivatedNsForTest(stamp);
  return (jlong)previous;
}

// Restores a burn-in stamp saved by backdateLeakSignalActivationForTest0().
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setLeakSignalActivatedNsForTest0(
    JNIEnv *env, jclass unused, jlong activatedNs) {
  if (activatedNs < 0) {
    // A raw jlong->u64 cast would turn a negative argument into a stamp near UINT64_MAX,
    // which secondsToOOM() reads as burn-in-never-passed - a mis-wired test would then look
    // like a dormant projection instead of an invalid input.
    throwNew(env, "java/lang/IllegalArgumentException",
             "activatedNs must be >= 0 (0 = never activated)");
    return;
  }
  ProfiledThread::initCurrentThreadSignalSafe();
  LivenessTracker::instance()->setLeakSignalActivatedNsForTest((u64)activatedNs);
}

// The current LivenessTracker::secondsToOOM() projection; negative means no projection.
extern "C" DLLEXPORT jdouble JNICALL
Java_com_datadoghq_profiler_JavaProfiler_secondsToOOMForTest0(JNIEnv *env,
                                                               jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  return (jdouble)LivenessTracker::instance()->secondsToOOM();
}

// isUrgent()'s latch. It is mutated under _engine_lock (threadLoop()/shouldRunPassForTest()), so
// read it under the same lock.
extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_urgentLatchedForTest0(JNIEnv *env,
                                                                jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
  MutexLocker engine_guard(tracker->_engine_lock);
  return tracker->urgentLatchedForTest() ? JNI_TRUE : JNI_FALSE;
}

// Drives the latch machine once on the live projection - what threadLoop()'s
// publishUrgencyState() does per iteration. The gate (hasLeakSignal()) no
// longer advances the machine, so tests that need a latched episode drive it
// here. Mutated under _engine_lock, same as the read above.
extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_isUrgentForTest0(JNIEnv *env,
                                                           jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  ReferenceChainTracker *tracker = ReferenceChainTracker::instance();
  MutexLocker engine_guard(tracker->_engine_lock);
  return tracker->isUrgentForTest() ? JNI_TRUE : JNI_FALSE;
}

// Places the previous pass a controlled distance in the past and sets the effective cadence
// shouldRunPass()'s minimum-spacing gate enforces - see setPassSpacingForTest().
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setReferenceChainPassSpacingForTest0(
    JNIEnv *env, jclass unused, jlong ms_since_last_pass, jlong cadence_ms) {
  ProfiledThread::initCurrentThreadSignalSafe();
  ReferenceChainTracker::instance()->setPassSpacingForTest(
      (u64)ms_since_last_pass, (u64)cadence_ms);
}

// Sets the root-enumeration scheduling state (last attempt's time and measured in-safepoint
// cost) - see setRootEnumStateForTest().
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setReferenceChainRootEnumStateForTest0(
    JNIEnv *env, jclass unused, jlong ms_since_last_enum,
    jlong last_enum_cost_ms) {
  ProfiledThread::initCurrentThreadSignalSafe();
  ReferenceChainTracker::instance()->setRootEnumStateForTest(
      (long)ms_since_last_enum, (u64)last_enum_cost_ms);
}

// Evaluates shouldRunRootEnum() with a synthetic clock so a test can place the last attempt a
// controlled distance in the past.
extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_shouldRunRootEnumForTest0(
    JNIEnv *env, jclass unused, jboolean manual_first_pass) {
  ProfiledThread::initCurrentThreadSignalSafe();
  return ReferenceChainTracker::instance()->shouldRunRootEnumForTest(
             OS::nanotime(), manual_first_pass == JNI_TRUE)
             ? JNI_TRUE
             : JNI_FALSE;
}

// Forces a started, RUNNING search with fresh pain budgets so shouldRunPassForTest0() evaluates
// the running-search gates deterministically - see forceRunningSearchForTest().
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_forceRunningReferenceChainSearchForTest0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  ReferenceChainTracker::instance()->forceRunningSearchForTest();
}

// Sets the canary chase's candidate count and found-bits mask so shouldRunPassForTest0()
// evaluates the canary lane - see setCanaryChaseStateForTest().
extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setReferenceChainCanaryStateForTest0(
    JNIEnv *env, jclass unused, jint candidate_count, jlong found_bits) {
  ProfiledThread::initCurrentThreadSignalSafe();
  ReferenceChainTracker::instance()->setCanaryChaseStateForTest(
      (int)candidate_count, (u64)found_bits);
}

// Current adaptive root-enumeration interval floor - see rootEnumIntervalFloorNs().
extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_rootEnumIntervalFloorNsForTest0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  return (jlong)ReferenceChainTracker::instance()
      ->rootEnumIntervalFloorNsForTest();
}

// Live GC-finish epoch - see gcFinishEpoch() (relaxed atomic load, no lock needed).
extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_referenceChainGcFinishEpochForTest0(
    JNIEnv *env, jclass unused) {
  ProfiledThread::initCurrentThreadSignalSafe();
  return (jlong)ReferenceChainTracker::instance()->gcFinishEpoch();
}

#else // !DEBUG

// Release builds: no-op stubs so the Java natives still link.
extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setGcGenerationsEnabled0(
    JNIEnv *env, jclass unused, jboolean enabled) {
  return JNI_FALSE;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_seedKlassPopulationSample0(
    JNIEnv *env, jclass unused, jint klassId, jint count, jlong epoch) {}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_seedTidTrendSample0(
    JNIEnv *env, jclass unused, jint klassId, jint tid, jint count,
    jlong epoch) {}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setKlassPopulationRepresentativeForTest0(
    JNIEnv *env, jclass unused, jint klassId, jobject representative) {}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_resetKlassPopulationForTest0(
    JNIEnv *env, jclass unused) {}

extern "C" DLLEXPORT jintArray JNICALL
Java_com_datadoghq_profiler_JavaProfiler_selectLeakCandidateKlassIds0(
    JNIEnv *env, jclass unused) {
  return env->NewIntArray(0);
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_tagAsReferenceChainRoot0(
    JNIEnv *env, jclass unused, jobject target) {
  return 0;
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_runReferenceChainPass0(
    JNIEnv *env, jclass unused) {
  return JNI_FALSE;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setRootEnumErrorInjection0(
    JNIEnv *env, jclass unused, jboolean enabled) {}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_pollReferenceChainTargets0(
    JNIEnv *env, jclass unused) {}

extern "C" DLLEXPORT jint JNICALL
Java_com_datadoghq_profiler_JavaProfiler_drainReferenceChainEventCount0(
    JNIEnv *env, jclass unused) {
  return 0;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_resetReferenceChainSearchForTest0(
    JNIEnv *env, jclass unused) {}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getReferenceChainPendingPositionForTest0(
    JNIEnv *env, jclass unused, jobject target) {
  return -2;
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getReferenceChainPendingSizeForTest0(
    JNIEnv *env, jclass unused) {
  return 0;
}

extern "C" DLLEXPORT jint JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getReferenceChainFrontierStateForTest0(
    JNIEnv *env, jclass unused, jobject target) {
  return -1;
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_getReferenceChainResolvedTargetTagForTest0(
    JNIEnv *env, jclass unused, jobject target) {
  return 0;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_heapFloorRecordForTest0(
    JNIEnv *env, jclass unused, jlong usedBytes, jlong timestampNs) {}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setMaxHeapBytesForTest0(
    JNIEnv *env, jclass unused, jlong maxHeapBytes) {}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setHeapFloorRecordingForTest0(
    JNIEnv *env, jclass unused, jboolean enabled) {}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_heapFloorResetForTest0(
    JNIEnv *env, jclass unused) {}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_heapFloorRisingForTest0(
    JNIEnv *env, jclass unused) {
  return JNI_FALSE;
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_shouldRunPassForTest0(JNIEnv *env,
                                                                jclass unused) {
  return JNI_FALSE;
}

extern "C" DLLEXPORT jint JNICALL
Java_com_datadoghq_profiler_JavaProfiler_referenceChainPassesRunForTest0(
    JNIEnv *env, jclass unused) {
  return 0;
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_backdateLeakSignalActivationForTest0(
    JNIEnv *env, jclass unused) {
  return 0;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setReferenceChainPassSpacingForTest0(
    JNIEnv *env, jclass unused, jlong ms_since_last_pass, jlong cadence_ms) {}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setReferenceChainRootEnumStateForTest0(
    JNIEnv *env, jclass unused, jlong ms_since_last_enum,
    jlong last_enum_cost_ms) {}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_shouldRunRootEnumForTest0(
    JNIEnv *env, jclass unused, jboolean manual_first_pass) {
  return JNI_FALSE;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_forceRunningReferenceChainSearchForTest0(
    JNIEnv *env, jclass unused) {}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setReferenceChainCanaryStateForTest0(
    JNIEnv *env, jclass unused, jint candidate_count, jlong found_bits) {}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_rootEnumIntervalFloorNsForTest0(
    JNIEnv *env, jclass unused) {
  return 0;
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_referenceChainGcFinishEpochForTest0(
    JNIEnv *env, jclass unused) {
  return 0;
}

extern "C" DLLEXPORT void JNICALL
Java_com_datadoghq_profiler_JavaProfiler_setLeakSignalActivatedNsForTest0(
    JNIEnv *env, jclass unused, jlong activatedNs) {}

extern "C" DLLEXPORT jdouble JNICALL
Java_com_datadoghq_profiler_JavaProfiler_secondsToOOMForTest0(JNIEnv *env,
                                                               jclass unused) {
  return -1.0;
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_urgentLatchedForTest0(JNIEnv *env,
                                                                jclass unused) {
  return JNI_FALSE;
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_isUrgentForTest0(JNIEnv *env,
                                                           jclass unused) {
  return JNI_FALSE;
}

#endif // DEBUG

// ---- Test-only reads of the current thread's OTEP record -----------------------------------
// Each reads the current carrier's record directly via ProfiledThread::current(), with no
// detach/attach (diagnostic-only, not on any signal-handler or hot write path).

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_testGetSpanId0(JNIEnv* env, jclass unused) {
  ProfiledThread* thrd = ProfiledThread::initCurrentThreadSignalSafe();
  if (thrd == nullptr) {
    return 0;
  }

  OtelThreadContextRecord* record = thrd->getOtelContextRecord();
  uint64_t beSpan;
  memcpy(&beSpan, record->span_id, 8);
  return (jlong)__builtin_bswap64(beSpan);
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_JavaProfiler_testGetRootSpanId0(JNIEnv* env, jclass unused) {
  ProfiledThread* thrd = ProfiledThread::initCurrentThreadSignalSafe();
  if (thrd == nullptr) {
    return 0;
  }
  u32* enc = thrd->getOtelTagEncodingsPtr();
  u64* lrs = reinterpret_cast<u64*>(enc + DD_TAGS_CAPACITY);
  return (jlong)*lrs;
}

extern "C" DLLEXPORT jstring JNICALL
Java_com_datadoghq_profiler_JavaProfiler_testReadTraceId0(JNIEnv* env, jclass unused) {
  ProfiledThread* thrd = ProfiledThread::initCurrentThreadSignalSafe();
  if(thrd == nullptr) {
    return nullptr;
  }

  OtelThreadContextRecord* record = thrd->getOtelContextRecord();
  static const char HEXD[16] =
      {'0','1','2','3','4','5','6','7','8','9','a','b','c','d','e','f'};
  char hex[33];
  for (int i = 0; i < 16; i++) {
    uint8_t b = record->trace_id[i];
    hex[i * 2] = HEXD[b >> 4];
    hex[i * 2 + 1] = HEXD[b & 0xF];
  }
  hex[32] = '\0';
  return env->NewStringUTF(hex);
}

extern "C" DLLEXPORT jstring JNICALL
Java_com_datadoghq_profiler_JavaProfiler_testReadContextAttribute0(JNIEnv* env, jclass unused, jint slot) {
  ProfiledThread *thrd = ProfiledThread::initCurrentThreadSignalSafe();
  if (thrd == nullptr || slot < 0 || slot >= (jint)DD_TAGS_CAPACITY) {
    return nullptr;
  }

  OtelThreadContextRecord* record = thrd->getOtelContextRecord();
  int targetKey = slot + 1;
  int size = record->attrs_data_size;
  uint8_t* d = record->attrs_data;
  int pos = 0;
  while (pos + 2 <= size) {
    int k = d[pos];
    int len = d[pos + 1];
    if (pos + 2 + len > size) {
      break;
    }
    if (k == targetKey) {
      char buf[256];
      memcpy(buf, d + pos + 2, len);
      buf[len] = '\0';
      return env->NewStringUTF(buf);
    }
    pos += 2 + len;
  }
  return nullptr;
}

extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_testIsContextValid0(JNIEnv* env, jclass unused) {
  ProfiledThread* thrd = ProfiledThread::initCurrentThreadSignalSafe();
  if (thrd == nullptr) {
    return JNI_FALSE;
  }
  OtelThreadContextRecord* record = thrd->getOtelContextRecord();
  return __atomic_load_n(&record->valid, __ATOMIC_ACQUIRE) ? JNI_TRUE : JNI_FALSE;
}

// Whether this process actually has a live TLS priming pool -- i.e. JVMSupport::initialize()
// found a valid ProfiledThread key that also passed ProfiledThread::supportPriming() and so
// created the pool (see jvmSupport.cpp). Tests that assert on priming having happened need this
// rather than a platform check: on glibc, supportPriming() depends on where in the pthread key
// space this process's key landed (see threadLocalData.cpp), which isn't determined by OS/libc
// alone.
extern "C" DLLEXPORT jboolean JNICALL
Java_com_datadoghq_profiler_JavaProfiler_testTlsPrimingAvailable(JNIEnv* env, jclass unused) {
  return ThreadLocalDataPool::isInitialized() ? JNI_TRUE : JNI_FALSE;
}

extern "C" DLLEXPORT jlong JNICALL
Java_com_datadoghq_profiler_wallclock_TaskBlockRecorderTestSupport_cursor0(JNIEnv* env, jclass unused) {
#ifdef DEBUG
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  return static_cast<jlong>(TaskBlockDiagnostics::instance().cursor());
#else
  return -1;
#endif
}

extern "C" DLLEXPORT jobjectArray JNICALL
Java_com_datadoghq_profiler_wallclock_TaskBlockRecorderTestSupport_stageNames0(JNIEnv* env, jclass unused) {
#ifdef DEBUG
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  jclass string_class = env->FindClass("java/lang/String");
  if (string_class == nullptr) return nullptr;
  jobjectArray names = env->NewObjectArray(TaskBlockDiagnostics::STAGES, string_class, nullptr);
  env->DeleteLocalRef(string_class);
  if (names == nullptr) return nullptr;
  for (size_t i = 0; i < TaskBlockDiagnostics::STAGES; ++i) {
    jstring name = env->NewStringUTF(TaskBlockDiagnostics::stageName(i));
    if (name == nullptr) return nullptr;
    env->SetObjectArrayElement(names, i, name);
    env->DeleteLocalRef(name);
    if (env->ExceptionCheck()) return nullptr;
  }
  return names;
#else
  return nullptr;
#endif
}

extern "C" DLLEXPORT jlongArray JNICALL
Java_com_datadoghq_profiler_wallclock_TaskBlockRecorderTestSupport_snapshot0(JNIEnv* env, jclass unused, jlong cursor) {
#ifdef DEBUG
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  auto& diagnostics = TaskBlockDiagnostics::instance();
  const u64 high = diagnostics.cursor();
  if (cursor < 0 || static_cast<u64>(cursor) > high) {
    throwNew(env, "java/lang/IllegalArgumentException", "Invalid TaskBlock diagnostic cursor");
    return nullptr;
  }
  const u64 oldest = TaskBlockDiagnostics::oldestRetained(high);
  const u64 first = std::max(static_cast<u64>(cursor) + 1, oldest);
  constexpr size_t header = 13;
  constexpr size_t width = TaskBlockDiagnosticRecord::WIDTH + 1;
  std::vector<jlong> words(header + TaskBlockDiagnostics::STAGES + (high - first + 1) * width, 0);
  words[0] = 1;
  words[1] = width;
  words[2] = TaskBlockDiagnostics::CAPACITY;
  words[3] = cursor;
  words[4] = oldest;
  words[5] = high;
  words[9] = TSC::frequency();
  words[10] = TSC::ticks();
  words[11] = TaskBlockDiagnostics::STAGES;
  words[12] = OS::micros();
  size_t offset = header + TaskBlockDiagnostics::STAGES;
  for (u64 ticket = first; ticket <= high; ++ticket) {
    TaskBlockDiagnosticRecord record{};
    if (diagnostics.read(ticket, record)) {
      words[offset] = ticket;
      for (size_t field = 0; field < record.words.size(); ++field) {
        words[offset + 1 + field] = static_cast<jlong>(record.words[field]);
      }
    }
    offset += width;
  }
  words[6] = diagnostics.reservationLosses();
  words[7] = diagnostics.cellLosses();
  words[8] = diagnostics.exhausted() ? 1 : 0;
  for (size_t stage = 0; stage < TaskBlockDiagnostics::STAGES; ++stage) {
    words[header + stage] = diagnostics.stageTotal(static_cast<TaskBlockStage>(stage));
  }
  jlongArray result = env->NewLongArray(words.size());
  if (result != nullptr) env->SetLongArrayRegion(result, 0, words.size(), words.data());
  return result;
#else
  return nullptr;
#endif
}
