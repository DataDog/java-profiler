/*
 * Copyright The async-profiler authors
 * Copyright 2025, 2026 Datadog, Inc
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _HOTSPOT_VMSTRUCTS_H
#define _HOTSPOT_VMSTRUCTS_H

#include <initializer_list>
#include <jni.h>
#include <jvmti.h>
#include <stdint.h>
#include <type_traits>
#include "codeCache.h"
#include "common.h"
#include "counters.h"
#include "faultInjection.h"
#include "jvmThread.h"
#include "safeAccess.h"
#include "spinLock.h"
#include "threadState.h"
#include "vmEntry.h"

inline bool isValidJMethodID(jmethodID method_id) {
  return method_id != JMETHODID_NOT_WALKABLE && method_id != nullptr;
}

class GCHeapSummary;
class HeapUsage;
class VMNMethod;


// During stack walking in the profiler's signal handler, GC or class unloading
// on another thread can free VMNMethod/VMMethod memory concurrently, making
// pointers stale between the readability check and the actual dereference.
// In release builds the sigsetjmp/siglongjmp crash protection in walkVM catches the
// resulting SIGSEGV. In debug builds the assert(isReadable) fires first,
// sending SIGABRT which is uncatchable by crash protection.
// When crash protection is active the assert is redundant — any bad read will
// be caught by the SIGSEGV handler and recovered via siglongjmp — so we skip it.
//
// Defined at the bottom of this file after VMThread is declared so that the
// VMThread fallback path (isExceptionActive) is accessible without forward-
// declaring the full class.
inline bool crashProtectionActive();

template <typename T>
inline T* cast_to(const void* ptr);


// Under the sanitizers these DIRECT_ACCESS helpers stay out of line and uninstrumented:
// they may read a freed C-heap VM object or a misaligned field, which must fault or
// load, not report.
#ifdef ASAN_ENABLED
#define VM_PLAIN_LOAD NOINLINE NOSANITIZE_UNTRUSTED_LOAD
#else
#define VM_PLAIN_LOAD
#endif

// Range check behind the `MemoryAccess` template parameter of the accessors below.
// SAFE_ACCESS probes with SafeAccess. DIRECT_ACCESS, for callers inside a sigsetjmp
// window, reads one byte per page: an unreadable page faults into the window.
template <MemoryAccess access>
VM_PLAIN_LOAD inline bool vmReadableRange(const void* ptr, size_t size) {
    if (access == SAFE_ACCESS) {
        return SafeAccess::isReadableRange(ptr, size);
    }
    assert(crashProtectionActive());
    assert(size > 0);
    uintptr_t start = reinterpret_cast<uintptr_t>(ptr);
    if (start > UINTPTR_MAX - (size - 1)) {
        return false;
    }
    uintptr_t first_page = align_down(start, OS::page_size);
    (void)*reinterpret_cast<const volatile char*>(start);
    // Walks down from the last page, so the page arithmetic cannot wrap.
    for (uintptr_t page = align_down(start + size - 1, OS::page_size); page > first_page; page -= OS::page_size) {
        (void)*reinterpret_cast<const volatile char*>(page);
    }
    return true;
}

template <typename T, MemoryAccess access>
T* cast_or_null(const void* ptr) {
    assert(VM::isHotspot()); // This should only be used in HotSpot-specific code
    assert(T::type_size() > 0); // Ensure type size has been initialized
    if(ptr == nullptr || vmReadableRange<access>(ptr, T::type_size())) {
        return reinterpret_cast<T*>(const_cast<void*>(ptr));
    } else {
        return nullptr;
    }
}

#define TYPE_SIZE_NAME(name)    _##name##_size

// MATCH_SYMBOLS macro expands into a string list, that is consumed by matchAny() method
#define MATCH_SYMBOLS(...)  std::initializer_list<const char*>{ __VA_ARGS__ }

/**
 * This macro defines a counterpart of a JVM class, e.g. VMKlass -> Klass.
 * By the convention, we prefix the class name with 'VM' to avoid namespace collision
 * with JVM inside a debug session. E.g.
 * gdb > p this
 * gdb > (VMKlass*)0x123456
 * gdb > p (Klass*)this
 * .... 
 *
 * The macro implicitly defines three static functions:
 *  - type_size()       Return class size defined in JVM.
 *  - cast()            It performs memory readability check before casts a void* pointer to this type.
 *                      It ensures the memory range [ptr, ptr + type_size()) is readable.
 *  - load_then_cast()  It loads a pointer from specified location, then does above cast.
 * cast_or_null() and load_then_cast() take a `MemoryAccess`: see vmReadableRange().
 */
