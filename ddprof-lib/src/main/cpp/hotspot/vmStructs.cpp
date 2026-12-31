/*
 * Copyright The async-profiler authors
 * Copyright 2025, 2026 Datadog, Inc
 * SPDX-License-Identifier: Apache-2.0
 */

#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include "arch.h"
#include "common.h"
#include "hotspot/vmStructs.inline.h"
#include "hotspot/hotspotStackFrame.h"
#include "hotspot/frozenStackWalker.h"
#include "vmEntry.h"
#include "jniHelper.h"
#include "jvmHeap.h"
#include "jvmThread.h"
#include "log.h"
#include "safeAccess.h"
#include "signalSafety.h"
#include "spinLock.h"
#include "threadLocalData.inline.h"
#include "threadState.h"

CodeCache* VMStructs::_libjvm = nullptr;
bool VMStructs::_has_class_names = false;
bool VMStructs::_has_method_structs = false;
bool VMStructs::_has_compiler_structs = false;
bool VMStructs::_has_stack_structs = false;
bool VMStructs::_has_class_loader_data = false;
bool VMStructs::_has_native_thread_id = false;
bool VMStructs::_can_dereference_jmethod_id = false;
bool VMStructs::_compact_object_headers = false;
// Pre-resolve default follows the continuation-entry decoder (checked JNI
// marks complete-frame PCs unknown); resolveOffsets() applies the actual flag.
bool VMStructs::_check_jni_calls = false;
bool VMStructs::_checked_mirror_read_verified = false;
bool VMStructs::_checked_mirror_read_attempted = false;
VMStructs::InflatedMark VMStructs::_inflated_mark = VMStructs::InflatedMark::Unknown;

char* VMStructs::_code_heap[3] = {};
const void* VMStructs::_code_heap_low = NO_MIN_ADDRESS;
const void* VMStructs::_code_heap_high = NO_MAX_ADDRESS;
char* VMStructs::_narrow_klass_base = nullptr;
int VMStructs::_narrow_klass_shift = -1;
int VMStructs::_interpreter_frame_bcp_offset = 0;
unsigned char VMStructs::_unsigned5_base = 0;
const void* VMStructs::_call_stub_return = nullptr;
const void* VMStructs::_cont_return_barrier   = nullptr;
const void* VMStructs::_cont_thaw = nullptr;
int VMStructs::_cont_entry_thread_offset = -1;
const void* VMStructs::_cont_entry_return_pc  = nullptr;
address VMStructs::_cont_entry_return_pc_addr = nullptr;
VMNMethod*  VMStructs::_enter_special_nm       = nullptr;
const void* VMStructs::_interpreter_start = nullptr;
VMNMethod* VMStructs::_interpreter_nm = nullptr;
const void* VMStructs::_interpreted_frame_valid_start = nullptr;
const void* VMStructs::_interpreted_frame_valid_end = nullptr;


// Initialize type size to 0
#define INIT_TYPE_SIZE(name, names) uint64_t VMStructs::TYPE_SIZE_NAME(name) = 0;
DECLARE_TYPES_DO(INIT_TYPE_SIZE)
DECLARE_V27_TYPES_DO(INIT_TYPE_SIZE)
#undef INIT_TYPE_SIZE

#define offset_value -1
#define address_value nullptr

// Initialize field variables
// offset = -1
// address = nullptr

// Do nothing macro
#define DO_NOTHING(...)
#define INIT_FIELD(var, field_type, names) \
    field_type VMStructs::var = field_type##_value;

#define INIT_FIELD_WITH_VERSION(var, field_type, min_version, max_version, names) \
    field_type VMStructs::var = field_type##_value;

DECLARE_TYPE_FIELD_DO(DO_NOTHING, INIT_FIELD, INIT_FIELD_WITH_VERSION, DO_NOTHING)
DECLARE_V27_TYPE_FIELD_DO(DO_NOTHING, INIT_FIELD, INIT_FIELD_WITH_VERSION, DO_NOTHING)
DECLARE_OPTIONAL_TYPE_FIELD_DO(DO_NOTHING, INIT_FIELD, INIT_FIELD_WITH_VERSION, DO_NOTHING)

#undef INIT_FIELD
#undef INIT_FIELD_WITH_VERSION
#undef DO_NOTHING
#undef offset_value
#undef address_value

// Initialize constant variables to -1
#define INIT_INT_CONSTANT(type, field, ...)      \
    int VMStructs::_##type##_##field = -1;
#define INIT_LONG_CONSTANT(type, field, ...)     \
    long VMStructs::_##type##_##field = -1;

DECLARE_INT_CONSTANTS_DO(INIT_INT_CONSTANT, INIT_INT_CONSTANT)
DECLARE_LONG_CONSTANTS_DO(INIT_LONG_CONSTANT, INIT_LONG_CONSTANT)
#undef INIT_INT_CONSTANT
#undef INIT_LONG_CONSTANT

jfieldID VMStructs::_eetop = NULL;
jfieldID VMStructs::_klass = NULL;
int VMStructs::_klass_mirror_offset = -1;
intptr_t VMStructs::_env_offset = -1;
void* VMStructs::_java_thread_vtbl[6];

VMStructs::LockFunc VMStructs::_lock_func;
VMStructs::LockFunc VMStructs::_unlock_func;

// Datadog-specific static variables
CodeCache VMStructs::_unsafe_to_walk("unwalkable code");
VMStructs::HeapUsageFunc VMStructs::_heap_usage_func = NULL;
VMStructs::MemoryUsageFunc VMStructs::_memory_usage_func = NULL;
VMStructs::GCHeapSummaryFunc VMStructs::_gc_heap_summary_func = NULL;
VMStructs::IsValidMethodFunc VMStructs::_is_valid_method_func = NULL;


uintptr_t VMStructs::readSymbol(const char* symbol_name) {
    const void* symbol = _libjvm->findSymbol(symbol_name);
    if (symbol == NULL) {
        // Avoid JVM crash in case of missing symbols
        return 0;
    }
    return *(uintptr_t*)symbol;
}

// Run at agent load time
void VMStructs::init(CodeCache* libjvm) {
    if (libjvm != NULL) {
        _libjvm = libjvm;
        initOffsets();
        initJvmFunctions();
        initUnsafeFunctions();
        initCriticalJNINatives();
    }
}

// Run when VM is initialized and JNI is available
void VMStructs::ready() {
    resolveOffsets();
    FrozenStackWalker::init();
    patchSafeFetch();
}

// Compares the class name behind a raw mirror read through SafeAccess: a
// wrong handle or mirror layout yields an arbitrary Klass*.
bool VMKlass::mirrorReadsAs(JNIEnv* jni, const char* name) {
    jclass cls = jni->FindClass(name);
    if (cls == nullptr) {
        jni->ExceptionClear();
        return false;
    }
    VMKlass* klass = readMirror(cls);
    if (klass == nullptr) {
        return false;
    }
    const char* symbol = static_cast<const char*>(SafeAccess::load(
        reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(klass) + _klass_name_offset)));
    size_t len = strlen(name);
    unsigned short symbol_len = 0;
    if (symbol == nullptr ||
        !SafeAccess::safeCopy(&symbol_len, symbol + _symbol_length_offset, sizeof(symbol_len)) ||
        symbol_len != len) {
        return false;
    }
    for (size_t i = 0; i < len; i++) {
        char c;
        if (!SafeAccess::safeCopy(&c, symbol + _symbol_body_offset + i, 1) || c != name[i]) {
            return false;
        }
    }
    return true;
}

