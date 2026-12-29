/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include "../../main/cpp/counters.h"
#include "../../main/cpp/flightRecorder.h"
#include "../../main/cpp/flightRecorder.inline.h"
#include "../../main/cpp/frame.h"
#include "../../main/cpp/hotspot/hotspotSupport.h"
#include "../../main/cpp/hotspot/klassRegistry.h"
#include "../../main/cpp/hotspot/klassTraceId.h"
#include "../../main/cpp/hotspot/vmStructs.h"
#include "../../main/cpp/jvmSupport.h"
#include "../../main/cpp/profiler.h"
#include "../../main/cpp/threadLocalData.inline.h"
#include "../../main/cpp/vmEntry.h"
#include "protectedWindowTestSupport.h"
#include "safeAccessTestSupport.h"

#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <vector>

// fjmethodid=lazy end to end, without a JVM: a raw Method* frame is captured
// with HotspotSupport::fillJavaFrame() exactly as walkVM does, the class's
// registry entry is manipulated the way ClassPrepare and class unloading
// would, and the frame is resolved with HotspotSupport::resolve() as the dump
// thread does.
//
// The metadata is fake but laid out the way the offsets below tell
// VMStructs to read it: Method -> ConstMethod -> ConstantPool -> Klass, with
// the constant pool holding the method's name and signature Symbols and the
// Klass its name and methods array. The class has no jmethodIDs at all, as in
// lazy mode. None of it is ever freed, so no fault handling is needed and the
// tests run on every platform.
//
// The Klass*-reuse tests model what aligned, reused class space makes likely:
// a class is unloaded, and a new class of the same shape is loaded at the
// same Klass* address with its methods at the same Method* addresses. A frame
// sampled from the old class must not resolve as a method of the new one.

class VMTestAccessor {
public:
    static bool getHotspot() { return VM::_hotspot; }
    static void setHotspot(bool value) { VM::_hotspot = value; }
    static JavaVM* getVm() { return VM::_vm; }
    static void setVm(JavaVM* vm) { VM::_vm = vm; }
    static jvmtiEnv* getJvmti() { return VM::_jvmti; }
    static void setJvmti(jvmtiEnv* env) { VM::_jvmti = env; }
    static int getHotspotVersion() { return VM::_hotspot_version; }
    static void setHotspotVersion(int v) { VM::_hotspot_version = v; }
    static int getJavaVersion() { return VM::_java_version; }
    static void setJavaVersion(int v) { VM::_java_version = v; }
};

class JVMSupportTestAccessor {
public:
    using LoadState = JVMSupport::JMethodIDLoadStats;
    static LoadState getLoadState() { return JVMSupport::getLoadState(); }
    static void setLoadState(LoadState s) { JVMSupport::setLoadState(s); }
    static constexpr LoadState LazyLoaded() { return JVMSupport::Lazy_loaded; }
    static constexpr LoadState PartialLoaded() { return JVMSupport::Partial_loaded; }
};

class HotspotSupportTestAccessor {
public:
    static bool isSafeAllocationStack(const ASGCT_CallFrame* frames, int depth) {
        return HotspotSupport::isSafeAllocationStack(frames, depth);
    }
    static KlassRegistry& registry() { return HotspotSupport::_klass_registry; }
    static void setLazyUsed(bool used) { HotspotSupport::_lazy_used = used; }
    static bool enterRedefinitionCall() { return HotspotSupport::enterRedefinitionCall(); }
    static void exitRedefinitionCall(bool untracked) { HotspotSupport::exitRedefinitionCall(untracked); }
    static bool awaitUntrackedRedefinitions(u64 max_wait_ns) {
        return HotspotSupport::awaitUntrackedRedefinitions(max_wait_ns);
    }
    static void setRedefinitionsUntracked(bool v) { HotspotSupport::_redefinitions_untracked = v; }
    static bool dumpClassesBuilt() { return HotspotSupport::_dump_classes != nullptr; }
    static void beforeClassRedefinition(jvmtiEnv* jvmti, JNIEnv* jni, jclass klass) {
        HotspotSupport::beforeClassRedefinition(jvmti, jni, klass);
    }
    static void afterClassRedefinition(jvmtiEnv* jvmti, JNIEnv* jni, jclass klass, bool succeeded) {
        HotspotSupport::afterClassRedefinition(jvmti, jni, klass, succeeded);
    }
    static uint32_t traceIdTagBit() { return HotspotSupport::TRACE_ID_TAG; }
    static bool registerClass(jvmtiEnv* jvmti, JNIEnv* jni, jclass klass) {
        return HotspotSupport::registerClass(jvmti, jni, klass);
    }
};

class ProfilerTestAccessor {
public:
    static bool getForceJmethodID(Profiler* p) { return p->_force_jmethodID; }
    static void setForceJmethodID(Profiler* p, bool v) { p->_force_jmethodID = v; }
};

// Points VMStructs at the fake layout below for the lifetime of a test, and
// restores whatever was there before.
class VMStructsTestAccessor {
public:
    struct State {
        int method_constmethod, constmethod_constants, constmethod_idnum, pool_holder;
        int jmethod_ids, methods;
        int constmethod_name_index, constmethod_sig_index, klass_name, symbol_length, symbol_body;
        int constmethod_flags, constmethod_code_size, klass_super, klass_access_flags;
        int instance_klass_misc_flags, misc_is_anonymous, misc_is_unsafe_anonymous;
        uint64_t method_size, const_method_size, constant_pool_size, klass_size, symbol_size;
        bool can_dereference_jmethod_id;
        bool check_jni_calls;
        int klass_mirror_offset;
        bool checked_mirror_read_verified;
        bool checked_mirror_read_attempted;
    };

    explicit VMStructsTestAccessor(const State& s) : _saved(save()) { apply(s); }
    ~VMStructsTestAccessor() { apply(_saved); }

    static jfieldID getKlassField() { return VMStructs::_klass; }
    static void setKlassField(jfieldID f) { VMStructs::_klass = f; }
    static int getKlassMirrorOffset() { return VMStructs::_klass_mirror_offset; }
    static void setKlassMirrorOffset(int off) { VMStructs::_klass_mirror_offset = off; }
    static bool getCheckJniCalls() { return VMStructs::_check_jni_calls; }
    static void setCheckJniCalls(bool v) { VMStructs::_check_jni_calls = v; }
    static bool getCheckedMirrorReadVerified() { return VMStructs::_checked_mirror_read_verified; }
    static void setCheckedMirrorReadVerified(bool v) { VMStructs::_checked_mirror_read_verified = v; }

private:
    State _saved;

    static State save() {
        return {
            VMStructs::_method_constmethod_offset,
            VMStructs::_constmethod_constants_offset,
            VMStructs::_constmethod_idnum_offset,
            VMStructs::_pool_holder_offset,
            VMStructs::_jmethod_ids_offset,
            VMStructs::_methods_offset,
            VMStructs::_constmethod_name_index_offset,
            VMStructs::_constmethod_sig_index_offset,
            VMStructs::_klass_name_offset,
            VMStructs::_symbol_length_offset,
            VMStructs::_symbol_body_offset,
            VMStructs::_constmethod_flags_offset,
            VMStructs::_constmethod_code_size_offset,
            VMStructs::_klass_super_offset,
            VMStructs::_klass_access_flags_offset,
            VMStructs::_instance_klass_misc_flags_offset,
            VMStructs::_InstanceKlass__misc_is_anonymous,
            VMStructs::_InstanceKlass__misc_is_unsafe_anonymous,
            VMStructs::TYPE_SIZE_NAME(VMMethod),
            VMStructs::TYPE_SIZE_NAME(VMConstMethod),
            VMStructs::TYPE_SIZE_NAME(VMConstantPool),
            VMStructs::TYPE_SIZE_NAME(VMKlass),
            VMStructs::TYPE_SIZE_NAME(VMSymbol),
            VMStructs::_can_dereference_jmethod_id,
            VMStructs::_check_jni_calls,
            VMStructs::_klass_mirror_offset,
            VMStructs::_checked_mirror_read_verified,
            VMStructs::_checked_mirror_read_attempted,
        };
    }

    static void apply(const State& s) {
        VMStructs::_method_constmethod_offset = s.method_constmethod;
        VMStructs::_constmethod_constants_offset = s.constmethod_constants;
        VMStructs::_constmethod_idnum_offset = s.constmethod_idnum;
        VMStructs::_pool_holder_offset = s.pool_holder;
        VMStructs::_jmethod_ids_offset = s.jmethod_ids;
        VMStructs::_methods_offset = s.methods;
        VMStructs::_constmethod_name_index_offset = s.constmethod_name_index;
        VMStructs::_constmethod_sig_index_offset = s.constmethod_sig_index;
        VMStructs::_klass_name_offset = s.klass_name;
        VMStructs::_symbol_length_offset = s.symbol_length;
        VMStructs::_symbol_body_offset = s.symbol_body;
        VMStructs::_constmethod_flags_offset = s.constmethod_flags;
        VMStructs::_constmethod_code_size_offset = s.constmethod_code_size;
        VMStructs::_klass_super_offset = s.klass_super;
        VMStructs::_klass_access_flags_offset = s.klass_access_flags;
        VMStructs::_instance_klass_misc_flags_offset = s.instance_klass_misc_flags;
        VMStructs::_InstanceKlass__misc_is_anonymous = s.misc_is_anonymous;
        VMStructs::_InstanceKlass__misc_is_unsafe_anonymous = s.misc_is_unsafe_anonymous;
        VMStructs::TYPE_SIZE_NAME(VMMethod) = s.method_size;
        VMStructs::TYPE_SIZE_NAME(VMConstMethod) = s.const_method_size;
        VMStructs::TYPE_SIZE_NAME(VMConstantPool) = s.constant_pool_size;
        VMStructs::TYPE_SIZE_NAME(VMKlass) = s.klass_size;
        VMStructs::TYPE_SIZE_NAME(VMSymbol) = s.symbol_size;
        VMStructs::_can_dereference_jmethod_id = s.can_dereference_jmethod_id;
        VMStructs::_check_jni_calls = s.check_jni_calls;
        VMStructs::_klass_mirror_offset = s.klass_mirror_offset;
        VMStructs::_checked_mirror_read_verified = s.checked_mirror_read_verified;
        VMStructs::_checked_mirror_read_attempted = s.checked_mirror_read_attempted;
    }
};

namespace {

struct FakeMethod {
    void* const_method;
};

struct FakeConstMethod {
    void* cpool;
    uint16_t idnum;
    uint16_t name_index;
    uint16_t sig_index;
    uint16_t pad;
};

// VMConstantPool::base() is `this + type_size()`, so the slots follow holder.
struct FakeConstantPool {
    void* holder;
    intptr_t symbols[3];
};

struct FakeSymbol {
    uint16_t length;
    char body[30];
};

// HotSpot's Array<Method*>: int length, then pointer-aligned elements.
struct FakeMethodArray {
    int32_t len;
    int32_t pad;
    void* data[2];
};

struct FakeKlass {
    void* ids;          // jmethodID cache; stays null
    FakeMethodArray* methods;
    uint64_t trace_id;  // JFR encoding: (id << 16) | tag bits
    FakeSymbol* name;
    uint32_t access_flags;  // AccessFlags, as on JDK 15-23
    uint16_t misc_flags;    // InstanceKlass::_misc_flags, as on JDK 11-14
};

// Fake JNI with weak-reference semantics, as in klassRegistry_ut.cpp, plus
// the JavaVM that VM::jni() goes through. Declared before LAYOUT so the
// mirror's Klass* field offset can be expressed with offsetof().
struct FakeObject {
    int id;
    const void* klass = nullptr;  // what java.lang.Class.klass holds, for mirrors
    bool collected = false;       // the class has been unloaded
};

const VMStructsTestAccessor::State LAYOUT = {
    /*method_constmethod*/    (int)offsetof(FakeMethod, const_method),
    /*constmethod_constants*/ (int)offsetof(FakeConstMethod, cpool),
    /*constmethod_idnum*/     (int)offsetof(FakeConstMethod, idnum),
    /*pool_holder*/           (int)offsetof(FakeConstantPool, holder),
    /*jmethod_ids*/           (int)offsetof(FakeKlass, ids),
    /*methods*/               (int)offsetof(FakeKlass, methods),
    /*constmethod_name_index*/ (int)offsetof(FakeConstMethod, name_index),
    /*constmethod_sig_index*/ (int)offsetof(FakeConstMethod, sig_index),
    /*klass_name*/            (int)offsetof(FakeKlass, name),
    /*symbol_length*/         (int)offsetof(FakeSymbol, length),
    /*symbol_body*/           (int)offsetof(FakeSymbol, body),
    /*constmethod_flags*/     -1,  // no line number tables
    /*constmethod_code_size*/ -1,
    /*klass_super*/           -1,
    /*klass_access_flags*/    (int)offsetof(FakeKlass, access_flags),
    /*instance_klass_misc*/   (int)offsetof(FakeKlass, misc_flags),
    /*misc_is_anonymous*/     1 << 5,
    /*misc_is_unsafe_anonymous*/ -1,
    /*method_size*/           sizeof(FakeMethod),
    /*const_method_size*/     sizeof(FakeConstMethod),
    /*constant_pool_size*/    offsetof(FakeConstantPool, symbols),
    /*klass_size*/            sizeof(FakeKlass),
    /*symbol_size*/           sizeof(FakeSymbol),
    /*can_dereference*/       true,
    /*check_jni_calls*/       false,
    /*klass_mirror_offset*/   (int)offsetof(FakeObject, klass),
    /*checked_mirror_read_verified*/ false,
    /*checked_mirror_read_attempted*/ false,
};

// One class, com/example/Spin, with one method, spin(J)V, and no jmethodIDs.
// Klass* and Method* addresses are those of these fields, which is what lets
// a test "reload" a class at the same addresses: it only has to register a
// new mirror for the same FakeKlass.
struct FakeClass {
    static constexpr const char* KLASS_NAME = "com/example/Spin";
    static constexpr const char* METHOD_NAME = "spin";
    static constexpr const char* SIGNATURE = "(J)V";