#define DECLARE(name) \
    class name : VMStructs { \
      public: \
        static uint64_t type_size() { return TYPE_SIZE_NAME(name); } \
        static name * cast(const void* ptr) { return cast_to<name>(ptr); } \
        template <MemoryAccess access> \
        static name * cast_or_null(const void* ptr) { return ::cast_or_null<name, access>(ptr); } \
        static name * cast_raw(const void* ptr) { return (name *)ptr; } \
        template <MemoryAccess access> \
        static name * load_then_cast(const void* ptr) {     \
            if (ptr == nullptr) return nullptr;             \
            return cast_or_null<access>(loadPtr<access>(ptr, nullptr)); }

#define DECLARE_END  };

/**
 * Defines a type and its matching symbols in vmStructs.
 * A type may match multiple names in different JVM versions.
 *  Macro expansion:
 *  - Declaration phase
 *   static uint64_t _TYPE_size;
 *   
 *   For example:
 *    f(VMClassLoaderData) -> static uint64_t _VMClassLoaderData_size;
 *
 *  - Initialization phase
 *    uint64_t VMStructs::_TYPE_size = 0;
 *
 *   For example:
 *    f(VMClassLoaderData) -> uint64_t VMStructs::_VMClassLoaderData_size = 0;
 * 
 * - Value population phase
 *   if (matchAny((char*)[]) { typeName, nullptr}) {
 *       _TYPE_size = size;
 *       continue;
 *   } 
 * 
 *  For example:
 *   f(VMClassLoaderData,    MATCH_SYMBOLS("ClassLoaderData")) ->
 *   if (matchAny((char*)[] {"ClassLoaderData", nullptr})) {
 *      _ClassLoaderData_size = size;
 *      continue;
 *    }
 * 
 * - Value verification phase
 *   assert(_TYPE_size > 0);
 * 
 *  For example:
 *  f(VMClassLoaderData,    MATCH_SYMBOLS("ClassLoaderData")) ->
 *  assert(_VMClassLoaderData_size > 0);
 */

#define DECLARE_TYPES_DO(f) \
    f(VMClassLoaderData,      MATCH_SYMBOLS("ClassLoaderData"))   \
    f(VMConstantPool,         MATCH_SYMBOLS("ConstantPool"))      \
    f(VMConstMethod,          MATCH_SYMBOLS("ConstMethod"))       \
    f(VMFlag,                 MATCH_SYMBOLS("JVMFlag", "Flag"))   \
    f(VMJavaFrameAnchor,      MATCH_SYMBOLS("JavaFrameAnchor"))   \
    f(VMJavaThread,           MATCH_SYMBOLS("JavaThread"))        \
    f(VMKlass,                MATCH_SYMBOLS("Klass"))             \
    f(VMMethod,               MATCH_SYMBOLS("Method"))            \
    f(VMNMethod,              MATCH_SYMBOLS("nmethod"))           \
    f(VMSymbol,               MATCH_SYMBOLS("Symbol"))            \
    f(VMThread,               MATCH_SYMBOLS("Thread"))

// ContinuationEntry type. Only exported via gHotSpotVMTypes starting in
// JDK 27 (JDK-8378985); there is no mangled-symbol fallback for its size.
// On JDK <27 type_size() stays 0 and any code that needs the layout
// (contEntry(), parent()) bails out.
#define DECLARE_V27_TYPES_DO(f) \
    f(VMContinuationEntry,    MATCH_SYMBOLS("ContinuationEntry"))

// Fields for virtual-thread / continuation support, all added to
// gHotSpotVMStructs / gHotSpotVMTypes in JDK 27 (JDK-8378985):
//   - JavaThread::_cont_entry            -> _cont_entry_offset
//   - StubRoutines::_cont_returnBarrier  -> _cont_return_barrier_addr
//   - ContinuationEntry::_return_pc      -> _cont_entry_return_pc_field
//   - ContinuationEntry::_parent         -> _cont_entry_parent_offset
// On JDK <27 these stay at their default (-1 / nullptr).  The stub
// *addresses* (_cont_return_barrier, _cont_entry_return_pc, _cont_thaw) are
// also resolved via Itanium-mangled symbol lookup in publishContEntryReturnPc()
// and publishContStubs() so the
// cont_returnBarrier / cont_entry_return_pc frame-boundary checks still work
// on JDK 21-26; the _offset fields have no such fallback.  All entries are
// intentionally excluded from verify_offsets() so a missing entry causes
// graceful degradation rather than SIGABRT.
#define DECLARE_V27_TYPE_FIELD_DO(type_begin, field, field_with_version, type_end) \
    type_begin(VMJavaThread, MATCH_SYMBOLS("JavaThread", "Thread"))                \
        field_with_version(_cont_entry_offset, offset, 27, MAX_VERSION, MATCH_SYMBOLS("_cont_entry")) \
    type_end()                                                                     \
    type_begin(VMStubRoutine, MATCH_SYMBOLS("StubRoutines"))                      \
        field_with_version(_cont_return_barrier_addr, address, 27, MAX_VERSION, MATCH_SYMBOLS("_cont_returnBarrier")) \
    type_end()                                                                     \
    type_begin(VMContinuationEntry, MATCH_SYMBOLS("ContinuationEntry"))           \
        field_with_version(_cont_entry_return_pc_field, address, 27, MAX_VERSION, MATCH_SYMBOLS("_return_pc")) \
        field_with_version(_cont_entry_parent_offset,  offset,  27, MAX_VERSION, MATCH_SYMBOLS("_parent"))    \
    type_end()

// Fields a supported build may not export, so they stay out of verify_offsets(). Callers treat -1 or
// nullptr as unknown: continuation recovery assumes possible OSR and unknown stack arguments, scopePc()
// decodes from the handler pc, and originalPC() and FrozenStackWalker::init skip frozen recovery.
#define DECLARE_OPTIONAL_TYPE_FIELD_DO(type_begin, field, field_with_version, type_end) \
    type_begin(VMNMethod, MATCH_SYMBOLS("CompiledMethod", "nmethod"))                \
        field_with_version(_nmethod_entry_bci_offset, offset, 21, MAX_VERSION, MATCH_SYMBOLS("_entry_bci")) \
        field(_nmethod_orig_pc_offset, offset, MATCH_SYMBOLS("_orig_pc_offset"))                                    \
        field_with_version(_nmethod_deopt_handler_address, offset, 9, 22, MATCH_SYMBOLS("_deopt_handler_begin"))    \
        field_with_version(_nmethod_deopt_mh_handler_address, offset, 9, 22,                                        \
                           MATCH_SYMBOLS("_deopt_mh_handler_begin"))                                                \
        field_with_version(_nmethod_deopt_handler_offset, offset, 23, MAX_VERSION,                                  \
                           MATCH_SYMBOLS("_deoptimize_offset", "_deopt_handler_offset",                             \
                                         "_deopt_handler_entry_offset"))                                            \
        field_with_version(_nmethod_deopt_mh_handler_offset, offset, 23, 25,                                        \
                           MATCH_SYMBOLS("_deopt_mh_handler_offset"))                                               \
    type_end()                                                                     \
    type_begin(VMConstMethod, MATCH_SYMBOLS("ConstMethod"))                        \
        field_with_version(_constmethod_stack_arg_slots_offset, offset, 21, MAX_VERSION, MATCH_SYMBOLS("_num_stack_arg_slots")) \
    type_end()                                                                     \
    type_begin(VMJavaThread, MATCH_SYMBOLS("JavaThread", "Thread"))                \
        field_with_version(_thread_oop_offset, offset, 21, MAX_VERSION, MATCH_SYMBOLS("_threadObj")) \
    type_end()                                                                     \
    type_begin(VMOopHandle, MATCH_SYMBOLS("OopHandle"))                                                             \
        field_with_version(_oop_handle_offset, offset, 21, MAX_VERSION, MATCH_SYMBOLS("_obj"))                     \
    type_end()                                                                                                      \
    type_begin(VMCompressedOops, MATCH_SYMBOLS("CompressedOops"))                                                  \
        field_with_version(_narrow_oop_base_addr, address, 21, MAX_VERSION, MATCH_SYMBOLS("_narrow_oop._base", "_base")) \
        field_with_version(_narrow_oop_shift_addr, address, 21, MAX_VERSION, MATCH_SYMBOLS("_narrow_oop._shift", "_shift")) \
    type_end()

/**
 * Following macros define field offsets, addresses or values of JVM classes that are exported by
 * vmStructs.
 *  - type_begin()        Start a definition of a type. The type name is not used at this moment, but
 *                        improves readability.
 *  - field()             Define a field of a class, can be either an offset, an address or a value
 *  - field_with_version  A field that only exits in the specified JVM version range
 *  - type_end()          End of a type definition
*/

typedef int offset;
typedef void* address;

#define MIN_VERSION 8

// JDK 128 :-)
#define MAX_VERSION 128

#define DECLARE_TYPE_FIELD_DO(type_begin, field, field_with_version, type_end)                                      \
    type_begin(VMMemRegion, MATCH_SYMBOLS("MemRegion"))                                                             \
        field(_region_start_offset, offset, MATCH_SYMBOLS("_start"))                                                \
        field(_region_size_offset, offset, MATCH_SYMBOLS("_word_size"))                                             \
    type_end()                                                                                                      \
    type_begin(VMNMethod, MATCH_SYMBOLS("CompiledMethod", "nmethod"))                                               \
        field(_nmethod_method_offset, offset,MATCH_SYMBOLS("_method"))                                              \
        field_with_version(_nmethod_entry_offset, offset, 23, MAX_VERSION, MATCH_SYMBOLS("_verified_entry_offset")) \
        field_with_version(_nmethod_entry_address, offset, 8, 22, MATCH_SYMBOLS("_verified_entry_point"))           \
        field(_nmethod_state_offset, offset, MATCH_SYMBOLS("_state"))                                               \
        field(_nmethod_level_offset, offset, MATCH_SYMBOLS("_comp_level"))                                          \
        field_with_version(_nmethod_metadata_offset, offset, MIN_VERSION, 24, MATCH_SYMBOLS("_metadata_offset"))    \
        field_with_version(_nmethod_immutable_offset, offset, 23, MAX_VERSION, MATCH_SYMBOLS("_immutable_data"))    \
        field(_scopes_pcs_offset, offset, MATCH_SYMBOLS("_scopes_pcs_offset"))                                      \
        field_with_version(_scopes_data_offset, offset, 23, MAX_VERSION, MATCH_SYMBOLS("_scopes_data_offset"))      \
        field_with_version(_scopes_data_address, offset, 9, 22, MATCH_SYMBOLS("_scopes_data_begin"))                \
    type_end()                                                                                                      \
    type_begin(VMMethod, MATCH_SYMBOLS("Method"))                                                                   \
        field(_method_constmethod_offset, offset, MATCH_SYMBOLS("_constMethod"))                                    \
        field(_method_code_offset, offset, MATCH_SYMBOLS("_code"))                                                  \
    type_end()                                                                                                      \
    type_begin(VMConstMethod, MATCH_SYMBOLS("ConstMethod"))                                                         \
        field(_constmethod_constants_offset, offset, MATCH_SYMBOLS("_constants"))                                   \
        field(_constmethod_idnum_offset, offset, MATCH_SYMBOLS("_method_idnum"))                                    \
        field(_constmethod_name_index_offset, offset, MATCH_SYMBOLS("_name_index"))                                 \
        field(_constmethod_sig_index_offset, offset, MATCH_SYMBOLS("_signature_index"))                             \
        field(_constmethod_flags_offset, offset, MATCH_SYMBOLS("_flags", "_flags._flags"))                          \
        field(_constmethod_code_size_offset, offset, MATCH_SYMBOLS("_code_size"))                                   \
    type_end()                                                                                                      \
    type_begin(VMConstantPool, MATCH_SYMBOLS("ConstantPool"))                                                       \
        field(_pool_holder_offset, offset, MATCH_SYMBOLS("_pool_holder"))                                           \
    type_end()                                                                                                      \
    type_begin(VMKlass, MATCH_SYMBOLS("Klass", "InstanceKlass"))                                                    \
        field(_klass_name_offset, offset, MATCH_SYMBOLS("_name"))                                                   \
        field(_klass_super_offset, offset, MATCH_SYMBOLS("_super"))                                                 \
        field(_klass_access_flags_offset, offset, MATCH_SYMBOLS("_access_flags"))                                   \
        field(_class_loader_data_offset, offset, MATCH_SYMBOLS("_class_loader_data"))                               \
        field(_methods_offset, offset, MATCH_SYMBOLS("_methods"))                                                   \
        field(_jmethod_ids_offset, offset, MATCH_SYMBOLS("_methods_jmethod_ids"))                                   \
    type_end()                                                                                                      \
    type_begin(VMInstanceKlass, MATCH_SYMBOLS("InstanceKlass"))                                                     \
        field_with_version(_instance_klass_misc_flags_offset, offset, 11, 16, MATCH_SYMBOLS("_misc_flags"))         \
    type_end()                                                                                                      \
    type_begin(VMClassLoaderData, MATCH_SYMBOLS("ClassLoaderData"))                                                 \
        field(_class_loader_data_next_offset, offset, MATCH_SYMBOLS("_next"))                                       \
    type_end()                                                                                                      \
    type_begin(VMJavaClass, MATCH_SYMBOLS("java_lang_Class"))                                                       \
        field(_klass_offset_addr, address, MATCH_SYMBOLS("_klass_offset"))                                          \
    type_end()                                                                                                      \
    type_begin(VMSymbol, MATCH_SYMBOLS("Symbol"))                                                                   \
        field(_symbol_length_offset, offset, MATCH_SYMBOLS("_length"))                                              \
        field(_symbol_body_offset, offset, MATCH_SYMBOLS("_body"))                                                  \
    type_end()                                                                                                      \
    type_begin(VMJavaThread, MATCH_SYMBOLS("JavaThread", "Thread"))                                                 \
        field(_thread_osthread_offset, offset, MATCH_SYMBOLS("_osthread"))                                          \
        field(_thread_anchor_offset, offset, MATCH_SYMBOLS("_anchor"))                                              \
        field(_thread_state_offset, offset, MATCH_SYMBOLS("_thread_state"))                                         \
        field(_thread_vframe_offset, offset, MATCH_SYMBOLS("_vframe_array_head"))                                   \
    type_end()                                                                                                      \
    type_begin(VMOSThread, MATCH_SYMBOLS("OSThread"))                                                               \
        field(_osthread_id_offset, offset, MATCH_SYMBOLS("_thread_id"))                                             \
        field_with_version(_osthread_state_offset, offset, 10, MAX_VERSION, MATCH_SYMBOLS("_state"))                \
    type_end()                                                                                                      \
    type_begin(VMThreadShadow, MATCH_SYMBOLS("ThreadShadow"))                                                         \
        field(_thread_exception_offset, offset, MATCH_SYMBOLS("_exception_file"))                                   \
    type_end()                                                                                                      \
    type_begin(VMCompilerThread, MATCH_SYMBOLS("CompilerThread"))                                                   \
        field(_comp_env_offset, offset, MATCH_SYMBOLS("_env"))                                                      \
    type_end()                                                                                                      \
    type_begin(VMciEnv, MATCH_SYMBOLS("ciEnv"))                                                                     \
        field(_comp_task_offset, offset, MATCH_SYMBOLS("_task"))                                                    \
    type_end()                                                                                                      \
    type_begin(VMCompileTask, MATCH_SYMBOLS("CompileTask"))                                                         \
        field(_comp_method_offset, offset, MATCH_SYMBOLS("_method"))                                                \
    type_end()                                                                                                      \
    type_begin(VMJavaCallWrapper, MATCH_SYMBOLS("JavaCallWrapper"))                                                 \
        field(_call_wrapper_anchor_offset, offset, MATCH_SYMBOLS("_anchor"))                                        \
    type_end()                                                                                                      \
    type_begin(VMJavaFrameAnchor, MATCH_SYMBOLS("JavaFrameAnchor"))                                                 \
        field(_anchor_sp_offset, offset, MATCH_SYMBOLS("_last_Java_sp"))                                            \
        field(_anchor_pc_offset, offset, MATCH_SYMBOLS("_last_Java_pc"))                                            \
        field(_anchor_fp_offset, offset, MATCH_SYMBOLS("_last_Java_fp"))                                            \
    type_end()                                                                                                      \
    type_begin(VMCodeBlob, MATCH_SYMBOLS("CodeBlob"))                                                               \
        field(_blob_size_offset, offset, MATCH_SYMBOLS("_size"))                                                    \
        field(_frame_size_offset, offset, MATCH_SYMBOLS("_frame_size"))                                             \
        field(_frame_complete_offset, offset, MATCH_SYMBOLS("_frame_complete_offset"))                              \
        field_with_version(_code_offset, offset, 23, MAX_VERSION, MATCH_SYMBOLS("_code_offset"))                    \
        field_with_version(_code_address, offset, 9, 22, MATCH_SYMBOLS("_code_begin"))                              \
        field(_data_offset, offset, MATCH_SYMBOLS("_data_offset"))                                                  \
        field_with_version(_mutable_data_offset, offset, 25, MAX_VERSION, MATCH_SYMBOLS("_mutable_data"))           \
        field_with_version(_relocation_size_offset, offset, 23, MAX_VERSION, MATCH_SYMBOLS("_relocation_size"))     \
        field(_nmethod_name_offset, offset, MATCH_SYMBOLS("_name"))                                                 \
    type_end()                                                                                                      \
    type_begin(VMCodeCache, MATCH_SYMBOLS("CodeCache"))                                                             \
        field(_code_heap_addr, address, MATCH_SYMBOLS("_heap", "_heaps"))                                           \
        field_with_version(_code_heap_low_addr, address, 9, MAX_VERSION, MATCH_SYMBOLS("_low_bound"))               \
        field_with_version(_code_heap_high_addr, address, 9, MAX_VERSION, MATCH_SYMBOLS("_high_bound"))             \
    type_end()                                                                                                      \
    type_begin(VMCodeHeap, MATCH_SYMBOLS("CodeHeap"))                                                               \
        field(_code_heap_memory_offset, offset, MATCH_SYMBOLS("_memory"))                                           \
        field(_code_heap_segmap_offset, offset, MATCH_SYMBOLS("_segmap"))                                           \
        field(_code_heap_segment_shift, offset, MATCH_SYMBOLS("_log2_segment_size"))                                \
    type_end()                                                                                                      \
    type_begin(VMHeapBlock, MATCH_SYMBOLS("HeapBlock::Header"))                                                     \
        field(_heap_block_used_offset, offset, MATCH_SYMBOLS("_used"))                                              \
    type_end()                                                                                                      \
    type_begin(VMVirtualSpace, MATCH_SYMBOLS("VirtualSpace"))                                                       \
        field(_vs_low_bound_offset, offset, MATCH_SYMBOLS("_low_boundary"))                                         \
        field(_vs_high_bound_offset, offset, MATCH_SYMBOLS("_high_boundary"))                                       \
        field(_vs_low_offset, offset, MATCH_SYMBOLS("_low"))                                                        \
        field(_vs_high_offset, offset, MATCH_SYMBOLS("_high"))                                                      \
    type_end()                                                                                                      \
    type_begin(VMStubRoutine, MATCH_SYMBOLS("StubRoutines"))                                                        \
        field(_call_stub_return_addr, address, MATCH_SYMBOLS("_call_stub_return_address"))                         \
    type_end()                                                                                                      \
    type_begin(VMGrowableArray, MATCH_SYMBOLS("GrowableArrayBase", "GenericGrowableArray"))                         \
        field(_array_len_offset, offset, MATCH_SYMBOLS("_len"))                                                     \
    type_end()                                                                                                      \
    type_begin(VMGrowableArrayInt, MATCH_SYMBOLS("GrowableArray<int>"))                                             \
        field(_array_data_offset, offset, MATCH_SYMBOLS("_data"))                                                   \
    type_end()                                                                                                      \
    type_begin(VMFlag, MATCH_SYMBOLS("JVMFlag", "Flag"))                                                            \
        field(_flag_name_offset, offset, MATCH_SYMBOLS("_name", "name"))                                            \
        field(_flag_addr_offset, offset, MATCH_SYMBOLS("_addr", "addr"))                                            \
        field(_flag_origin_offset, offset, MATCH_SYMBOLS("_flags", "origin"))                                       \
        field(_flags_addr, address, MATCH_SYMBOLS("flags"))                                                         \
        field(_flag_count, address, MATCH_SYMBOLS("numFlags"))                                                      \
        field(_flag_type_offset, offset, MATCH_SYMBOLS("_type", "type"))                                            \
    type_end()                                                                                                      \
    type_begin(VMOop, MATCH_SYMBOLS("oopDesc"))                                                                     \
        field(_oop_klass_offset, offset, MATCH_SYMBOLS("_metadata._klass", "_compressed_klass"))                    \
    type_end()                                                                                                      \
    type_begin(VMUniverse, MATCH_SYMBOLS("Universe", "CompressedKlassPointers"))                                    \
        field(_narrow_klass_base_addr, address, MATCH_SYMBOLS("_narrow_klass._base", "_base"))                      \
        field(_narrow_klass_shift_addr, address, MATCH_SYMBOLS("_narrow_klass._shift", "_shift"))                   \
        field(_collected_heap_addr, address, MATCH_SYMBOLS("_collectedHeap"))                                       \
    type_end()

/**
 * The following macros declare JVM constants that are exported by vmStructs
 *   - constant defines a constant of a class
 */

// The has_linenumber_table bit of ConstMethod::_flags. JDK 21 moved the flags
// into ConstMethodFlags (and widened _flags from u2 to u4).
#define DECLARE_INT_CONSTANTS_DO(constant, constant_with_version)                 \
    constant(frame, entry_frame_call_wrapper_offset)                             \
    constant_with_version(ConstMethod, _has_linenumber_table, 8, 20)             \
    constant_with_version(ConstMethodFlags, _misc_has_linenumber_table, 21, MAX_VERSION) \
    constant_with_version(InstanceKlass, _misc_is_anonymous, 11, 11)             \
    constant_with_version(InstanceKlass, _misc_is_unsafe_anonymous, 12, 16)

#define DECLARE_LONG_CONSTANTS_DO(constant, constant_with_version)  \
    constant_with_version(markWord, klass_shift, 24, MAX_VERSION)   \
    constant_with_version(markWord, monitor_value, 24, MAX_VERSION)

// (method, address) pairs that VMStructs::NativeMethodBind() sees before a
// JNIEnv is available, replayed by the first call that has one.
class DelayedNativeBindings {
  public:
    static const int CAPACITY = 512;

    constexpr DelayedNativeBindings() : _lock(), _bindings(), _count(0), _drained(false) {}

    // Records a binding. Returns false, dropping it, when the list is full or
    // closed by a drain.
    bool add(jmethodID method, void* address) {
        ExclusiveLockGuard guard(&_lock);
        bool added = !_drained && _count < CAPACITY;
        if (added) {
            _bindings[_count].method = method;
            _bindings[_count].address = address;
            _count++;
        }
        return added;
    }

    // Calls f(method, address) for each recorded binding, outside the lock.
    // A drain that finds bindings closes the list for good, so later add()
    // calls never write to it and reading it needs no lock.
    template <typename F>
    void drain(F f) {
        int count;
        {
            ExclusiveLockGuard guard(&_lock);
            count = _drained ? 0 : _count;
            if (count > 0) {
                _drained = true;
            }
        }
        for (int i = 0; i < count; i++) {
            f(_bindings[i].method, _bindings[i].address);
        }
    }

  private:
    struct Binding {
        jmethodID method;
        void* address;
    };

    SpinLock _lock;
    Binding _bindings[CAPACITY];
    int _count;
    bool _drained;
};

class VMStructs {
  public:
    typedef bool (*IsValidMethodFunc)(void *);

  protected:
    enum { MONITOR_BIT = 2, LOCK_MASK = 3 };

    static CodeCache* _libjvm;

    static bool _has_class_names;
    static bool _has_method_structs;
    static bool _has_compiler_structs;
    static bool _has_stack_structs;
    static bool _has_class_loader_data;
    static bool _has_native_thread_id;
    static bool _can_dereference_jmethod_id;
    static bool _compact_object_headers;
    // HotSpot's CheckJNICalls flag: gates the mirror-read skip and marks
    // complete-frame PCs unknown for the continuation-entry decoders.
    static bool _check_jni_calls;
    // Set once VMKlass::verifyCheckedMirrorRead() has matched raw mirror reads
    // against known classes; lifts the checked-JNI mirror-read skip.
    static bool _checked_mirror_read_verified;
    // One check per process in the live phase, so a failure warns once.
    static bool _checked_mirror_read_attempted;
    // What an inflated compact mark holds, derived from the UseObjectMonitorTable flag.
    enum class InflatedMark { Unknown, MonitorPointer, Header };
    enum class BoolFlag { Absent, NotBool, False, True };
    static InflatedMark _inflated_mark;
    static BoolFlag readBoolFlag(const char* name);
    static constexpr int kFirstJdkWithObjectMonitorTableFlag = 24;
    static constexpr int kLastJdkWithObjectMonitorTableFlag = 25;
    // Without the flag, an older JVM predates the monitor table and a newer one always uses
    // it. A missing flag where it must exist, or a non-bool flag, leaves the layout Unknown.
    static InflatedMark inflatedMarkFor(BoolFlag object_monitor_table, int hotspot_version) {
        switch (object_monitor_table) {
        case BoolFlag::Absent:
            if (hotspot_version < kFirstJdkWithObjectMonitorTableFlag) return InflatedMark::MonitorPointer;
            if (hotspot_version > kLastJdkWithObjectMonitorTableFlag) return InflatedMark::Header;
            break;
        case BoolFlag::True:
            return InflatedMark::Header;
        case BoolFlag::False:
            return InflatedMark::MonitorPointer;
        case BoolFlag::NotBool:
            break;
        }
        return InflatedMark::Unknown;
    }
    
    static int _narrow_klass_shift;
    static char* _code_heap[3];
    static const void* _code_heap_low;
    static const void* _code_heap_high;
    static char* _narrow_klass_base;
    static int _interpreter_frame_bcp_offset;
    static unsigned char _unsigned5_base;
    static const void* _call_stub_return;
    static const void* _cont_return_barrier;
    static const void* _cont_thaw;
    static int _cont_entry_thread_offset;
    static const void* _cont_entry_return_pc;
    static address _cont_entry_return_pc_addr;
    static VMNMethod*  _enter_special_nm;
    static const void* _interpreter_start;
    static VMNMethod* _interpreter_nm;
    static const void* _interpreted_frame_valid_start;
    static const void* _interpreted_frame_valid_end;


// Declare type size variables
 #define DECLARE_TYPE_SIZE_VAR(name, names) \
    static uint64_t TYPE_SIZE_NAME(name);

    DECLARE_TYPES_DO(DECLARE_TYPE_SIZE_VAR)
    DECLARE_V27_TYPES_DO(DECLARE_TYPE_SIZE_VAR)
#undef DECLARE_TYPE_SIZE_VAR

// Declare vmStructs' field offsets and addresses

// Do nothing macro
#define DO_NOTHING(...)
#define DECLARE_TYPE_FIELD(var, field_type, names) \
    static field_type var;
#define DECLARE_TYPE_FIELD_WITH_VERSION(var, field_type, min_version, max_version, names) \
    static field_type var;

    DECLARE_TYPE_FIELD_DO(DO_NOTHING, DECLARE_TYPE_FIELD, DECLARE_TYPE_FIELD_WITH_VERSION, DO_NOTHING)
    DECLARE_V27_TYPE_FIELD_DO(DO_NOTHING, DECLARE_TYPE_FIELD, DECLARE_TYPE_FIELD_WITH_VERSION, DO_NOTHING)
    DECLARE_OPTIONAL_TYPE_FIELD_DO(DO_NOTHING, DECLARE_TYPE_FIELD, DECLARE_TYPE_FIELD_WITH_VERSION, DO_NOTHING)
#undef DECLARE_TYPE_FIELD
#undef DECLARE_TYPE_FIELD_WITH_VERSION
#undef DO_NOTHING

// Declare int constant variables
#define DECLARE_INT_CONSTANT_VAR(type, field, ...) \
    static int _##type##_##field;
    DECLARE_INT_CONSTANTS_DO(DECLARE_INT_CONSTANT_VAR, DECLARE_INT_CONSTANT_VAR)
#undef DECLARE_INT_CONSTANT_VAR

// Declare long constant variables
#define DECLARE_LONG_CONSTANT_VAR(type, field, ...) \
    static long _##type##_##field;
    DECLARE_LONG_CONSTANTS_DO(DECLARE_LONG_CONSTANT_VAR, DECLARE_LONG_CONSTANT_VAR)
#undef DECLARE_LONG_CONSTANT_VAR


    static jfieldID _eetop;
    static jfieldID _klass;
    // java_lang_Class::_klass_offset: where the mirror stores its Klass*.
    // fromJavaClass_or_null reads the mirror field directly through it.
    static int _klass_mirror_offset;
    static intptr_t _env_offset;
    static void* _java_thread_vtbl[6];

    typedef void (*LockFunc)(void*);
    static LockFunc _lock_func;
    static LockFunc _unlock_func;

    // Datadog-specific extensions
    static CodeCache _unsafe_to_walk;
    typedef HeapUsage (*HeapUsageFunc)(const void *);
    static HeapUsageFunc _heap_usage_func;
    typedef void *(*MemoryUsageFunc)(void *, void *, bool);
    static MemoryUsageFunc _memory_usage_func;
    typedef GCHeapSummary (*GCHeapSummaryFunc)(void *);
    static GCHeapSummaryFunc _gc_heap_summary_func;
    static IsValidMethodFunc _is_valid_method_func;

    static uintptr_t readSymbol(const char* symbol_name);

    // Read VM information from vmStructs
    static void init_type_sizes();
    static void init_offsets_and_addresses();
    static void init_constants();
    static void initOffsets();

#ifdef DEBUG
    static void verify_offsets();
#endif

    static void resolveOffsets();
    static void publishContEntryReturnPc();
    static void publishContStubs();
    static void initContEntryThreadOffset();
    static void patchSafeFetch();
    static void initJvmFunctions();
    static void initTLS(void* vm_thread);
    static void initThreadBridge();

    // Datadog-specific private methods
    static void initUnsafeFunctions();
    static void initCriticalJNINatives();
    static void checkNativeBinding(jvmtiEnv *jvmti, JNIEnv *jni, jmethodID method, void *address);
    static const void *findHeapUsageFunc();

    inline const char* at(int offset);
    inline const char* at(int offset) const;

    template <typename T, MemoryAccess access>
    T load_at_offset(int offset) const;

    // Loads behind the `MemoryAccess` template parameter of the accessors: SAFE_ACCESS
    // goes through SafeAccess and returns `fallback` on a fault; DIRECT_ACCESS is
    // a plain load, legal only inside a sigsetjmp window (asserted).
    template <MemoryAccess access>
    VM_PLAIN_LOAD static void* loadPtr(const void* addr, void* fallback) {
        if (access == SAFE_ACCESS) {
            return SafeAccess::loadPtr((void**)addr, fallback);
        }
        assert(crashProtectionActive());
        return *(void* const*)addr;
    }

    template <MemoryAccess access>
    VM_PLAIN_LOAD static int32_t load32(const void* addr, int32_t fallback) {
        if (access == SAFE_ACCESS) {
            return SafeAccess::load32((int32_t*)addr, fallback);
        }
        assert(crashProtectionActive());
        return *(const int32_t*)addr;
    }

    // A u16 field such as ConstMethod::_method_idnum is only 2-byte aligned, so the
    // plain load reads exactly 16 bits; SafeAccess has no 16-bit fetch (little-endian).
    template <MemoryAccess access>
    VM_PLAIN_LOAD static uint16_t loadU16(const void* addr, uint16_t fallback) {
        if (access == SAFE_ACCESS) {
            int32_t* word = reinterpret_cast<int32_t*>(const_cast<void*>(addr));
            return static_cast<uint16_t>(SafeAccess::load32(word, fallback));
        }
        assert(crashProtectionActive());
        return *reinterpret_cast<const uint16_t*>(addr);
    }

    static bool goodPtr(const void* ptr) {
        return (uintptr_t)ptr >= 0x1000 && ((uintptr_t)ptr & (sizeof(uintptr_t) - 1)) == 0;
    }

    template<typename T>
    static T align(const void* ptr) {
        static_assert(std::is_pointer<T>::value, "T must be a pointer type");
        return (T)((uintptr_t)ptr & ~(sizeof(T) - 1));
    }

    friend class VMStructsTestAccessor;

  public:
    static void init(CodeCache* libjvm);
    static void ready();

    static CodeCache* libjvm() {
        return _libjvm;
    }

    static bool hasClassNames() {
        return _has_class_names;
    }

    // With CheckJNICalls, enterSpecial's x64 cleanup on JDK 24 and 25 pushes RAX and calls
    // into the VM, moving SP at PCs the continuation-entry decoders cannot place.
    static bool checkJniCalls() {
        return _check_jni_calls;
    }

    static bool hasMethodStructs() {
        return _has_method_structs;
    }

    static bool hasCompilerStructs() {
        return _has_compiler_structs;
    }

    static bool hasStackStructs() {
        return _has_stack_structs;
    }

    static bool hasClassLoaderData() {
        return _has_class_loader_data;
    }

    // What fjmethodid=lazy needs on top of the Method* walk: mapping a
    // java.lang.Class to its Klass* (KlassRegistry) and reading a Klass*'s
    // methods array (VMKlass::containsMethod).
    static bool hasKlassMethods() {
        return _has_method_structs && _methods_offset >= 0 && _klass != NULL;
    }

    static bool hasNativeThreadId() {
        return _has_native_thread_id;
    }

    static bool isInterpretedFrameValidFunc(const void* pc) {
        return pc >= _interpreted_frame_valid_start && pc < _interpreted_frame_valid_end;
    }

    static bool isContReturnBarrier(const void* pc) {
        const void* barrier = __atomic_load_n(&_cont_return_barrier, __ATOMIC_ACQUIRE);
        return barrier != nullptr && pc == barrier;
    }

    // Start of StubRoutines::cont_thaw, the stub enterSpecial calls to remount a continuation.
    static bool isContThaw(const void* pc) {
        const void* thaw = __atomic_load_n(&_cont_thaw, __ATOMIC_ACQUIRE);
        return thaw != nullptr && pc == thaw;
    }

    // Re-reads the JVM's static: the enterSpecial wrapper can be generated after init.
    static const void* contEntryReturnPc() {
        // Acquire loads pair with publishContEntryReturnPc()'s release stores: VM::ready
        // can run it again while an existing profiler instance is active.
        const void** addr = (const void**)__atomic_load_n(&_cont_entry_return_pc_addr, __ATOMIC_ACQUIRE);
        return addr != nullptr ? __atomic_load_n(addr, __ATOMIC_ACQUIRE)
                : __atomic_load_n(&_cont_entry_return_pc, __ATOMIC_ACQUIRE);
    }

    // True when the bottom VT frame's return PC is cont_entry_return_pc, meaning all
    // VT frames are thawed (CPU-bound VT that never yielded).
    // Available on JDK 21+ via vmStructs or symbol fallback.
    static bool isContEntryReturnPc(const void* pc) {
        const void* return_pc = contEntryReturnPc();
        return return_pc != nullptr && pc == return_pc;
    }

    static VMNMethod* enterSpecialNMethod();

    // Inferred from a recognized return-barrier prefix, independently of the
    // JDK 27 exported fields. Does not enable anchor or nested-entry handling.
    static int contEntryThreadOffset() {
        return __atomic_load_n(&_cont_entry_thread_offset, __ATOMIC_ACQUIRE);
    }

    // Datadog-specific extensions
    static bool isSafeToWalk(uintptr_t pc);
    static void JNICALL NativeMethodBind(jvmtiEnv *jvmti, JNIEnv *jni,
                                         jthread thread, jmethodID method,
                                         void *address, void **new_address_ptr);

    static int thread_osthread_offset() {
        return _thread_osthread_offset;
    }

    static int osthread_state_offset() {
        return _osthread_state_offset;
    }

    static int osthread_id_offset() {
        return _osthread_id_offset;
    }

    static int thread_state_offset() {
        return _thread_state_offset;
    }

    static int flag_type_offset() {
        return _flag_type_offset;
    }

    static int method_constmethod_offset() {
      return _method_constmethod_offset;
    }

    static int constmethod_constants_offset() {
      return _constmethod_constants_offset;
    }

    static int pool_holder_offset() {
      return _pool_holder_offset;
    }

    static int class_loader_data_offset() {
      return _class_loader_data_offset;
    }

    static IsValidMethodFunc is_valid_method_func() {
        return _is_valid_method_func;
    }
};

class HeapUsage : VMStructs {
    friend class HeapUsageTestAccessor; // test-only: heapUsage_ut.cpp
private:
    static bool is_jmx_attempted;
    static bool is_jmx_supported; // default to not-supported
public:
    size_t _initSize = -1;
    size_t _used = -1;
    size_t _committed = -1;
    size_t _maxSize = -1;
    size_t _used_at_last_gc = -1;

    static void initJMXUsage(JNIEnv* env);

    static bool isJMXSupported() {
        initJMXUsage(VM::jni());
        return is_jmx_supported;
    }

    static bool isLastGCUsageSupported();
    static bool needsNativeBindingInterception();
    static jlong getMaxHeap(JNIEnv *env);
    static HeapUsage get();
    static HeapUsage get(bool allow_jmx);
};

class MethodList {
  public:
    enum { SIZE = 8 };

  private:
    intptr_t _method[SIZE];
    int _ptr;
    MethodList* _next;
    int _padding;

  public:
    MethodList(MethodList* next) : _ptr(0), _next(next), _padding(0) {
        for (int i = 0; i < SIZE; i++) {
            _method[i] = 0x37;
        }
    }
};


class VMNMethod;
class VMMethod;

DECLARE(VMSymbol)
    unsigned short length() {
        assert(_symbol_length_offset >= 0);
        return *(unsigned short*) at(_symbol_length_offset);
    }

    const char* body() {
        assert(_symbol_body_offset >= 0);
        return at(_symbol_body_offset);
    }

    // Public accessors for safefetch-based dump-time resolution (no `this`
    // deref): used to compute the address of the length/body fields without
    // touching the Symbol's memory, so callers can probe with SafeAccess.
    static int lengthOffset() { return _symbol_length_offset; }
    static int bodyOffset()   { return _symbol_body_offset; }
DECLARE_END

DECLARE(VMClassLoaderData)
  private:
    void* mutex() {
        return *(void**) at(sizeof(uintptr_t) * 3);
    }

  public:
    void lock() {
        _lock_func(mutex());
    }

    void unlock() {
        _unlock_func(mutex());
    }

    MethodList** methodList() {
        return (MethodList**) at(sizeof(uintptr_t) * 6 + 8);
    }
DECLARE_END

DECLARE(VMKlass)    
  private:
    static bool mirrorLayoutKnown() {
        return VM::isHotspot() && _klass != nullptr && _klass_mirror_offset >= 0 && type_size() > 0;
    }

    // The raw read behind fromJavaClass_or_null(); callers check mirrorLayoutKnown().
    static VMKlass* readMirror(jclass cls) {
        const void* mirror = SafeAccess::load(reinterpret_cast<void**>(cls));
        if (mirror == nullptr) {
            return nullptr;
        }
        const void* raw = sizeof(VMKlass*) == 8
            ? reinterpret_cast<const void*>(SafeAccess::load(
                  reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(mirror) + _klass_mirror_offset)))
            : reinterpret_cast<const void*>(static_cast<uintptr_t>(SafeAccess::load32(
                  reinterpret_cast<int32_t*>(reinterpret_cast<uintptr_t>(mirror) + _klass_mirror_offset))));
        return VMKlass::cast_or_null<SAFE_ACCESS>(raw);
    }

    static bool mirrorReadsAs(JNIEnv* jni, const char* name);

  public:
    // Reads the mirror's Klass* without JNI: a jobject on HotSpot is a handle
    // whose slot holds the oop, and the mirror stores its Klass* at
    // java_lang_Class::_klass_offset. Keeps the fabricated jfieldID (_klass)
    // away from -Xcheck:jni and from the JVMTI field-access-watch probe, which
    // asserts a real field descriptor (fastdebug abort). Under checked JNI the
    // read waits for verifyCheckedMirrorRead(). Returns nullptr when VMStructs,
    // the mirror, or the read makes the lookup unsafe; gated skips and failed
    // reads are counted separately (VM_MIRROR_READ_SKIPPED / VM_MIRROR_READ_NULL).
    static VMKlass* fromJavaClass_or_null(jclass cls) {
        if (cls == nullptr || !mirrorLayoutKnown() ||
            (_check_jni_calls && !__atomic_load_n(&_checked_mirror_read_verified, __ATOMIC_ACQUIRE))) {
            if (cls != nullptr) {
                Counters::increment(VM_MIRROR_READ_SKIPPED);
            }
            return nullptr;
        }
        VMKlass* klass = readMirror(cls);
        if (klass == nullptr) {
            Counters::increment(VM_MIRROR_READ_NULL);
        }
        return klass;
    }

    // Under checked JNI, enables fromJavaClass_or_null() once raw reads of the
    // java.lang.Object and java.lang.String mirrors name those classes. Needs
    // the live phase for FindClass and runs once; a failed check keeps the skip.
    static void verifyCheckedMirrorRead(jvmtiEnv* jvmti, JNIEnv* jni);

    static VMKlass* fromHandle(uintptr_t handle) {
        return VMKlass::cast((const void*)handle);
    }

    // Reads the oop header with SafeAccess and validates the decoded klass, so unreadable
    // memory yields nullptr instead of faulting the caller's stack walk. SafeAccess returns
    // 0 on a fault; a valid mark word or narrow klass is never 0.
    static VMKlass* fromOop(uintptr_t oop) {
        if (_narrow_klass_shift >= 0) {
            uintptr_t narrow_klass;
            if (_compact_object_headers) {
                uintptr_t mark = reinterpret_cast<uintptr_t>(SafeAccess::load(reinterpret_cast<void**>(oop)));
                uintptr_t lock = mark & LOCK_MASK;
                // A marked header's upper bits are a GC pointer; an Unknown inflated mark may be one.
                if (lock == LOCK_MASK || (lock == MONITOR_BIT && _inflated_mark == InflatedMark::Unknown)) {
                    return nullptr;
                }
                // A MonitorPointer mark points to the ObjectMonitor holding the displaced header.
                if (lock == MONITOR_BIT && _inflated_mark == InflatedMark::MonitorPointer) {
                    // TOCTOU: MonitorDeflationThread may free the ObjectMonitor between
                    // reading the mark word and dereferencing the monitor pointer. Use
                    // safeFetch64 so a concurrent deflation/free does not crash here.
                    // Two reads with different error values disambiguate a genuine fault
                    // from a real header word that happens to equal one sentinel value
                    // (mirrors SafeAccess::isReadable()'s double-read trick).
                    int64_t* monitor_addr = (int64_t*)(mark ^ MONITOR_BIT);
                    uintptr_t tmp = (uintptr_t)SafeAccess::safeFetch64(monitor_addr, 1);
                    if (tmp != 1) {
                        mark = tmp;
                    } else {
                        tmp = (uintptr_t)SafeAccess::safeFetch64(monitor_addr, 2);
                        if (tmp != 2) {
                            mark = tmp;
                        } else {
                            return nullptr;
                        }
                    }
                }
                narrow_klass = mark >> _markWord_klass_shift;
            } else {
                narrow_klass = static_cast<uint32_t>(
                    SafeAccess::load32(reinterpret_cast<int32_t*>(oop + _oop_klass_offset)));
            }
            if (narrow_klass == 0) {
                return nullptr;
            }
            // A valid JVM zero base is an integer address, not a C++ array pointer.
            return VMKlass::cast_or_null<SAFE_ACCESS>(reinterpret_cast<const void*>(
                    reinterpret_cast<uintptr_t>(_narrow_klass_base) + (narrow_klass << _narrow_klass_shift)));
        } else {
            return VMKlass::cast_or_null<SAFE_ACCESS>(SafeAccess::load(reinterpret_cast<void**>(oop + _oop_klass_offset)));
        }
    }

    template <MemoryAccess access>
    VMSymbol* name() {
        assert(_klass_name_offset >= 0);
        return VMSymbol::load_then_cast<access>(at(_klass_name_offset));
    }

    // Super class, or nullptr for java.lang.Object and interfaces, or when the
    // VM does not export Klass::_super.
    template <MemoryAccess access>
    VMKlass* super_or_null() {
        if (_klass_super_offset < 0) return nullptr;
        return VMKlass::load_then_cast<access>(at(_klass_super_offset));
    }

    // Klass::_access_flags (an AccessFlags, i.e. one jint) into `*flags`, or
    // false if the VM does not export it or the address is unreadable.
    bool accessFlags(uint32_t* flags) {
        if (_klass_access_flags_offset < 0) return false;
        return SafeAccess::safeCopy(flags, at(_klass_access_flags_offset), sizeof(*flags));
    }

    // InstanceKlass::_misc_flags anonymous bit (JDK 11 _misc_is_anonymous,
    // JDK 12-16 _misc_is_unsafe_anonymous). Caller must pass an InstanceKlass.
    bool isAnonymous(bool* out) {
        int mask = _InstanceKlass__misc_is_anonymous != -1
            ? _InstanceKlass__misc_is_anonymous
            : _InstanceKlass__misc_is_unsafe_anonymous;
        if (_instance_klass_misc_flags_offset < 0 || mask == -1) {
            return false;
        }
        uint16_t misc = 0;
        if (!SafeAccess::safeCopy(&misc, at(_instance_klass_misc_flags_offset), sizeof(misc))) {
            return false;
        }
        *out = (misc & static_cast<uint16_t>(mask)) != 0;
        return true;
    }

    template <MemoryAccess access>
    VMClassLoaderData* classLoaderData() {
        assert(_class_loader_data_offset >= 0);
        return VMClassLoaderData::load_then_cast<access>(at(_class_loader_data_offset));
    }

    int methodCount() {
        assert(_methods_offset >= 0);
        int* methods = *(int**) at(_methods_offset);
        return methods == NULL ? 0 : *methods & 0xffff;
    }

    jmethodID* jmethodIDs() {
        assert(_jmethod_ids_offset >= 0);
        return __atomic_load_n((jmethodID**) at(_jmethod_ids_offset), __ATOMIC_ACQUIRE);
    }

    // True if `method` is one of the current methods of this InstanceKlass.
    // InstanceKlass::_methods is an Array<Method*>: an int length followed by
    // the elements, which start at the next pointer-aligned offset. `method` is
    // only compared, never dereferenced, so it may be stale. `idnum_hint` is
    // the method's idnum if known (or -1). HotSpot assigns idnums in method
    // order when it parses a class, so methods()->at(idnum) is usually the
    // method itself; methods added later (default-method overpasses merged in
    // at link time, redefinitions) can break that. Then only a class of at
    // most MAX_METHODS_SCANNED methods is scanned; for a larger one the
    // method counts as not found, and `*not_scanned` (if given) is set.
    //
    // Keeping the class alive does not keep this array alive: a redefinition
    // swaps in a new array at a safepoint and frees the old one at a later
    // one, and a caller in native state does not hold up either. So every
    // load may fault: with SAFE_ACCESS a fault reads as "not a member".
    static const int MAX_METHODS_SCANNED = 256;

    template <MemoryAccess access>
    bool containsMethod(const void* method, int idnum_hint, bool* not_scanned = nullptr) {
        assert(_methods_offset >= 0);
        const char* methods = (const char*) loadPtr<access>(at(_methods_offset), nullptr);
        if (methods == NULL) {
            return false;
        }
        // Array<Method*>::_length is an int; a method count beyond u2 is not a
        // valid class file, so a larger value means the array is gone.
        int len = load32<access>(methods, -1);
        if (len < 0 || len > 0xffff) {
            return false;
        }
        // HotSpot's Array<T> (oops/array.hpp) is `int _length; T _data[1];`,
        // so for pointer elements the data starts at the pointer size.
        void** data = (void**)(methods + sizeof(void*));
        if (idnum_hint >= 0 && idnum_hint < len && loadPtr<access>(&data[idnum_hint], nullptr) == method) {
            return true;
        }
        if (len > MAX_METHODS_SCANNED) {
            if (not_scanned != nullptr) {
                *not_scanned = true;
            }
            return false;
        }
        for (int i = 0; i < len; i++) {
            if (loadPtr<access>(&data[i], nullptr) == method) {
                return true;
            }
        }
        return false;
    }