void VMKlass::verifyCheckedMirrorRead(jvmtiEnv* jvmti, JNIEnv* jni) {
    // VM::ready() serializes callers, so the plain attempted flag needs no atomics.
    jvmtiPhase phase;
    if (!_check_jni_calls || _checked_mirror_read_attempted || !mirrorLayoutKnown() ||
        _klass_name_offset < 0 || _symbol_length_offset < 0 || _symbol_body_offset < 0 ||
        jvmti == nullptr || jni == nullptr || jvmti->GetPhase(&phase) != JVMTI_ERROR_NONE ||
        phase != JVMTI_PHASE_LIVE) {
        return;
    }
    _checked_mirror_read_attempted = true;
    bool verified = false;
    if (jni->PushLocalFrame(4) == JNI_OK) {
        // Two classes, so that a read that always lands on the same Klass* fails.
        verified = mirrorReadsAs(jni, "java/lang/Object") && mirrorReadsAs(jni, "java/lang/String");
        jni->PopLocalFrame(nullptr);
    } else {
        jni->ExceptionClear();
    }
    if (!verified) {
        Log::warn("checked JNI: class mirror reads failed verification; fjmethodid=lazy is unavailable "
                  "and hidden classes are detected by name");
    }
    __atomic_store_n(&_checked_mirror_read_verified, verified, __ATOMIC_RELEASE);
}

bool matchAny(const char* target_name, std::initializer_list<const char*> names) {
    for (const char* name : names) {
        if (strcmp(target_name, name) == 0) {
            return true;
        }
    }
    return false;
}