    FakeMethod method;
    FakeConstMethod const_method;
    FakeConstantPool cpool;
    FakeKlass klass;
    FakeMethodArray methods;
    FakeSymbol klass_name, method_name, signature;

    FakeClass() {
        memset(this, 0, sizeof(*this));
        method.const_method = &const_method;
        const_method.cpool = &cpool;
        const_method.idnum = 0;
        const_method.name_index = 1;
        const_method.sig_index = 2;
        cpool.holder = &klass;
        cpool.symbols[1] = (intptr_t)&method_name;
        cpool.symbols[2] = (intptr_t)&signature;
        klass.methods = &methods;
        klass.trace_id = (uint64_t)1000 << 16;
        klass.name = &klass_name;
        methods.len = 1;
        methods.data[0] = &method;
        setSymbol(klass_name, KLASS_NAME);
        setSymbol(method_name, METHOD_NAME);
        setSymbol(signature, SIGNATURE);
    }

    static void setSymbol(FakeSymbol& sym, const char* text) {
        sym.length = (uint16_t)strlen(text);
        memcpy(sym.body, text, sym.length);
    }

    const void* klassPtr() const { return &klass; }
    VMMethod* vmMethod() { return reinterpret_cast<VMMethod*>(&method); }
};

struct FakeWeak {
    FakeObject* referent;
};

// A JNI handle, as HotSpot models it: a jobject is a pointer to a slot that
// holds the oop. fromJavaClass_or_null() dereferences the slot itself.
struct FakeHandle {
    FakeObject* oop;
};

class FakeJvm {
public:
    FakeJvm() : _saved_vm(VMTestAccessor::getVm()) {
        s_instance = this;
        _jni_tbl.NewWeakGlobalRef = &newWeakGlobalRef;
        _jni_tbl.DeleteWeakGlobalRef = &deleteWeakGlobalRef;
        _jni_tbl.IsSameObject = &isSameObject;
        _jni_tbl.NewLocalRef = &newLocalRef;
        _jni_tbl.DeleteLocalRef = &deleteLocalRef;
        _jni_tbl.ExceptionCheck = &exceptionCheck;
        _jni_tbl.ExceptionClear = &exceptionClear;
        _jni_tbl.ExceptionOccurred = &exceptionOccurred;
        _jni_tbl.Throw = &throwException;
        _jni_tbl.FindClass = &findClass;
        _jni_tbl.PushLocalFrame = &pushLocalFrame;
        _jni_tbl.PopLocalFrame = &popLocalFrame;
        _jni_env.functions = &_jni_tbl;
        _jvmti_tbl.GetClassStatus = &getClassStatus;
        _jvmti_tbl.GetClassMethods = &getClassMethods;
        _jvmti_tbl.GetClassSignature = &getClassSignature;
        _jvmti_tbl.Deallocate = &deallocate;
        _jvmti_tbl.GetPhase = &getPhase;
        _jvmti.functions = &_jvmti_tbl;
        _saved_jvmti = VMTestAccessor::getJvmti();
        VMTestAccessor::setJvmti(&_jvmti);
        _vm_tbl.GetEnv = &getEnv;
        _vm.functions = &_vm_tbl;
        VMTestAccessor::setVm(reinterpret_cast<JavaVM*>(&_vm));
    }

    ~FakeJvm() {
        VMTestAccessor::setJvmti(_saved_jvmti);
        VMTestAccessor::setVm(_saved_vm);
        for (FakeWeak* w : _weaks) {
            delete w;
        }
        s_instance = nullptr;
    }

    JNIEnv* jni() { return &_jni_env; }
    jvmtiEnv* jvmti() { return &_jvmti; }

    int new_local_ref_calls = 0;
    int get_class_methods_calls = 0;
    bool fail_weak_refs = false;  // NewWeakGlobalRef fails, as when out of memory
    bool exception_pending = false;  // set by a failed NewWeakGlobalRef, as JNI does
    int throws = 0;
    // JNI forbids these calls while an exception is pending.
    int calls_with_exception_pending = 0;
    // JVMTI GetClassSignature() payload, keyed by the jclass mirror the dump
    // pins; a mirror absent from the map fails the call.
    std::map<jclass, const char*> mirror_signatures;
    // FindClass() results by class name; a missing name throws, as JNI does.
    std::map<std::string, jclass> classes;
    int find_class_calls = 0;
    int pushed_frames = 0;
    int popped_frames = 0;
    jvmtiPhase phase = JVMTI_PHASE_LIVE;
    bool phase_error = false;
    bool fail_push_frame = false;  // PushLocalFrame fails with OutOfMemoryError

    jclass mirror(FakeObject& obj) {
        FakeHandle& h = _handles[&obj];
        h.oop = &obj;
        return reinterpret_cast<jclass>(&h);
    }

    // Class unloading: the class is no longer among the loaded classes, and
    // the mirror's weak references are cleared.
    void collect(FakeObject& obj) {
        obj.collected = true;
        for (FakeWeak* w : _weaks) {
            if (w->referent == &obj) {
                w->referent = nullptr;
            }
        }
    }

private:
    // A fresh handle slot for the oop, the way NewLocalRef hands production a
    // plain local reference regardless of the incoming reference's encoding.
    jobject wrapLocal(void* oop) {
        _local_handles.push_back(FakeHandle{reinterpret_cast<FakeObject*>(oop)});
        return reinterpret_cast<jclass>(&_local_handles.back());
    }

    jobject resolve(jobject ref) {
        FakeWeak* w = reinterpret_cast<FakeWeak*>(ref);
        if (_weaks.count(w) != 0) {
            return reinterpret_cast<jobject>(w->referent);
        }
        // A handle resolves to its oop; the mirror field is read from there.
        // The map is keyed by oop, so match on the mapped handle's address.
        for (const auto& kv : _handles) {
            if (&kv.second == reinterpret_cast<FakeHandle*>(ref)) {
                return reinterpret_cast<jobject>(kv.second.oop);
            }
        }
        return ref;
    }

    static void checkNoException() {
        if (s_instance->exception_pending) {
            s_instance->calls_with_exception_pending++;
        }
    }
    static jweak JNICALL newWeakGlobalRef(JNIEnv*, jobject obj) {
        checkNoException();
        if (s_instance->fail_weak_refs) {
            s_instance->exception_pending = true;  // OutOfMemoryError
            return nullptr;
        }
        FakeWeak* w = new FakeWeak{reinterpret_cast<FakeObject*>(s_instance->resolve(obj))};
        s_instance->_weaks.insert(w);
        return reinterpret_cast<jweak>(w);
    }
    static void JNICALL deleteWeakGlobalRef(JNIEnv*, jweak) {}
    static jboolean JNICALL exceptionCheck(JNIEnv*) {
        return s_instance->exception_pending ? JNI_TRUE : JNI_FALSE;
    }
    static void JNICALL exceptionClear(JNIEnv*) { s_instance->exception_pending = false; }
    static jthrowable JNICALL exceptionOccurred(JNIEnv*) {
        return s_instance->exception_pending ? reinterpret_cast<jthrowable>(&s_instance->_throwable) : nullptr;
    }
    static jint JNICALL throwException(JNIEnv*, jthrowable) {
        s_instance->throws++;
        s_instance->exception_pending = true;
        return 0;
    }
    static jboolean JNICALL isSameObject(JNIEnv*, jobject a, jobject b) {
        checkNoException();
        return s_instance->resolve(a) == s_instance->resolve(b) ? JNI_TRUE : JNI_FALSE;
    }
    static jobject JNICALL newLocalRef(JNIEnv*, jobject ref) {
        checkNoException();
        s_instance->new_local_ref_calls++;
        return s_instance->wrapLocal(s_instance->resolve(ref));
    }
    static void JNICALL deleteLocalRef(JNIEnv*, jobject) {}
    static jclass JNICALL findClass(JNIEnv*, const char* name) {
        checkNoException();
        s_instance->find_class_calls++;
        auto it = s_instance->classes.find(name);
        if (it == s_instance->classes.end()) {
            s_instance->exception_pending = true;  // NoClassDefFoundError
            return nullptr;
        }
        return it->second;
    }
    static jint JNICALL pushLocalFrame(JNIEnv*, jint) {
        if (s_instance->fail_push_frame) {
            s_instance->exception_pending = true;
            return JNI_ERR;
        }
        s_instance->pushed_frames++;
        return JNI_OK;
    }
    static jobject JNICALL popLocalFrame(JNIEnv*, jobject result) {
        s_instance->popped_frames++;
        return result;
    }
    static jvmtiError JNICALL getPhase(jvmtiEnv*, jvmtiPhase* phase) {
        if (s_instance->phase_error) {
            return JVMTI_ERROR_INTERNAL;
        }
        *phase = s_instance->phase;
        return JVMTI_ERROR_NONE;
    }
    // A jmethodID preload (loadMethodIDsIfNeededImpl()); only the call is
    // recorded. Resolution never makes it: only a successful redefinition
    // preloads.
    static jvmtiError JNICALL getClassMethods(jvmtiEnv*, jclass, jint* count, jmethodID** methods) {
        s_instance->get_class_methods_calls++;
        *count = 0;
        *methods = nullptr;
        return JVMTI_ERROR_NONE;
    }
    // resolveLazily()'s anonymous-class signature lookup: returns a malloc'd
    // copy of mirror_signatures[mirror] when present, otherwise
    // JVMTI_ERROR_NOT_AVAILABLE so callers exercise the /0x<addr> fallback.
    static jvmtiError JNICALL getClassSignature(jvmtiEnv*, jclass mirror, char** sig, char** generic) {
        auto it = s_instance->mirror_signatures.find(mirror);
        if (it == s_instance->mirror_signatures.end()) {
            *sig = nullptr;
            *generic = nullptr;
            return JVMTI_ERROR_NOT_AVAILABLE;
        }
        size_t len = strlen(it->second);
        char* copy = static_cast<char*>(malloc(len + 1));
        memcpy(copy, it->second, len + 1);
        *sig = copy;
        *generic = nullptr;
        return JVMTI_ERROR_NONE;
    }
    // Deallocate must free: overrideWithJVMTISignature() releases the
    // GetClassSignature() buffers through it, and a leak sanitizer run fails
    // on a no-op.
    static jvmtiError JNICALL deallocate(jvmtiEnv*, unsigned char* mem) {
        free(mem);
        return JVMTI_ERROR_NONE;
    }
    static jvmtiError JNICALL getClassStatus(jvmtiEnv*, jclass, jint* status) {
        *status = JVMTI_CLASS_STATUS_PREPARED;
        return JVMTI_ERROR_NONE;
    }
    static jint JNICALL getEnv(JavaVM*, void** penv, jint) {
        *penv = &s_instance->_jni_env;
        return JNI_OK;
    }

    static FakeJvm* s_instance;

    JavaVM* _saved_vm;
    JNINativeInterface_ _jni_tbl{};
    JNIEnv_ _jni_env{};
    JNIInvokeInterface_ _vm_tbl{};
    JavaVM_ _vm{};
    jvmtiInterface_1_ _jvmti_tbl{};
    _jvmtiEnv _jvmti{};
    jvmtiEnv* _saved_jvmti = nullptr;
    std::set<FakeWeak*> _weaks;
    // Address-stable handle slots for the FakeObjects handed to production.
    std::map<FakeObject*, FakeHandle> _handles;
    // Local references created by newLocalRef(); deque keeps slots stable.
    std::deque<FakeHandle> _local_handles;
    int _throwable = 0;  // what ExceptionOccurred() returns
};
FakeJvm* FakeJvm::s_instance = nullptr;

} // namespace

class HotspotLazyResolveTest : public ::testing::Test {
protected:
    VMStructsTestAccessor _layout{LAYOUT};
    FakeJvm _jvm;
    FakeClass _cls;
    FakeObject _old_mirror{1};
    FakeObject _new_mirror{2};
    bool _saved_hotspot = false;
    bool _saved_force = true;
    int _saved_trace_id_offset = -1;
    jfieldID _saved_klass_field = nullptr;
    int _saved_klass_mirror_offset = -1;
    JVMSupportTestAccessor::LoadState _saved_state{};

    void SetUp() override {
        _saved_hotspot = VMTestAccessor::getHotspot();
        VMTestAccessor::setHotspot(true);
        // fromJavaClass_or_null() gates on _klass like production does:
        // VMStructs found the injected field.
        _saved_klass_field = VMStructsTestAccessor::getKlassField();
        VMStructsTestAccessor::setKlassField(reinterpret_cast<jfieldID>(1));
        // fromJavaClass_or_null() reads the mirror oop's Klass* field at this
        // offset instead of going through JNI.
        _saved_klass_mirror_offset = VMStructsTestAccessor::getKlassMirrorOffset();
        VMStructsTestAccessor::setKlassMirrorOffset((int)offsetof(FakeObject, klass));
        _saved_state = JVMSupportTestAccessor::getLoadState();
        JVMSupportTestAccessor::setLoadState(JVMSupportTestAccessor::LazyLoaded());
        // fillJavaFrame() only stores raw Method* frames when jmethodIDs are
        // not forced, which is how fjmethodid=lazy configures the profiler.
        _saved_force = ProfilerTestAccessor::getForceJmethodID(Profiler::instance());
        ProfilerTestAccessor::setForceJmethodID(Profiler::instance(), false);
        _saved_trace_id_offset = KlassTraceId::offset();
        KlassTraceId::setOffsetForTest((int)offsetof(FakeKlass, trace_id));
        // The redefinition hooks find the class through java.lang.Class.klass.
        _old_mirror.klass = _cls.klassPtr();
        _new_mirror.klass = _cls.klassPtr();
        // resolve() installs crash protection on the current ProfiledThread.
        ProfiledThread::initCurrentThread();
        ASSERT_NE(nullptr, ProfiledThread::current());
        HotspotSupportTestAccessor::setLazyUsed(true);
    }