DECLARE_END

DECLARE(VMJavaFrameAnchor)
  private:
    enum { MAX_CALL_WRAPPER_DISTANCE = 512 };

  public:
    template <MemoryAccess access>
    NOADDRSANITIZE static VMJavaFrameAnchor* fromEntryFrame(uintptr_t fp) {
        assert(_frame_entry_frame_call_wrapper_offset != -1);
        assert(_call_wrapper_anchor_offset >= 0);
        const char* call_wrapper = (const char*) loadPtr<access>((void*)(fp + _frame_entry_frame_call_wrapper_offset), nullptr);
        if (!goodPtr(call_wrapper) || (uintptr_t)call_wrapper - fp > MAX_CALL_WRAPPER_DISTANCE) {
            return NULL;
        }
        return VMJavaFrameAnchor::cast((const void*)(call_wrapper + _call_wrapper_anchor_offset));
    }

    NOADDRSANITIZE uintptr_t lastJavaSP() {
        assert(_anchor_sp_offset >= 0);
        return (uintptr_t) *(void**) at(_anchor_sp_offset);
    }

    NOADDRSANITIZE uintptr_t lastJavaFP() {
        assert(_anchor_fp_offset >= 0);
        return (uintptr_t) *(void**) at(_anchor_fp_offset);
    }

    NOADDRSANITIZE const void* lastJavaPC() {
        assert(_anchor_pc_offset >= 0);
        return *(void**) at(_anchor_pc_offset);
    }

    template <MemoryAccess access>
    bool setLastJavaPC(const void* pc) {
        assert(_anchor_pc_offset >= 0);
        if (access == SAFE_ACCESS) {
            return SafeAccess::storePtr((void**)at(_anchor_pc_offset), (void*)pc);
        } else {
           *(const void**) at(_anchor_pc_offset) = pc;
           return true;
        }
    }

    NOADDRSANITIZE bool getFrame(const void*& pc, uintptr_t& sp, uintptr_t& fp) {
        if (lastJavaPC() != NULL && lastJavaSP() != 0) {
            pc = lastJavaPC();
            sp = lastJavaSP();
            fp = lastJavaFP();
            return true;
        }
        return false;
    }
