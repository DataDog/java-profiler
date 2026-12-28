/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

// Shared mock JVM driving LivenessTracker's public API headlessly (no live JVM):
// a JavaVM whose GetEnv() hands out a mock JNIEnv, and a mock jvmtiEnv, swapped
// into VM's statics via VMTestAccessor. Objects are entries of a fixed array;
// a jweak/local ref is the object's own address, and "collecting" an object
// just flips its alive flag (IsSameObject(ref, nullptr) and NewLocalRef()
// report it dead from then on).
//
// start() initializes the tracking table only once per process (the table
// deliberately survives recordings), so every user of this fixture must leave
// the table empty: TearDown() kills all mock objects and runs one more sweep to
// reap their rows before the mock JVM goes away.
#ifndef LIVENESS_TRACKER_MOCK_JVM_H
#define LIVENESS_TRACKER_MOCK_JVM_H

#include <gtest/gtest.h>
#include "livenessTracker.h"
#include "arguments.h"
#include "objectSampler.h"
#include "profiler.h"
#include "referenceChainsTestAccessors.h"
#include "vmEntry.h"
#include "../../main/cpp/gtest_crash_handler.h"
#include <cstring>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <vector>

namespace liveness_mock_jvm {

static constexpr char LIVENESS_TRACKER_MOCK_JVM_TEST_NAME[] = "LivenessTrackerMockJvmTest";

inline int g_get_objects_with_tags_calls = 0;

struct MockJvmObject {
    bool alive;
    void *klass; // fake jclass: the address of a MockJvm class marker
};

struct MockJvm {
    static constexpr int kMaxObjects = 1024;
    // One distinct class per trailing entry in the resolve-budget test.
    // Together with the retained class this fills the tracker's klass
    // population and per-sweep klass-count scratch exactly
    // (MAX_KLASS_POPULATION_ENTRIES == 256, livenessTracker.h), so no class
    // is evicted or dropped.
    static constexpr int kTrailingClasses = 255;

    JNIInvokeInterface_ vm_tbl{};
    JavaVM_ vm{};
    JNINativeInterface_ jni_tbl{};
    JNIEnv_ jni{};
    jvmtiInterface_1_ jvmti_tbl{};
    _jvmtiEnv jvmti{};

    // Reserved up front and never grown, so object addresses stay stable.
    std::vector<MockJvmObject> objects;
    std::unordered_map<const void *, jlong> tags;
    int weak_refs_deleted = 0;
    // Fake jclass -> JVMTI class signature.
    std::unordered_map<const void *, const char *> class_signatures;

    // Address-only markers standing in for classes and objects the tracker's
    // initialization resolves (java.lang.Runtime, java.lang.Class, the
    // Runtime instance) and for the tracked objects' classes.
    char runtime_class, class_class, runtime_object;
    char retained_class;
    char trailing_classes[kTrailingClasses];
    std::vector<std::string> trailing_signatures;

    MockJvmObject *asObject(const void *p) {
        if (objects.empty()) {
            return nullptr;
        }
        const MockJvmObject *first = objects.data();
        const MockJvmObject *last = first + objects.size();
        const MockJvmObject *o = static_cast<const MockJvmObject *>(p);
        return (o >= first && o < last) ? const_cast<MockJvmObject *>(o) : nullptr;
    }