    void TearDown() override {
        HotspotSupport::endDump();
        HotspotSupportTestAccessor::setLazyUsed(false);
        HotspotSupportTestAccessor::setRedefinitionsUntracked(false);
        HotspotSupportTestAccessor::registry().clear(_jvm.jni());
        ProfiledThread::release();
        KlassTraceId::setOffsetForTest(_saved_trace_id_offset);
        ProfilerTestAccessor::setForceJmethodID(Profiler::instance(), _saved_force);
        JVMSupportTestAccessor::setLoadState(_saved_state);
        VMStructsTestAccessor::setKlassField(_saved_klass_field);
        VMStructsTestAccessor::setKlassMirrorOffset(_saved_klass_mirror_offset);
        VMTestAccessor::setHotspot(_saved_hotspot);
    }

    // Classes loaded so far; collect() unloads them.
    std::vector<FakeObject*> _loaded;

    // A class is loaded: from now on it is among the classes a dump pins.
    void registerClass(FakeObject& mirror) {
        _loaded.push_back(&mirror);
    }

    // The class list of the current dump; like finishChunk()'s, it must stay
    // valid until the dump ends.
    std::vector<jclass> _dump_classes;

    // What Recording::finishChunk() does at the start of a dump: pins the
    // classes that are loaded now.
    void beginDump() {
        HotspotSupport::endDump();
        _dump_classes.clear();
        for (FakeObject* m : _loaded) {
            if (!m->collected) {
                _dump_classes.push_back(_jvm.mirror(*m));
            }
        }
        HotspotSupport::beginDump(_jvm.jni(), _dump_classes.data(), (int)_dump_classes.size());
    }

    // The old class is unloaded and a new class of the same shape is loaded at
    // the same Klass* and Method* addresses: its mirror is new, and so is the
    // trace ID JFR assigns at creation.
    void loadNewClassAtSameAddress() {
        _jvm.collect(_old_mirror);
        _cls.klass.trace_id = ((_cls.klass.trace_id >> 16) + 37) << 16;
        registerClass(_new_mirror);
    }

    // What walkVM stores for a frame of a class without a jmethodID yet,
    // inside a window like walkVM's.
    static void fillInWindow(ASGCT_CallFrame& frame, FrameTypeId type, int bci, const VMMethod* method) {
        ASSERT_TRUE(runInProtectedWindow(ProfiledThread::current(), [&] {
            HotspotSupport::fillJavaFrame(frame, type, bci, nullptr, method);
        }));
    }

    ASGCT_CallFrame sample() {
        ASGCT_CallFrame frame{};
        fillInWindow(frame, FRAME_JIT_COMPILED, 7, _cls.vmMethod());
        EXPECT_TRUE(FrameType::isRawPointer(frame.bci));
        return frame;
    }

    // What VM::RetransformClassesHook does around the original call.
    void redefine(bool succeeded) {
        HotspotSupportTestAccessor::beforeClassRedefinition(_jvm.jvmti(), _jvm.jni(), _jvm.mirror(_old_mirror));
        HotspotSupportTestAccessor::afterClassRedefinition(_jvm.jvmti(), _jvm.jni(), _jvm.mirror(_old_mirror),
                                                           succeeded);
    }

    // What Lookup::fillRawMethod() does with a raw frame in a dump that
    // starts now.
    bool resolve(const ASGCT_CallFrame& frame) {
        beginDump();
        ResolvedMethod result;
        return HotspotSupport::resolve(frame.method, frame.bci, result);
    }

    // Whether `frame` resolves, and to the names of the fake class's method.
    bool resolvesToSpin(const ASGCT_CallFrame& frame) {
        beginDump();
        ResolvedMethod result;
        return HotspotSupport::resolve(frame.method, frame.bci, result) &&
               strcmp(FakeClass::KLASS_NAME, result.klassName()) == 0 &&
               strcmp(FakeClass::METHOD_NAME, result.methodName()) == 0 &&
               strcmp(FakeClass::SIGNATURE, result.methodSignature()) == 0;
    }
};

// A hidden class gets the name JVMTI GetClassSignature() reports, so its
// frames are named the same with and without jmethodIDs; other names that
// merely contain a '+' are left alone. On JDK 24+, where the hidden flag is
// not readable, the name alone decides.
TEST_F(HotspotLazyResolveTest, HiddenClassNamedAsJvmtiSignature) {
    registerClass(_old_mirror);
    const struct { const char* vm_name; const char* expected; bool hidden; } cases[] = {
        {"a/Spin$$Lambda+0x8010a0", "a/Spin$$Lambda.0x8010a0", true},
        {"a/B+0x1+0x2f", "a/B+0x1.0x2f", true},
        {"a/Plus+Sign", "a/Plus+Sign", false},
        {"a/Spin+0x", "a/Spin+0x", false},
        {"a/Spin+0x12g", "a/Spin+0x12g", false},
    };
    int saved_version = VMTestAccessor::getHotspotVersion();
    VMTestAccessor::setHotspotVersion(25);
    beginDump();
    for (const auto& c : cases) {
        SCOPED_TRACE(c.vm_name);
        FakeClass::setSymbol(_cls.klass_name, c.vm_name);
        ASGCT_CallFrame frame = sample();
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        EXPECT_STREQ(c.expected, result.klassName());
        EXPECT_EQ(c.hidden, result.isHiddenClass());
        EXPECT_FALSE(result.hasAuthoritativeHiddenClass());
    }
    VMTestAccessor::setHotspotVersion(saved_version);
}

// Where the hidden flag is readable (JDK 15-23, Klass::_access_flags), only
// a class that has it is renamed: an ordinary class may be named
// "a/Plain+0x1234" too. Before JDK 15 there are no hidden classes.
TEST_F(HotspotLazyResolveTest, OnlyClassesFlaggedHiddenAreRenamed) {
    static const uint32_t JVM_ACC_IS_HIDDEN_CLASS = 0x04000000;
    registerClass(_old_mirror);
    FakeClass::setSymbol(_cls.klass_name, "a/Plain+0x1234");
    const struct { int version; uint32_t flags; const char* expected; bool hidden; bool auth; } cases[] = {
        {21, 0, "a/Plain+0x1234", false, true},
        {21, JVM_ACC_IS_HIDDEN_CLASS, "a/Plain.0x1234", true, true},
        {17, JVM_ACC_IS_HIDDEN_CLASS, "a/Plain.0x1234", true, true},
        {23, 0, "a/Plain+0x1234", false, true},
        {11, JVM_ACC_IS_HIDDEN_CLASS, "a/Plain+0x1234", false, true},
        // Boundaries: JDK 14 must not consult Klass::_access_flags (it uses
        // _misc_flags, unset here); JDK 15 is the first version that does.
        {14, JVM_ACC_IS_HIDDEN_CLASS, "a/Plain+0x1234", false, true},
        {15, JVM_ACC_IS_HIDDEN_CLASS, "a/Plain.0x1234", true, true},
    };
    int saved_version = VMTestAccessor::getHotspotVersion();
    beginDump();
    for (const auto& c : cases) {
        SCOPED_TRACE(testing::Message() << "JDK " << c.version << " flags " << c.flags);
        VMTestAccessor::setHotspotVersion(c.version);
        _cls.klass.access_flags = c.flags;
        ASGCT_CallFrame frame = sample();
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        EXPECT_STREQ(c.expected, result.klassName());
        EXPECT_EQ(c.hidden, result.isHiddenClass());
        EXPECT_EQ(c.auth, result.hasAuthoritativeHiddenClass());
    }
    _cls.klass.access_flags = 0;
    VMTestAccessor::setHotspotVersion(saved_version);
}

// On JDK 11-14, VM anonymous classes lack a "/<hash>" suffix in Klass::_name;
// InstanceKlass::_misc_flags & _misc_is_anonymous supplies an authoritative
// verdict. resolveLazily() names an anonymous class exactly as JVMTI
// GetClassSignature() reports it (InstanceKlass::signature_name()); when
// JVMTI cannot provide one, the Klass::external_name() form "/0x<klass_addr>"
// keeps classes sharing Klass::_name distinct.
TEST_F(HotspotLazyResolveTest, Jdk11AnonymousKlassDetectedViaMiscFlags) {
    static constexpr uint16_t MISC_IS_ANONYMOUS = 1 << 5;
    // A second anonymous class with its own mirror, so the per-mirror JVMTI
    // signature mapping (Klass* -> mirror table slot) can be asserted.
    FakeClass second_cls;
    FakeClass::setSymbol(second_cls.klass_name, "a/Spin$$Lambda$2");
    FakeObject second_mirror{7, second_cls.klassPtr(), false};
    second_cls.klass.trace_id = (uint64_t)3000 << 16;
    registerClass(_old_mirror);
    registerClass(second_mirror);
    FakeClass::setSymbol(_cls.klass_name, "a/Spin$$Lambda$1");
    int saved_version = VMTestAccessor::getHotspotVersion();
    VMTestAccessor::setHotspotVersion(11);
    beginDump();

    _cls.klass.misc_flags = 0;
    {
        ASGCT_CallFrame frame = sample();
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        EXPECT_STREQ("a/Spin$$Lambda$1", result.klassName());
        EXPECT_FALSE(result.isHiddenClass());
        EXPECT_TRUE(result.hasAuthoritativeHiddenClass());
    }

    char expected_anon[64];
    snprintf(expected_anon, sizeof(expected_anon), "a/Spin$$Lambda$1/0x%0*" PRIxPTR,
             static_cast<int>(sizeof(uintptr_t) * 2),
             reinterpret_cast<uintptr_t>(_cls.klassPtr()));
    _cls.klass.misc_flags = MISC_IS_ANONYMOUS;
    {
        ASGCT_CallFrame frame = sample();
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        EXPECT_STREQ(expected_anon, result.klassName());
        EXPECT_TRUE(result.isHiddenClass());
        EXPECT_TRUE(result.hasAuthoritativeHiddenClass());
    }

    // GetClassSignature() available: its signature ("La/Spin$$Lambda$1/123;"
    // stripped) wins over the address fallback, and each registered mirror
    // gets its OWN signature (the dump maps Klass* -> mirror by table slot).
    second_cls.klass.misc_flags = MISC_IS_ANONYMOUS;
    _jvm.mirror_signatures[_jvm.mirror(_old_mirror)] = "La/Spin$$Lambda$1/123;";
    _jvm.mirror_signatures[_jvm.mirror(second_mirror)] = "La/Spin$$Lambda$2/456;";
    {
        ASGCT_CallFrame frame = sample();
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        EXPECT_STREQ("a/Spin$$Lambda$1/123", result.klassName());
        EXPECT_TRUE(result.isHiddenClass());
        EXPECT_TRUE(result.hasAuthoritativeHiddenClass());
    }
    {
        ASGCT_CallFrame frame{};
        fillInWindow(frame, FRAME_JIT_COMPILED, 7, second_cls.vmMethod());
        ASSERT_TRUE(FrameType::isRawPointer(frame.bci));
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        EXPECT_STREQ("a/Spin$$Lambda$2/456", result.klassName());
        EXPECT_TRUE(result.isHiddenClass());
        EXPECT_TRUE(result.hasAuthoritativeHiddenClass());
    }
    _jvm.mirror_signatures.clear();

    _cls.klass.misc_flags = 0;
    VMTestAccessor::setHotspotVersion(saved_version);
}

// The JVMTI-signature override switches between ResolvedMethod's inline
// klass-name buffer and the malloc'd long name exactly at MAX_KLASS_NAME_LEN:
// a stripped signature of MAX_KLASS_NAME_LEN - 1 characters stays inline, one
// of MAX_KLASS_NAME_LEN takes the malloc path, and both resolve to the same
// name.
TEST_F(HotspotLazyResolveTest, JvmtiSignatureNameAtInlineBufferBoundary) {
    static constexpr uint16_t MISC_IS_ANONYMOUS = 1 << 5;
    registerClass(_old_mirror);
    int saved_version = VMTestAccessor::getHotspotVersion();
    VMTestAccessor::setHotspotVersion(13);
    beginDump();

    const size_t lens[] = {ResolvedMethod::MAX_KLASS_NAME_LEN - 1,
                           ResolvedMethod::MAX_KLASS_NAME_LEN};
    for (size_t name_len : lens) {
        SCOPED_TRACE(name_len);
        std::string name = "a/";
        name.append(name_len - 2, 'x');
        std::string sig = "L" + name + ";";
        _jvm.mirror_signatures[_jvm.mirror(_old_mirror)] = sig.c_str();
        _cls.klass.misc_flags = MISC_IS_ANONYMOUS;
        ASGCT_CallFrame frame = sample();
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        EXPECT_STREQ(name.c_str(), result.klassName());
        EXPECT_TRUE(result.isHiddenClass());
        // The switch is >= MAX_KLASS_NAME_LEN, not >: the malloc'd long-name
        // buffer is used exactly at the boundary.
        EXPECT_EQ(name_len == ResolvedMethod::MAX_KLASS_NAME_LEN,
                  result.usesLongKlassName());
        _jvm.mirror_signatures.clear();
    }
    VMTestAccessor::setHotspotVersion(saved_version);
}