DECLARE_END

DECLARE(VMContinuationEntry)
    // Address of the enterSpecial frame's {saved_fp, return_addr} pair.
    // Layout above this address: [saved_fp][return_addr_to_carrier][carrier_sp...]
    // The ContinuationEntry struct is embedded on the carrier stack immediately
    // below enterSpecial's saved-fp slot; its size() equals the JVM's
    // ContinuationEntry::size() static method, confirmed at:
    //   https://github.com/openjdk/jdk/blob/master/src/hotspot/share/runtime/continuationEntry.hpp
    //   https://github.com/openjdk/jdk/blob/master/src/hotspot/share/runtime/continuationEntry.cpp
    uintptr_t entryFP() const {
        assert(type_size() > 0); // must not be called before ContinuationEntry is resolved
        constexpr uintptr_t alignment = 2 * sizeof(uintptr_t);
        const uintptr_t size = (type_size() + alignment - 1) & ~(alignment - 1);
        return (uintptr_t)this + size;
    }

    // Returns the enclosing ContinuationEntry when continuations are nested
    // (e.g. a Continuation.run() call inside a virtual thread).  Returns
    // nullptr when there is no enclosing entry or the field is unavailable.
    template <MemoryAccess access>
    VMContinuationEntry* parent() const {
        if (_cont_entry_parent_offset < 0) return nullptr;
        void* ptr = loadPtr<access>(at(_cont_entry_parent_offset), nullptr);
        return ptr != nullptr ? VMContinuationEntry::cast(ptr) : nullptr;
    }