    jobject newObject(void *klass) {
        objects.push_back({true, klass});
        return reinterpret_cast<jobject>(&objects.back());
    }
};

inline MockJvm *g_mock_jvm = nullptr;

inline jint JNICALL mockGetEnv(JavaVM *, void **penv, jint) {
    *penv = &g_mock_jvm->jni;
    return JNI_OK;
}

inline jclass JNICALL mockFindClass(JNIEnv *, const char *name) {
    if (strcmp(name, "java/lang/Runtime") == 0) {
        return reinterpret_cast<jclass>(&g_mock_jvm->runtime_class);
    }
    if (strcmp(name, "java/lang/Class") == 0) {
        return reinterpret_cast<jclass>(&g_mock_jvm->class_class);
    }
    return nullptr;
}

inline jmethodID JNICALL mockGetMethodID(JNIEnv *, jclass clazz, const char *, const char *) {
    return reinterpret_cast<jmethodID>(clazz);
}

inline jobject JNICALL mockCallStaticObjectMethodV(JNIEnv *, jclass, jmethodID, va_list) {
    return reinterpret_cast<jobject>(&g_mock_jvm->runtime_object);
}

// Runtime.maxMemory(): large enough that the tracking table's capacity is not
// the limiting factor for any test here.
inline jlong JNICALL mockCallLongMethodV(JNIEnv *, jobject, jmethodID, va_list) {
    return 64LL * 1024 * 1024 * 1024;
}

inline jboolean JNICALL mockExceptionCheck(JNIEnv *) { return JNI_FALSE; }
inline void JNICALL mockExceptionClear(JNIEnv *) {}
inline void JNICALL mockExceptionDescribe(JNIEnv *) {}

inline jweak JNICALL mockNewWeakGlobalRef(JNIEnv *, jobject obj) {
    return reinterpret_cast<jweak>(obj);
}
inline void JNICALL mockDeleteWeakGlobalRef(JNIEnv *, jweak) {
    g_mock_jvm->weak_refs_deleted++;
}

inline jobject JNICALL mockNewLocalRef(JNIEnv *, jobject ref) {
    MockJvmObject *o = g_mock_jvm->asObject(ref);
    return (o != nullptr && !o->alive) ? nullptr : ref;
}
inline void JNICALL mockDeleteLocalRef(JNIEnv *, jobject) {}

inline jboolean JNICALL mockIsSameObject(JNIEnv *, jobject a, jobject b) {
    if (b == nullptr) {
        MockJvmObject *o = g_mock_jvm->asObject(a);
        return (a == nullptr || (o != nullptr && !o->alive)) ? JNI_TRUE : JNI_FALSE;
    }
    return a == b ? JNI_TRUE : JNI_FALSE;
}

inline jclass JNICALL mockGetObjectClass(JNIEnv *, jobject obj) {
    MockJvmObject *o = g_mock_jvm->asObject(obj);
    return reinterpret_cast<jclass>(o != nullptr ? o->klass : &g_mock_jvm->class_class);
}

// Class.getName(): the dot-notation name of the class, standing in for the
// returned jstring. Lets a test detect a dot-notation lookup in the class map.
constexpr const char *kRetainedDotName = "com.datadoghq.lt.Retained";

inline jobject JNICALL mockCallObjectMethodV(JNIEnv *, jobject obj, jmethodID, va_list) {
    return obj == reinterpret_cast<jobject>(&g_mock_jvm->retained_class)
               ? reinterpret_cast<jobject>(const_cast<char *>(kRetainedDotName))
               : nullptr;
}

inline const char *JNICALL mockGetStringUTFChars(JNIEnv *, jstring str, jboolean *is_copy) {
    if (is_copy != nullptr) {
        *is_copy = JNI_FALSE;
    }
    return reinterpret_cast<const char *>(str);
}

inline void JNICALL mockReleaseStringUTFChars(JNIEnv *, jstring, const char *) {}

inline jvmtiError JNICALL mockSetEventNotificationMode(jvmtiEnv *, jvmtiEventMode, jvmtiEvent,
                                                jthread, ...) {
    return JVMTI_ERROR_NONE;
}

inline jvmtiError JNICALL mockGetTag(jvmtiEnv *, jobject obj, jlong *tag) {
    auto it = g_mock_jvm->tags.find(obj);
    *tag = it != g_mock_jvm->tags.end() ? it->second : 0;
    return JVMTI_ERROR_NONE;
}

inline jvmtiError JNICALL mockSetTag(jvmtiEnv *, jobject obj, jlong tag) {
    g_mock_jvm->tags[obj] = tag;
    return JVMTI_ERROR_NONE;
}

inline jvmtiError JNICALL mockGetClassSignature(jvmtiEnv *, jclass klass, char **signature,
                                         char **generic) {
    auto it = g_mock_jvm->class_signatures.find(klass);
    if (it == g_mock_jvm->class_signatures.end()) {
        return JVMTI_ERROR_INVALID_CLASS;
    }
    *signature = strdup(it->second);
    if (generic != nullptr) {
        *generic = nullptr;
    }
    return JVMTI_ERROR_NONE;
}

inline jvmtiError JNICALL mockDeallocate(jvmtiEnv *, unsigned char *mem) {
    free(mem);
    return JVMTI_ERROR_NONE;
}

constexpr const char *kRetainedSignature = "Lcom/datadoghq/lt/Retained;";

// The class id resolveKlassId() produces for `signature`: same
// normalizeClassSignature() + Profiler::lookupClass() sequence.
inline u32 classIdOf(const char *signature) {
    const char *name = nullptr;
    size_t len = 0;
    if (!ObjectSampler::normalizeClassSignature(signature, &name, &len)) {
        return 0;
    }
    int id = Profiler::instance()->lookupClass(name, len);
    return id > 0 ? (u32)id : 0;
}

inline jint JNICALL mockPushLocalFrame(JNIEnv *, jint) { return JNI_OK; }
inline jobject JNICALL mockPopLocalFrame(JNIEnv *, jobject result) { return result; }

// Hands back every mock object whose tag is one of `tags`, in JVMTI-allocated
// arrays that mockDeallocate() frees.
inline jvmtiError JNICALL mockGetObjectsWithTags(jvmtiEnv *, jint tag_count, const jlong *tags,
                                          jint *count, jobject **objects, jlong **found) {
    g_get_objects_with_tags_calls++;
    // Sorted batch + binary search: the former per-entry linear scan over the batch was
    // O(map x batch), and its break-early cost varied with the hash-ordered map's correlation
    // to the batch layout - it dominated cpu_ns and made it bimodal across ASLR layouts.
    std::vector<jlong> batch(tags, tags + tag_count);
    std::sort(batch.begin(), batch.end());
    std::vector<std::pair<const void *, jlong>> hits;
    for (const auto &entry : g_mock_jvm->tags) {
        if (entry.second != 0 &&
            std::binary_search(batch.begin(), batch.end(), entry.second)) {
            hits.push_back(entry);
        }
    }
    *count = static_cast<jint>(hits.size());
    *objects = static_cast<jobject *>(malloc(sizeof(jobject) * (hits.size() + 1)));
    *found = static_cast<jlong *>(malloc(sizeof(jlong) * (hits.size() + 1)));
    for (size_t i = 0; i < hits.size(); i++) {
        (*objects)[i] = reinterpret_cast<jobject>(const_cast<void *>(hits[i].first));
        (*found)[i] = hits[i].second;
    }
    return JVMTI_ERROR_NONE;
}

class LivenessTrackerMockJvmTest : public ::testing::Test {
protected:
    MockJvm jvm;
    JavaVM *saved_vm = nullptr;
    jvmtiEnv *saved_jvmti = nullptr;
    bool saved_hotspot = false;
    int saved_hotspot_version = 0;