// JDK 12-16 renamed the misc bit to _misc_is_unsafe_anonymous; with that
// constant exported (and _misc_is_anonymous absent), VM anonymous classes are
// still detected and named.
TEST_F(HotspotLazyResolveTest, Jdk12To16UnsafeAnonymousKlassDetectedViaMiscFlags) {
    static constexpr uint16_t MISC_IS_UNSAFE_ANONYMOUS = 1 << 6;
    VMStructsTestAccessor::State state = LAYOUT;
    state.misc_is_anonymous = -1;
    state.misc_is_unsafe_anonymous = MISC_IS_UNSAFE_ANONYMOUS;
    VMStructsTestAccessor override_layout(state);

    registerClass(_old_mirror);
    FakeClass::setSymbol(_cls.klass_name, "a/Spin$$Lambda$1");
    int saved_version = VMTestAccessor::getHotspotVersion();
    VMTestAccessor::setHotspotVersion(13);
    beginDump();

    _cls.klass.misc_flags = MISC_IS_UNSAFE_ANONYMOUS;
    {
        ASGCT_CallFrame frame = sample();
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        char expected[64];
        snprintf(expected, sizeof(expected), "a/Spin$$Lambda$1/0x%0*" PRIxPTR,
                 static_cast<int>(sizeof(uintptr_t) * 2),
                 reinterpret_cast<uintptr_t>(_cls.klassPtr()));
        EXPECT_STREQ(expected, result.klassName());
        EXPECT_TRUE(result.isHiddenClass());
        EXPECT_TRUE(result.hasAuthoritativeHiddenClass());
    }

    _cls.klass.misc_flags = 0;
    {
        ASGCT_CallFrame frame = sample();
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        EXPECT_STREQ("a/Spin$$Lambda$1", result.klassName());
        EXPECT_FALSE(result.isHiddenClass());
    }

    VMTestAccessor::setHotspotVersion(saved_version);
}

// JDK 15-16 with an unreadable _misc_flags: the anonymous status is unknown,
// so readMethod() must not claim authority and must not rename the name
// either (renaming an ordinary class is corruption); the hidden status comes
// from the un-renamed name's heuristic.
TEST_F(HotspotLazyResolveTest, Jdk15UnknownAnonymousStatusKeepsNameFallback) {
    VMStructsTestAccessor::State no_misc = LAYOUT;
    no_misc.instance_klass_misc_flags = -1;
    VMStructsTestAccessor override_layout(no_misc);

    registerClass(_old_mirror);
    FakeClass::setSymbol(_cls.klass_name, "a/Spin+0x123");
    _cls.klass.access_flags = 0;
    int saved_version = VMTestAccessor::getHotspotVersion();
    VMTestAccessor::setHotspotVersion(16);
    beginDump();

    ASGCT_CallFrame frame = sample();
    ResolvedMethod result;
    ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
    EXPECT_STREQ("a/Spin+0x123", result.klassName());
    EXPECT_FALSE(result.isHiddenClass());
    EXPECT_FALSE(result.hasAuthoritativeHiddenClass());

    // A non-hidden-shaped name stays non-hidden without an authoritative verdict.
    FakeClass::setSymbol(_cls.klass_name, "com/example/Spin");
    frame = sample();
    ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
    EXPECT_STREQ("com/example/Spin", result.klassName());
    EXPECT_FALSE(result.isHiddenClass());
    EXPECT_FALSE(result.hasAuthoritativeHiddenClass());

    VMTestAccessor::setHotspotVersion(saved_version);
}

// buildDumpClasses() must skip mirror reads under checked JNI until the
// startup check passes: the dump pins nothing (so lazy frames resolve as
// unknown), counted in vm_mirror_read_skipped.
TEST_F(HotspotLazyResolveTest, BeginDumpSkipsPinningUnderUnverifiedCheckedJni) {
    registerClass(_old_mirror);
    VMStructsTestAccessor::State checked = LAYOUT;
    checked.check_jni_calls = true;
    VMStructsTestAccessor override_layout(checked);
    beginDump();
    long long null_reads = Counters::getCounter(VM_MIRROR_READ_SKIPPED);
    ASGCT_CallFrame frame = sample();
    ResolvedMethod result;
    EXPECT_FALSE(HotspotSupport::resolve(frame.method, frame.bci, result));
    // The skipped pinning is not silent: one class, one gated skip.
    EXPECT_EQ(null_reads + 1, Counters::getCounter(VM_MIRROR_READ_SKIPPED));
}

// Once verifyCheckedMirrorRead() has passed, checked JNI pins and resolves
// like unchecked JNI.
TEST_F(HotspotLazyResolveTest, BeginDumpPinsUnderVerifiedCheckedJni) {
    registerClass(_old_mirror);
    VMStructsTestAccessor::State checked = LAYOUT;
    checked.check_jni_calls = true;
    checked.checked_mirror_read_verified = true;
    VMStructsTestAccessor override_layout(checked);
    beginDump();
    long long skipped = Counters::getCounter(VM_MIRROR_READ_SKIPPED);
    ASGCT_CallFrame frame = sample();
    ResolvedMethod result;
    ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
    EXPECT_STREQ(FakeClass::KLASS_NAME, result.klassName());
    EXPECT_EQ(skipped, Counters::getCounter(VM_MIRROR_READ_SKIPPED));
}

// verifyCheckedMirrorRead(): java.lang.Object and java.lang.String mirrors,
// each with a Klass* whose name the test controls.
class CheckedMirrorReadTest : public HotspotLazyResolveTest {
protected:
    FakeClass _object_cls;
    FakeClass _string_cls;
    FakeObject _object_mirror{10};
    FakeObject _string_mirror{11};
    VMStructsTestAccessor::State _checked = checkedLayout();
    VMStructsTestAccessor _checked_layout{_checked};

    static VMStructsTestAccessor::State checkedLayout() {
        VMStructsTestAccessor::State checked = LAYOUT;
        checked.check_jni_calls = true;
        return checked;
    }

    void SetUp() override {
        HotspotLazyResolveTest::SetUp();
        FakeClass::setSymbol(_object_cls.klass_name, "java/lang/Object");
        FakeClass::setSymbol(_string_cls.klass_name, "java/lang/String");
        _object_mirror.klass = _object_cls.klassPtr();
        _string_mirror.klass = _string_cls.klassPtr();
        _jvm.classes["java/lang/Object"] = _jvm.mirror(_object_mirror);
        _jvm.classes["java/lang/String"] = _jvm.mirror(_string_mirror);
    }

    const void* read(FakeObject& mirror) {
        return VMKlass::fromJavaClass_or_null(_jvm.mirror(mirror));
    }
};

TEST_F(CheckedMirrorReadTest, MatchingNamesEnableReads) {
    EXPECT_EQ(nullptr, read(_object_mirror));
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    EXPECT_TRUE(VMStructsTestAccessor::getCheckedMirrorReadVerified());
    EXPECT_EQ(_object_cls.klassPtr(), read(_object_mirror));
    EXPECT_EQ(2, _jvm.find_class_calls);
    EXPECT_EQ(1, _jvm.pushed_frames);
    EXPECT_EQ(1, _jvm.popped_frames);
}

// A read that lands on the wrong class keeps the skip; String is checked too,
// so a read that always yields the same Klass* fails.
TEST_F(CheckedMirrorReadTest, WrongClassKeepsSkip) {
    FakeClass::setSymbol(_string_cls.klass_name, "java/lang/Object");
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    EXPECT_FALSE(VMStructsTestAccessor::getCheckedMirrorReadVerified());
    EXPECT_EQ(nullptr, read(_object_mirror));
    EXPECT_EQ(1, _jvm.popped_frames);
}

// A same-length name with different bytes must fail the comparison.
TEST_F(CheckedMirrorReadTest, SameLengthDifferentNameKeepsSkip) {
    FakeClass::setSymbol(_object_cls.klass_name, "java/lang/Obxect");
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    EXPECT_FALSE(VMStructsTestAccessor::getCheckedMirrorReadVerified());
}

// FindClass needs the live phase; the check under Agent_OnLoad waits for VMInit.
TEST_F(CheckedMirrorReadTest, WaitsForLivePhase) {
    _jvm.phase = JVMTI_PHASE_ONLOAD;
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    EXPECT_FALSE(VMStructsTestAccessor::getCheckedMirrorReadVerified());
    EXPECT_EQ(0, _jvm.find_class_calls);
    _jvm.phase = JVMTI_PHASE_LIVE;
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    EXPECT_TRUE(VMStructsTestAccessor::getCheckedMirrorReadVerified());
    EXPECT_EQ(2, _jvm.find_class_calls);
}

// A failed FindClass leaves no pending exception behind.
TEST_F(CheckedMirrorReadTest, MissingClassClearsException) {
    _jvm.classes.erase("java/lang/String");
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    EXPECT_FALSE(VMStructsTestAccessor::getCheckedMirrorReadVerified());
    EXPECT_FALSE(_jvm.exception_pending);
    EXPECT_EQ(0, _jvm.calls_with_exception_pending);
    EXPECT_EQ(1, _jvm.popped_frames);
}

// One check per process: a failure is not retried, so it warns once.
TEST_F(CheckedMirrorReadTest, RunsOncePerProcess) {
    FakeClass::setSymbol(_string_cls.klass_name, "java/lang/Object");
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    FakeClass::setSymbol(_string_cls.klass_name, "java/lang/String");
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    EXPECT_FALSE(VMStructsTestAccessor::getCheckedMirrorReadVerified());
    EXPECT_EQ(2, _jvm.find_class_calls);
}

TEST_F(CheckedMirrorReadTest, FailedPushLocalFrameClearsException) {
    _jvm.fail_push_frame = true;
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    EXPECT_FALSE(VMStructsTestAccessor::getCheckedMirrorReadVerified());
    EXPECT_FALSE(_jvm.exception_pending);
    EXPECT_EQ(0, _jvm.find_class_calls);
    EXPECT_EQ(0, _jvm.popped_frames);
}

// Missing environments, a failed phase query or an unknown mirror or name
// layout make no JNI calls and leave the check for a later VM::ready().
TEST_F(CheckedMirrorReadTest, UnusableEnvironmentSkipsCheck) {
    VMKlass::verifyCheckedMirrorRead(nullptr, _jvm.jni());
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), nullptr);
    _jvm.phase_error = true;
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    _jvm.phase_error = false;
    int saved_offset = VMStructsTestAccessor::getKlassMirrorOffset();
    VMStructsTestAccessor::setKlassMirrorOffset(-1);
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    VMStructsTestAccessor::setKlassMirrorOffset(saved_offset);
    for (int field = 0; field < 3; field++) {
        VMStructsTestAccessor::State no_names = _checked;
        (field == 0 ? no_names.klass_name : field == 1 ? no_names.symbol_length : no_names.symbol_body) = -1;
        VMStructsTestAccessor override_layout(no_names);
        VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    }
    EXPECT_EQ(0, _jvm.find_class_calls);
    EXPECT_EQ(0, _jvm.pushed_frames);
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    EXPECT_TRUE(VMStructsTestAccessor::getCheckedMirrorReadVerified());
}

TEST_F(CheckedMirrorReadTest, MissingClassNameKeepsSkip) {
    _object_cls.klass.name = nullptr;
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    EXPECT_FALSE(VMStructsTestAccessor::getCheckedMirrorReadVerified());
}

// Unchecked JNI reads without the check, so it makes no JNI calls.
TEST_F(CheckedMirrorReadTest, UncheckedJniSkipsCheck) {
    VMStructsTestAccessor::setCheckJniCalls(false);
    VMKlass::verifyCheckedMirrorRead(_jvm.jvmti(), _jvm.jni());
    EXPECT_EQ(0, _jvm.find_class_calls);
    EXPECT_FALSE(VMStructsTestAccessor::getCheckedMirrorReadVerified());
    EXPECT_EQ(_object_cls.klassPtr(), read(_object_mirror));
}

// With CheckJNICalls flagged and no verified mirror read, tryIsHiddenClass
// bails out before the mirror read so callers fall back to isHiddenClassName().
TEST_F(HotspotLazyResolveTest, TryIsHiddenClassSkipsJniUnderCheckedJni) {
    static constexpr uint32_t JVM_ACC_IS_HIDDEN_CLASS = 0x04000000;
    jclass mirror = _jvm.mirror(_old_mirror);
    int saved_version = VMTestAccessor::getHotspotVersion();
    jfieldID saved_klass_field = VMStructsTestAccessor::getKlassField();
    bool saved_check_jni = VMStructsTestAccessor::getCheckJniCalls();

    VMStructsTestAccessor::setKlassField(reinterpret_cast<jfieldID>(1));
    VMStructsTestAccessor::setCheckJniCalls(true);
    VMTestAccessor::setHotspotVersion(11);
    _cls.klass.access_flags = JVM_ACC_IS_HIDDEN_CLASS;
    bool hidden = true;
    // Passing nullptr JNIEnv* proves the guard returns before any JNI call.
    EXPECT_FALSE(JVMSupport::tryIsHiddenClass(nullptr, mirror, &hidden));

    VMTestAccessor::setHotspotVersion(21);
    EXPECT_FALSE(JVMSupport::tryIsHiddenClass(nullptr, mirror, &hidden));

    // A verified read gives the authoritative answer under checked JNI too.
    bool saved_verified = VMStructsTestAccessor::getCheckedMirrorReadVerified();
    VMStructsTestAccessor::setCheckedMirrorReadVerified(true);
    hidden = false;
    EXPECT_TRUE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));
    EXPECT_TRUE(hidden);
    VMStructsTestAccessor::setCheckedMirrorReadVerified(saved_verified);

    _cls.klass.access_flags = 0;
    VMStructsTestAccessor::setCheckJniCalls(saved_check_jni);
    VMStructsTestAccessor::setKlassField(saved_klass_field);
    VMTestAccessor::setHotspotVersion(saved_version);
}