DECLARE_END

// Copied from JDK's globalDefinitions.hpp 'JavaThreadState' enum
enum JVMJavaThreadState {
    _thread_uninitialized     =  0, // should never happen (missing initialization)
    _thread_new               =  2, // just starting up, i.e., in process of being initialized
    _thread_new_trans         =  3, // corresponding transition state (not used, included for completeness)
    _thread_in_native         =  4, // running in native code
    _thread_in_native_trans   =  5, // corresponding transition state
    _thread_in_vm             =  6, // running in VM
    _thread_in_vm_trans       =  7, // corresponding transition state
    _thread_in_Java           =  8, // running in Java or in stub code
    _thread_in_Java_trans     =  9, // corresponding transition state (not used, included for completeness)
    _thread_blocked           = 10, // blocked in vm
    _thread_blocked_trans     = 11, // corresponding transition state
    _thread_max_state         = 12  // maximum thread state+1 - used for statistics allocation
};

DECLARE(VMThread)
  friend class JVMThread;
    static void* initialize(jthread thread);

    static inline VMThread* current();
    static inline VMThread* fromJavaThread(JNIEnv* env, jthread thread);
    template <MemoryAccess access>
    static bool isJavaThread(VMThread* thread);
    static ExecutionMode getExecutionMode();
    static OSThreadState getOSThreadState();

    template <MemoryAccess access>
    int osThreadId();
    JNIEnv* jni();

    template <MemoryAccess access>
    OSThreadState osThreadState();

    template <MemoryAccess access>
    JVMJavaThreadState state();

    // Only read under a collector/state guard and walkVM's fault recovery.
    uintptr_t carrierThreadOop() {
        if (_thread_oop_offset < 0 || _oop_handle_offset < 0) return 0;
        uintptr_t* handle = *reinterpret_cast<uintptr_t* const*>(at(_thread_oop_offset + _oop_handle_offset));
        return handle == nullptr ? 0 : __atomic_load_n(handle, __ATOMIC_ACQUIRE);
    }

    template <MemoryAccess access>
    bool inDeopt() {
        if (!isJavaThread<access>(this)) return false;
        assert(_thread_vframe_offset >= 0);
        return loadPtr<access>(at(_thread_vframe_offset), nullptr) != NULL;
    }

    // Check if the thread object memory is readable up to the largest used
    // offset. On some JVMs (e.g. GraalVM 25 aarch64), a wall-clock signal
    // can hit a thread whose memory is only partially mapped — the vtable
    // at offset 0 may be readable while fields deeper in the object are not.
    // On non-HotSpot JVMs (J9, Zing) offsets stay at -1; skip the check.
    // Always a SafeAccess probe, also inside a sigsetjmp window: it gates
    // VM::jni(), whose GetEnv() reads the thread inside libjvm, where a fault
    // is not recovered.
    bool isThreadAccessible() {
        int max_offset = -1;
        if (_thread_exception_offset > max_offset) max_offset = _thread_exception_offset;
        if (_thread_state_offset > max_offset) max_offset = _thread_state_offset;
        if (_thread_osthread_offset > max_offset) max_offset = _thread_osthread_offset;
        if (_thread_anchor_offset > max_offset) max_offset = _thread_anchor_offset;
        if (_thread_vframe_offset > max_offset) max_offset = _thread_vframe_offset;
        if (max_offset < 0) return true;
        return SafeAccess::isReadableRange(this, max_offset + sizeof(void*));
    }

    void*& exception() {
        if (_thread_exception_offset < 0) {
            static void* _null_exception = nullptr;
            return _null_exception;
        }
        return *(void**) at(_thread_exception_offset);
    }

    template <MemoryAccess access>
    NOADDRSANITIZE VMJavaFrameAnchor* anchor() {
        if (!isJavaThread<access>(this)) return NULL;
        assert(_thread_anchor_offset >= 0);
        return VMJavaFrameAnchor::cast(at(_thread_anchor_offset));
    }

    // Returns true when this thread is currently executing a virtual thread
    // (i.e. JavaThread::_cont_entry is non-null).  _cont_entry_offset is
    // only populated on JDK 27+ (from gHotSpotVMStructs, JDK-8378985); there
    // is no symbol fallback, so this returns false on JDK <27.
    // Does NOT require ContinuationEntry type_size().
    template <MemoryAccess access>
    bool isCarryingVirtualThread() const {
        if (_cont_entry_offset < 0) return false;
        return loadPtr<access>(at(_cont_entry_offset), nullptr) != nullptr;
    }

    // Returns the innermost active ContinuationEntry for this thread, or nullptr
    // if none exists or ContinuationEntry layout is unavailable (JDK <27, where
    // neither _cont_entry_offset nor ContinuationEntry are in gHotSpotVMStructs/
    // gHotSpotVMTypes so type_size() == 0).
    // Used by stackWalker to locate the enterSpecial frame when crossing the
    // virtual-thread continuation boundary.
    template <MemoryAccess access>
    VMContinuationEntry* contEntry() {
        if (_cont_entry_offset < 0 || VMContinuationEntry::type_size() == 0) return nullptr;
        void* ptr = loadPtr<access>(at(_cont_entry_offset), nullptr);
        return ptr != nullptr ? VMContinuationEntry::cast(ptr) : nullptr;
    }

    template <MemoryAccess access>
    inline VMMethod* compiledMethod();