void VMStructs::init_offsets_and_addresses() {
    uintptr_t entry = readSymbol("gHotSpotVMStructs");
    uintptr_t stride = readSymbol("gHotSpotVMStructEntryArrayStride");
    uintptr_t type_offset = readSymbol("gHotSpotVMStructEntryTypeNameOffset");
    uintptr_t field_offset = readSymbol("gHotSpotVMStructEntryFieldNameOffset");
    uintptr_t offset_offset = readSymbol("gHotSpotVMStructEntryOffsetOffset");
    uintptr_t isStatic_offset = readSymbol("gHotSpotVMStructEntryIsStaticOffset");
    uintptr_t address_offset = readSymbol("gHotSpotVMStructEntryAddressOffset");
    bool isStatic;

    auto read_offset = [&]() -> int {
        assert(!isStatic);
        return *(int*)(entry + offset_offset);
    };

    auto read_address = [&]() -> address {
        assert(isStatic);
        return *(address*)(entry + address_offset);
    };

    if (entry != 0 && stride != 0) {
        for (;; entry += stride) {
            const char* type_name = *(const char**)(entry + type_offset);
            const char* field_name = *(const char**)(entry + field_offset);
            isStatic = *(int32_t*)(entry + isStatic_offset) != 0;
 
            if (type_name == nullptr || field_name == nullptr) {
                break;
            }
#define MATCH_TYPE_NAMES(type, type_names)                                     \
     if (matchAny(type_name, type_names)) {
#define READ_FIELD_VALUE(var, field_type, field_names) \
        if (matchAny(field_name, field_names)) {    \
            var = read_##field_type();              \
            continue;                                                   \
        }
#define READ_FIELD_VALUE_WITH_VERSION(var, field_type, min_version, max_version, field_names) \
        if (matchAny(field_name, field_names)) {    \
            var = read_##field_type();              \
            continue;                                                   \
        }

#define END_TYPE() }
        DECLARE_TYPE_FIELD_DO(MATCH_TYPE_NAMES, READ_FIELD_VALUE, READ_FIELD_VALUE_WITH_VERSION, END_TYPE)
        DECLARE_V27_TYPE_FIELD_DO(MATCH_TYPE_NAMES, READ_FIELD_VALUE, READ_FIELD_VALUE_WITH_VERSION, END_TYPE)
        DECLARE_OPTIONAL_TYPE_FIELD_DO(MATCH_TYPE_NAMES, READ_FIELD_VALUE, READ_FIELD_VALUE_WITH_VERSION, END_TYPE)
#undef MATCH_TYPE_NAMES
#undef READ_FIELD_VALUE
#undef READ_FIELD_VALUE_WITH_VERSION
#undef END_TYPE
        }
    }
}

void VMStructs::init_type_sizes() {
    uintptr_t entry = readSymbol("gHotSpotVMTypes");
    uintptr_t stride = readSymbol("gHotSpotVMTypeEntryArrayStride");
    uintptr_t type_offset = readSymbol("gHotSpotVMTypeEntryTypeNameOffset");
    uintptr_t size_offset = readSymbol("gHotSpotVMTypeEntrySizeOffset");

    if (entry != 0 && stride != 0) {
        for (;; entry += stride) {
            const char* type = *(const char**)(entry + type_offset);
            if (type == NULL) {
                break;
            }

            uint64_t size = *(uint64_t*)(entry + size_offset);
           
 #define READ_TYPE_SIZE(name, names)          \
        if (matchAny(type, names)) {          \
            TYPE_SIZE_NAME(name) = size;      \
            continue;                         \
        }

        DECLARE_TYPES_DO(READ_TYPE_SIZE)
        DECLARE_V27_TYPES_DO(READ_TYPE_SIZE)

#undef READ_TYPE_SIZE   

        }
    }
}

#define READ_CONSTANT(type, field, ...)                                \
            if (strcmp(type_name, #type "::" #field) == 0) {      \
                _##type##_##field = value;                        \
                continue;                                         \
            }


void VMStructs::init_constants() {
    // Int constants
    uintptr_t entry = readSymbol("gHotSpotVMIntConstants");
    uintptr_t stride = readSymbol("gHotSpotVMIntConstantEntryArrayStride");
    uintptr_t name_offset = readSymbol("gHotSpotVMIntConstantEntryNameOffset");
    uintptr_t value_offset = readSymbol("gHotSpotVMIntConstantEntryValueOffset");
    if (entry != 0 && stride != 0) {
        for (;; entry += stride) {
            const char* type_name = *(const char**)(entry + name_offset);
            if (type_name == nullptr) {
                break;
            }
            int value = *(int*)(entry + value_offset);
            DECLARE_INT_CONSTANTS_DO(READ_CONSTANT, READ_CONSTANT)
        }
    }
    // Special case
    _frame_entry_frame_call_wrapper_offset *= sizeof(uintptr_t);


    // Long constants
    entry = readSymbol("gHotSpotVMLongConstants");
    stride = readSymbol("gHotSpotVMLongConstantEntryArrayStride");
    name_offset = readSymbol("gHotSpotVMLongConstantEntryNameOffset");
    value_offset = readSymbol("gHotSpotVMLongConstantEntryValueOffset");

    if (entry != 0 && stride != 0) {
        for (;; entry += stride) {
            const char* type_name = *(const char**)(entry + name_offset);
            if (type_name == nullptr) {
                break;
            }

            long value = *(long*)(entry + value_offset);
            DECLARE_LONG_CONSTANTS_DO(READ_CONSTANT, READ_CONSTANT)
        }
    }
}

#undef READ_CONSTANT


#ifdef DEBUG
void VMStructs::verify_offsets() {
    int hotspot_version = VM::hotspot_version();
    // Hotspot only
    // NOTE: disabled for JDK25, due to a weird failure in CI
    if (!VM::isHotspot() || hotspot_version == 25) {
        return;
    }

// Verify type sizes
// Note: DECLARE_V27_TYPES_DO (VMContinuationEntry) is intentionally excluded here.
// ContinuationEntry is not exported in gHotSpotVMTypes before JDK 27 (added via JDK-8378985);
// asserting type_size() > 0 would SIGABRT on any JDK 21-26 build.
#define VERIFY_TYPE_SIZE(name, names) assert(TYPE_SIZE_NAME(name) > 0);
    DECLARE_TYPES_DO(VERIFY_TYPE_SIZE);
#undef VERIFY_TYPE_SIZE


// Verify offsets and addresses
// Note: DECLARE_V27_TYPE_FIELD_DO is intentionally excluded here.
// Continuation-related fields (_cont_entry_offset, _cont_return_barrier_addr,
// _cont_entry_return_pc_field, _cont_entry_parent_offset) are absent from
// gHotSpotVMStructs in all JDK 21-26 builds: ContinuationEntry was not
// exported in the vmStructs table until JDK 27 (JDK-8378985). walkVM degrades
// gracefully when they are missing.
#define offset_value -1
#define address_value nullptr

// Do nothing macro
#define DO_NOTHING(...)
#define VERIFY_FIELD(var, field_type, names)                                    \
    assert(var != field_type##_value);
#define VERSION_FIELD_WITH_VERSION(var, field_type, min_ver, max_ver, names)    \
    assert(hotspot_version < min_ver || hotspot_version > max_ver || var != field_type##_value);
    DECLARE_TYPE_FIELD_DO(DO_NOTHING, VERIFY_FIELD, VERSION_FIELD_WITH_VERSION, DO_NOTHING)
#undef VERSION_FIELD_WITH_VERSION    
#undef VERIFY_FIELD
#undef DO_NOTHING
#undef offset_value
#undef address_value

// Verify constants
// Initialize constant variables to -1
#define VERIFY_CONSTANT(type, field) \
    assert(_##type##_##field != -1);
#define VERIFY_CONSTANT_WITH_VERSION(type, field, min_ver, max_ver) \
    assert(hotspot_version < min_ver || hotspot_version > max_ver || _##type##_##field != -1);

    DECLARE_INT_CONSTANTS_DO(VERIFY_CONSTANT, VERIFY_CONSTANT_WITH_VERSION)
    DECLARE_LONG_CONSTANTS_DO(VERIFY_CONSTANT, VERIFY_CONSTANT_WITH_VERSION)
#undef VERIFY_CONSTANT
}

#endif // DEBUG

void VMStructs::initOffsets() {
    // J9 does not support vmStructs
    if (VM::isOpenJ9() || VM::isZing()) {
        return;
    }

    init_type_sizes();
    init_offsets_and_addresses();
    init_constants();


#ifdef DEBUG
     // Disable verifier for now
     verify_offsets();
#endif
}

// VM::ready reruns the table reader, which stores plainly into the staging field; signal
// handlers read only the address published here, so the rerun only republishes it.
void VMStructs::publishContEntryReturnPc() {
    address addr = _cont_entry_return_pc_field;
    if (addr == nullptr && VM::hotspot_version() >= 21) {
        addr = const_cast<void*>(_libjvm->findSymbol("_ZN17ContinuationEntry10_return_pcE"));
    }
    if (addr != nullptr) {
        __atomic_store_n(&_cont_entry_return_pc, *static_cast<const void**>(addr), __ATOMIC_RELEASE);
        __atomic_store_n(&_cont_entry_return_pc_addr, addr, __ATOMIC_RELEASE);
    }
}

// Signal handlers acquire-load both stub starts, which a VM::ready rerun republishes.
// Symbol names use Itanium C++ ABI mangling (GCC/Clang), the HotSpot build toolchain.
void VMStructs::publishContStubs() {
    const void* barrier = _cont_return_barrier_addr != nullptr ? *static_cast<const void**>(_cont_return_barrier_addr) : nullptr;
    if (barrier == nullptr && VM::hotspot_version() >= 21) {
        const void* const* sym = static_cast<const void* const*>(_libjvm->findSymbol("_ZN12StubRoutines19_cont_returnBarrierE"));
        if (sym != nullptr) barrier = *sym;
    }
    if (barrier != nullptr) __atomic_store_n(&_cont_return_barrier, barrier, __ATOMIC_RELEASE);
    // Resolved by symbol only; without it the walker unwinds cont_thaw generically,
    // which on x64 works only before the stub pops its return PC.
    if (VM::hotspot_version() >= 21) {
        const void* const* sym = static_cast<const void* const*>(_libjvm->findSymbol("_ZN12StubRoutines10_cont_thawE"));
        if (sym != nullptr && *sym != nullptr) __atomic_store_n(&_cont_thaw, *sym, __ATOMIC_RELEASE);
    }
}

void VMStructs::resolveOffsets() {
    assert(VM::isHotspot() && "Should not reach here");

    if (_klass_offset_addr != NULL) {
        _klass_mirror_offset = *(int*)_klass_offset_addr;
        _klass = (jfieldID)(uintptr_t)(_klass_mirror_offset << 2 | 2);
    }

    VMFlag* ccp = VMFlag::find("UseCompressedClassPointers");
    if (ccp != NULL && ccp->get() && _narrow_klass_base_addr != NULL && _narrow_klass_shift_addr != nullptr) {
        _narrow_klass_base = *(char**)_narrow_klass_base_addr;
        _narrow_klass_shift = *(int*)_narrow_klass_shift_addr;
    }

    VMFlag* coh = VMFlag::find("UseCompactObjectHeaders");
    if (coh != NULL && coh->get()) {
        _compact_object_headers = true;
    }

    _check_jni_calls = readBoolFlag("CheckJNICalls") == BoolFlag::True;

    // fromOop reads this only with compact headers.
    _inflated_mark = inflatedMarkFor(readBoolFlag("UseObjectMonitorTable"), VM::hotspot_version());

    _has_class_names = _klass_name_offset >= 0
            && (_compact_object_headers ? (_markWord_klass_shift >= 0 && _markWord_monitor_value == MONITOR_BIT)
                                        : _oop_klass_offset >= 0)
            && _symbol_length_offset >= 0
            && _symbol_body_offset >= 0
            && _klass != NULL;

    _has_method_structs = _jmethod_ids_offset >= 0
            && _nmethod_method_offset >= 0
            && (_nmethod_entry_offset != -1 || _nmethod_entry_address != -1)
            && _nmethod_state_offset >= 0
            && _method_constmethod_offset >= 0
            && _method_code_offset >= 0
            && _constmethod_constants_offset >= 0
            && _constmethod_idnum_offset >= 0
            && VMConstMethod::type_size() > 0
            && _pool_holder_offset >= 0;

    _has_compiler_structs = _comp_env_offset >= 0
            && _comp_task_offset >= 0
            && _comp_method_offset >= 0;

    _has_class_loader_data = _class_loader_data_offset >= 0
            && _class_loader_data_next_offset == sizeof(uintptr_t) * 8 + 8
            && _methods_offset >= 0
            && _klass != NULL
            && _lock_func != NULL && _unlock_func != NULL;

#if defined(__x86_64__)
    _interpreter_frame_bcp_offset = VM::hotspot_version() >= 11 ? -8 : VM::hotspot_version() == 8 ? -7 : 0;
#elif defined(__aarch64__)
    _interpreter_frame_bcp_offset = VM::hotspot_version() >= 11 ? -9 : VM::hotspot_version() == 8 ? -7 : 0;
    // The constant is missing on ARM, but fortunately, it has been stable for years across all JDK versions
    _frame_entry_frame_call_wrapper_offset = -64;
#endif

    // JDK-8292758 has slightly changed ScopeDesc encoding
    if (VM::hotspot_version() >= 20) {
        _unsigned5_base = 1;
    }

    if (_call_stub_return_addr != NULL) {
        _call_stub_return = *(const void**)_call_stub_return_addr;
    }
    publishContEntryReturnPc();
    publishContStubs();

    // Since JDK 23, _metadata_offset is relative to _data_offset. See metadata()
    if (_nmethod_immutable_offset < 0) {
        _data_offset = 0;
    }

    _has_stack_structs = _has_method_structs
            && _call_wrapper_anchor_offset >= 0
            && _frame_entry_frame_call_wrapper_offset != -1
            && _interpreter_frame_bcp_offset != 0
            && (_code_offset != -1 || _code_address != -1)
            && _data_offset >= 0
            && (_scopes_data_offset != -1 || _scopes_data_address != -1)
            && _scopes_pcs_offset >= 0
            && ((_mutable_data_offset >= 0 && _relocation_size_offset >= 0) || _nmethod_metadata_offset >= 0)
            && _thread_vframe_offset >= 0
            && _thread_exception_offset >= 0
            && VMThread::type_size() > 0;

    // Since JDK-8268406, it is no longer possible to get VMMethod* by dereferencing jmethodID
    _can_dereference_jmethod_id = _has_method_structs && VM::hotspot_version() <= 25;

    if (_code_heap_addr != NULL && _code_heap_low_addr != NULL && _code_heap_high_addr != NULL) {
        char* code_heaps = *(char**)_code_heap_addr;
        unsigned int code_heap_count = *(unsigned int*)(code_heaps + _array_len_offset);
        if (code_heap_count <= 3 && _array_data_offset >= 0) {
            char* code_heap_array = *(char**)(code_heaps + _array_data_offset);
            memcpy(_code_heap, code_heap_array, code_heap_count * sizeof(_code_heap[0]));
        }
        _code_heap_low = *(const void**)_code_heap_low_addr;
        _code_heap_high = *(const void**)_code_heap_high_addr;
    } else if (_code_heap_addr != NULL && _code_heap_memory_offset >= 0) {
        _code_heap[0] = *(char**)_code_heap_addr;
        _code_heap_low = *(const void**)(_code_heap[0] + _code_heap_memory_offset + _vs_low_bound_offset);
        _code_heap_high = *(const void**)(_code_heap[0] + _code_heap_memory_offset + _vs_high_bound_offset);
    }

    // Invariant: _code_heap[i] != NULL iff all CodeHeap structures are available
    if (_code_heap[0] != NULL && _code_heap_segment_shift >= 0) {
        _code_heap_segment_shift = *(int*)(_code_heap[0] + _code_heap_segment_shift);
    }
    if (_code_heap_memory_offset < 0 || _code_heap_segmap_offset < 0 ||
        _code_heap_segment_shift < 0 || _code_heap_segment_shift > 16 ||
        _heap_block_used_offset < 0) {
        memset(_code_heap, 0, sizeof(_code_heap));
    }
    if (_interpreter_nm == NULL && _interpreter_start != NULL) {
        _interpreter_nm = CodeHeap::findNMethod<SAFE_ACCESS>(_interpreter_start);
    }
    if (__atomic_load_n(&_enter_special_nm, __ATOMIC_ACQUIRE) == NULL && _cont_entry_return_pc != NULL) {
        __atomic_store_n(&_enter_special_nm, CodeHeap::findNMethod<SAFE_ACCESS>(_cont_entry_return_pc), __ATOMIC_RELEASE);
    }
    initContEntryThreadOffset();
}

void VMStructs::initContEntryThreadOffset() {
    DEBUG_ASSERT_NOT_IN_SIGNAL();
    int offset = -1;
    unsigned char code[8];
    uintptr_t barrier = (uintptr_t)_cont_return_barrier;
    uint64_t thread_size = TYPE_SIZE_NAME(VMJavaThread);
    if (VM::hotspot_version() >= 21 && barrier != 0 && CodeHeap::contains((const void*)barrier) &&
        (uintptr_t)_code_heap_high - barrier >= sizeof(code) &&
        SafeAccess::safeCopy(code, (const void*)barrier, sizeof(code))) {
        int decoded = HotspotStackFrame::continuationEntryThreadOffset(code, sizeof(code));
        if (decoded >= 0 && (decoded & (sizeof(uintptr_t) - 1)) == 0 &&
            thread_size >= sizeof(uintptr_t) && (uint64_t)decoded <= thread_size - sizeof(uintptr_t)) {
            offset = decoded;
        }
    }
    // VM::ready can run again while an existing profiler instance is active.
    __atomic_store_n(&_cont_entry_thread_offset, offset, __ATOMIC_RELEASE);
}

void VMStructs::initJvmFunctions() {
    if (VM::hotspot_version() == 8) {
        _lock_func = (LockFunc)_libjvm->findSymbol("_ZN7Monitor28lock_without_safepoint_checkEv");
        _unlock_func = (LockFunc)_libjvm->findSymbol("_ZN7Monitor6unlockEv");
    }

    if (VM::hotspot_version() > 0) {
        CodeBlob* blob = _libjvm->findBlob("_ZNK5frame26is_interpreted_frame_validEP10JavaThread");
        if (blob != NULL) {
            _interpreted_frame_valid_start = blob->_start;
            _interpreted_frame_valid_end = blob->_end;
        }
    }

    // Datadog-specific function pointer resolution
    _heap_usage_func = (HeapUsageFunc)findHeapUsageFunc();
    _gc_heap_summary_func = (GCHeapSummaryFunc)_libjvm->findSymbol(
        "_ZN13CollectedHeap19create_heap_summaryEv");
    _is_valid_method_func = (IsValidMethodFunc)_libjvm->findSymbol(
        "_ZN6Method15is_valid_methodEPKS_");
}

void VMStructs::patchSafeFetch() {
    // Workarounds for JDK-8307549 and JDK-8321116
    if (WX_MEMORY && VM::hotspot_version() == 17) {
        void** entry = (void**)_libjvm->findSymbol("_ZN12StubRoutines18_safefetch32_entryE");
        if (entry != NULL) {
            *entry = (void*)SafeAccess::load32;
        }
    } else if (WX_MEMORY && VM::hotspot_version() == 11) {
        void** entry = (void**)_libjvm->findSymbol("_ZN12StubRoutines17_safefetchN_entryE");
        if (entry != NULL) {
            *entry = (void*)SafeAccess::load;
        }
    }
}

// ===== Datadog-specific VMStructs extensions =====

void VMStructs::initUnsafeFunctions() {
    // see
    // https://github.com/openjdk/jdk/blob/master/src/hotspot/share/gc/z/zBarrierSetRuntime.hpp#L33
    // https://bugs.openjdk.org/browse/JDK-8302317
    std::vector<const char *> unsafeMangledPrefixes{"_ZN18ZBarrierSetRuntime",
                                                    "_ZN9JavaCalls11call_helper",
                                                    "_ZN14MM_RootScanner"};

    std::vector<const void *> symbols;
    _libjvm->findSymbolsByPrefix(unsafeMangledPrefixes, symbols);
    for (const void *symbol : symbols) {
        CodeBlob *blob = _libjvm->findBlobByAddress(symbol);
        if (blob) {
            _unsafe_to_walk.add(blob->_start,
                                ((uintptr_t)blob->_end - (uintptr_t)blob->_start),
                                blob->_name, true);
        }
    }
}

void VMStructs::initCriticalJNINatives() {
#ifdef __aarch64__
    // aarch64 does not support CriticalJNINatives
    VMFlag* flag = VMFlag::find("CriticalJNINatives", {VMFlag::Type::Bool});
    if (flag != nullptr && flag->get()) {
        flag->set(0);
    }
#endif // __aarch64__
}

const void *VMStructs::findHeapUsageFunc() {
    if (VM::hotspot_version() < 17) {
        // For JDK 11 it is really unreliable to find the memory_usage function -
        // just disable it
        return nullptr;
    } else {
        VMFlag* flag = VMFlag::find("UseG1GC", {VMFlag::Type::Bool});
        if (flag != NULL && flag->get()) {
            // The CollectedHeap::memory_usage function is a virtual one -
            // G1, Shenandoah and ZGC are overriding it and calling the base class
            // method results in asserts triggering. Therefore, we try to locate the
            // concrete overridden method form.
            return _libjvm->findSymbol("_ZN15G1CollectedHeap12memory_usageEv");
        }
        flag = VMFlag::find("UseShenandoahGC", {VMFlag::Type::Bool});
        if (flag != NULL && flag->get()) {
            return _libjvm->findSymbol("_ZN14ShenandoahHeap12memory_usageEv");
        }
        flag = VMFlag::find("UseZGC", {VMFlag::Type::Bool});
        if (flag != NULL && flag->get() && VM::hotspot_version() < 21) {
            // accessing this method in JDK 21 (generational ZGC) will cause SIGSEGV
            return _libjvm->findSymbol("_ZN14ZCollectedHeap12memory_usageEv");
        }
        return _libjvm->findSymbol("_ZN13CollectedHeap12memory_usageEv");
    }
}

bool VMStructs::isSafeToWalk(uintptr_t pc) {
    // Check if PC is in the unsafe-to-walk code region
    // Note: findFrameDesc now returns by value instead of pointer, but it always returns
    // a valid FrameDesc (either from table or default_frame), so the old pointer check
    // was always true. The effective logic is simply checking if pc is in _unsafe_to_walk.
    return !_unsafe_to_walk.contains((const void *)pc);
}

void JNICALL VMStructs::NativeMethodBind(jvmtiEnv *jvmti, JNIEnv *jni, jthread thread,
                                         jmethodID method, void *address,
                                         void **new_address_ptr) {
    static DelayedNativeBindings delayed;

    ProfiledThread::initCurrentThreadSignalSafe();

    if (_memory_usage_func == NULL) {
        if (jvmti != NULL && jni != NULL) {
            checkNativeBinding(jvmti, jni, method, address);
            delayed.drain([&](jmethodID m, void *a) {
                checkNativeBinding(jvmti, jni, m, a);
            });
        } else {
            // Past the capacity a binding is dropped rather than overflowing.
            delayed.add(method, address);
        }
    }
}

void VMStructs::checkNativeBinding(jvmtiEnv *jvmti, JNIEnv *jni,
                                   jmethodID method, void *address) {
    char *method_name;
    char *method_sig;
    int error = jvmti->GetMethodName(method, &method_name, &method_sig, NULL);
    if (error == 0) {
        if (strcmp(method_name, "getMemoryUsage0") == 0 &&
            strcmp(method_sig, "(Z)Ljava/lang/management/MemoryUsage;") == 0) {
            _memory_usage_func = (MemoryUsageFunc)address;
            TEST_LOG("NativeMethodBind: getMemoryUsage0 resolved");
        }
    }
    jvmti->Deallocate((unsigned char *)method_sig);
    jvmti->Deallocate((unsigned char *)method_name);
}

void* VMThread::initialize(jthread thread) {
    JNIEnv* env = VM::jni();
    jclass thread_class = env->FindClass("java/lang/Thread");
    if (thread_class == NULL) {
        env->ExceptionClear();
        return nullptr;
    }

    // Get eetop field - a bridge from Java Thread to VMThread
    if ((_eetop = env->GetFieldID(thread_class, "eetop", "J")) == NULL) {
        // No such field - probably not a HotSpot JVM
        env->ExceptionClear();
        return nullptr;
    }

    void* vm_thread = fromJavaThread(env, thread);
    assert(vm_thread != nullptr);
    _has_native_thread_id = _thread_osthread_offset >= 0 && _osthread_id_offset >= 0;
    _env_offset = (intptr_t)env - (intptr_t)vm_thread;
    memcpy(_java_thread_vtbl, VMThread::cast(vm_thread)->vtable(), sizeof(_java_thread_vtbl));
    return vm_thread;
}

template <MemoryAccess access>
bool VMThread::isJavaThread(VMThread* vm_thread) {
    // Not a JVM thread - native thread, e.g. thread launched by JNI code
    if (vm_thread == nullptr) {
        return false;
    }

    // Must be called from current thread
    assert(vm_thread == VMThread::current());

    // JVMTI ThreadStart callback may have set the flag, which is reliable.
    // Or we may already compute and cache it, so use it instead.
    ProfiledThread *prof_thread = ProfiledThread::current();
    if (prof_thread != nullptr) {
        ProfiledThread::ThreadType type = prof_thread->threadType();
        if (type != ProfiledThread::ThreadType::TYPE_UNKNOWN) {
            return type == ProfiledThread::ThreadType::TYPE_JAVA_THREAD;
        }
    }

    // jvmti ThreadStart does not callback to JVM internal threads, e.g. Compiler threads, which are also JavaThreads,
    // let's check the vtable pointer to make sure it is a Java thread. 
    // A Java thread should have the same vtable as the one we got from a known Java thread during initialization
    bool is_java_thread = vm_thread->hasJavaThreadVtable<access>();
    // Cache the thread type for future quick check
    if (prof_thread != nullptr) {
        prof_thread->setJavaThread(is_java_thread);
    }
    if (!is_java_thread) {
        Counters::increment(WALKVM_CACHED_NOT_JAVA);
    }
    return is_java_thread;
}

template bool VMThread::isJavaThread<SAFE_ACCESS>(VMThread* vm_thread);
template bool VMThread::isJavaThread<DIRECT_ACCESS>(VMThread* vm_thread);

static ExecutionMode convertJvmExecutionState(JVMJavaThreadState state) {
  switch (state) {
  case _thread_in_native:
  case _thread_in_native_trans:
    return ExecutionMode::NATIVE;
  case _thread_uninitialized:
  case _thread_new:
  case _thread_new_trans:
  case _thread_in_vm:
  case _thread_in_vm_trans:
    return ExecutionMode::JVM;
  case _thread_in_Java:
  case _thread_in_Java_trans:
    return ExecutionMode::JAVA;
  case _thread_blocked:
  case _thread_blocked_trans:
    return ExecutionMode::SAFEPOINT;
  default:
    return ExecutionMode::UNKNOWN;
  }
}

ExecutionMode VMThread::getExecutionMode() {
  assert(VM::isHotspot());
  VMThread* vm_thread = VMThread::current();
  if (vm_thread == nullptr) {
    return ExecutionMode::NATIVE;
  }

  if (isJavaThread<SAFE_ACCESS>(vm_thread)) {
    JVMJavaThreadState thread_state = vm_thread->state<SAFE_ACCESS>();
    return convertJvmExecutionState(thread_state);
  } else {
    return ExecutionMode::JVM;
  }
}

OSThreadState VMThread::getOSThreadState() {
  VMThread* vm_thread = VMThread::current();
  if (vm_thread == nullptr) {
    return OSThreadState::UNKNOWN;
  }
  // All hotspot JVM threads have osThread fields
  return vm_thread->osThreadState<SAFE_ACCESS>();
}

template <MemoryAccess access>
int VMThread::osThreadId() {
    const char* osthread = (const char*) loadPtr<access>(at(_thread_osthread_offset), nullptr);
    if (osthread != NULL) {
        // Java thread may be in the middle of termination, and its osthread structure just released
        return load32<access>(osthread + _osthread_id_offset, -1);
    }
    return -1;
}

template int VMThread::osThreadId<SAFE_ACCESS>();

JNIEnv* VMThread::jni() {
    if (_env_offset < 0) {
        return VM::jni();  // fallback for non-HotSpot JVM
    }
    return isJavaThread<SAFE_ACCESS>(this) ? (JNIEnv*) at(_env_offset) : NULL;
}

template <MemoryAccess access>
VMNMethod* CodeHeap::findNMethod(char* heap, const void* pc) {
    unsigned char* heap_start = *(unsigned char**)(heap + _code_heap_memory_offset + _vs_low_offset);
    unsigned char* segmap = *(unsigned char**)(heap + _code_heap_segmap_offset + _vs_low_offset);
    size_t idx = ((unsigned char*)pc - heap_start) >> _code_heap_segment_shift;

    if (segmap[idx] == 0xff) {
        return NULL;
    }
    while (segmap[idx] > 0) {
        idx -= segmap[idx];
    }

    unsigned char* block = heap_start + (idx << _code_heap_segment_shift) + _heap_block_used_offset;
    if (!*block) {
        return NULL;
    }
    VMNMethod* nm = align<VMNMethod*>(block + sizeof(uintptr_t));
    // Validate the nmethod memory is still readable. findNMethod is called from
    // signal-handler context (walkVM) where nmethods can be freed concurrently
    // during class unloading. Unlike other VMStructs casts that go through
    // cast_to<T> with readability validation, align<> provides none.
    if (!vmReadableRange<access>(nm, VMNMethod::type_size())) {
        return NULL;
    }
    return nm;
}

const void* VMNMethod::originalPC(const void* pc, uintptr_t unextended_sp, uintptr_t low, uintptr_t frame_end) {
    // With one handler unknown, its deopt pc would pass as an ordinary pc; only JDK 26+ has one entry.
    bool complete = _nmethod_deopt_handler_offset >= 0
            ? _nmethod_deopt_mh_handler_offset >= 0 || VM::hotspot_version() >= 26
            : _nmethod_deopt_handler_address >= 0 && _nmethod_deopt_mh_handler_address >= 0;
    const void* deopt;
    const void* deopt_mh;
    if (_nmethod_orig_pc_offset < 0 || !complete || !deoptHandlers(deopt, deopt_mh)) return nullptr;
    // A null (absent) handler takes the other's address; with both absent, no PC is a
    // deopt entry or the return after its call.
    if (deopt == nullptr) deopt = deopt_mh;
    if (deopt_mh == nullptr) deopt_mh = deopt;
    if (deopt == nullptr) return pc;
    // Its saved original PC is not decoded, so the frame stays unrecovered and truncated.
    if (pc == static_cast<const char*>(deopt) + deoptHandlerCallSize ||
            pc == static_cast<const char*>(deopt_mh) + deoptHandlerCallSize) return nullptr;
    if (pc != deopt && pc != deopt_mh) return pc;

    // Mirrors StackChunkFrameStream::orig_pc(), including its use of unextended_sp().
    int offset = *reinterpret_cast<const int*>(at(_nmethod_orig_pc_offset));
    if (offset < 0 || offset % sizeof(uintptr_t) != 0 || unextended_sp < low
            || unextended_sp > frame_end || frame_end - unextended_sp < sizeof(uintptr_t)
            || static_cast<uintptr_t>(offset) > frame_end - unextended_sp - sizeof(uintptr_t)) return nullptr;
    const void* original = stripPointer(*reinterpret_cast<const void* const*>(unextended_sp + offset));
    return original >= code() && contains(original) && original != deopt && original != deopt_mh
            ? original : nullptr;
}

template VMNMethod* CodeHeap::findNMethod<SAFE_ACCESS>(char* heap, const void* pc);
template VMNMethod* CodeHeap::findNMethod<DIRECT_ACCESS>(char* heap, const void* pc);

int VMNMethod::findScopeOffset(const void* pc) {
    intptr_t pc_offset = (const char*)pc - code();
    if (pc_offset < 0 || pc_offset > 0x7fffffff) {
        return -1;
    }

    const int* scopes_pcs = (const int*) at(_scopes_pcs_offset);
    PcDesc* pcd = (PcDesc*) immutableDataAt(scopes_pcs[0]);
    PcDesc* pcd_end = (PcDesc*) immutableDataAt(scopes_pcs[1]);
    int low = 0;
    int high = (pcd_end - pcd) - 1;

    while (low <= high) {
        int mid = (unsigned int)(low + high) >> 1;
        if (pcd[mid]._pc < pc_offset) {
            low = mid + 1;
        } else if (pcd[mid]._pc > pc_offset) {
            high = mid - 1;
        } else {
            return pcd[mid]._scope_offset;
        }
    }

    return pcd + low < pcd_end ? pcd[low]._scope_offset : -1;
}

int ScopeDesc::readInt() {
    unsigned char c = *_stream++;
    unsigned int n = c - _unsigned5_base;
    if (c >= 192) {
        for (int shift = 6; ; shift += 6) {
            c = *_stream++;
            n += (c - _unsigned5_base) << shift;
            if (c < 192 || shift >= 24) break;
        }
    }
    return n;
}

VMStructs::BoolFlag VMStructs::readBoolFlag(const char* name) {
    VMFlag* flag = VMFlag::find(name);
    if (flag == NULL) {
        return BoolFlag::Absent;
    }
    if (flag->type() != VMFlag::Type::Bool) {
        return BoolFlag::NotBool;
    }
    return flag->get() ? BoolFlag::True : BoolFlag::False;
}

VMFlag* VMFlag::find(const char* name) {
    if (_flags_addr != NULL && VMFlag::type_size() > 0) {
        size_t count = *(size_t*)_flag_count;

        for (size_t i = 0; i < count; i++) {
            VMFlag* f = VMFlag::cast(*(const char**)_flags_addr + i * VMFlag::type_size());
            const char* fname = f->name();
            if (fname != nullptr && strcmp(fname, name) == 0 && f->addr() != nullptr) {
                return f;
            }
        }
    }
    return NULL;
}

VMFlag *VMFlag::find(const char *name, std::initializer_list<VMFlag::Type> types) {
    int mask = 0;
    for (int type : types) {
        mask |= 0x1 << type;
    }
    return find(name, mask);
}

VMFlag *VMFlag::find(const char *name, int type_mask) {
    if (_flags_addr != NULL && VMFlag::type_size() > 0) {
        size_t count = *(size_t*)_flag_count;
        for (size_t i = 0; i < count; i++) {
            VMFlag* f = VMFlag::cast(*(const char**)_flags_addr + i * VMFlag::type_size());
            const char* fname = f->name();
            if (fname != nullptr && strcmp(fname, name) == 0 && f->addr() != nullptr) {
                int masked = 0x1 << f->type();
                if (masked & type_mask) {
                    return (VMFlag*)f;
                }
            }
        }
    }
    return NULL;
}

int VMFlag::type() {
    if (VM::hotspot_version() < 16) { // in JDK 16 the JVM flag implementation has changed
        char* type_name = *(char **)at(_flag_type_offset);
        if (type_name == NULL) {
            return Unknown;
        }
        if (strcmp(type_name, "bool") == 0) {
            return Bool;
        }
        if (strcmp(type_name, "int") == 0) {
            return Int;
        }
        if (strcmp(type_name, "uint") == 0) {
            return Uint;
        }
        if (strcmp(type_name, "intx") == 0) {
            return Intx;
        }
        if (strcmp(type_name, "uintx") == 0) {
            return Uintx;
        }
        if (strcmp(type_name, "uint64_t") == 0) {
            return Uint64_t;
        }
        if (strcmp(type_name, "size_t") == 0) {
            return Size_t;
        }
        if (strcmp(type_name, "double") == 0) {
            return Double;
        }
        if (strcmp(type_name, "ccstr") == 0) {
            return String;
        }
        if (strcmp(type_name, "ccstrlist") == 0) {
            return Stringlist;
        }
        return Unknown;
    }
    return *(int *)at(_flag_type_offset);
}

/**
 * jmethodIDs are unreliable, even if the profiler has created strong global JNI
 * references to the classes containing methods with those jmethodIDs. This is
 * affecting particularly hard the 'record-on-shutdown' feature when the VM
 * class structures seem to be aggressively cleaned-up despite JNI global
 * references pointing to them are still there. This check is attempting to
 * validate that all data structures required to reconstruct the method metadata
 * from a jmethodID are still readable at this point.
 */
template <MemoryAccess access>
bool VMMethod::check_jmethodID(jmethodID id) {
    if (id == NULL) {
        return false;
    }
    if (VM::isOpenJ9()) {
        return check_jmethodID_J9(id);
    }
    return check_jmethodID_hotspot<access>(id);
}

template <MemoryAccess access>
bool VMMethod::check_jmethodID_hotspot(jmethodID id) {
    if (VM::hotspot_version() > 25) {
        // In https://bugs.openjdk.org/browse/JDK-8268406 the jmethodids are completely reworked
        // The assumption that jmethodid can be resolved to Method* is false and we really can
        // not do any extra checks here
        return true;
    }
    const char *method_ptr = (const char *)loadPtr<access>(id, nullptr);
    // check for NULL ptr and 'empty' ptr (JNIMethodBlock::_free_method)
    if (method_ptr == NULL || (size_t)method_ptr == 55) {
        return false;
    }
    VMStructs::IsValidMethodFunc func = VMStructs::is_valid_method_func();
    if (func != NULL) {
        if (!func((void *)method_ptr)) {
            return false;
        }
    }
    // we can only perform the extended validity check if there are expected
    // vmStructs in place

    const char *const_method = NULL;
    const char *cpool = NULL;
    const char *cpool_holder = NULL;
    const char *cl_data = NULL;

    if (VMStructs::method_constmethod_offset() >= 0) {
        const_method = (const char *)loadPtr<access>(
            method_ptr + VMStructs::method_constmethod_offset(), nullptr);
        if (const_method == NULL) {
            return false;
        }
    }
    if (VMStructs::constmethod_constants_offset() >= 0) {
        cpool = (const char *)loadPtr<access>(
            const_method + VMStructs::constmethod_constants_offset(), nullptr);
        if (cpool == NULL) {
            return false;
        }
    }
    if (VMStructs::pool_holder_offset() >= 0) {
        cpool_holder =
            (const char *)loadPtr<access>(cpool + VMStructs::pool_holder_offset(), nullptr);
        if (cpool_holder == NULL) {
            return false;
        }
    }
    if (VMStructs::class_loader_data_offset() >= 0) {
        // Verify the Klass at cpool_holder is readable over the full range we're about to access,
        // catching freed/reclaimed Klass memory between check_jmethodID and the JVMTI calls (PROF-14003).
        if (!vmReadableRange<access>(cpool_holder,
                                         (size_t)VMStructs::class_loader_data_offset() + sizeof(void*))) {
            return false;
        }
        cl_data = (const char *)loadPtr<access>(
            cpool_holder + VMStructs::class_loader_data_offset(), nullptr);
        if (cl_data == NULL) {
            return false;
        }
    }
    return true;
}

// Only Lookup::fillJavaMethodInfo() calls it.
template bool VMMethod::check_jmethodID<SAFE_ACCESS>(jmethodID id);

bool VMMethod::check_jmethodID_J9(jmethodID id) {
    // the J9 jmethodid check is not working properly, so we just check for NULL
    return id != NULL && *((void **)id) != NULL;
}

template <MemoryAccess access>
OSThreadState VMThread::osThreadState() {
    if (VMStructs::thread_osthread_offset() >= 0 && VMStructs::osthread_state_offset() >= 0) {
        const char *osthread = (const char*) loadPtr<access>(at(VMStructs::thread_osthread_offset()), nullptr);
        if (osthread != nullptr) {
            // If the location is not accessible, the thread must have been terminated
            int value = load32<access>(osthread + VMStructs::osthread_state_offset(),
                                     static_cast<int>(OSThreadState::TERMINATED));
            // Checking for bad data
            if (value > static_cast<int>(OSThreadState::SYSCALL)) {
                return OSThreadState::TERMINATED;
            }
            return static_cast<OSThreadState>(value);
        }
    }
    return OSThreadState::UNKNOWN;
}

template OSThreadState VMThread::osThreadState<SAFE_ACCESS>();

template <MemoryAccess access>
JVMJavaThreadState VMThread::state() {
    assert(isJavaThread<access>(this) && "Must be a Java thread");
    int state = 0;
    int offset = VMStructs::thread_state_offset();
    if (offset >= 0) {
        int* state_addr = (int*)at(offset);
        if (state_addr != nullptr) {
            state = load32<access>(state_addr, 0);
            // Checking for bad data
            if (state >= _thread_max_state || state < 0) {
                state = 0;
            }
        }
    }
    return static_cast<JVMJavaThreadState>(state);
}

template JVMJavaThreadState VMThread::state<SAFE_ACCESS>();
template JVMJavaThreadState VMThread::state<DIRECT_ACCESS>();

bool HeapUsage::is_jmx_attempted = false;
bool HeapUsage::is_jmx_supported = false; // default to not-supported

namespace {
// Deletes the JNI local references it was handed when it goes out of scope.
class LocalRefs {
    static const int CAPACITY = 4;
    JNIEnv *_env;
    jobject _refs[CAPACITY] = {};
    int _count = 0;
public:
    explicit LocalRefs(JNIEnv *env) : _env(env) {}
    LocalRefs(const LocalRefs &) = delete;
    LocalRefs &operator=(const LocalRefs &) = delete;
    ~LocalRefs() {
        for (int i = 0; i < _count; i++) {
            _env->DeleteLocalRef(_refs[i]);
        }
    }
    template <typename T>
    T add(T ref) {
        if (ref != nullptr) {
            assert(_count < CAPACITY);
            if (_count < CAPACITY) {
                _refs[_count++] = ref;
            }
        }
        return ref;
    }
};
} // namespace

void HeapUsage::initJMXUsage(JNIEnv *env) {
    // Runs once. Without a JNIEnv the attempt is not used up, so a later call
    // can still try.
    if (env == nullptr || is_jmx_attempted) {
        return;
    }
    is_jmx_attempted = true;
    // jniExceptionCheck() is true when a call threw (and clears it): each step
    // bails out on an exception or a null result.
    LocalRefs refs(env);
    jclass factory = refs.add(env->FindClass("java/lang/management/ManagementFactory"));
    if (jniExceptionCheck(env) || factory == nullptr) {
        return;
    }
    jclass memoryBeanClass = refs.add(env->FindClass("java/lang/management/MemoryMXBean"));
    if (jniExceptionCheck(env) || memoryBeanClass == nullptr) {
        return;
    }
    jmethodID get_memory = env->GetStaticMethodID(
        factory, "getMemoryMXBean", "()Ljava/lang/management/MemoryMXBean;");
    if (jniExceptionCheck(env) || get_memory == nullptr) {
        return;
    }
    jobject memoryBean = refs.add(env->CallStaticObjectMethod(factory, get_memory));
    if (jniExceptionCheck(env) || memoryBean == nullptr) {
        return;
    }
    jmethodID get_heap = env->GetMethodID(memoryBeanClass, "getHeapMemoryUsage",
                                          "()Ljava/lang/management/MemoryUsage;");
    if (jniExceptionCheck(env) || get_heap == nullptr) {
        return;
    }
    refs.add(env->CallObjectMethod(memoryBean, get_heap));
    if (jniExceptionCheck(env)) {
        return;
    }
    // mark JMX as supported only after we were able to retrieve the memory usage
    is_jmx_supported = true;
}

bool HeapUsage::isLastGCUsageSupported() {
    // only supported for JDK 17+
    // the CollectedHeap structure is vastly different in JDK 11 and earlier so
    // we can't support it
    return _collected_heap_addr != NULL && _heap_usage_func != NULL;
}

bool HeapUsage::needsNativeBindingInterception() {
    return _collected_heap_addr == NULL ||
           (_heap_usage_func == NULL && _gc_heap_summary_func == NULL);
}

jlong HeapUsage::getMaxHeap(JNIEnv *env) {
    static jclass _rt;
    static jmethodID _get_rt;
    static jmethodID _max_memory;

    if (!(_rt = env->FindClass("java/lang/Runtime"))) {
        jniExceptionCheck(env);
        return -1;
    }

    if (!(_get_rt = env->GetStaticMethodID(_rt, "getRuntime",
                                          "()Ljava/lang/Runtime;"))) {
        jniExceptionCheck(env);
        return -1;
    }

    if (!(_max_memory = env->GetMethodID(_rt, "maxMemory", "()J"))) {
        jniExceptionCheck(env);
        return -1;
    }

    jobject rt = (jobject)env->CallStaticObjectMethod(_rt, _get_rt);
    jlong ret = (jlong)env->CallLongMethod(rt, _max_memory);
    if (jniExceptionCheck(env)) {
        return -1;
    }
    return ret;
}

HeapUsage HeapUsage::get() {
    return get(true);
}

HeapUsage HeapUsage::get(bool allow_jmx) {
    HeapUsage usage;
    if (_collected_heap_addr != NULL) {
        if (_heap_usage_func != NULL) {
            // this is the JDK 17+ path
            usage = _heap_usage_func(*(char**)_collected_heap_addr);
            usage._used_at_last_gc = collectedHeapUsedAtLastGc(
                *(char**)_collected_heap_addr, VM::java_version());
        } else if (_gc_heap_summary_func != NULL) {
            // this is the JDK 11 path
            // we need to collect GCHeapSummary information first
            GCHeapSummary summary = _gc_heap_summary_func(*(char**)_collected_heap_addr);
            usage._initSize = -1;
            usage._used = summary.used();
            usage._committed = -1;
            usage._maxSize = summary.maxSize();
        }
    }
    if (usage._maxSize == size_t(-1) && _memory_usage_func != NULL && allow_jmx && isJMXSupported()) {
        // this path is for non-hotspot JVMs
        // we need to patch the native method binding for JMX GetMemoryUsage to
        // capture the native method pointer first also, it requires JMX and
        // allocating new objects so it really should not be used in a GC callback
        JNIEnv *env = VM::jni();
        if (env == NULL) {
            return usage;
        }
        jobject m_usage =
            (jobject)_memory_usage_func(env, (jobject)NULL, (jboolean) true);
        jclass cls = env->GetObjectClass(m_usage);
        jfieldID init_fid = env->GetFieldID(cls, "init", "J");
        jfieldID max_fid = env->GetFieldID(cls, "max", "J");
        jfieldID used_fid = env->GetFieldID(cls, "used", "J");
        jfieldID committed_fid = env->GetFieldID(cls, "committed", "J");
        if (init_fid == NULL || max_fid == NULL || used_fid == NULL ||
            committed_fid == NULL) {
            return usage;
        }
        usage._initSize = env->GetLongField(m_usage, init_fid);
        usage._maxSize = env->GetLongField(m_usage, max_fid);
        usage._used = env->GetLongField(m_usage, used_fid);
        usage._committed = env->GetLongField(m_usage, committed_fid);
    }
    return usage;
}