    // maybeForceCleanup() only sweeps once 30s have passed since its last
    // sweep. The tracker keeps that timestamp across tests, so the fake clock
    // is process-wide and only moves forward.
    inline static u64 fake_now_ns = 0;

    void SetUp() override {
        installGtestCrashHandler<LIVENESS_TRACKER_MOCK_JVM_TEST_NAME>();
        jvm.objects.reserve(MockJvm::kMaxObjects);
        jvm.class_signatures[&jvm.retained_class] = kRetainedSignature;
        jvm.trailing_signatures.reserve(MockJvm::kTrailingClasses);
        for (int i = 0; i < MockJvm::kTrailingClasses; i++) {
            jvm.trailing_signatures.push_back("Lcom/datadoghq/lt/Trailing" +
                                              std::to_string(i) + ";");
            jvm.class_signatures[&jvm.trailing_classes[i]] =
                jvm.trailing_signatures.back().c_str();
        }

        jvm.vm_tbl.GetEnv = &mockGetEnv;
        jvm.vm.functions = &jvm.vm_tbl;

        jvm.jni_tbl.FindClass = &mockFindClass;
        jvm.jni_tbl.GetMethodID = &mockGetMethodID;
        jvm.jni_tbl.GetStaticMethodID = &mockGetMethodID;
        jvm.jni_tbl.CallStaticObjectMethodV = &mockCallStaticObjectMethodV;
        jvm.jni_tbl.CallLongMethodV = &mockCallLongMethodV;
        jvm.jni_tbl.ExceptionCheck = &mockExceptionCheck;
        jvm.jni_tbl.ExceptionClear = &mockExceptionClear;
        jvm.jni_tbl.ExceptionDescribe = &mockExceptionDescribe;
        jvm.jni_tbl.NewWeakGlobalRef = &mockNewWeakGlobalRef;
        jvm.jni_tbl.DeleteWeakGlobalRef = &mockDeleteWeakGlobalRef;
        jvm.jni_tbl.NewLocalRef = &mockNewLocalRef;
        jvm.jni_tbl.DeleteLocalRef = &mockDeleteLocalRef;
        jvm.jni_tbl.IsSameObject = &mockIsSameObject;
        jvm.jni_tbl.GetObjectClass = &mockGetObjectClass;
        jvm.jni_tbl.CallObjectMethodV = &mockCallObjectMethodV;
        jvm.jni_tbl.GetStringUTFChars = &mockGetStringUTFChars;
        jvm.jni_tbl.ReleaseStringUTFChars = &mockReleaseStringUTFChars;
        jvm.jni.functions = &jvm.jni_tbl;

        jvm.jvmti_tbl.SetEventNotificationMode = &mockSetEventNotificationMode;
        jvm.jvmti_tbl.GetTag = &mockGetTag;
        jvm.jvmti_tbl.SetTag = &mockSetTag;
        jvm.jvmti_tbl.GetClassSignature = &mockGetClassSignature;
        jvm.jvmti_tbl.Deallocate = &mockDeallocate;
        jvm.jvmti_tbl.GetObjectsWithTags = &mockGetObjectsWithTags;
        jvm.jvmti.functions = &jvm.jvmti_tbl;
        jvm.jni_tbl.PushLocalFrame = &mockPushLocalFrame;
        jvm.jni_tbl.PopLocalFrame = &mockPopLocalFrame;
        g_get_objects_with_tags_calls = 0;

        g_mock_jvm = &jvm;
        saved_vm = VMTestAccessor::getVm();
        saved_jvmti = VMTestAccessor::getJvmti();
        saved_hotspot = VMTestAccessor::getHotspot();
        saved_hotspot_version = VMTestAccessor::getHotspotVersion();
        VMTestAccessor::setVm(&jvm.vm);
        VMTestAccessor::setJvmti(&jvm.jvmti);
        // initialize() disables tracking below Java 11.
        VMTestAccessor::setHotspot(true);
        VMTestAccessor::setHotspotVersion(17);

        LivenessTracker *tracker = LivenessTracker::instance();
        tracker->klassPopulationResetForTest();
        tracker->leakTagPoolResetForTest();
        Arguments args;
        ASSERT_FALSE(args.parse("generations=true"));
        ASSERT_FALSE(tracker->start(args));
        // Track every allocation handed to track().
        tracker->setSubsampleRatioForTest(1.0);
    }