private:
    static inline int nativeThreadId(JNIEnv* jni, jthread thread);
    inline void** vtable();
    template <MemoryAccess access>
    inline bool hasJavaThreadVtable();

DECLARE_END

DECLARE(VMConstantPool)
    template <MemoryAccess access>
    inline VMKlass* holder_or_null() const;
    template <MemoryAccess access>
    inline VMSymbol* symbolAt(int index) const;
 private:
    inline intptr_t* base() const;
DECLARE_END

DECLARE(VMConstMethod)
    // ConstMethod::_num_stack_arg_slots is read from JDK 21, when the JVM exports it.
    static bool hasStackArgSlots() { return _constmethod_stack_arg_slots_offset >= 0; }

    // ConstMethod stores 4-byte VMReg slots; compiled frames round to whole machine words.
    int stackArgWords() const {
        if (!hasStackArgSlots()) return -1;
        unsigned short slots = *(const unsigned short*)at(_constmethod_stack_arg_slots_offset);
        return (slots + 1) / 2;
    }

    template <MemoryAccess access>
    inline VMConstantPool* constants_or_null() const;
    template <MemoryAccess access>
    inline VMSymbol* name() const;
    template <MemoryAccess access>
    inline VMSymbol* signature() const;
    inline u16 idnum() const;
    inline u16 codeSize() const;
    // Start of the compressed line number table, which HotSpot places right
    // after the bytecodes, or nullptr if the method has none (or the VM does
    // not export what is needed to locate it).
    inline const unsigned char* compressedLineNumberTable() const;