// JVMSupport::tryIsHiddenClass() (the jmethodID resolution path): authoritative
// on HotSpot JDK 11-14 (_misc_flags anonymous) and JDK 15-23 (_access_flags,
// with JDK 15-16 also reading the unsafe-anonymous misc bit), falls back on
// JDK 8-10, JDK 24+, non-HotSpot VMs, or when _klass field id is unavailable.
TEST_F(HotspotLazyResolveTest, TryIsHiddenClassViaJClassMirror) {
    static constexpr uint32_t JVM_ACC_IS_HIDDEN_CLASS = 0x04000000;
    static constexpr uint16_t MISC_IS_ANONYMOUS = 1 << 5;
    jclass mirror = _jvm.mirror(_old_mirror);
    int saved_version = VMTestAccessor::getHotspotVersion();
    jfieldID saved_klass_field = VMStructsTestAccessor::getKlassField();

    // Without _klass initialized, must return false without touching JNI.
    VMStructsTestAccessor::setKlassField(nullptr);
    VMTestAccessor::setHotspotVersion(21);
    _cls.klass.access_flags = JVM_ACC_IS_HIDDEN_CLASS;
    bool hidden = true;
    EXPECT_FALSE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));

    // With _klass initialized: JDK 15-23 reads Klass::_access_flags.
    VMStructsTestAccessor::setKlassField(reinterpret_cast<jfieldID>(1));
    EXPECT_TRUE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));
    EXPECT_TRUE(hidden);

    _cls.klass.access_flags = 0;
    EXPECT_TRUE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));
    EXPECT_FALSE(hidden);

    // JDK 11-14 reads InstanceKlass::_misc_flags & _misc_is_anonymous.
    VMTestAccessor::setHotspotVersion(11);
    _cls.klass.misc_flags = MISC_IS_ANONYMOUS;
    EXPECT_TRUE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));
    EXPECT_TRUE(hidden);

    _cls.klass.misc_flags = 0;
    EXPECT_TRUE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));
    EXPECT_FALSE(hidden);

    // JDK 14 is the upper edge of the _misc_flags range: _access_flags must
    // not be consulted there, while JDK 15 is the first to read it.
    _cls.klass.access_flags = JVM_ACC_IS_HIDDEN_CLASS;
    _cls.klass.misc_flags = 0;
    VMTestAccessor::setHotspotVersion(14);
    EXPECT_TRUE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));
    EXPECT_FALSE(hidden);
    _cls.klass.misc_flags = MISC_IS_ANONYMOUS;
    _cls.klass.access_flags = 0;
    EXPECT_TRUE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));
    EXPECT_TRUE(hidden);
    VMTestAccessor::setHotspotVersion(15);
    // JDK 15-16: _misc_is_unsafe_anonymous marks a hidden class too, even
    // without the JVM_ACC_IS_HIDDEN_CLASS access flag.
    EXPECT_TRUE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));
    EXPECT_TRUE(hidden);
    _cls.klass.misc_flags = 0;
    EXPECT_TRUE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));
    EXPECT_FALSE(hidden);

    // JDK 15-16 with an unreadable _misc_flags offset: the secondary check
    // cannot decide, so tryIsHiddenClass must return false (unknown) instead
    // of an authoritative false, letting callers keep the name fallback.
    VMStructsTestAccessor::State no_misc = LAYOUT;
    no_misc.instance_klass_misc_flags = -1;
    {
        VMStructsTestAccessor override_layout(no_misc);
        _cls.klass.misc_flags = MISC_IS_ANONYMOUS;
        EXPECT_FALSE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));
    }

    // JDK 24+ and JDK 8 cannot decide via VMStructs -> false (use name fallback).
    _cls.klass.access_flags = JVM_ACC_IS_HIDDEN_CLASS;
    _cls.klass.misc_flags = MISC_IS_ANONYMOUS;
    VMTestAccessor::setHotspotVersion(24);
    EXPECT_FALSE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));
    VMTestAccessor::setHotspotVersion(8);
    EXPECT_FALSE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));

    // Non-HotSpot VM always falls back.
    VMTestAccessor::setHotspotVersion(21);
    VMTestAccessor::setHotspot(false);
    EXPECT_FALSE(JVMSupport::tryIsHiddenClass(_jvm.jni(), mirror, &hidden));
    VMTestAccessor::setHotspot(true);

    // Null jclass mirror must safely return false.
    EXPECT_FALSE(JVMSupport::tryIsHiddenClass(_jvm.jni(), nullptr, &hidden));

    _cls.klass.access_flags = 0;
    _cls.klass.misc_flags = 0;
    VMStructsTestAccessor::setKlassField(saved_klass_field);
    VMTestAccessor::setHotspotVersion(saved_version);
}

// End-to-end Lookup::resolveMethod() -> fillRawMethod() -> recordClassHidden()
// check: when VMStructs disagrees with isHiddenClassName(), the override is
// recorded into ClassHiddenOverrides and honored by a subsequent chunk's Lookup.
TEST_F(HotspotLazyResolveTest, LookupRecordsAuthoritativeClassHiddenOverrides) {
    static constexpr uint32_t JVM_ACC_IS_HIDDEN_CLASS = 0x04000000;
    registerClass(_old_mirror);
    int saved_version = VMTestAccessor::getHotspotVersion();
    // Case 2's "/<digits>" name only counts as hidden-shaped below JDK 17;
    // pin the version instead of relying on the gtest default of 0.
    int saved_java_version = VMTestAccessor::getJavaVersion();
    VMTestAccessor::setJavaVersion(11);
    beginDump();

    MethodMap method_map;
    StringDictionary classes;
    ClassHiddenOverrides class_hidden;

    // Case 1: JDK 21 hidden class whose name does not match isHiddenClassName(),
    // so name fallback says false while VMStructs (JVM_ACC_IS_HIDDEN_CLASS) says true.
    VMTestAccessor::setHotspotVersion(21);
    FakeClass::setSymbol(_cls.klass_name, "a/CustomHidden");
    _cls.klass.access_flags = JVM_ACC_IS_HIDDEN_CLASS;
    {
        Lookup chunk1(/*rec=*/nullptr, &method_map, &classes, &class_hidden);
        ASGCT_CallFrame frame = sample();
        MethodInfo* mi = chunk1.resolveMethod(frame);
        ASSERT_NE(nullptr, mi);
        EXPECT_TRUE(mi->isHidden());
        bool override_value = true;
        ASSERT_TRUE(class_hidden.find(mi->_class, &override_value));
        EXPECT_TRUE(override_value);

        // Subsequent chunk where the class stays in _class_map without resampling.
        Lookup chunk2(/*rec=*/nullptr, &method_map, &classes, &class_hidden);
        EXPECT_TRUE(chunk2.isClassHidden(mi->_class, "a/CustomHidden"));

        // A later authoritative verdict that agrees with the heuristic erases
        // the stale override: the id is re-interned by same-named classes, so
        // first-wins would pin the new class to the old verdict.
        _cls.klass.access_flags = 0;
        mi->_mark = false;  // writeMethodEntry() clears it after each chunk
        Lookup chunk3(/*rec=*/nullptr, &method_map, &classes, &class_hidden);
        ASGCT_CallFrame refilled = sample();
        MethodInfo* mi3 = chunk3.resolveMethod(refilled);
        ASSERT_NE(nullptr, mi3);
        EXPECT_FALSE(mi3->isHidden());
        bool erased_value = true;
        EXPECT_FALSE(class_hidden.find(mi3->_class, &erased_value));
        EXPECT_FALSE(chunk3.isClassHidden(mi3->_class, "a/CustomHidden"));

        // Erasing an absent id removes nothing: a neighbouring override and
        // the boundary guard must both survive.
        class_hidden.erase(mi3->_class + 1);
        class_hidden.set(mi3->_class + 2, true);
        class_hidden.erase(mi3->_class + 1);
        bool neighbour_value = false;
        EXPECT_TRUE(class_hidden.find(mi3->_class + 2, &neighbour_value));
        EXPECT_TRUE(neighbour_value);
        EXPECT_FALSE(class_hidden.find(mi3->_class + 1, &neighbour_value));
    }

    // Case 2: JDK 21 ordinary class whose name matches "/<digits>", so name
    // fallback says true while VMStructs (access_flags=0) says false.
    VMTestAccessor::setHotspotVersion(21);
    FakeClass::setSymbol(_cls.klass_name, "a/123");
    _cls.klass.access_flags = 0;
    _cls.klass.misc_flags = 0;
    {
        Lookup chunk1(/*rec=*/nullptr, &method_map, &classes, &class_hidden);
        ASGCT_CallFrame frame = sample();
        MethodInfo* mi = chunk1.resolveMethod(frame);
        ASSERT_NE(nullptr, mi);
        EXPECT_FALSE(mi->isHidden());
        bool override_value = true;
        ASSERT_TRUE(class_hidden.find(mi->_class, &override_value));
        EXPECT_FALSE(override_value);

        Lookup chunk2(/*rec=*/nullptr, &method_map, &classes, &class_hidden);
        EXPECT_FALSE(chunk2.isClassHidden(mi->_class, "a/123"));
    }

    _cls.klass.misc_flags = 0;
    _cls.klass.access_flags = 0;
    VMTestAccessor::setJavaVersion(saved_java_version);
    VMTestAccessor::setHotspotVersion(saved_version);
}

// JDK 11-14 lazy mode: anonymous and ordinary classes sharing raw Klass::_name
// must get distinct _classes IDs (via "/0x<klass_addr>") so both coexist in
// one chunk with accurate Method.hidden and Class.hidden flags.
TEST_F(HotspotLazyResolveTest, Jdk11AnonymousAndOrdinaryClassesWithSameRawNameStayDistinct) {
    static constexpr uint16_t MISC_IS_ANONYMOUS = 1 << 5;
    FakeClass anon_cls;
    FakeObject anon_mirror = {3, anon_cls.klassPtr(), false};
    anon_cls.klass.trace_id = (uint64_t)2000 << 16;

    FakeClass::setSymbol(_cls.klass_name, "a/Shared");
    FakeClass::setSymbol(anon_cls.klass_name, "a/Shared");
    _cls.klass.misc_flags = 0;
    anon_cls.klass.misc_flags = MISC_IS_ANONYMOUS;

    registerClass(_old_mirror);
    registerClass(anon_mirror);
    int saved_version = VMTestAccessor::getHotspotVersion();
    VMTestAccessor::setHotspotVersion(11);
    beginDump();

    ASGCT_CallFrame anon_frame{};
    fillInWindow(anon_frame, FRAME_JIT_COMPILED, 7, anon_cls.vmMethod());
    ASSERT_TRUE(FrameType::isRawPointer(anon_frame.bci));
    ASGCT_CallFrame ordinary_frame = sample();

    MethodMap method_map;
    StringDictionary classes;
    ClassHiddenOverrides class_hidden;

    char expected_anon[64];
    snprintf(expected_anon, sizeof(expected_anon), "a/Shared/0x%0*" PRIxPTR,
             static_cast<int>(sizeof(uintptr_t) * 2),
             reinterpret_cast<uintptr_t>(anon_cls.klassPtr()));

    // Resolve the anonymous copy BEFORE the ordinary class (the collision order
    // that previously poisoned the shared class_id with hidden=true).
    Lookup chunk1(/*rec=*/nullptr, &method_map, &classes, &class_hidden);
    MethodInfo* anon_mi = chunk1.resolveMethod(anon_frame);
    ASSERT_NE(nullptr, anon_mi);
    MethodInfo* ordinary_mi = chunk1.resolveMethod(ordinary_frame);
    ASSERT_NE(nullptr, ordinary_mi);

    EXPECT_NE(anon_mi->_class, ordinary_mi->_class);
    EXPECT_TRUE(anon_mi->isHidden());
    EXPECT_FALSE(ordinary_mi->isHidden());
    EXPECT_TRUE(chunk1.isClassHidden(anon_mi->_class, expected_anon));
    EXPECT_FALSE(chunk1.isClassHidden(ordinary_mi->_class, "a/Shared"));

    // Subsequent chunk keeps the same verdicts for both class entries.
    Lookup chunk2(/*rec=*/nullptr, &method_map, &classes, &class_hidden);
    EXPECT_TRUE(chunk2.isClassHidden(anon_mi->_class, expected_anon));
    EXPECT_FALSE(chunk2.isClassHidden(ordinary_mi->_class, "a/Shared"));

    // Long class names exercising both inline->heap (1015 + 19 >= 1024) and
    // heap->heap (1100 >= 1024) paths in useAnonymousClassSignatureName().
    struct LongFakeSymbol {
        uint16_t length;
        char body[1200];
    } long_sym{};
    FakeSymbol* saved_name = anon_cls.klass.name;
    anon_cls.klass.name = reinterpret_cast<FakeSymbol*>(&long_sym);
    for (size_t len : {size_t{1015}, size_t{1100}}) {
        std::string long_name(len, 'x');
        long_name[0] = 'a';
        long_name[1] = '/';
        long_sym.length = static_cast<uint16_t>(long_name.size());
        memcpy(long_sym.body, long_name.data(), long_sym.length);
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(anon_frame.method, anon_frame.bci, result));
        char suffix[32];
        snprintf(suffix, sizeof(suffix), "/0x%0*" PRIxPTR,
                 static_cast<int>(sizeof(uintptr_t) * 2),
                 reinterpret_cast<uintptr_t>(anon_cls.klassPtr()));
        EXPECT_EQ(long_name + suffix, std::string(result.klassName()));
        EXPECT_TRUE(result.isHiddenClass());
    }
    anon_cls.klass.name = saved_name;
    VMTestAccessor::setHotspotVersion(saved_version);
}

