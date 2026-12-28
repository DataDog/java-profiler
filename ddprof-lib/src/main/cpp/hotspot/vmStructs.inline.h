/*
 * Copyright The async-profiler authors
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _HOTSPOT_VMSTRUCTS_INLINE_H
#define _HOTSPOT_VMSTRUCTS_INLINE_H

#include "hotspot/hotspotSupport.h"
#include "hotspot/vmStructs.h"
#include "jvmThread.h"
#include "safeAccess.h"
#include "threadLocalData.inline.h"

inline bool crashProtectionActive() {
    ProfiledThread* pt = ProfiledThread::current();
    if (pt != nullptr) {
        return pt->isProtected();
    }
    return false;
}

inline VMNMethod* VMStructs::enterSpecialNMethod() {
    VMNMethod* nm = __atomic_load_n(&_enter_special_nm, __ATOMIC_ACQUIRE);
    if (nm != nullptr) return nm;
    // The native wrapper can be generated after profiler initialization. As with the
    // initialization-time lookup, the result is kept; racing publishers store the same value.
    // A plain-load lookup: the only caller, walkVM, runs it inside its sigsetjmp window.
    const void* pc = contEntryReturnPc();
    nm = pc != nullptr ? CodeHeap::findNMethod<DIRECT_ACCESS>(pc) : nullptr;
    if (nm != nullptr) __atomic_store_n(&_enter_special_nm, nm, __ATOMIC_RELEASE);
    return nm;
}

template <typename T>
inline T* cast_to(const void* ptr) {
    assert(VM::isHotspot()); // This should only be used in HotSpot-specific code
    assert(T::type_size() > 0); // Ensure type size has been initialized
    assert(crashProtectionActive() || ptr == nullptr || SafeAccess::isReadableRange(ptr, T::type_size()));
    return reinterpret_cast<T*>(const_cast<void*>(ptr));
}

inline const char* VMStructs::at(int offset) {
    const char* ptr = (const char*)this + offset;
    assert(crashProtectionActive() || SafeAccess::isReadable(ptr));
    // Poison only the returned pointer; the assert above sees the real ptr.
    return INJECT_FAULT_ADDRESS_RARE(ptr);
}

inline const char* VMStructs::at(int offset) const {
    const char* ptr = (const char*)this + offset;
    assert(crashProtectionActive() || SafeAccess::isReadable(ptr));
    return INJECT_FAULT_ADDRESS_RARE(ptr);
}

template <typename T, MemoryAccess access>
T VMStructs::load_at_offset(int offset) const {
    const char* raw = (const char*)this + offset;
    if (access == SAFE_ACCESS) {
        // SafeAccess loads must work even when crash protection isn't active; avoid at() asserts.
        return (T)SafeAccess::loadPtr((void**)INJECT_FAULT_ADDRESS_RARE(raw), nullptr);
    }
    assert(crashProtectionActive() || SafeAccess::isReadable(raw));
    return *((T*)INJECT_FAULT_ADDRESS_RARE(raw));
}


VMThread* VMThread::current() {
    assert(VM::isHotspot());
    return VMThread::cast(JVMThread::current());
}

VMThread* VMThread::fromJavaThread(JNIEnv* env, jthread thread) {
    assert(VM::isHotspot());
    assert(_eetop != nullptr);
    if (_eetop != nullptr) {
        jlong eetop = env->GetLongField(thread, _eetop);
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            return nullptr;
        }
        return eetop != 0 ? VMThread::cast((void*)eetop) : nullptr;
    } else {
        return nullptr;
    }
}

int VMThread::nativeThreadId(JNIEnv* jni, jthread thread) {
    if (_has_native_thread_id) {
        VMThread* vm_thread = fromJavaThread(jni, thread);
        return vm_thread != NULL ? vm_thread->osThreadId<SAFE_ACCESS>() : -1;
    }
    return -1;
}

void** VMThread::vtable() {
    assert(crashProtectionActive() || SafeAccess::isReadable(this));
    return *(void***)this;
}

// This thread is considered a JavaThread if at least 2 of the selected 3 vtable entries
// match those of a known JavaThread (which is either application thread or AttachListener).
// Indexes were carefully chosen to work on OpenJDK 8 to 25, both product an debug builds.
template <MemoryAccess access>
bool VMThread::hasJavaThreadVtable() {
    void** vtbl = vtable();
    return (loadPtr<access>(&vtbl[1], nullptr) == _java_thread_vtbl[1]) +
           (loadPtr<access>(&vtbl[3], nullptr) == _java_thread_vtbl[3]) +
           (loadPtr<access>(&vtbl[5], nullptr) == _java_thread_vtbl[5]) >= 2;
}

VMNMethod* VMMethod::code() {
    assert(_method_code_offset >= 0);
    const void* code_ptr = *(const void**) at(_method_code_offset);
    return VMNMethod::cast(code_ptr);
}

template <MemoryAccess access>
VMMethod* VMThread::compiledMethod() {
    if (!isJavaThread<access>(this)) return NULL;
    assert(_comp_method_offset >= 0);
    assert(_comp_env_offset >= 0);
    assert(_comp_task_offset >= 0);
    const char* env = *(const char**) at(_comp_env_offset);
    if (env != NULL) {
        const char* task = *(const char**) (env + _comp_task_offset);
        if (task != NULL) {
            return VMMethod::load_then_cast<access>((const void*)(task + _comp_method_offset));
        }
    }
    return NULL;
}

template <MemoryAccess access>
VMConstMethod* VMMethod::constMethod_or_null() const {
    assert(_method_constmethod_offset >= 0);
    return VMConstMethod::cast_or_null<access>(readableConstMethod<access>());
}

template <MemoryAccess access>
VMConstMethod* VMMethod::readableConstMethod() const {
    const char* slot = reinterpret_cast<const char*>(this) + _method_constmethod_offset;
    const void* const_method = loadPtr<access>(INJECT_FAULT_ADDRESS_RARE(slot), nullptr);
    return goodPtr(const_method) ? VMConstMethod::cast_raw(const_method) : nullptr;
}

template <MemoryAccess access>
const void* VMMethod::holderOrNull() const {
    const VMConstMethod* const_method = readableConstMethod<access>();
    return const_method != nullptr ? const_method->holderOrNull<access>() : nullptr;
}

template <MemoryAccess access>
jmethodID VMMethod::id() {
    // We may find a bogus NMethod during stack walking, it does not always point to a valid VMMethod.
    // With DIRECT_ACCESS a fault on it lands in the caller's sigsetjmp window and ends the walk.
    const VMConstMethod* const_method = readableConstMethod<access>();
    if (const_method == nullptr) {
        return JMETHODID_NOT_WALKABLE;
    }

    const char* cpool_slot = reinterpret_cast<const char*>(const_method) + _constmethod_constants_offset;
    const char* cpool = (const char*) loadPtr<access>(cpool_slot, nullptr);
    unsigned short num = const_method->idnum<access>();
    if (goodPtr(cpool)) {
        VMKlass* holder = (VMKlass*) loadPtr<access>(cpool + _pool_holder_offset, nullptr);
        if (goodPtr(holder)) {
            jmethodID* ids = (jmethodID*) loadPtr<access>((char*)holder + _jmethod_ids_offset, nullptr);
            if (ids != NULL) {
                size_t len = (size_t) load32<access>(ids, 0);
                if (num < len) {
                    return (jmethodID) loadPtr<access>(ids + num + 1, JMETHODID_NOT_WALKABLE);
                } else {
                    // Cache exists but this slot is out of range — likely
                    // post-invalidation after RedefineClasses/RetransformClasses
                    // shrank the cache. Return nullptr; fillJavaFrame decides
                    // whether to use the raw Method* fallback (fjmethodid=false)
                    // or the sentinel (fjmethodid=true).
                    return nullptr;
                }
            } else {
                // No jmethodID cache allocated for this klass. With fjmethodid=false
                // this is a deliberate persistent state; with fjmethodid=true it is
                // a transient gap during class loading. fillJavaFrame decides
                // whether the raw Method* fallback is appropriate.
                return nullptr;
            }
        }
    }
    return JMETHODID_NOT_WALKABLE;
}


template <MemoryAccess access>
jmethodID VMMethod::validatedId() {
    jmethodID method_id = id<access>();
    // id() returns nullptr when no jmethodID is available (unprimed klass or
    // post-invalidation). fillJavaFrame handles the raw Method* fallback.
    if (method_id == JMETHODID_NOT_WALKABLE || method_id == nullptr) {
        return method_id;
    }
    if (!_can_dereference_jmethod_id) {
        return method_id;
    }
    if (!goodPtr(method_id)) {
        return JMETHODID_NOT_WALKABLE;
    }
    const void* target = loadPtr<access>(method_id, nullptr);
    if (target == this) {
        return method_id;
    }
    if (isRedefinedAs<access>(target)) {
        Counters::increment(WALKVM_REDEFINED_METHOD);
        return method_id;
    }
    return JMETHODID_NOT_WALKABLE;
}

template <MemoryAccess access>
bool VMMethod::isRedefinedAs(const void* target) const {
    if (!goodPtr(target) || _method_idnum_count_offset < 0) {
        return false;
    }
    const VMConstMethod* mine = readableConstMethod<access>();
    const VMConstMethod* theirs = VMMethod::cast_raw(target)->readableConstMethod<access>();
    if (mine == nullptr || theirs == nullptr) {
        return false;
    }
    const void* holder = mine->holderOrNull<access>();
    if (holder == nullptr || holder != theirs->holderOrNull<access>()) {
        return false;
    }
    // At saturation, HotSpot cannot assign an obsolete version a fresh idnum.
    constexpr u16 MAX_METHOD_IDNUM = 0xFFFE;
    const char* count = reinterpret_cast<const char*>(holder) + _method_idnum_count_offset;
    if (loadU16<access>(count, 0xFFFF) >= MAX_METHOD_IDNUM) {
        return false;
    }
    const u16 idnum = mine->idnum<access>();
    return idnum != 0xFFFF && idnum == theirs->idnum<access>();
}

template <MemoryAccess access>
VMKlass* VMConstantPool::holder_or_null() const {
    assert(_pool_holder_offset >= 0);
    return VMKlass::load_then_cast<access>(at(_pool_holder_offset));
}

template <MemoryAccess access>
VMSymbol* VMConstantPool::symbolAt(int index) const {
    if (index < 0) return nullptr;
    void* ptr = loadPtr<access>(&base()[index], nullptr);
    return VMSymbol::cast_or_null<access>(ptr);
}

intptr_t* VMConstantPool::base() const {
    assert(_VMConstantPool_size > 0);
    return (intptr_t*)(((char*)this) + _VMConstantPool_size);
}

template <MemoryAccess access>
VMConstantPool* VMConstMethod::constants_or_null() const {
    return VMConstantPool::load_then_cast<access>(at(_constmethod_constants_offset));
}

template <MemoryAccess access>
const void* VMConstMethod::holderOrNull() const {
    const char* slot = reinterpret_cast<const char*>(this) + _constmethod_constants_offset;
    const char* cpool = static_cast<const char*>(loadPtr<access>(slot, nullptr));
    if (!goodPtr(cpool)) {
        return nullptr;
    }
    const void* holder = loadPtr<access>(cpool + _pool_holder_offset, nullptr);
    return goodPtr(holder) ? holder : nullptr;
}

template <MemoryAccess access>
VMSymbol* VMConstMethod::name() const {
    VMConstantPool* cpool = constants_or_null<access>();
    if (cpool == nullptr) return nullptr;

    u16 name_index = nameIndex();
    return cpool->symbolAt<access>(name_index);
}

template <MemoryAccess access>
VMSymbol* VMConstMethod::signature() const {
    VMConstantPool* cpool = constants_or_null<access>();
    if (cpool == nullptr) return nullptr;

    u16 sig_index = signatureIndex();
    return cpool->symbolAt<access>(sig_index);
}

template <MemoryAccess access>
u16 VMConstMethod::idnum() const {
    assert(_constmethod_idnum_offset >= 0 && "Invalid idnum offset");
    const char* slot = reinterpret_cast<const char*>(this) + _constmethod_idnum_offset;
    return loadU16<access>(INJECT_FAULT_ADDRESS_RARE(slot), 0xFFFF);
}

u16 VMConstMethod::codeSize() const {
    assert(_constmethod_code_size_offset >= 0);
    return *(u16*)at(_constmethod_code_size_offset);
}

const unsigned char* VMConstMethod::compressedLineNumberTable() const {
    if (_constmethod_flags_offset < 0 || _constmethod_code_size_offset < 0) {
        return nullptr;
    }
    bool has_table;
    if (_ConstMethodFlags__misc_has_linenumber_table != -1) {
        // JDK 21+: u4 ConstMethodFlags::_flags
        has_table = (*(u32*)at(_constmethod_flags_offset) & (u32)_ConstMethodFlags__misc_has_linenumber_table) != 0;
    } else if (_ConstMethod__has_linenumber_table != -1) {
        // JDK 8 - 20: u2 ConstMethod::_flags
        has_table = (*(u16*)at(_constmethod_flags_offset) & (u16)_ConstMethod__has_linenumber_table) != 0;
    } else {
        return nullptr;
    }
    if (!has_table) {
        return nullptr;
    }
    // ConstMethod::compressed_linenumber_table() == code_end()
    return (const unsigned char*)at((int)type_size()) + codeSize();
}

u16 VMConstMethod::nameIndex() const {
    assert(_constmethod_name_index_offset >= 0 && "Invalid name index");
    return *(u16*)at(_constmethod_name_index_offset);
}

u16 VMConstMethod::signatureIndex() const {
    assert(_constmethod_sig_index_offset >= 0 && "Invalid signature index");
    return *(u16*)at(_constmethod_sig_index_offset);
}

// This method may be called without crash protection, so read the name via SafeAccess.
inline const char* VMFlag::name() const {
    assert(_flag_name_offset >= 0);
    return load_at_offset<const char*, SAFE_ACCESS>(_flag_name_offset);
}

#endif // _HOTSPOT_VMSTRUCTS_INLINE_H