private:
    inline u16 nameIndex() const;
    inline u16 signatureIndex() const;
 DECLARE_END


DECLARE(VMMethod)   
    private:
    static bool check_jmethodID_J9(jmethodID id);
    template <MemoryAccess access>
    static bool check_jmethodID_hotspot(jmethodID id);

  public:
    template <MemoryAccess access>
    inline jmethodID id();

    // Performs extra validation when VMMethod comes from incomplete frame
    template <MemoryAccess access>
    inline jmethodID validatedId();

    // The holder Klass* (constMethod -> constants -> pool holder); nullptr if
    // a link is implausible, or with SAFE_ACCESS, unreadable.
    template <MemoryAccess access>
    inline const void* holderOrNull() const;

    const char* bytecode() {
        assert(_method_constmethod_offset >= 0);
        return *(const char**) at(_method_constmethod_offset) + VMConstMethod::type_size();
    }

    template <MemoryAccess access>
    inline VMConstMethod* constMethod_or_null() const;
    // Reads the _constMethod slot: this Method* must be non-null but may be bogus. nullptr
    // if the slot holds no plausible pointer; the ConstMethod is not checked.
    template <MemoryAccess access>
    inline VMConstMethod* readableConstMethod() const;
    inline VMNMethod* code();

    template <MemoryAccess access>
    static bool check_jmethodID(jmethodID id);
DECLARE_END

// Inline string comparison to avoid indirect call to strncmp
template<size_t N>
static inline bool startsWith(const char* s, const char (&pattern)[N]) {
    for (size_t i = 0; i < N - 1; i++) {
        if (s[i] != pattern[i]) return false;
    }
    return true;
}

DECLARE(VMNMethod)
    // True unless the nmethod is known to be a standard entry: a missing entry BCI
    // offset counts as possible OSR, so callers skip argument-based recovery.
    bool mayBeOsr() const {
        if (_nmethod_entry_bci_offset < 0) return true;
        return *(const int*)at(_nmethod_entry_bci_offset) != -1;
    }

    // ContinuationEntry::bottom_sender_sp() subtracts stack arguments and aligns down
    // to 16 bytes. enterSpecial's frame size includes its saved FP and return PC.
    uintptr_t continuationEntryFP(uintptr_t sp, int stack_args) {
        int frame_size = frameSize();
        // A reference occupies one of the JVM's 255 parameter slots but a full
        // machine word on the stack; allow that limit plus alignment padding.
        if (frame_size < 4 || frame_size > 256 || (frame_size & 1) != 0 ||
                stack_args < 0 || stack_args > 256 || (sp & 15) != 0) {
            return 0;
        }
        uintptr_t words = ((stack_args + 1) & ~1) + frame_size - 2;
        if (sp > UINTPTR_MAX - words * sizeof(uintptr_t)) return 0;
        return sp + words * sizeof(uintptr_t);
    }

    int size() {
        assert(_blob_size_offset >= 0);
        return *(int*) at(_blob_size_offset);
    }

    int frameSize() {
        assert(_frame_size_offset >= 0);
        return *(int*) at(_frame_size_offset);
    }

    short frameCompleteOffset() {
        assert(_frame_complete_offset >= 0);
        return *(short*) at(_frame_complete_offset);
    }

    void setFrameCompleteOffset(int offset) {
        if (_nmethod_immutable_offset > 0) {
            // _frame_complete_offset is short on JDK 23+
            *(short*) at(_frame_complete_offset) = offset;
        } else {
            *(int*) at(_frame_complete_offset) = offset;
        }
    }

    const char* immutableDataAt(int offset) {
        if (_nmethod_immutable_offset > 0) {
            return *(const char**) at(_nmethod_immutable_offset) + offset;
        }
        return at(offset);
    }

    const char* code() {
        if (_code_offset != -1) { // JDK23+
            return at(*(int*) at(_code_offset));
        } else {
            return *(const char**) at(_code_address);
        }
    }

    const char* scopes() {
        if (_scopes_data_offset != -1) { // JDK23+
            return immutableDataAt(*(int*) at(_scopes_data_offset));
        } else {
            return *(const char**) at(_scopes_data_address);
        }
    }

    const void* entry() {
        if (_nmethod_entry_offset != -1) { // JDK23+
            return at(*(int*) at(_code_offset) + *(unsigned short*) at(_nmethod_entry_offset));
        } else {
            return *(void**) at(_nmethod_entry_address);
        }
    }

    bool contains(const void* pc) {
        return pc >= this && pc < at(size());
    }

    bool isFrameCompleteAt(const void* pc) {
        return pc >= code() + frameCompleteOffset();
    }

    bool isEntryFrame(const void* pc) {
        return pc == _call_stub_return;
    }

    const char* name() {
        assert(_nmethod_name_offset >= 0);
        return *(const char**) at(_nmethod_name_offset);
    }

    bool isInterpreter() {
        return this == _interpreter_nm;
    }

    bool isNMethod() {
        const char* n = name();
        return n != NULL && (startsWith(n, "nmethod\0") || startsWith(n, "native nmethod\0"));
    }

    bool isStub() {
        const char* n = name();
        return n != NULL && startsWith(n, "StubRoutines");
    }

    bool isVTableStub() {
        const char* n = name();
        return n != NULL && startsWith(n, "vtable chunks");
    }

    template <MemoryAccess access>
    VMMethod* method() {
        assert(_nmethod_method_offset >= 0);
        return VMMethod::load_then_cast<access>((const void*)at(_nmethod_method_offset));
    }

    char state() {
        return *at(_nmethod_state_offset);
    }

    bool isAlive() {
        return state() >= 0 && state() <= 1;
    }

    int level() {
        return _nmethod_level_offset >= 0 ? *(signed char*) at(_nmethod_level_offset) : 0;
    }

    VMMethod** metadata() {
        if (_mutable_data_offset >= 0) {
            // Since JDK 25
            assert(_relocation_size_offset >= 0);
            return (VMMethod**) (*(char**) at(_mutable_data_offset) + *(int*) at(_relocation_size_offset));
        } else if (_data_offset > 0) {
            // since JDK 23
            assert(_nmethod_metadata_offset >= 0);
            assert(_data_offset >= 0);
            return (VMMethod**) at(*(int*) at(_data_offset) + *(unsigned short*) at(_nmethod_metadata_offset));
        }
        assert(_nmethod_metadata_offset >= 0);
        return (VMMethod**) at(*(int*) at(_nmethod_metadata_offset));
    }

    int findScopeOffset(const void* pc);

    // On JDK 21-25, nmethod::is_deopt_pc also accepts the return address after a JVMCI
    // handler's call, NativeCall::instruction_size bytes past the handler; rejecting it on
    // other JDKs only leaves the frame unrecovered.