// BCI_VTABLE_RECEIVER* stores a raw Klass::_name VMSymbol*. Only the
// confirmed-hidden state renames "+0x<hex>" to ".0x<hex>" so it shares the
// ordinary method frame's class ID; an ordinary or 15-23-unknown receiver
// keeps the raw name (renaming an ordinary class whose own name ends in
// "+0x<hex>" would corrupt it and break its join with the JVMTI-sourced
// class record), while a 24+-unknown receiver renames (name shape is the only
// signal there) — and Method.hidden for the unknown state comes from the
// name heuristic.
TEST_F(HotspotLazyResolveTest, VTableReceiverNormalizesHiddenClassNames) {
    static constexpr uint32_t JVM_ACC_IS_HIDDEN_CLASS = 0x04000000;
    FakeClass::setSymbol(_cls.klass_name, "app/Work$$Lambda+0x123");
    _cls.klass.access_flags = JVM_ACC_IS_HIDDEN_CLASS;
    registerClass(_old_mirror);

    int saved_version = VMTestAccessor::getHotspotVersion();
    VMTestAccessor::setHotspotVersion(21);
    beginDump();

    MethodMap method_map;
    StringDictionary classes;
    ClassHiddenOverrides class_hidden;
    Lookup lookup(/*rec=*/nullptr, &method_map, &classes, &class_hidden);

    auto resolveVtable = [&](const void* sym, jint bci = BCI_VTABLE_RECEIVER) {
        ASGCT_CallFrame frame{};
        frame.bci = bci;
        frame.method_id = reinterpret_cast<jmethodID>(const_cast<void*>(sym));
        return lookup.resolveMethod(frame);
    };

    // Resolve the UNKNOWN-state receiver BEFORE the ordinary method frame:
    // a 15-23 unknown receiver keeps its raw name, so it does not join the
    // hidden method frame's normalized class entry (the accepted 15-23
    // unreadable-flags gap; JDK 24+ unknown receivers rename, see below).
    MethodInfo* vtable_mi = resolveVtable(&_cls.klass_name);
    ASSERT_NE(nullptr, vtable_mi);

    ASGCT_CallFrame method_frame = sample();
    MethodInfo* method_mi = lookup.resolveMethod(method_frame);
    ASSERT_NE(nullptr, method_mi);

    EXPECT_NE(vtable_mi->_class, method_mi->_class);
    EXPECT_TRUE(method_mi->isHidden());
    // The unknown state's Method.hidden comes from the name heuristic on the
    // stored name; "+0x<hex>" is not a hidden shape.
    EXPECT_FALSE(vtable_mi->isHidden());

    // An unknown receiver whose stored name IS a hidden shape (dot form) is
    // flagged hidden by the same heuristic.
    FakeSymbol dot_sym{};
    FakeClass::setSymbol(dot_sym, "app/Dotted.0x7");
    MethodInfo* dot_mi = resolveVtable(&dot_sym);
    ASSERT_NE(nullptr, dot_mi);
    EXPECT_TRUE(dot_mi->isHidden());

    // The HIDDEN bci must get its own row: a distinct symbol, so the row
    // filling below is not shared with the unknown-state receiver above.
    FakeSymbol hidden2_sym{};
    FakeClass::setSymbol(hidden2_sym, "app/Hidden2+0x9");
    MethodInfo* hidden2_mi = resolveVtable(&hidden2_sym, BCI_VTABLE_RECEIVER_HIDDEN);
    ASSERT_NE(nullptr, hidden2_mi);
    EXPECT_TRUE(hidden2_mi->isHidden());

    // LambdaForm$MH+0x... collapses to LambdaForm$MH without leaking the raw name.
    struct WideFakeSymbol {
        uint16_t length;
        char body[64];
    } lf_sym{};
    const char lf_name[] = "java/lang/invoke/LambdaForm$MH+0x456";
    lf_sym.length = static_cast<uint16_t>(sizeof(lf_name) - 1);
    memcpy(lf_sym.body, lf_name, lf_sym.length);
    MethodInfo* lf_mi = resolveVtable(&lf_sym);
    ASSERT_NE(nullptr, lf_mi);

    // Ordinary receiver stays non-hidden.
    FakeSymbol ordinary_sym{};
    FakeClass::setSymbol(ordinary_sym, "app/Work");
    MethodInfo* ordinary_mi = resolveVtable(&ordinary_sym);
    ASSERT_NE(nullptr, ordinary_mi);

    // An ordinary receiver whose own raw name ends in "+0x<hex>" must keep
    // that name (BCI_VTABLE_RECEIVER_ORDINARY): renaming it would break the
    // join with its JVMTI-sourced class record. The dot-form name makes the
    // ORDINARY arm's false verdict observable against entry.hidden (whose
    // name heuristic would say true).
    FakeSymbol odd_sym{};
    FakeClass::setSymbol(odd_sym, "app/Odd.0x42");
    MethodInfo* odd_mi = resolveVtable(&odd_sym, BCI_VTABLE_RECEIVER_ORDINARY);
    ASSERT_NE(nullptr, odd_mi);
    EXPECT_FALSE(odd_mi->isHidden());

    std::map<u32, const char*> collected;
    classes.standby()->collect(collected);
    // 8 entries: resolveMethod()'s "" class for _unknown_method + 7 receivers
    // and method frames.
    EXPECT_EQ(8u, collected.size());
    EXPECT_STREQ("app/Work$$Lambda+0x123", collected[vtable_mi->_class]);
    EXPECT_FALSE(lookup.isClassHidden(vtable_mi->_class, collected[vtable_mi->_class]));
    EXPECT_STREQ("app/Work$$Lambda.0x123", collected[method_mi->_class]);
    EXPECT_TRUE(lookup.isClassHidden(method_mi->_class, collected[method_mi->_class]));
    EXPECT_STREQ("app/Dotted.0x7", collected[dot_mi->_class]);
    EXPECT_TRUE(lookup.isClassHidden(dot_mi->_class, collected[dot_mi->_class]));
    EXPECT_STREQ("java/lang/invoke/LambdaForm$MH", collected[lf_mi->_class]);
    EXPECT_TRUE(lookup.isClassHidden(lf_mi->_class, collected[lf_mi->_class]));
    EXPECT_STREQ("app/Work", collected[ordinary_mi->_class]);
    EXPECT_FALSE(lookup.isClassHidden(ordinary_mi->_class, collected[ordinary_mi->_class]));
    EXPECT_STREQ("app/Hidden2.0x9", collected[hidden2_mi->_class]);
    EXPECT_TRUE(lookup.isClassHidden(hidden2_mi->_class, collected[hidden2_mi->_class]));
    EXPECT_STREQ("app/Odd.0x42", collected[odd_mi->_class]);
    // The authoritative ORDINARY verdict wins at both levels: Method.hidden
    // and the recorded class-pool override both say false, so the .0x-shaped
    // name's heuristic is overridden, not just ignored for the method.
    EXPECT_FALSE(odd_mi->isHidden());
    EXPECT_FALSE(lookup.isClassHidden(odd_mi->_class, collected[odd_mi->_class]));

    // On JDK 11 (< 15), "+0x<hex>" is not HotSpot's hidden-class separator.
    VMTestAccessor::setHotspotVersion(11);
    FakeSymbol jdk11_sym{};
    FakeClass::setSymbol(jdk11_sym, "app/Plus+0x789");
    MethodInfo* jdk11_mi = resolveVtable(&jdk11_sym);
    ASSERT_NE(nullptr, jdk11_mi);
    collected.clear();
    classes.standby()->collect(collected);
    EXPECT_STREQ("app/Plus+0x789", collected[jdk11_mi->_class]);
    EXPECT_FALSE(lookup.isClassHidden(jdk11_mi->_class, collected[jdk11_mi->_class]));

    // The authoritative ORDINARY verdict also reaches the class pool: a
    // generated ordinary class named app/123 appears only as a receiver, and
    // without the override writeClasses() would flag Class.hidden from the
    // decimal-suffix heuristic (true below JDK 17) while Method.hidden is
    // false.
    FakeSymbol numeric_sym{};
    FakeClass::setSymbol(numeric_sym, "app/123");
    MethodInfo* numeric_mi = resolveVtable(&numeric_sym, BCI_VTABLE_RECEIVER_ORDINARY);
    ASSERT_NE(nullptr, numeric_mi);
    EXPECT_FALSE(numeric_mi->isHidden());
    collected.clear();
    classes.standby()->collect(collected);
    EXPECT_STREQ("app/123", collected[numeric_mi->_class]);
    EXPECT_FALSE(lookup.isClassHidden(numeric_mi->_class, collected[numeric_mi->_class]));

    // Unknown first, authoritative verdict later on the same Symbol: the
    // cache hit must still record the override, so the class pool never
    // keeps a first-come name heuristic.
    FakeSymbol numeric_unknown_sym{};
    FakeClass::setSymbol(numeric_unknown_sym, "app/321");
    MethodInfo* unknown_mi = resolveVtable(&numeric_unknown_sym);
    ASSERT_NE(nullptr, unknown_mi);
    collected.clear();
    classes.standby()->collect(collected);
    EXPECT_TRUE(lookup.isClassHidden(unknown_mi->_class, collected[unknown_mi->_class]));
    MethodInfo* late_ordinary_mi = resolveVtable(&numeric_unknown_sym, BCI_VTABLE_RECEIVER_ORDINARY);
    ASSERT_NE(nullptr, late_ordinary_mi);
    EXPECT_EQ(unknown_mi->_class, late_ordinary_mi->_class);
    EXPECT_FALSE(lookup.isClassHidden(late_ordinary_mi->_class, collected[late_ordinary_mi->_class]));
    // The row filled from the unknown state keeps its name-heuristic verdict:
    // method rows are never re-attributed after fill (an authoritative frame
    // of the same Symbol keys its own row instead).
    EXPECT_TRUE(unknown_mi->isHidden());

    // On JDK 24+ the unknown state renames (the name shape is the only
    // signal there, matching readMethod and the JVMTI class pass), so the
    // receiver joins its class record and its Method.hidden is true. JDK 23
    // pins the boundary: its flags are exported, so unknown keeps the raw
    // name.
    VMTestAccessor::setHotspotVersion(23);
    FakeSymbol jdk23_sym{};
    FakeClass::setSymbol(jdk23_sym, "app/B23+0x5");
    MethodInfo* jdk23_mi = resolveVtable(&jdk23_sym);
    ASSERT_NE(nullptr, jdk23_mi);
    collected.clear();
    classes.standby()->collect(collected);
    EXPECT_STREQ("app/B23+0x5", collected[jdk23_mi->_class]);
    EXPECT_FALSE(jdk23_mi->isHidden());

    // Unknown first, confirmed hidden later on the same Symbol: the cache
    // hit re-canonicalizes the raw name to the .0x form so the receiver
    // joins the ordinary method frames of the same class, and the
    // provisional row follows.
    FakeSymbol late_sym{};
    FakeClass::setSymbol(late_sym, "app/Late+0x7");
    MethodInfo* late_unknown_mi = resolveVtable(&late_sym);
    ASSERT_NE(nullptr, late_unknown_mi);
    u32 raw_class = late_unknown_mi->_class;
    MethodInfo* late_hidden_mi = resolveVtable(&late_sym, BCI_VTABLE_RECEIVER_HIDDEN);
    ASSERT_NE(nullptr, late_hidden_mi);
    collected.clear();
    classes.standby()->collect(collected);
    EXPECT_STREQ("app/Late+0x7", collected[raw_class]);
    EXPECT_NE(raw_class, late_hidden_mi->_class);
    EXPECT_STREQ("app/Late.0x7", collected[late_hidden_mi->_class]);
    // The first (unknown) row keeps its raw-name class id and heuristic
    // verdict; the authoritative frames serialize under the canonical entry.
    EXPECT_STREQ("app/Late+0x7", collected[late_unknown_mi->_class]);
    EXPECT_TRUE(late_hidden_mi->isHidden());

    VMTestAccessor::setHotspotVersion(24);
    FakeSymbol jdk24_sym{};
    FakeClass::setSymbol(jdk24_sym, "app/D24+0x5");
    MethodInfo* jdk24_mi = resolveVtable(&jdk24_sym);
    ASSERT_NE(nullptr, jdk24_mi);
    collected.clear();
    classes.standby()->collect(collected);
    EXPECT_STREQ("app/D24.0x5", collected[jdk24_mi->_class]);
    EXPECT_TRUE(jdk24_mi->isHidden());
    EXPECT_TRUE(lookup.isClassHidden(jdk24_mi->_class, collected[jdk24_mi->_class]));

    _cls.klass.access_flags = 0;
    VMTestAccessor::setHotspotVersion(saved_version);
}

// A hidden and an ordinary unresolved receiver (resolution fails, so both map
// to the sentinel class id) must not share one method row: the hidden bit in
// the MethodMap key splits them, so Method.hidden never flips on whichever
// filled first.
TEST_F(HotspotLazyResolveTest, UnresolvedReceiversSplitByHiddenBit) {
    registerClass(_old_mirror);
    int saved_version = VMTestAccessor::getHotspotVersion();
    VMTestAccessor::setHotspotVersion(21);
    beginDump();

    MethodMap method_map;
    StringDictionary classes;
    ClassHiddenOverrides class_hidden;
    Lookup lookup(/*rec=*/nullptr, &method_map, &classes, &class_hidden);

    // A byte below 0x20 makes resolveVTableReceiver() reject the Symbol.
    FakeSymbol garbage_sym{};
    FakeClass::setSymbol(garbage_sym, "app/Bad\x01Name");

    auto frameFor = [&](jint bci) {
        ASGCT_CallFrame frame{};
        frame.bci = bci;
        frame.method_id = reinterpret_cast<jmethodID>(&garbage_sym);
        return frame;
    };
    ASGCT_CallFrame hidden_frame = frameFor(BCI_VTABLE_RECEIVER_HIDDEN);
    ASGCT_CallFrame ordinary_frame = frameFor(BCI_VTABLE_RECEIVER_ORDINARY);
    ASGCT_CallFrame unknown_frame = frameFor(BCI_VTABLE_RECEIVER);
    MethodInfo* hidden_mi = lookup.resolveMethod(hidden_frame);
    MethodInfo* ordinary_mi = lookup.resolveMethod(ordinary_frame);
    MethodInfo* unknown_mi = lookup.resolveMethod(unknown_frame);
    ASSERT_NE(nullptr, hidden_mi);
    ASSERT_NE(nullptr, ordinary_mi);
    ASSERT_NE(nullptr, unknown_mi);

    // Hidden gets its own row with a true verdict; ordinary and unknown (name
    // heuristic on the sentinel name: false) share the non-hidden row.
    EXPECT_NE(hidden_mi, ordinary_mi);
    EXPECT_NE(hidden_mi, unknown_mi);
    EXPECT_EQ(ordinary_mi, unknown_mi);
    EXPECT_TRUE(hidden_mi->isHidden());
    EXPECT_FALSE(ordinary_mi->isHidden());
    EXPECT_FALSE(unknown_mi->isHidden());

    VMTestAccessor::setHotspotVersion(saved_version);
}