    void TearDown() override {
        for (MockJvmObject &o : jvm.objects) {
            o.alive = false;
        }
        LivenessTracker *tracker = LivenessTracker::instance();
        sweep();
        tracker->klassPopulationResetForTest();
        tracker->leakTagPoolResetForTest();
        tracker->admissionResetForTest();
        tracker->setSubsampleRatioForTest(0.1);
        tracker->setGcGenerationsForTest(false);
        // 0 = "never activated"; the next start() re-stamps it through the CAS from 0.
        tracker->setLeakSignalActivatedNsForTest(0);
        // start() resolved the heap limits from the mock JVM.
        tracker->heapLimitsResetForTest();
        VMTestAccessor::setVm(saved_vm);
        VMTestAccessor::setJvmti(saved_jvmti);
        VMTestAccessor::setHotspot(saved_hotspot);
        VMTestAccessor::setHotspotVersion(saved_hotspot_version);
        g_mock_jvm = nullptr;
        g_get_objects_with_tags_calls = 0;
        restoreDefaultSignalHandlers();
    }

    // start() as SetUp() runs it: leaves the tracker as TearDown() expects.
    void restart() {
        Arguments args;
        ASSERT_FALSE(args.parse("generations=true"));
        ASSERT_FALSE(LivenessTracker::instance()->start(args));
        LivenessTracker::instance()->setSubsampleRatioForTest(1.0);
    }

    // Puts a pool tag on a live object, as tagLeakInstances() does.
    jobject tagWithLeakTag() {
        jlong tag = LivenessTracker::instance()->acquireLeakTagForTest();
        EXPECT_NE(0, tag);
        jobject obj = jvm.newObject(&jvm.retained_class);
        jvm.tags[obj] = tag;
        return obj;
    }

    jobject trackNew(void *klass, jint tid) {
        jobject obj = jvm.newObject(klass);
        track(obj, tid);
        return obj;
    }

    void track(jobject obj, jint tid) {
        AllocEvent event;
        event._size = 16;
        LivenessTracker::instance()->track(&jvm.jni, event, tid, obj,
                                           /*call_trace_id=*/1,
                                           LivenessTracker::instance()->tableGeneration());
    }

    // Read-only probe of the class map: the id `name` has, or 0 if absent.
    static u32 classMapIdOf(const char *name) {
        return Profiler::instance()->classMap()->bounded_lookup(name, strlen(name));
    }

    static u32 cachedKlassIdAt(u32 idx) {
        int ready = 0;
        jlong leak_tag = 0;
        u32 cached = 0;
        EXPECT_TRUE(LivenessTracker::instance()->trackingSlotForTest(
            idx, &ready, &leak_tag, &cached));
        return cached;
    }

    // One GC (the JVMTI GarbageCollectionFinish callback, which bumps the GC
    // epoch) followed by the background-thread sweep for it
    // (cleanup_table(force=true, allow_resolve=true)).
    void sweep() {
        LivenessTracker *tracker = LivenessTracker::instance();
        LivenessTracker::GarbageCollectionFinish(&jvm.jvmti);
        fake_now_ns += 60ULL * 1000 * 1000 * 1000;
        tracker->maybeForceCleanup(fake_now_ns);
    }
};

} // namespace liveness_mock_jvm

#endif // LIVENESS_TRACKER_MOCK_JVM_H