#if defined(__x86_64__)
    static constexpr uintptr_t deoptHandlerCallSize = 5;
#else
    static constexpr uintptr_t deoptHandlerCallSize = 4;
#endif

    // A deoptimized frozen frame stores its original PC relative to unextended SP.
    // Returns nullptr if the saved slot or PC cannot be validated within this frame/nmethod.
    const void* originalPC(const void* pc, uintptr_t unextended_sp, uintptr_t low, uintptr_t frame_end);

    // Sets this nmethod's deopt handler entries, nullptr where a field is unknown; false if all are.
    // Offsets from the nmethod header (JDK 8 via _deoptimize_offset, 23+) win over addresses (9-22).
    bool deoptHandlers(const void*& deopt, const void*& deopt_mh) {
        if (_nmethod_deopt_handler_offset >= 0) {
            deopt = at(*reinterpret_cast<const int*>(at(_nmethod_deopt_handler_offset)));
            deopt_mh = _nmethod_deopt_mh_handler_offset >= 0
                    ? at(*reinterpret_cast<const int*>(at(_nmethod_deopt_mh_handler_offset))) : nullptr;
            return true;
        }
        if (_nmethod_deopt_handler_address < 0 && _nmethod_deopt_mh_handler_address < 0) {
            return false;
        }
        deopt = _nmethod_deopt_handler_address >= 0
                ? *reinterpret_cast<const void* const*>(at(_nmethod_deopt_handler_address)) : nullptr;
        deopt_mh = _nmethod_deopt_mh_handler_address >= 0
                ? *reinterpret_cast<const void* const*>(at(_nmethod_deopt_mh_handler_address)) : nullptr;
        return true;
    }

    // True if pc is a deopt handler entry that frame::deoptimize() writes over
    // the return address of a frame of this nmethod still on a stack. JDK 8's MH handler is not mapped:
    // aarch64 JDK 8 keeps an MH call site's unextended sp in fp, not sp.
    bool isDeoptPc(const void* pc) {
        const void* deopt;
        const void* deopt_mh;
        return pc != nullptr && deoptHandlers(deopt, deopt_mh) && (pc == deopt || pc == deopt_mh);
    }

    // The pc to decode the scopes of a frame of this nmethod at pc. sp must be the frame's unextended
    // sp, the base of HotSpot's orig_pc_addr(). A deopt handler pc has no PcDesc: decode from the saved
    // original pc, unless it is outside this nmethod (null included) or in its prologue.
    const void* scopePc(const void* pc, uintptr_t sp) {
        if (_nmethod_orig_pc_offset < 0 || !isDeoptPc(pc)) {
            return pc;
        }
        // Read without synchronization: a deoptimization racing this walk can leave the slot stale.
        // SafeAccess and the bounds checks keep the read safe; at worst one sample shows wrong frames.
        const void* original_pc = SafeAccess::load(
            reinterpret_cast<void**>(sp + *reinterpret_cast<const int*>(at(_nmethod_orig_pc_offset))));
        return contains(original_pc) && isFrameCompleteAt(original_pc) ? original_pc : pc;
    }
DECLARE_END

class CodeHeap : VMStructs {
  private:
    static bool contains(char* heap, const void* pc) {
        return heap != NULL &&
               pc >= *(const void**)(heap + _code_heap_memory_offset + _vs_low_offset) &&
               pc <  *(const void**)(heap + _code_heap_memory_offset + _vs_high_offset);
    }

    template <MemoryAccess access>
    static VMNMethod* findNMethod(char* heap, const void* pc);

  public:
    static bool available() {
        return _code_heap_addr != NULL;
    }

    static bool contains(const void* pc) {
        return _code_heap_low <= pc && pc < _code_heap_high;
    }

    static void updateBounds(const void* start, const void* end) {
        for (const void* low = _code_heap_low;
             start < low && !__sync_bool_compare_and_swap(&_code_heap_low, low, start);
             low = _code_heap_low);
        for (const void* high = _code_heap_high;
             end > high && !__sync_bool_compare_and_swap(&_code_heap_high, high, end);
             high = _code_heap_high);
    }

    static void setInterpreterStart(const void* start) {
        _interpreter_start = start;
        _interpreter_nm = findNMethod<SAFE_ACCESS>(start);
    }

    template <MemoryAccess access>
    static VMNMethod* findNMethod(const void* pc) {
        if (contains(_code_heap[0], pc)) return findNMethod<access>(_code_heap[0], pc);
        if (contains(_code_heap[1], pc)) return findNMethod<access>(_code_heap[1], pc);
        if (contains(_code_heap[2], pc)) return findNMethod<access>(_code_heap[2], pc);
        return NULL;
    }
};

DECLARE(VMFlag)
  private:
    enum {
        ORIGIN_DEFAULT = 0,
        ORIGIN_MASK    = 15,
        SET_ON_CMDLINE = 1 << 17
    };
    static VMFlag* find(const char *name, int type_mask);

  public:
    enum Type {
        Bool = 0,
        Int = 1,
        Uint = 2,
        Intx = 3,
        Uintx = 4,
        Uint64_t = 5,
        Size_t = 6,
        Double = 7,
        String = 8,
        Stringlist = 9,
        Unknown = -1
    };

    static VMFlag* find(const char* name);
    static VMFlag *find(const char* name, std::initializer_list<Type> types);

    inline const char* name() const;

    int type();

    void* addr() {
        assert(_flag_addr_offset >= 0);
        return *(void**) at(_flag_addr_offset);
    }

    char origin() {
        return _flag_origin_offset >= 0 ? (*(char*) at(_flag_origin_offset)) & 15 : 0;
    }

    bool isDefault() {
        return _flag_origin_offset < 0 || (*(int*) at(_flag_origin_offset) & ORIGIN_MASK) == ORIGIN_DEFAULT;
    }

    void setCmdline() {
        if (_flag_origin_offset >= 0) {
            *(int*) at(_flag_origin_offset) |= SET_ON_CMDLINE;
        }
    }

    char get() {
        return *((char*)addr());
    }

    void set(char value) {
        *((char*)addr()) = value;
    }
DECLARE_END

class PcDesc {
  public:
    int _pc;
    int _scope_offset;
    int _obj_offset;
    int _flags;
};

class ScopeDesc : VMStructs {
  private:
    const unsigned char* _scopes;
    VMMethod** _metadata;
    const unsigned char* _stream;
    int _method_offset;
    int _bci;

    int readInt();

  public:
    ScopeDesc(VMNMethod* nm) {
        _scopes = (const unsigned char*)nm->scopes();
        _metadata = nm->metadata();
    }

    int decode(int offset) {
        _stream = _scopes + offset;
        int sender_offset = readInt();
        _method_offset = readInt();
        _bci = readInt() - 1;
        return sender_offset;
    }

    VMMethod* method() {
        return _method_offset > 0 ? _metadata[_method_offset - 1] : NULL;
    }

    int bci() {
        return _bci;
    }
};

// Decoder for ConstMethod's compressed line number table, a mirror of
// HotSpot's CompressedLineNumberReadStream. Each entry is either a single byte
// holding (bci_delta << 3 | line_delta), or 0xFF followed by the two deltas as
// signed CompressedStream ints. A 0 byte terminates the table.
//
// Reads the raw stream without any safety checks: callers must run with crash
// protection installed and bound the number of entries they accept.
class VMLineNumberStream : VMStructs {
  private:
    const unsigned char* _stream;
    int _bci;
    int _line;

    // Same UNSIGNED5 decoding as ScopeDesc::readInt() (see JDK-8292758 for
    // the _unsigned5_base shift).
    unsigned int readUInt() {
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

    int readSignedInt() {
        unsigned int n = readUInt();
        return (int)(n >> 1) ^ -(int)(n & 1);
    }

  public:
    explicit VMLineNumberStream(const unsigned char* table) : _stream(table), _bci(0), _line(0) {}

    // Advances to the next (bci, line) pair; returns false at the terminator.
    bool readPair() {
        unsigned char next = *_stream++;
        if (next == 0) {
            return false;
        }
        if (next == 0xFF) {
            _bci += readSignedInt();
            _line += readSignedInt();
        } else {
            _bci += next >> 3;
            _line += next & 0x7;
        }
        return true;
    }

    int bci() const { return _bci; }
    int line() const { return _line; }
};

class InterpreterFrame : VMStructs {
  public:
    enum {
        sender_sp_offset = -1,
        method_offset = -3
    };

    static int bcp_offset() {
        return _interpreter_frame_bcp_offset;
    }
};

#endif // _HOTSPOT_VMSTRUCTS_H