// The names come from VM metadata: no jmethodIDs are allocated.
TEST_F(HotspotLazyResolveTest, LiveClassResolves) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();
    EXPECT_TRUE(resolvesToSpin(frame));
    EXPECT_EQ(0, _jvm.get_class_methods_calls);
}

TEST_F(HotspotLazyResolveTest, UnloadedClassDoesNotResolve) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();
    _jvm.collect(_old_mirror);
    EXPECT_FALSE(resolve(frame));
}

// The old class is unloaded and a new one is registered at the same Klass*,
// with its method at the same Method* address. The frame was sampled from the
// old class, so it must not resolve to the new class's method.
TEST_F(HotspotLazyResolveTest, FrameFromBeforeKlassReuseDoesNotResolveToNewClass) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();

    loadNewClassAtSameAddress();

    EXPECT_FALSE(resolve(frame));
}

// Frames sampled from the new class after the reuse must still resolve.
TEST_F(HotspotLazyResolveTest, FrameFromAfterKlassReuseResolves) {
    registerClass(_old_mirror);
    loadNewClassAtSameAddress();

    ASGCT_CallFrame frame = sample();
    EXPECT_TRUE(resolvesToSpin(frame));
}

// A frame from the old class and one from the new class must be told apart
// already at capture time; otherwise the call trace storage merges them into
// one trace before resolve() ever runs.
TEST_F(HotspotLazyResolveTest, FramesFromBeforeAndAfterKlassReuseDiffer) {
    registerClass(_old_mirror);
    ASGCT_CallFrame before = sample();
    loadNewClassAtSameAddress();
    ASGCT_CallFrame after = sample();

    EXPECT_FALSE(before.bci == after.bci && before.method == after.method);
}

// Tags identify the class load itself, so another class's unloading and the
// reuse of its address leave this class's frames unchanged, and the same stack
// keeps deduplicating into one trace.
TEST_F(HotspotLazyResolveTest, UnrelatedReuseDoesNotChangeFrames) {
    registerClass(_old_mirror);
    ASGCT_CallFrame before = sample();

    static FakeKlass other_klass;
    other_klass = _cls.klass;
    other_klass.trace_id = ((_cls.klass.trace_id >> 16) + 7) << 16;
    static FakeObject other_old{10};
    static FakeObject other_new{11};
    other_old = FakeObject{10, &other_klass};
    other_new = FakeObject{11, &other_klass};
    registerClass(other_old);
    _jvm.collect(other_old);
    other_klass.trace_id += (uint64_t)1 << 16;
    registerClass(other_new);

    ASGCT_CallFrame after = sample();
    EXPECT_EQ(before.bci, after.bci);
    EXPECT_EQ(before.method, after.method);
    EXPECT_TRUE(resolvesToSpin(after));
}

// The JFR tag bits below the ID change while JFR runs; they must not affect
// the frame's tag or its resolution.
TEST_F(HotspotLazyResolveTest, JfrTagBitsDoNotAffectTraceIdTags) {
    registerClass(_old_mirror);
    ASGCT_CallFrame before = sample();
    _cls.klass.trace_id |= 0x0303;
    ASGCT_CallFrame after = sample();
    EXPECT_EQ(before.bci, after.bci);
    EXPECT_EQ(before.method, after.method);
    EXPECT_TRUE(resolvesToSpin(before));
}

// Partial mode (fjmethodid=false) stores the plain Method*, untagged, and
// never reads the holder's trace ID: a frame whose trace ID is unreadable is
// still stored raw, not turned into an unknown frame.
TEST_F(HotspotLazyResolveTest, PartialModeFramesAreStoredUntagged) {
    JVMSupportTestAccessor::setLoadState(JVMSupportTestAccessor::PartialLoaded());
    KlassTraceId::setOffsetForTest(-1);  // trace ID unreadable
    ASGCT_CallFrame frame = sample();
    EXPECT_EQ(static_cast<const void*>(_cls.vmMethod()), frame.method);
    EXPECT_EQ(0u, FrameType::rawTag(frame.bci, frame.method) & HotspotSupportTestAccessor::traceIdTagBit());
    EXPECT_EQ(static_cast<const void*>(_cls.vmMethod()), HotspotSupport::rawFrameMethod(frame.bci, frame.method));
}

// The walker counts the slot before fillJavaFrame() writes it, so a fault in the
// lazy tag's plain loads must leave an unknown-method frame there, not garbage.
TEST_F(HotspotLazyResolveTest, FaultWhileTaggingLeavesTheSlotUnknown) {
    // No range: checkFault() then recovers every pc, the gtest binary's included.
    Profiler::resetAddressRangeForTest();
    // Installed first: GuardedPage::ok() probes the guard page through SafeAccess.
    ProfilerFaultHandlersScope handlers;
    GuardedPage page;
    ASSERT_TRUE(page.ok()) << "guard page unavailable";
    const VMMethod* unreadable = reinterpret_cast<const VMMethod*>(page.guardStart());
    ASGCT_CallFrame frame{};
    bool completed = runInProtectedWindow(ProfiledThread::current(), [&] {
        HotspotSupport::fillJavaFrame(frame, FRAME_JIT_COMPILED, 7, nullptr, unreadable);
    });
    ASSERT_FALSE(completed) << "reading the unreadable Method* must fault into the window";
    EXPECT_FALSE(FrameType::isRawPointer(frame.bci));
    EXPECT_EQ(JMETHODID_NOT_WALKABLE, frame.method_id);
}

// Partial mode (no JVMTI mirror available) names JDK 11-16 VM anonymous
// classes with the /0x<addr> suffix, and leaves every ordinary class name
// untouched: the anonymous verdict must come from the misc-flags bit, not
// from the fact that it was readable.
TEST_F(HotspotLazyResolveTest, PartialModeSuffixesOnlyAnonymousClasses) {
    static constexpr uint16_t MISC_IS_ANONYMOUS = 1 << 5;
    registerClass(_old_mirror);
    FakeClass::setSymbol(_cls.klass_name, "a/Spin$$Lambda$1");
    int saved_version = VMTestAccessor::getHotspotVersion();
    JVMSupportTestAccessor::setLoadState(JVMSupportTestAccessor::PartialLoaded());
    VMTestAccessor::setHotspotVersion(13);

    _cls.klass.misc_flags = 0;
    {
        ASGCT_CallFrame frame = sample();
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        EXPECT_STREQ("a/Spin$$Lambda$1", result.klassName());
        EXPECT_FALSE(result.isHiddenClass());
    }

    char expected_anon[64];
    snprintf(expected_anon, sizeof(expected_anon), "a/Spin$$Lambda$1/0x%0*" PRIxPTR,
             static_cast<int>(sizeof(uintptr_t) * 2),
             reinterpret_cast<uintptr_t>(_cls.klassPtr()));
    _cls.klass.misc_flags = MISC_IS_ANONYMOUS;
    {
        ASGCT_CallFrame frame = sample();
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        EXPECT_STREQ(expected_anon, result.klassName());
        EXPECT_TRUE(result.isHiddenClass());
    }

    _cls.klass.misc_flags = 0;
    VMTestAccessor::setHotspotVersion(saved_version);
}

// JDK 15-16 partial mode: unsafe-anonymous classes carry no "+" tail in
// Klass::_name (mangle_hidden_class_name runs only for hidden classes), so
// they need the /0x<addr> suffix to stay distinct from same-named ordinary
// classes, exactly like JDK 11-14.
TEST_F(HotspotLazyResolveTest, Jdk15PartialModeSuffixesUnsafeAnonymousClasses) {
    static constexpr uint16_t MISC_IS_UNSAFE_ANONYMOUS = 1 << 5;
    VMStructsTestAccessor::State misc16 = LAYOUT;
    misc16.misc_is_anonymous = -1;
    misc16.misc_is_unsafe_anonymous = MISC_IS_UNSAFE_ANONYMOUS;
    VMStructsTestAccessor override_layout(misc16);

    registerClass(_old_mirror);
    FakeClass::setSymbol(_cls.klass_name, "a/Spin$$Lambda$1");
    int saved_version = VMTestAccessor::getHotspotVersion();
    JVMSupportTestAccessor::setLoadState(JVMSupportTestAccessor::PartialLoaded());
    VMTestAccessor::setHotspotVersion(15);

    char expected_anon[64];
    snprintf(expected_anon, sizeof(expected_anon), "a/Spin$$Lambda$1/0x%0*" PRIxPTR,
             static_cast<int>(sizeof(uintptr_t) * 2),
             reinterpret_cast<uintptr_t>(_cls.klassPtr()));
    _cls.klass.misc_flags = MISC_IS_UNSAFE_ANONYMOUS;
    {
        ASGCT_CallFrame frame = sample();
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        EXPECT_STREQ(expected_anon, result.klassName());
        EXPECT_TRUE(result.isHiddenClass());
    }

    // An ordinary class sharing the raw name keeps it (readable misc verdict:
    // not anonymous, and the hidden bit is clear).
    _cls.klass.misc_flags = 0;
    {
        ASGCT_CallFrame frame = sample();
        ResolvedMethod result;
        ASSERT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
        EXPECT_STREQ("a/Spin$$Lambda$1", result.klassName());
        EXPECT_FALSE(result.isHiddenClass());
    }

    VMTestAccessor::setHotspotVersion(saved_version);
}

// A raw frame is later looked up by its Method* with the bits above 2^48
// masked off, so a Method* that uses them is stored as an unknown frame in
// every mode instead of one that would resolve to another address.
TEST_F(HotspotLazyResolveTest, RawFrameAboveTaggableAddressesIsStoredUnknown) {
    const VMMethod* high = reinterpret_cast<const VMMethod*>((uintptr_t)1 << 52 | (uintptr_t)_cls.vmMethod());
    for (bool lazy : {true, false}) {
        JVMSupportTestAccessor::setLoadState(lazy ? JVMSupportTestAccessor::LazyLoaded()
                                                  : JVMSupportTestAccessor::PartialLoaded());
        ASGCT_CallFrame frame{};
        fillInWindow(frame, FRAME_JIT_COMPILED, 7, high);
        EXPECT_FALSE(FrameType::isRawPointer(frame.bci)) << "lazy=" << lazy;
        EXPECT_EQ(JMETHODID_NOT_WALKABLE, frame.method_id) << "lazy=" << lazy;
    }
}

// resolve() goes by the mode the frame was sampled in, not the current one:
// a lazy-mode frame kept across a restart in partial mode still resolves
// against the classes the dump pins, which is what keeps a custom loader's
// class from being unloaded while its metadata is read.
TEST_F(HotspotLazyResolveTest, LazyFrameResolvesAgainstPinnedClassesAfterSwitchToPartialMode) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();
    ASSERT_NE(0u, FrameType::rawTag(frame.bci, frame.method) & HotspotSupportTestAccessor::traceIdTagBit());
    JVMSupportTestAccessor::setLoadState(JVMSupportTestAccessor::PartialLoaded());
    EXPECT_TRUE(resolvesToSpin(frame));
}

// A dump collects the pinned classes' Klass*s only when it resolves its first
// lazy frame, so a dump without lazy frames pays nothing for them.
TEST_F(HotspotLazyResolveTest, DumpCollectsPinnedClassesOnlyForLazyFrames) {
    registerClass(_old_mirror);
    beginDump();
    EXPECT_FALSE(HotspotSupportTestAccessor::dumpClassesBuilt());
    ASGCT_CallFrame frame = sample();
    ResolvedMethod result;
    EXPECT_TRUE(HotspotSupport::resolve(frame.method, frame.bci, result));
    EXPECT_TRUE(HotspotSupportTestAccessor::dumpClassesBuilt());
    HotspotSupport::endDump();
    EXPECT_FALSE(HotspotSupportTestAccessor::dumpClassesBuilt());
}

// A redefined class that is unloaded leaves its mark behind in the registry;
// a new class at the same address was never redefined, and its frames resolve.
TEST_F(HotspotLazyResolveTest, RedefinitionMarkDoesNotCarryOverToNewClassAtSameAddress) {
    registerClass(_old_mirror);
    redefine(true);
    ASSERT_FALSE(resolve(sample()));
    loadNewClassAtSameAddress();
    EXPECT_TRUE(resolvesToSpin(sample()));
}

// A dump whose GetLoadedClasses() failed passes no list; it must not fall back
// to an earlier dump's list, whose local references are gone.
TEST_F(HotspotLazyResolveTest, DumpWithoutClassListPinsNothing) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();
    ASSERT_TRUE(resolvesToSpin(frame));  // an earlier dump, ended without endDump()
    HotspotSupport::beginDump(_jvm.jni(), nullptr, 0);
    ResolvedMethod result;
    EXPECT_FALSE(HotspotSupport::resolve(frame.method, frame.bci, result));
}

// Enough pinned classes to grow the set past its minimum size, so lookups
// probe across a larger table.
TEST_F(HotspotLazyResolveTest, ClassIsFoundAmongManyPinnedClasses) {
    static FakeKlass others[3000];
    static FakeObject other_mirrors[3000];
    for (int i = 0; i < 3000; i++) {
        others[i] = _cls.klass;
        other_mirrors[i] = FakeObject{100 + i, &others[i]};
        registerClass(other_mirrors[i]);
    }
    registerClass(_old_mirror);
    EXPECT_TRUE(resolvesToSpin(sample()));
}

// If a redefinition cannot be marked, nothing tells its class's frames apart
// any more, so every lazy frame is refused from then on.
TEST_F(HotspotLazyResolveTest, UnmarkableRedefinitionRefusesAllLazyFrames) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();
    _jvm.fail_weak_refs = true;
    redefine(false);
    _jvm.fail_weak_refs = false;
    // The failed allocation's OutOfMemoryError must not reach the caller of
    // RedefineClasses.
    EXPECT_FALSE(_jvm.exception_pending);
    EXPECT_FALSE(resolve(frame));
}

// JVMTI allows a redefinition with a Java exception pending. The hooks set it
// aside instead of calling JNI with it pending, mark the class as usual, and
// throw it again for the caller of RedefineClasses.
TEST_F(HotspotLazyResolveTest, RedefinitionWithPendingExceptionIsMarked) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();
    long long add_failed = Counters::getCounter(KLASS_REGISTRY_ADD_FAILED);
    _jvm.exception_pending = true;
    redefine(true);
    EXPECT_TRUE(_jvm.exception_pending);
    EXPECT_EQ(2, _jvm.throws);  // once per hook
    EXPECT_EQ(0, _jvm.calls_with_exception_pending);
    _jvm.exception_pending = false;
    EXPECT_EQ(1u, HotspotSupportTestAccessor::registry().size());
    EXPECT_FALSE(resolve(frame));
    EXPECT_EQ(add_failed, Counters::getCounter(KLASS_REGISTRY_ADD_FAILED));
}

// A rejected call with an exception pending leaves the class as it was: no
// mark is left behind, so its frames still resolve.
TEST_F(HotspotLazyResolveTest, RejectedRedefinitionWithPendingExceptionLeavesFramesResolvable) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();
    _jvm.exception_pending = true;
    redefine(false);
    EXPECT_TRUE(_jvm.exception_pending);
    EXPECT_EQ(0, _jvm.calls_with_exception_pending);
    _jvm.exception_pending = false;
    EXPECT_TRUE(resolvesToSpin(frame));
}

// A redefinition call that started before lazy mode does not mark its
// classes, so lazy mode must not start sampling until it has returned.
TEST_F(HotspotLazyResolveTest, LazyStartWaitsForRedefinitionsStartedBeforeIt) {
    HotspotSupportTestAccessor::setLazyUsed(false);
    bool untracked = HotspotSupportTestAccessor::enterRedefinitionCall();
    EXPECT_TRUE(untracked);
    HotspotSupportTestAccessor::setLazyUsed(true);  // what initLazyResolution() does first
    EXPECT_FALSE(HotspotSupportTestAccessor::awaitUntrackedRedefinitions(10 * 1000 * 1000));
    HotspotSupportTestAccessor::exitRedefinitionCall(untracked);
    EXPECT_TRUE(HotspotSupportTestAccessor::awaitUntrackedRedefinitions(10 * 1000 * 1000));

    // A call that starts once lazy mode is on is tracked, and not waited for.
    bool later = HotspotSupportTestAccessor::enterRedefinitionCall();
    EXPECT_FALSE(later);
    EXPECT_TRUE(HotspotSupportTestAccessor::awaitUntrackedRedefinitions(0));
    HotspotSupportTestAccessor::exitRedefinitionCall(later);
}

// Before lazy mode has started there are no lazy frames, so redefinitions
// are not tracked.
TEST_F(HotspotLazyResolveTest, RedefinitionBeforeLazyModeIsNotTracked) {
    HotspotSupportTestAccessor::setLazyUsed(false);
    redefine(true);
    EXPECT_EQ(0u, HotspotSupportTestAccessor::registry().size());
}

// Outside a dump no class is pinned, so a lazy frame is never read.
TEST_F(HotspotLazyResolveTest, FrameIsRefusedOutsideADump) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();
    HotspotSupport::endDump();
    ResolvedMethod result;
    EXPECT_FALSE(HotspotSupport::resolve(frame.method, frame.bci, result));
}

// ClassPrepare registers nothing: a class enters the registry only when it is
// redefined, to hold its redefinition mark.
TEST_F(HotspotLazyResolveTest, ClassPrepareRegistersNothing) {
    ASSERT_TRUE(HotspotSupportTestAccessor::registerClass(_jvm.jvmti(), _jvm.jni(), _jvm.mirror(_old_mirror)));
    EXPECT_EQ(0u, HotspotSupportTestAccessor::registry().size());
    registerClass(_old_mirror);
    redefine(false);
    EXPECT_EQ(1u, HotspotSupportTestAccessor::registry().size());
}

// A redefinition frees the class's old Method*s once they are off every
// stack, and a later redefinition of the same class can allocate a new method
// at the same address. The class, its mirror and its trace ID all
// stay the same, so nothing but the redefinition itself tells the frames
// apart: raw frames of a class marked before its redefinition are refused.
TEST_F(HotspotLazyResolveTest, FrameOfRedefinedClassIsRefused) {
    registerClass(_old_mirror);
    ASGCT_CallFrame before = sample();
    // Afterwards the Method* at the sampled address is (still, or again)
    // among the class's methods.
    redefine(true);
    EXPECT_FALSE(resolve(before));
    // Its later frames get jmethodIDs instead of being raw.
    EXPECT_EQ(1, _jvm.get_class_methods_calls);
}

// A redefinition JVMTI rejects (e.g. an unmodifiable class) changes nothing:
// the class's raw frames stay resolvable and no jmethodIDs are preloaded.
TEST_F(HotspotLazyResolveTest, FailedRedefinitionLeavesFramesResolvable) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();
    redefine(false);
    EXPECT_TRUE(resolvesToSpin(frame));
    EXPECT_EQ(0, _jvm.get_class_methods_calls);
}

// While the redefinition call runs, the methods may be swapped at any moment.
TEST_F(HotspotLazyResolveTest, FramesAreRefusedWhileRedefinitionRuns) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();
    HotspotSupportTestAccessor::beforeClassRedefinition(_jvm.jvmti(), _jvm.jni(), _jvm.mirror(_old_mirror));
    EXPECT_FALSE(resolve(frame));
    HotspotSupportTestAccessor::afterClassRedefinition(_jvm.jvmti(), _jvm.jni(), _jvm.mirror(_old_mirror), false);
    EXPECT_TRUE(resolvesToSpin(frame));
}

// Redefinitions are tracked in every mode once the registry has entries:
// raw frames of a lazy session can outlive a restart in another mode, and a
// later lazy session must not trust a class redefined in between.
TEST_F(HotspotLazyResolveTest, RedefinitionIsTrackedOutsideLazyMode) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();
    JVMSupportTestAccessor::setLoadState(JVMSupportTestAccessor::PartialLoaded());
    redefine(true);
    EXPECT_TRUE(HotspotSupportTestAccessor::registry().isRedefined(_jvm.jni(), _cls.klassPtr()));
    EXPECT_FALSE(resolve(frame));
    // The other modes load jmethodIDs their own way (JVMSupport).
    EXPECT_EQ(0, _jvm.get_class_methods_calls);
}

// The sampled class is unloaded and its Method* memory goes to a class loaded
// later at a different Klass* address. Reading the holder from the stale
// Method* now yields the new class, which is alive and lists the method.
TEST_F(HotspotLazyResolveTest, MethodMemoryReusedByClassAtOtherAddressDoesNotResolve) {
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();

    _jvm.collect(_old_mirror);
    static FakeKlass other_klass;
    static FakeMethodArray other_methods;
    other_klass = _cls.klass;
    other_klass.methods = &other_methods;
    other_klass.trace_id = ((_cls.klass.trace_id >> 16) + 41) << 16;
    other_methods = *_cls.klass.methods;
    _cls.cpool.holder = &other_klass;  // the reused Method* now belongs to it
    _new_mirror.klass = &other_klass;
    registerClass(_new_mirror);

    EXPECT_FALSE(resolve(frame));
}

// Tripwire for tag collisions: each dump reports how many of the classes it
// pins have a trace ID that no longer fits in the 25-bit tag, the point from
// which a stale frame could match a newer class by its tag.
TEST_F(HotspotLazyResolveTest, CountsClassesWithTraceIdBeyondTagRange) {
#ifndef COUNTERS
    GTEST_SKIP() << "debug counters are not compiled into this build";
#else
    _cls.klass.trace_id = ((uint64_t)(1u << 25) - 1) << 16;  // largest ID that still fits
    registerClass(_old_mirror);
    EXPECT_TRUE(resolve(sample()));
    EXPECT_EQ(0, Counters::getCounter(KLASS_TRACE_ID_BEYOND_TAG_RANGE));

    static FakeKlass big_klass;
    big_klass = _cls.klass;
    big_klass.trace_id = ((uint64_t)1 << 25) << 16;
    _new_mirror.klass = &big_klass;
    registerClass(_new_mirror);
    EXPECT_TRUE(resolve(sample()));
    EXPECT_EQ(1, Counters::getCounter(KLASS_TRACE_ID_BEYOND_TAG_RANGE));
    EXPECT_EQ(2, Counters::getCounter(LAZY_DUMP_CLASSES));
#endif
}

// A frame whose Method* metadata was freed after the sample (here: its
// ConstMethod pointer cleared) cannot even be traced to a class. It is
// refused and counted as unreadable, not as any of the registry outcomes.
TEST_F(HotspotLazyResolveTest, FrameWithFreedMethodIsCountedUnreadable) {
#ifndef COUNTERS
    GTEST_SKIP() << "debug counters are not compiled into this build";
#else
    registerClass(_old_mirror);
    ASGCT_CallFrame frame = sample();
    _jvm.collect(_old_mirror);
    _cls.method.const_method = nullptr;

    const CounterId registry_outcomes[] = {METHOD_RESOLVE_LAZY_UNLOADED, METHOD_RESOLVE_LAZY_STALE,
                                           METHOD_RESOLVE_LAZY_NOT_CURRENT, METHOD_RESOLVE_LAZY_CLASS_TOO_LARGE,
                                           METHOD_RESOLVE_LAZY_REDEFINED, METHOD_RESOLVE_LAZY_RESOLVED};
    long long before[6];
    for (int i = 0; i < 6; i++) {
        before[i] = Counters::getCounter(registry_outcomes[i]);
    }
    long long unreadable = Counters::getCounter(METHOD_RESOLVE_LAZY_UNREADABLE);

    EXPECT_FALSE(resolve(frame));

    EXPECT_EQ(unreadable + 1, Counters::getCounter(METHOD_RESOLVE_LAZY_UNREADABLE));
    for (int i = 0; i < 6; i++) {
        EXPECT_EQ(before[i], Counters::getCounter(registry_outcomes[i])) << "counter " << registry_outcomes[i];
    }
    _cls.method.const_method = &_cls.const_method;
#endif
}

// Lookup resolves each distinct raw method once per dump, however often it
// recurs, and whatever bci or frame type the occurrences carry.
TEST_F(HotspotLazyResolveTest, LookupResolvesEachRawMethodOncePerDump) {
    registerClass(_old_mirror);
    ASGCT_CallFrame a = sample();
    ASGCT_CallFrame b{};
    fillInWindow(b, FRAME_INTERPRETED, 42, _cls.vmMethod());
    ASSERT_TRUE(FrameType::isRawPointer(b.bci));
    ASSERT_NE(a.bci, b.bci);

    StringDictionary classes;
    MethodMap methods;
    Lookup lookup(nullptr, &methods, &classes);
    beginDump();
#ifdef COUNTERS
    long long before = Counters::getCounter(METHOD_RESOLVE_LAZY_RESOLVED);
#endif
    MethodInfo* row = lookup.resolveMethod(a);
    ASSERT_NE(&lookup._unknown_method, row);
    EXPECT_EQ(lookup.getSymbol(FakeClass::METHOD_NAME), row->_name);
    EXPECT_EQ(lookup.getSymbol(FakeClass::SIGNATURE), row->_sig);
    EXPECT_EQ(row, lookup.resolveMethod(a));
    EXPECT_EQ(row, lookup.resolveMethod(b));
#ifdef COUNTERS
    EXPECT_EQ(1, Counters::getCounter(METHOD_RESOLVE_LAZY_RESOLVED) - before);
#endif

    // The next dump starts with an empty cache, resolves the frame again and
    // refills the same row.
    row->_mark = false;  // what writeMethods() does at the end of a chunk
    Lookup next(nullptr, &methods, &classes);
    beginDump();
    EXPECT_EQ(row, next.resolveMethod(a));
    EXPECT_TRUE(row->_mark);
#ifdef COUNTERS
    EXPECT_EQ(2, Counters::getCounter(METHOD_RESOLVE_LAZY_RESOLVED) - before);
#endif
    EXPECT_EQ(0, _jvm.get_class_methods_calls);
}

// Frames from two loads of a class at the same addresses carry different tags,
// so the cache keeps their outcomes apart.
TEST_F(HotspotLazyResolveTest, LookupCacheSeparatesFramesOfDifferentClassLoads) {
    registerClass(_old_mirror);
    ASGCT_CallFrame before = sample();
    loadNewClassAtSameAddress();
    ASGCT_CallFrame after = sample();

    StringDictionary classes;
    MethodMap methods;
    Lookup lookup(nullptr, &methods, &classes);
    beginDump();
    EXPECT_EQ(&lookup._unknown_method, lookup.resolveMethod(before));
    MethodInfo* row = lookup.resolveMethod(after);
    EXPECT_NE(&lookup._unknown_method, row);
    EXPECT_EQ(&lookup._unknown_method, lookup.resolveMethod(before));
    EXPECT_EQ(row, lookup.resolveMethod(after));
}


TEST_F(HotspotLazyResolveTest, AllocationStacksRejectUntaggedMethodPointers) {
    ASGCT_CallFrame frame = sample();
    EXPECT_TRUE(HotspotSupportTestAccessor::isSafeAllocationStack(&frame, 1));
    JVMSupportTestAccessor::setLoadState(JVMSupportTestAccessor::PartialLoaded());
    frame = sample();
    ASSERT_EQ(0u, FrameType::rawTag(frame.bci, frame.method));
    EXPECT_FALSE(HotspotSupportTestAccessor::isSafeAllocationStack(&frame, 1));
    frame.bci = FrameType::encode(FRAME_JIT_COMPILED, 7);
    frame.method_id = reinterpret_cast<jmethodID>(1);
    EXPECT_TRUE(HotspotSupportTestAccessor::isSafeAllocationStack(&frame, 1));
    frame.method_id = JMETHODID_NOT_WALKABLE;
    EXPECT_FALSE(HotspotSupportTestAccessor::isSafeAllocationStack(&frame, 1));
}
