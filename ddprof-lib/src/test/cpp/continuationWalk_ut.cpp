/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
#include <array>
#include <cstddef>
#include <cstring>
#include <new>
#include <ucontext.h>
#include "callTraceHashTable.h"
#include "codeCache.h"
#include "counters.h"
#include "dwarf.h"
#include "flightRecorder.h"
#include "hotspot/contEntryTable.h"
#include "hotspot/hotspotSupport.h"
#include "hotspot/hotspotStackFrame.h"
#include "hotspot/jitCodeCache.h"
#include "hotspot/vmStructs.h"
#include "jvmThread.h"
#include "libraries.h"
#include "stackFrame.h"
#include "threadLocalData.inline.h"
#include "protectedWindowTestSupport.h"
#include "safeAccessTestSupport.h"
#include <memory>

class JVMThreadTestAccessor {
public:
    static jfieldID tid() { return JVMThread::_tid; }
    static void install(pthread_key_t key, jfieldID tid) {
        JVMThread::_tid = tid;
        JVMThread::_jvm_thread._key = key;
    }
};

class VMTestAccessor {
public:
    static bool hotspot() { return VM::_hotspot; }
    static int version() { return VM::_hotspot_version; }
    static void install(bool hotspot, int version) {
        VM::_hotspot = hotspot;
        VM::_hotspot_version = version;
    }
};

class ContEntryTableTestAccessor : public ContEntryTable {
public:
    static void markBuilding() { _state = BUILDING; }
};

class HotspotSupportTestAccessor {
public:
    static int walk(void* context, ASGCT_CallFrame* frames, StackWalkFeatures features,
                    int max_depth, bool* truncated, EventType event_type = EXECUTION_SAMPLE,
                    bool table_building = false) {
        // Each fixture installs its own enterSpecial code, often at a reused address.
        ContEntryTable::resetForTesting();
        if (table_building) ContEntryTableTestAccessor::markBuilding();
        return HotspotSupport::walkVM(context, frames, max_depth, features,
                                     event_type, 0, truncated);
    }
};

class RecordingTestAccessor {
public:
    static void writeHeader(Buffer* buffer, const CallTrace* trace, const MethodInfo* root) {
        Recording::writeStackTraceHeader(buffer, trace, root);
    }
};

namespace {

// The native walker inspects instructions at these synthetic PCs.
alignas(16) const char SYNTHETIC_CODE[0x1000] = {};
const char* const CODE_BASE = SYNTHETIC_CODE;
const char* const LEAF_PC = CODE_BASE + 0x108;
const char* const BOUNDARY_PC = CODE_BASE + 0x208;
const char* const CARRIER_PC = CODE_BASE + 0x308;
const char* const THREAD_ENTRY_PC = CODE_BASE + 0x408;
const char* const HOOK_PC = CODE_BASE + 0x508;

bool isThreadEntry(const char* name) { return strcmp(name, "continuation_thread_entry") == 0; }
bool isProfilerHook(const char* name) { return strcmp(name, "continuation_profiler_hook") == 0; }

template<typename T> class ScopedValue {
    T& _slot;
    T _previous;

public:
    ScopedValue(T& slot, T value) : _slot(slot), _previous(slot) { _slot = value; }
    ~ScopedValue() { _slot = _previous; }
    ScopedValue(const ScopedValue&) = delete;
    ScopedValue& operator=(const ScopedValue&) = delete;
};

// The code heap contains the boundary PC, but none of its heaps owns an nmethod
// there. Native frames before/after it use an explicit SP-based unwind row.
// This drives the real nm == NULL branch and successful carrier recovery without
// depending on a particular installed JVM's continuation metadata exports.
class ContinuationWalkTest : public ::testing::Test, protected VMStructs {
protected:
    static constexpr int MAX_DEPTH = 8;
    struct AnchorLayout { uintptr_t sp; uintptr_t fp; const void* pc; };
    struct ThreadLayout { void* entry; AnchorLayout anchor; void* vframe; } thread{};
    int entry_frame_size = 8;
    ASGCT_CallFrame frames[MAX_DEPTH + 1]{};
    // Every native leaf in the fixture library unwinds through this row.
    static FrameDesc* leaf_row;

    static void SetUpTestSuite() {
        static CodeCache library("continuation_walk", -1, CODE_BASE, CODE_BASE + 0x1000);
        library.add(CODE_BASE + 0x100, 0x20, "continuation_sampled_leaf");
        library.add(CODE_BASE + 0x300, 0x20, "continuation_carrier");
        library.add(CODE_BASE + 0x400, 0x20, "continuation_thread_entry");
        library.add(CODE_BASE + 0x500, 0x20, "continuation_profiler_hook");
        library.mark(isThreadEntry, MARK_THREAD_ENTRY);
        library.mark(isProfilerHook, MARK_JAVA_PROFILER);
        library.sort();
        static FrameDesc row{0, DW_REG_SP | (2 * sizeof(uintptr_t) << 8),
                             -2 * (int)sizeof(uintptr_t), -(int)sizeof(uintptr_t), 0};
        library.setDwarfTable(nullptr, 0, row);
        leaf_row = &row;
        ASSERT_TRUE(Libraries::instance()->addLibraryForTest(&library));
    }

    void SetUp() override {
        old_hotspot = VMTestAccessor::hotspot();
        old_version = VMTestAccessor::version();
        old_key = JVMThread::key();
        old_tid = JVMThreadTestAccessor::tid();
        old_low = _code_heap_low;
        old_high = _code_heap_high;
        old_barrier = _cont_return_barrier;
        old_entry_thread_offset = _cont_entry_thread_offset;
        _cont_entry_thread_offset = -1;
        old_return_pc = _cont_entry_return_pc;
        old_entry_offset = _cont_entry_offset;
        old_frame_size_offset = _frame_size_offset;
        old_entry_nm = _enter_special_nm;
        old_anchor_offset = _thread_anchor_offset;
        old_anchor_sp = _anchor_sp_offset;
        old_anchor_fp = _anchor_fp_offset;
        old_anchor_pc = _anchor_pc_offset;
        old_vframe_offset = _thread_vframe_offset;
        old_anchor_size = TYPE_SIZE_NAME(VMJavaFrameAnchor);
        old_entry_size = TYPE_SIZE_NAME(VMContinuationEntry);
        old_thread_size = TYPE_SIZE_NAME(VMThread);
        old_java_thread_size = TYPE_SIZE_NAME(VMJavaThread);
        ASSERT_EQ(0, pthread_key_create(&owned_key, nullptr));
        ASSERT_EQ(0, pthread_setspecific(owned_key, &thread));
        VMTestAccessor::install(true, 27);
        ProfiledThread::initCurrentThread();
        ASSERT_NE(nullptr, ProfiledThread::current());
        // No Java frames need decoding: only the thread's exported entry field
        // is read. Suppress vtable/anchor introspection on this synthetic thread.
        ProfiledThread::current()->setJavaThread(false);
        thread.entry = nullptr;
        JVMThreadTestAccessor::install(owned_key, (jfieldID)1);
        _cont_entry_offset = offsetof(ThreadLayout, entry);
        _frame_size_offset = 0;
        _enter_special_nm = VMNMethod::cast_raw(&entry_frame_size);
        _thread_anchor_offset = offsetof(ThreadLayout, anchor);
        _anchor_sp_offset = offsetof(AnchorLayout, sp);
        _anchor_fp_offset = offsetof(AnchorLayout, fp);
        _anchor_pc_offset = offsetof(AnchorLayout, pc);
        _thread_vframe_offset = offsetof(ThreadLayout, vframe);
        TYPE_SIZE_NAME(VMJavaFrameAnchor) = sizeof(AnchorLayout);
        TYPE_SIZE_NAME(VMThread) = sizeof(ThreadLayout);
        TYPE_SIZE_NAME(VMJavaThread) = sizeof(ThreadLayout);
        TYPE_SIZE_NAME(VMContinuationEntry) = 0;
        _code_heap_low = CODE_BASE + 0x200;
        _code_heap_high = CODE_BASE + 0x220;
        _cont_return_barrier = nullptr;
        _cont_entry_return_pc = CODE_BASE + 0x210; // deliberately does not match
    }

    void TearDown() override {
        ContEntryTable::resetForTesting();
        _code_heap_low = old_low;
        _code_heap_high = old_high;
        _cont_return_barrier = old_barrier;
        _cont_entry_thread_offset = old_entry_thread_offset;
        _cont_entry_return_pc = old_return_pc;
        _cont_entry_offset = old_entry_offset;
        _frame_size_offset = old_frame_size_offset;
        _enter_special_nm = old_entry_nm;
        _thread_anchor_offset = old_anchor_offset;
        _anchor_sp_offset = old_anchor_sp;
        _anchor_fp_offset = old_anchor_fp;
        _anchor_pc_offset = old_anchor_pc;
        _thread_vframe_offset = old_vframe_offset;
        TYPE_SIZE_NAME(VMJavaFrameAnchor) = old_anchor_size;
        TYPE_SIZE_NAME(VMContinuationEntry) = old_entry_size;
        TYPE_SIZE_NAME(VMThread) = old_thread_size;
        TYPE_SIZE_NAME(VMJavaThread) = old_java_thread_size;
        JVMThreadTestAccessor::install(old_key, old_tid);
        if (owned_key != INVALID_KEY) pthread_key_delete(owned_key);
        VMTestAccessor::install(old_hotspot, old_version);
        ProfiledThread::release();
    }

    int walk(bool carrier_frames, bool* truncated, bool frozen = false,
             bool valid_carrier = true, int max_depth = MAX_DEPTH, bool with_anchor = false) {
        // walkVM bounds SP relative to its own stack frame, so a heap-allocated
        // fixture member cannot represent the sampled thread's stack reliably.
        alignas(16) uintptr_t stack[32]{};
        thread.entry = &stack[6];
        thread.anchor = {(uintptr_t)&stack[2], 0, LEAF_PC};
        if (with_anchor) ProfiledThread::current()->setJavaThread(true);
        // First native frame recovers a boundary PC plus the bottom VT FP.
        // A frozen crossing must not depend on the saved FP being a pointer.
        stack[0] = frozen ? 1 : (uintptr_t)&stack[8];
        stack[1] = (uintptr_t)BOUNDARY_PC;
        int entry_fp = frozen ? 12 : 8;
        entry_frame_size = frozen ? 12 : 8;
        stack[entry_fp] = valid_carrier ? (uintptr_t)&stack[24] : 0;
        stack[entry_fp + FRAME_PC_SLOT] = (uintptr_t)CARRIER_PC;
        int carrier_sp = entry_fp + FRAME_PC_SLOT + 1;
        stack[carrier_sp] = (uintptr_t)&stack[26];
        stack[carrier_sp + 1] = (uintptr_t)THREAD_ENTRY_PC;
        ucontext_t context{};
#ifdef __APPLE__
        _STRUCT_MCONTEXT64 machine_context{};
        context.uc_mcontext = &machine_context;
#endif
        StackFrame frame(&context);
        frame.pc() = (uintptr_t)(with_anchor ? BOUNDARY_PC : LEAF_PC);
        frame.sp() = (uintptr_t)stack;
        frame.fp() = (uintptr_t)&stack[8];
        StackWalkFeatures features{};
        features.carrier_frames = carrier_frames;
        return HotspotSupportTestAccessor::walk(&context, frames, features, max_depth, truncated);
    }

    enum class EntryPhase {
        BeforeSave, AfterSave, BeforeAllocation, Complete, BeforeSpRestore, AfterDeallocation, AfterRestore, AfterAllocation
    };
    enum class EntryCase {
        Native, CompiledNonPointerFp, CompiledNullMethod, CompiledUnreadableConstMethod, CompiledNoStackArgSlots, NativeNonPointerFp, BlobNonPointerFp, SavedFpDiffersFromSampled, NullTruncated,
        InvalidPc, MisalignedSp, OutOfBoundsSp, InvalidFrameSize, ReturnPc, UnsupportedPrologue, ExportedParentEntry, PointerAuthentication,
        ExceptionMove, ExceptionBranch, AuthenticatedExceptionMove, AuthenticatedExceptionBranch,
        ExceptionMoveWithoutBranch, ExceptionBranchWithoutMove, InterpretedEntry, UnsupportedInterpretedEntry,
        LeafSpillBeforeSave, LeafSpillMove, LeafSpillCall, LeafSpillRestore, LeafSpillAfterRestore,
        LeafSpillOneMove, LeafSpillMovn, LeafSpillLogicalImmediate, LeafSpillFourMoves, LeafSpillNativePrefix,
        LeafSpillNativePrefixExportedNull, LeafSpillNativePrefixExportedParent, LeafSpillNativePrefixExportedTrackedChild,
        LeafSpillNativePrefixExportedInvalidSize, LeafSpillNativePrefixTableBuilding, LeafSpillNativePrefixUnknownSequence,
        LeafSpillUnknownSequence,
        BarrierInterior, BarrierInteriorRoot, BarrierInteriorNativePrefix, ThawStubInteriorNativePrefix,
        X64ExceptionNativePrefixExportedNull, X64ExceptionNativePrefixExportedParent,
        X64ExceptionSample, X64ExceptionSampleExportedNull, X64ExceptionSampleExportedParent,
        X64ExceptionNativePrefix, X64ExceptionMalformed, X64ExceptionReturnPcAfterPop,
        X64ExceptionInvalidCarrierPc, X64ExceptionFarCall, X64ExceptionFarCallNativePrefix,
        X64ExceptionBadBranch, X64ExceptionTruncatedCode, X64ExceptionInteriorPc, X64ExceptionInteriorReturnPc,
        X64ExceptionByteTest, X64ExceptionByteTestNativePrefix, ReturnPcUndecodableFrameExported, ReturnPcLazyEntryNMethod,
        ReturnInsideEntryPublishedAtSp, ReturnInsideEntryUnlinked, SampledEntryWithoutCarrierFrames, SignalRestoredEntry,
        SignalRestoredEntryWithoutCarrierFrames, SignalRestoredEntryAtDepthZero, ReturnPcFromThawStub,
        ThawStubFrameSizeFallback, NativeWrapper, NativeWrapperBranch, NativeWrapperReturn, NativeWrapperReturnPc
    };

    // Generated prologue/setup and normal cleanup excerpts, captured from
    // Temurin 25.0.2 macOS aarch64 and 21.0.12.1 Linux x64 (PAC disabled).
    // These follow gen_continuation_enter/setup/cleanup in HotSpot's
    // cpu/{aarch64,x86}/sharedRuntime_*.cpp. The body between them is omitted.
    // Metadata and registers are synthetic; the production walker decodes them.
    void assertCarrierFromEntry(EntryPhase phase, EntryCase test_case = EntryCase::Native, int exception_offset = 164) {
        bool native_wrapper = test_case == EntryCase::NativeWrapper || test_case == EntryCase::NativeWrapperBranch ||
                test_case == EntryCase::NativeWrapperReturn || test_case == EntryCase::NativeWrapperReturnPc;
        bool x64_exception_prefix = test_case == EntryCase::X64ExceptionNativePrefixExportedNull ||
                test_case == EntryCase::X64ExceptionNativePrefixExportedParent ||
                test_case == EntryCase::X64ExceptionNativePrefix || test_case == EntryCase::X64ExceptionReturnPcAfterPop ||
                test_case == EntryCase::X64ExceptionFarCallNativePrefix || test_case == EntryCase::X64ExceptionInteriorReturnPc ||
                test_case == EntryCase::X64ExceptionByteTestNativePrefix;
        bool x64_byte_test = test_case == EntryCase::X64ExceptionByteTest || test_case == EntryCase::X64ExceptionByteTestNativePrefix;
        bool x64_far_call = test_case == EntryCase::X64ExceptionFarCall || test_case == EntryCase::X64ExceptionFarCallNativePrefix;
        int x64_phase = x64_far_call && exception_offset >= 178 ? exception_offset - 14 :
                x64_far_call && exception_offset >= 166 ? 159 :
                x64_byte_test && exception_offset >= 133 ? exception_offset + 2 : exception_offset;
        bool x64_exception = x64_exception_prefix || test_case == EntryCase::X64ExceptionSample ||
                test_case == EntryCase::X64ExceptionSampleExportedNull || test_case == EntryCase::X64ExceptionSampleExportedParent ||
                test_case == EntryCase::X64ExceptionMalformed || test_case == EntryCase::X64ExceptionInvalidCarrierPc || x64_far_call || x64_byte_test ||
                test_case == EntryCase::X64ExceptionBadBranch || test_case == EntryCase::X64ExceptionTruncatedCode || test_case == EntryCase::X64ExceptionInteriorPc;
        bool tracked_child = test_case == EntryCase::LeafSpillNativePrefixExportedTrackedChild;
        bool unlinked_return = test_case == EntryCase::ReturnInsideEntryUnlinked;
        bool undecodable_return = test_case == EntryCase::ReturnPcUndecodableFrameExported || unlinked_return ||
                test_case == EntryCase::ReturnInsideEntryPublishedAtSp;
        bool lazy_entry_nm = test_case == EntryCase::ReturnPcLazyEntryNMethod;
        bool thaw_stub = test_case == EntryCase::ReturnPcFromThawStub;
        bool thaw_stub_fallback = test_case == EntryCase::ThawStubFrameSizeFallback;
        bool unrecorded_leaf = test_case == EntryCase::SignalRestoredEntryAtDepthZero;
        bool signal_restored = test_case == EntryCase::SignalRestoredEntry ||
                test_case == EntryCase::SignalRestoredEntryWithoutCarrierFrames || unrecorded_leaf;
        bool invalid_exported_size = test_case == EntryCase::LeafSpillNativePrefixExportedInvalidSize;
        bool table_building = test_case == EntryCase::LeafSpillNativePrefixTableBuilding;
        bool native_unknown_spill = test_case == EntryCase::LeafSpillNativePrefixUnknownSequence;
        bool leaf_native_prefix = test_case == EntryCase::LeafSpillNativePrefix || table_building || native_unknown_spill ||
                test_case == EntryCase::LeafSpillNativePrefixExportedNull || test_case == EntryCase::LeafSpillNativePrefixExportedParent || tracked_child || invalid_exported_size;
        alignas(16) uintptr_t stack_storage[56]{};
        uintptr_t* stack = stack_storage + 8; // room for a native frame and the temporary VM-leaf spill
        struct ConstMethod { void* constants = nullptr; unsigned short idnum = 0; unsigned short slots = 0; } const_method;
        // HotSpot's Method starts with Metadata's vtable, so _constMethod is not at offset 0.
        struct Method { void* vtable; ConstMethod* const_method; } method{nullptr, &const_method};
        std::unique_ptr<GuardedPage> unreadable;
        if (test_case == EntryCase::CompiledUnreadableConstMethod) {
            // A plausible ConstMethod* into unmapped memory, as a stale Method* can hold.
            unreadable.reset(new GuardedPage());
            ASSERT_TRUE(unreadable->ok());
            method.const_method = reinterpret_cast<ConstMethod*>(unreadable->guardStart());
        }
        struct NMethod {
            const char* name = "native nmethod";
            int frame_size = 10;
            int size = sizeof(NMethod);
            short frame_complete;
            const void* code_begin;
            const void* entry;
            Method* method;
            signed char level = 4;
            int scopes[2] = {offsetof(NMethod, code), offsetof(NMethod, code)};
            uint32_t code[56]{};
        };
        struct Blob { uintptr_t used = 1; NMethod nm; };
        static_assert(offsetof(Blob, nm) == sizeof(uintptr_t), "CodeHeap header precedes the blob");
        static_assert(sizeof(Blob) <= 512, "Each blob occupies one CodeHeap segment");
        // The thaw stub case returns inside cont_thaw after its return PC was popped.
        bool thaw_interior = test_case == EntryCase::ThawStubInteriorNativePrefix;
        bool barrier_interior = test_case == EntryCase::BarrierInterior || test_case == EntryCase::BarrierInteriorRoot ||
                test_case == EntryCase::BarrierInteriorNativePrefix || thaw_interior;
        alignas(16) unsigned char local_heap_memory[1024]{};
        // Runtime-stub registrations are never removed. Keep each registered
        // range alive and distinct so later cases cannot overlap a stale entry.
        alignas(16) static unsigned char barrier_heap_memory[4][1024]{};
        unsigned char* heap_memory = barrier_interior
                ? barrier_heap_memory[(int)test_case - (int)EntryCase::BarrierInterior] : local_heap_memory;
        Blob& blob = *new (heap_memory) Blob;
        Blob& carrier = *new (heap_memory + 512) Blob;
#ifdef __aarch64__
        const uint32_t instructions[] = {
            0xa9bf7bfd,  // stp x29, x30, [sp, #-16]!
            0x910003fd,  // mov x29, sp
            0xd10103ff,  // sub sp, sp, #64
            0xf942d388,  // ldr x8, [x28, #1440]
            0xf90007e8,  // str x8, [sp, #8]
            0x910003e8,  // mov x8, sp
            0xf902d388,  // str x8, [x28, #1440]
            0xf9000be1,  // str x1, [sp, #16]: frame complete
            // Normal cleanup, following the omitted wrapper body.
            0xf94017e8, 0xf902d788, // restore parent fastpath
            0xf9401be8, 0xf902df88, // restore parent held-monitor count
            0xf94007e9, 0xf902d389, // restore parent ContinuationEntry
            0x910103fd,  // add x29, sp, #64
            0x910003bf,  // mov sp, x29
            0xa8c17bfd,  // ldp x29, x30, [sp], #16
            0xd65f03c0,  // ret
        };
        const int offsets[] = {0, 4, 8, 28, 60, 64, 68, 12};
#else
        const unsigned char instructions[] = {
            0x55,                    // push rbp
            0x48, 0x8b, 0xec,        // mov rbp, rsp
            0x48, 0x83, 0xec, 0x40,  // sub rsp, 64
            0x49, 0x8b, 0x87, 0x38, 0x05, 0x00, 0x00, // load parent ContinuationEntry
            0x48, 0x89, 0x44, 0x24, 0x08,             // save parent
            0x49, 0x89, 0xa7, 0x38, 0x05, 0x00, 0x00, // publish entry
            0x48, 0x89, 0x74, 0x24, 0x10,             // frame complete
            // Normal cleanup, following the omitted wrapper body.
            0x48, 0x8b, 0x5c, 0x24, 0x28,
            0x49, 0x89, 0x9f, 0x40, 0x05, 0x00, 0x00, // restore parent fastpath
            0x48, 0x8b, 0x5c, 0x24, 0x30,
            0x49, 0x89, 0x9f, 0x50, 0x05, 0x00, 0x00, // restore parent monitor count
            0x48, 0x8b, 0x5c, 0x24, 0x08,
            0x49, 0x89, 0x9f, 0x38, 0x05, 0x00, 0x00, // restore parent entry
            0x48, 0x83, 0xc4, 0x40,  // add rsp, 64
            0x5d,                    // pop rbp
            0xc3,                    // ret
        };
        const int offsets[] = {0, 1, 4, 27, 68, 72, 73, 8};
#endif
        memcpy(blob.nm.code, instructions, sizeof(instructions));
#ifdef __x86_64__
        if (x64_exception) {
            // OpenJDK 21u gen_continuation_enter + call_VM_leaf_base. Copy
            // the same cleanup as the normal path (including parent removal),
            // then retain the actual alignment diamond instead of omitting it.
            memset((char*)blob.nm.code + 74, 0x90, 6); // omitted code/alignment between excerpts
            memcpy((char*)blob.nm.code + 80, instructions + 32, 41);
            const unsigned char exception[] = {
                0x49, 0x8b, 0xff,                         // 121: mov rdi, r15
                0x48, 0x8b, 0x34, 0x24,                   // 124: mov rsi, [rsp]
                0x50,                                     // 128: push rax (exception oop)
                0xf7, 0xc4, 0x0f, 0, 0, 0,               // 129: test esp, 15
                0x0f, 0x84, 0x12, 0, 0, 0,               // 135: je 159
                0x48, 0x83, 0xec, 0x08,                   // 141: sub rsp, 8
                0xe8, 0, 0, 0, 0,                         // 145: padded resolver call
                0x48, 0x83, 0xc4, 0x08,                   // 150: add rsp, 8
                0xe9, 0x05, 0, 0, 0,                     // 154: jmp 164
                0xe8, 0, 0, 0, 0,                         // 159: aligned resolver call
                0x48, 0x8b, 0xd8,                         // 164: mov rbx, rax
                0x58,                                     // 167: pop rax
                0x5a,                                     // 168: pop rdx (return PC)
                0xff, 0xe3                                // 169: jmp rbx
            };
            memcpy((char*)blob.nm.code + 121, exception, sizeof(exception));
            if (x64_far_call) {
                // MacroAssembler::call(AddressLiteral) defaults to RAX when
                // the resolver needs a full 64-bit address; both calls grow by 7.
                const unsigned char far_calls[] = {
                    0x0f, 0x84, 0x19, 0, 0, 0,             // 135: je 166
                    0x48, 0x83, 0xec, 8,                   // 141: sub rsp, 8
                    0x48, 0xb8, 1, 2, 3, 4, 5, 6, 7, 8,  // 145: movabs rax, resolver
                    0xff, 0xd0,                           // 155: call rax
                    0x48, 0x83, 0xc4, 8,                   // 157: add rsp, 8
                    0xe9, 0x0c, 0, 0, 0,                   // 161: jmp 178
                    0x48, 0xb8, 1, 2, 3, 4, 5, 6, 7, 8,  // 166: movabs rax, resolver
                    0xff, 0xd0,                           // 176: call rax
                    0x48, 0x8b, 0xd8, 0x58, 0x5a, 0xff, 0xe3 // 178: handler/exception/PC/jump
                };
                memcpy((char*)blob.nm.code + 135, far_calls, sizeof(far_calls));
            }
            if (x64_byte_test) {
                // Actual Linux amd64 JDK 21.0.12.1 PrintNativeNMethods bytes:
                // testl(rsp, 15) is optimized to REX + test spl, 15 (four bytes).
                memmove((char*)blob.nm.code + 133, (char*)blob.nm.code + 135, 36);
                const unsigned char test[] = {0x40, 0xf6, 0xc4, 0x0f};
                memcpy((char*)blob.nm.code + 129, test, sizeof(test));
            }
            if (test_case == EntryCase::X64ExceptionMalformed) ((char*)blob.nm.code)[169] = 0x90;
            if (test_case == EntryCase::X64ExceptionBadBranch) ((char*)blob.nm.code)[137] = 0x11;
            if (test_case == EntryCase::X64ExceptionTruncatedCode) blob.nm.size = offsetof(NMethod, code) + 170;
        }
#endif
        if (barrier_interior) {
            auto prefix = barrierInstructions();
            if (!thaw_interior) memcpy(blob.nm.code, prefix.data(), prefix.size());
            blob.nm.name = "StubRoutines";
        }
        blob.nm.frame_complete = offsets[(int)EntryPhase::Complete];
        blob.nm.code_begin = blob.nm.entry = blob.nm.code;
        carrier.nm.name = test_case == EntryCase::BlobNonPointerFp ? "RuntimeBlob" : "nmethod";
        carrier.nm.frame_size = 4;
        carrier.nm.frame_complete = 0;
        carrier.nm.code_begin = carrier.nm.entry = carrier.nm.code;
        // walkVM must not call a member on a null Method*; the frame is recorded as unwalkable.
        carrier.nm.method = test_case == EntryCase::CompiledNullMethod ? nullptr : &method;
        if (barrier_interior) carrier.nm.frame_size = 10;
#ifdef __aarch64__
        carrier.nm.code[0] = 0xd503201f; // nop, not an epilogue
#else
        carrier.nm.code[0] = 0x90909090;
#endif
        int prefix = 0;
#ifdef __aarch64__
        bool exception_exit = test_case == EntryCase::ExceptionMove || test_case == EntryCase::ExceptionBranch ||
                test_case == EntryCase::AuthenticatedExceptionMove || test_case == EntryCase::AuthenticatedExceptionBranch ||
                test_case == EntryCase::ExceptionMoveWithoutBranch || test_case == EntryCase::ExceptionBranchWithoutMove;
        if (test_case == EntryCase::PointerAuthentication || test_case == EntryCase::AuthenticatedExceptionMove ||
                test_case == EntryCase::AuthenticatedExceptionBranch) {
            memmove(blob.nm.code + 1, blob.nm.code, sizeof(instructions));
            blob.nm.code[0] = 0xd503231f; // paciaz before saving FP/LR
            blob.nm.code[18] = 0xd503239f; // autiaz after restoring FP/LR
            blob.nm.code[19] = 0xd65f03c0;
            prefix = 4;
            blob.nm.frame_complete += prefix;
        }
        if (exception_exit) {
            // gen_continuation_enter's exception exit follows leave() with
            // mov x3, lr; br x1 instead of the normal ret instruction.
            int tail = prefix == 0 ? 17 : 19;
            blob.nm.code[tail] = test_case == EntryCase::ExceptionBranchWithoutMove ? 0xd503201f : 0xaa1e03e3;
            blob.nm.code[tail + 1] = test_case == EntryCase::ExceptionMoveWithoutBranch ? 0xd61f0040 : 0xd61f0020;
        }
        bool leaf_spill = test_case >= EntryCase::LeafSpillBeforeSave && test_case <= EntryCase::LeafSpillUnknownSequence;
        if (leaf_spill) {
            // call_VM_leaf_base: save scratch/method, load resolver, call, restore.
            const uint32_t leaf[] = {0xa9bf33e8, 0xd2824688, 0xf2aacf08, 0xf2c24688,
                                     0xd63f0100, 0xa8c133e8, 0xd503201f};
            memcpy(blob.nm.code + 7, leaf, sizeof(leaf));
            if (test_case == EntryCase::LeafSpillOneMove || test_case == EntryCase::LeafSpillMovn ||
                    test_case == EntryCase::LeafSpillLogicalImmediate) {
                blob.nm.code[8] = test_case == EntryCase::LeafSpillMovn ? 0x92824688 :
                        test_case == EntryCase::LeafSpillLogicalImmediate ? 0xb2401fe8 : 0xd2824688;
                blob.nm.code[9] = 0xd63f0100;
                blob.nm.code[10] = 0xa8c133e8;
                blob.nm.code[11] = 0xd503201f;
            } else if (test_case == EntryCase::LeafSpillFourMoves) {
                blob.nm.code[11] = 0xf2e24688;
                blob.nm.code[12] = 0xd63f0100;
                blob.nm.code[13] = 0xa8c133e8;
                blob.nm.code[14] = 0xd503201f;
            }
            if (test_case == EntryCase::LeafSpillUnknownSequence || native_unknown_spill) blob.nm.code[11] = 0xd503201f;
        }
#endif
        #ifdef __aarch64__
        if (native_wrapper) {
            // Temurin 21 JNI wrapper: 96-byte frame, leave(), exception check, ret.
            blob.nm.frame_size = 12;
            blob.nm.method = &method;
            blob.nm.code[2] = 0xd10143ff; // sub sp, sp, #80
            blob.nm.code[14] = 0xd503201f; // JNI leave() uses the established FP.
            blob.nm.code[17] = 0xf9400788; // ldr x8, [x28, #8]
            blob.nm.code[18] = 0xb5000048; // cbnz x8, forward_exception
            blob.nm.code[19] = 0xd65f03c0;
        }
#endif
        if (test_case == EntryCase::UnsupportedPrologue) blob.nm.code[0] = 0;
        if (test_case == EntryCase::InterpretedEntry || test_case == EntryCase::UnsupportedInterpretedEntry) {
            // The interpreted entry precedes the verified compiled entry. Its
            // frame is established before the compiled frame-complete offset.
            memcpy(blob.nm.code + 24, instructions, 12);
            blob.nm.entry = blob.nm.code + 24;
            blob.nm.frame_complete += 24 * sizeof(uint32_t);
            if (test_case == EntryCase::UnsupportedInterpretedEntry) blob.nm.code[0] = 0;
        }
        struct Heap { const void* low; const void* high; unsigned char* map; };
        unsigned char map[] = {0, 0};
        Heap heap{heap_memory, heap_memory + sizeof(local_heap_memory), map};
        ScopedValue<int> memory(_code_heap_memory_offset, 0);
        ScopedValue<int> segmap(_code_heap_segmap_offset, offsetof(Heap, map));
        ScopedValue<int> low(_vs_low_offset, offsetof(Heap, low));
        ScopedValue<int> high(_vs_high_offset, offsetof(Heap, high));
        ScopedValue<int> shift(_code_heap_segment_shift, 9);
        ScopedValue<int> used(_heap_block_used_offset, 0);
        ScopedValue<int> name(_nmethod_name_offset, offsetof(NMethod, name));
        ScopedValue<int> frame_size(_frame_size_offset, offsetof(NMethod, frame_size));
        ScopedValue<int> size(_blob_size_offset, offsetof(NMethod, size));
        ScopedValue<int> frame_complete(_frame_complete_offset, offsetof(NMethod, frame_complete));
        ScopedValue<int> code_offset(_code_offset, -1);
        ScopedValue<int> code_address(_code_address, offsetof(NMethod, code_begin));
        ScopedValue<int> entry_offset(_nmethod_entry_offset, -1);
        ScopedValue<int> entry_address(_nmethod_entry_address, offsetof(NMethod, entry));
        ScopedValue<int> method_offset(_nmethod_method_offset, offsetof(NMethod, method));
        ScopedValue<int> level(_nmethod_level_offset, offsetof(NMethod, level));
        ScopedValue<int> scopes(_scopes_pcs_offset, offsetof(NMethod, scopes));
        ScopedValue<int> immutable(_nmethod_immutable_offset, -1);
        ScopedValue<int> constmethod(_method_constmethod_offset, offsetof(Method, const_method));
        ScopedValue<int> constants(_constmethod_constants_offset, offsetof(ConstMethod, constants));
        ScopedValue<int> idnum(_constmethod_idnum_offset, offsetof(ConstMethod, idnum));
        // No exported slots field. A zero ConstMethod size makes cast_or_null assert if the
        // walker probes anyway; release builds compile that assert out, so only debug catches it.
        bool no_slots = test_case == EntryCase::CompiledNoStackArgSlots;
        ScopedValue<int> slots(_constmethod_stack_arg_slots_offset, no_slots ? -1 : static_cast<int>(offsetof(ConstMethod, slots)));
        bool exported_parent = test_case == EntryCase::ExportedParentEntry || test_case == EntryCase::LeafSpillNativePrefixExportedParent ||
                test_case == EntryCase::X64ExceptionNativePrefixExportedParent || test_case == EntryCase::X64ExceptionSampleExportedParent;
        bool exported_entry = exported_parent || test_case == EntryCase::LeafSpillNativePrefixExportedNull || tracked_child || invalid_exported_size ||
                test_case == EntryCase::X64ExceptionNativePrefixExportedNull || test_case == EntryCase::X64ExceptionSampleExportedNull ||
                undecodable_return;
        ScopedValue<int> cont_entry_offset(_cont_entry_offset, exported_entry ? offsetof(ThreadLayout, entry) : -1);
        ScopedValue<int> parent_offset(_cont_entry_parent_offset, 0);
        ScopedValue<uint64_t> entry_size(TYPE_SIZE_NAME(VMContinuationEntry), exported_entry ? (invalid_exported_size ? 80 : 64) : 0);
        if (exported_entry) thread.entry = exported_parent ? &stack[16] : nullptr;
        // A 64-byte entry at SP has entryFP() &stack[8]; an unlinked child leaves its parent published.
        if (undecodable_return) thread.entry = unlinked_return ? &stack[16] : stack;
        ScopedValue<uint64_t> type_size(TYPE_SIZE_NAME(VMNMethod), sizeof(NMethod));
        ScopedValue<uint64_t> method_size(TYPE_SIZE_NAME(VMMethod), sizeof(Method));
        ScopedValue<uint64_t> constmethod_size(TYPE_SIZE_NAME(VMConstMethod), no_slots ? 0 : sizeof(ConstMethod));
        ScopedValue<char*> heap0(_code_heap[0], reinterpret_cast<char*>(&heap));
        ScopedValue<char*> heap1(_code_heap[1], nullptr);
        ScopedValue<char*> heap2(_code_heap[2], nullptr);
        ScopedValue<const void*> heap_low(_code_heap_low, heap.low);
        ScopedValue<const void*> heap_high(_code_heap_high, heap.high);
        ScopedValue<VMNMethod*> entry_nm(_enter_special_nm, lazy_entry_nm || native_wrapper ? nullptr :
                reinterpret_cast<VMNMethod*>(barrier_interior ? &carrier.nm : &blob.nm));
        ScopedValue<const void*> return_barrier(_cont_return_barrier, thaw_interior ? nullptr
                : barrier_interior ? blob.nm.code : _cont_return_barrier);
        ScopedValue<const void*> thaw(_cont_thaw, thaw_interior ? blob.nm.code : nullptr);
        ScopedValue<int> inferred_entry_offset(_cont_entry_thread_offset, barrier_interior ? 0 : _cont_entry_thread_offset);
        if (barrier_interior) {
            thread.entry = stack;
            JitCodeCache::DynamicCodeGenerated(nullptr, thaw_interior ? "cont_thaw" : "cont return barrier",
                                               blob.nm.code, sizeof(blob.nm.code));
        }
        const void* sampled_pc = (const char*)blob.nm.code + offsets[(int)phase] + prefix;
#ifdef __x86_64__
        if (x64_exception) sampled_pc = (const char*)blob.nm.code + exception_offset;
#endif
#ifdef __aarch64__
        if (test_case == EntryCase::NativeWrapperBranch) sampled_pc = blob.nm.code + 18;
        if (test_case == EntryCase::NativeWrapperReturn) sampled_pc = blob.nm.code + 19;
        if (exception_exit && prefix != 0) sampled_pc = (const char*)sampled_pc + sizeof(uint32_t); // after autiaz
        if (test_case == EntryCase::ExceptionBranch || test_case == EntryCase::AuthenticatedExceptionBranch ||
                test_case == EntryCase::ExceptionBranchWithoutMove) sampled_pc = (const char*)sampled_pc + sizeof(uint32_t);
        if (leaf_spill) {
            int instruction = test_case == EntryCase::LeafSpillBeforeSave ? 0 :
                    test_case == EntryCase::LeafSpillMove || test_case == EntryCase::LeafSpillUnknownSequence ? 1 :
                    test_case == EntryCase::LeafSpillCall ? 4 :
                    test_case == EntryCase::LeafSpillRestore || leaf_native_prefix ? 5 : 6;
            if (test_case >= EntryCase::LeafSpillOneMove && test_case <= EntryCase::LeafSpillFourMoves) instruction = 1;
            sampled_pc = blob.nm.code + 7 + instruction;
        }
#endif
        ScopedValue<const void*> return_pc(_cont_entry_return_pc,
                test_case == EntryCase::ReturnPc || test_case == EntryCase::ReturnPcUndecodableFrameExported || lazy_entry_nm ||
                thaw_stub || thaw_stub_fallback ? sampled_pc : tracked_child ? blob.nm.code + 31 : _cont_entry_return_pc);
        VMTestAccessor::install(true, exported_entry ? 27 : 21);

        bool unwalkable_carrier = test_case == EntryCase::CompiledNullMethod || test_case == EntryCase::CompiledUnreadableConstMethod ||
                test_case == EntryCase::CompiledNoStackArgSlots;
        bool nonpointer_fp = test_case == EntryCase::CompiledNonPointerFp || unwalkable_carrier ||
                test_case == EntryCase::NativeNonPointerFp || test_case == EntryCase::BlobNonPointerFp;
        uintptr_t saved_fp = nonpointer_fp ? 1 : (uintptr_t)&stack[24];
        uintptr_t carrier_pc = test_case == EntryCase::CompiledNonPointerFp || unwalkable_carrier ||
                test_case == EntryCase::BlobNonPointerFp
                ? (uintptr_t)carrier.nm.code : (uintptr_t)CARRIER_PC;
        if (test_case == EntryCase::InvalidPc) carrier_pc = 1;
        stack[8] = saved_fp;
        stack[9] = carrier_pc;
        stack[10] = (uintptr_t)&stack[26];
        stack[11] = (uintptr_t)THREAD_ENTRY_PC;
        stack[12] = (uintptr_t)&stack[26];
        stack[13] = (uintptr_t)THREAD_ENTRY_PC;
        if (test_case == EntryCase::X64ExceptionNativePrefixExportedParent || test_case == EntryCase::X64ExceptionSampleExportedParent) {
            // The published parent is independently walkable. Following it
            // would fabricate ancestry for the already unlinked child.
            stack[24] = (uintptr_t)&stack[40];
            stack[25] = (uintptr_t)LEAF_PC; // a different ancestry; cannot satisfy carrier assertion
            stack[26] = (uintptr_t)&stack[42];
            stack[27] = (uintptr_t)THREAD_ENTRY_PC;
        }
        int sp_slot = phase == EntryPhase::Complete || phase == EntryPhase::BeforeSpRestore ||
                phase == EntryPhase::AfterAllocation ? 0 : 8;
#ifdef __aarch64__
        if (leaf_spill && test_case != EntryCase::LeafSpillBeforeSave && test_case != EntryCase::LeafSpillAfterRestore) sp_slot = -2;
#endif
        if (native_wrapper && (phase == EntryPhase::Complete || phase == EntryPhase::BeforeSpRestore ||
                test_case == EntryCase::NativeWrapperReturnPc)) sp_slot = -2;
        uintptr_t sampled_fp = (uintptr_t)&stack[8];
        if (phase == EntryPhase::AfterSave) sampled_fp = saved_fp;
        // Two or more words: the carrier FP comes from the saved slot, not the sampled register.
        if (test_case == EntryCase::SavedFpDiffersFromSampled) sampled_fp = 1;
        if ((phase == EntryPhase::BeforeSave || phase == EntryPhase::AfterRestore) && test_case != EntryCase::NativeWrapperReturnPc) {
            sampled_fp = saved_fp;
            stack[8] = 0; // Below sampled SP; may be overwritten by signal delivery.
#ifdef __aarch64__
            sp_slot = 10;
            stack[9] = 0;
#else
            sp_slot = 9; // Return address remains on stack until ret.
#endif
        }
#ifdef __x86_64__
        if (x64_exception) {
            // Literal stack states, independently derived from the instructions:
            // saved RBP/PC at slots 8/9; carrier SP at slot 10 throughout.
            sp_slot = x64_phase <= 116 ? 0 : x64_phase == 120 ? 8 :
                    x64_phase <= 128 ? 9 : x64_phase == 168 ? 9 : x64_phase >= 169 ? 10 : 8;
            sampled_fp = x64_phase >= 121 ? saved_fp : (uintptr_t)&stack[8];
            if (x64_phase >= 121) stack[8] = 0; // retired slot below live SP
            if (x64_phase >= 129 && x64_phase <= 167) stack[8] = 1; // exception, not FP
            if (x64_phase >= 169) stack[9] = 0; // return PC has left the stack
        }
#endif
        if (test_case == EntryCase::ReturnPc || lazy_entry_nm) sampled_fp = 1;
        if (test_case == EntryCase::InvalidFrameSize) blob.nm.frame_size = 2;
        if (undecodable_return) blob.nm.frame_size = 258; // phase decoders reject sizes above 256 words
        ucontext_t context{};
#ifdef __APPLE__
        _STRUCT_MCONTEXT64 machine_context{};
        context.uc_mcontext = &machine_context;
#endif
#ifdef __aarch64__
#ifdef __APPLE__
        machine_context.__ss.__lr = carrier_pc;
#else
        context.uc_mcontext.regs[30] = carrier_pc;
#endif
#endif
        StackFrame frame(&context);
        frame.pc() = (uintptr_t)sampled_pc;
        frame.sp() = (uintptr_t)&stack[sp_slot];
        if (test_case == EntryCase::MisalignedSp) frame.sp() += 8;
        if (test_case == EntryCase::OutOfBoundsSp) frame.sp() = (UINTPTR_MAX / 2) & ~(uintptr_t)15;
        frame.fp() = sampled_fp;
#ifdef __x86_64__
        if (x64_exception) {
            uintptr_t rdx = test_case == EntryCase::X64ExceptionInvalidCarrierPc ? 1 : (uintptr_t)CARRIER_PC;
            if (x64_exception_prefix && test_case != EntryCase::X64ExceptionReturnPcAfterPop) rdx = (uintptr_t)THREAD_ENTRY_PC;
#ifdef __APPLE__
            machine_context.__ss.__rdx = rdx;
#else
            context.uc_mcontext.gregs[REG_RDX] = rdx;
#endif
        }
        if (x64_exception_prefix) {
            // The real native unwind row reconstructs the older RBP and SP.
            // Its interrupted RDX deliberately names the wrong frame.
            stack[sp_slot - 2] = saved_fp;
            stack[sp_slot - 1] = (uintptr_t)sampled_pc;
            frame.pc() = (uintptr_t)LEAF_PC;
            frame.sp() = (uintptr_t)&stack[sp_slot - 2];
            // SP-based DWARF restores saved_fp even when the interrupted
            // native callee uses RBP as a non-pointer. Borrowing frame.fp()
            // instead of the reconstructed local FP must fail carrier admission.
            frame.fp() = 1;
        } else
#endif
        if (leaf_native_prefix || x64_exception_prefix || test_case == EntryCase::BarrierInteriorNativePrefix ||
                thaw_interior || signal_restored) {
            stack[-4] = sampled_fp;
            stack[-3] = (uintptr_t)sampled_pc;
            frame.pc() = (uintptr_t)LEAF_PC;
            frame.sp() = (uintptr_t)(stack - 4);
            // A malloc sample's hook boundary resets depth and is unwound without recording a frame;
            // the fixture's shared leaf row also makes that frame the signal frame.
            if (unrecorded_leaf) frame.pc() = (uintptr_t)HOOK_PC;
        }
        if (undecodable_return) {
            // The leaf's caller SP is then stack, where the entry under test lives.
            stack[-2] = sampled_fp;
            stack[-1] = (uintptr_t)sampled_pc;
            frame.pc() = (uintptr_t)LEAF_PC;
            frame.sp() = (uintptr_t)(stack - 2);
        }
        if (thaw_stub) {
            // The remount's cont_thaw call: the sampled stub entry returns to the entry return PC.
            carrier.nm.name = "StubRoutines::cont_thaw";
            frame.pc() = (uintptr_t)carrier.nm.code;
#ifdef __aarch64__
#ifdef __APPLE__
            machine_context.__ss.__lr = (uintptr_t)sampled_pc;
#else
            context.uc_mcontext.regs[30] = (uintptr_t)sampled_pc;
#endif
#else
            stack[-1] = (uintptr_t)sampled_pc;
            frame.sp() = (uintptr_t)(stack - 1);
#endif
        }
        if (thaw_stub_fallback) {
            // The leaf returns inside a stub with no known prologue, so the walker
            // unwinds the stub by its frame size to the entry return PC.
            carrier.nm.name = "StubRoutines::cont_thaw";
            carrier.nm.frame_size = 2;
            stack[-4] = sampled_fp;
            stack[-3] = (uintptr_t)(carrier.nm.code + 2);
            stack[-2] = sampled_fp;
            stack[-1] = (uintptr_t)sampled_pc;
            frame.pc() = (uintptr_t)LEAF_PC;
            frame.sp() = (uintptr_t)(stack - 4);
        }
        if (tracked_child) {
            // Cross a child first, recover its parent's unlinked resolver frame,
            // then reach the grandparent boundary. Replaying the parent fails.
            // Each entry lies at the SP its enterSpecial frame has at the call return.
            thread.entry = stack;
            stack[0] = (uintptr_t)&stack[14];
            stack[8] = (uintptr_t)&stack[40];
            stack[9] = (uintptr_t)LEAF_PC;
            stack[10] = (uintptr_t)&stack[40];
            stack[11] = (uintptr_t)sampled_pc;
            stack[14] = (uintptr_t)&stack[24];
            stack[22] = (uintptr_t)&stack[40];
            stack[23] = (uintptr_t)_cont_entry_return_pc;
            stack[32] = (uintptr_t)&stack[40];
            stack[33] = (uintptr_t)CARRIER_PC;
            stack[34] = (uintptr_t)&stack[40];
            stack[35] = (uintptr_t)THREAD_ENTRY_PC;
            frame.pc() = (uintptr_t)_cont_entry_return_pc;
            frame.sp() = (uintptr_t)stack;
            frame.fp() = (uintptr_t)&stack[8];
        }
        if (test_case == EntryCase::NativeWrapperReturnPc) {
            // A recovered return PC is not an interrupted epilogue. Its full
            // frame is still present; the sampled LR belongs to the native leaf.
            stack[-4] = sampled_fp;
            stack[-3] = reinterpret_cast<uintptr_t>(sampled_pc);
            frame.pc() = reinterpret_cast<uintptr_t>(LEAF_PC);
            frame.sp() = reinterpret_cast<uintptr_t>(stack - 4);
#ifdef __aarch64__
#ifdef __APPLE__
            machine_context.__ss.__lr = 1;
#else
            context.uc_mcontext.regs[30] = 1;
#endif
#endif
        }
        StackWalkFeatures features{};
        features.carrier_frames = test_case != EntryCase::BarrierInteriorRoot &&
                test_case != EntryCase::SampledEntryWithoutCarrierFrames &&
                test_case != EntryCase::SignalRestoredEntryWithoutCarrierFrames;
        bool truncated = false;
        bool* truncated_out = test_case == EntryCase::NullTruncated ? nullptr : &truncated;
        // A signal-frame leaf restores its caller's exact PC rather than a return address.
        if (signal_restored) leaf_row->flags = FrameDesc::FLAG_SIGNAL_FRAME;
        auto framesize_fallback_before = Counters::getCounter(WALKVM_STUB_FRAMESIZE_FALLBACK);
        auto thaw_hits_before = Counters::getCounter(WALKVM_CONT_THAW_HIT);
        auto frozen_failed_before = Counters::getCounter(WALKVM_FROZEN_FAILED);
        auto frozen_declined_before = Counters::getCounter(WALKVM_FROZEN_DECLINED);
        int depth = HotspotSupportTestAccessor::walk(&context, frames, features, MAX_DEPTH, truncated_out,
                                                     unrecorded_leaf ? MALLOC_SAMPLE : EXECUTION_SAMPLE, table_building);
        leaf_row->flags = 0;
        if (signal_restored) {
            int leaf_frames = unrecorded_leaf ? 0 : 1;
            ASSERT_EQ(leaf_frames + 1, depth);
            if (!unrecorded_leaf) EXPECT_STREQ("continuation_sampled_leaf", (const char*)frames[0].method_id);
            bool root = test_case == EntryCase::SignalRestoredEntryWithoutCarrierFrames;
            EXPECT_EQ(root ? BCI_NATIVE_FRAME : BCI_ERROR, frames[leaf_frames].bci);
            EXPECT_STREQ(root ? "JVM Continuation" : "break_cont_entry_fp", (const char*)frames[leaf_frames].method_id);
            EXPECT_TRUE(truncated);
            return;
        }
        if (thaw_stub || thaw_stub_fallback) {
            int stub = thaw_stub_fallback ? 1 : 0;
            ASSERT_EQ(stub + 2, depth);
            if (thaw_stub_fallback) EXPECT_STREQ("continuation_sampled_leaf", (const char*)frames[0].method_id);
            EXPECT_EQ(framesize_fallback_before + stub, Counters::getCounter(WALKVM_STUB_FRAMESIZE_FALLBACK));
            EXPECT_EQ(BCI_NATIVE_FRAME, frames[stub].bci);
            EXPECT_STREQ("StubRoutines::cont_thaw", (const char*)frames[stub].method_id);
            EXPECT_EQ(BCI_NATIVE_FRAME, frames[stub + 1].bci);
            EXPECT_STREQ("continuation_carrier", (const char*)frames[stub + 1].method_id);
            EXPECT_TRUE(truncated); // the thaw has not yet copied the frozen callers
            return;
        }
        // A wrapper generated after initialization is published for later walks.
        if (lazy_entry_nm) EXPECT_EQ(reinterpret_cast<VMNMethod*>(&blob.nm), _enter_special_nm);
        if (test_case == EntryCase::SampledEntryWithoutCarrierFrames) {
            ASSERT_EQ(1, depth);
            EXPECT_EQ(BCI_NATIVE_FRAME, frames[0].bci);
            EXPECT_STREQ("JVM Continuation", (const char*)frames[0].method_id);
            EXPECT_TRUE(truncated); // cstack=vm stops at the root, but the callers may still be frozen
            return;
        }
        if (native_wrapper) {
            int prefix_depth = test_case == EntryCase::NativeWrapperReturnPc ? 1 : 0;
            ASSERT_EQ(2 + prefix_depth, depth);
            if (prefix_depth != 0) EXPECT_STREQ("continuation_sampled_leaf", reinterpret_cast<const char*>(frames[0].method_id));
            EXPECT_EQ(FrameType::encode(FRAME_JIT_COMPILED, 0), frames[prefix_depth].bci);
            EXPECT_EQ(JMETHODID_NOT_WALKABLE, frames[prefix_depth].method_id);
            EXPECT_EQ(BCI_NATIVE_FRAME, frames[1 + prefix_depth].bci);
            EXPECT_STREQ("continuation_carrier", reinterpret_cast<const char*>(frames[1 + prefix_depth].method_id));
            EXPECT_FALSE(truncated);
            return;
        }
        if (barrier_interior) {
            EXPECT_EQ(thaw_hits_before + (thaw_interior ? 1 : 0), Counters::getCounter(WALKVM_CONT_THAW_HIT));
            if (thaw_interior) {
                // The stub skips recovery: append never runs, so neither outcome is counted.
                EXPECT_EQ(frozen_failed_before, Counters::getCounter(WALKVM_FROZEN_FAILED));
                EXPECT_EQ(frozen_declined_before, Counters::getCounter(WALKVM_FROZEN_DECLINED));
            }
            if (test_case == EntryCase::BarrierInteriorNativePrefix || thaw_interior) assertCarrier(depth);
            else {
                ASSERT_EQ(1, depth);
                ASSERT_EQ(BCI_NATIVE_FRAME, frames[0].bci);
                EXPECT_STREQ(features.carrier_frames ? "continuation_carrier" : "JVM Continuation", (const char*)frames[0].method_id);
            }
            EXPECT_TRUE(truncated);
            return;
        }
        if (x64_exception) {
            bool rejected = test_case == EntryCase::X64ExceptionMalformed || test_case == EntryCase::X64ExceptionReturnPcAfterPop ||
                    test_case == EntryCase::X64ExceptionInvalidCarrierPc || test_case == EntryCase::X64ExceptionBadBranch ||
                    test_case == EntryCase::X64ExceptionTruncatedCode || test_case == EntryCase::X64ExceptionInteriorPc || test_case == EntryCase::X64ExceptionInteriorReturnPc;
            if (rejected) {
                ASSERT_EQ(x64_exception_prefix ? 2 : 1, depth);
                EXPECT_EQ(BCI_ERROR, frames[depth - 1].bci);
                EXPECT_TRUE(truncated);
            } else {
                if (x64_exception_prefix) assertCarrier(depth);
                else {
                    ASSERT_EQ(1, depth);
                    ASSERT_EQ(BCI_NATIVE_FRAME, frames[0].bci)
                            << (frames[0].bci == BCI_ERROR ? (const char*)frames[0].method_id : "unexpected frame type");
                    EXPECT_STREQ("continuation_carrier", (const char*)frames[0].method_id);
                }
                EXPECT_EQ(!x64_exception_prefix, truncated); // only resolver returns reach it as a caller
            }
            return;
        }
        if (unlinked_return) {
            ASSERT_EQ(2, depth);
            EXPECT_EQ(BCI_ERROR, frames[1].bci);
            EXPECT_STREQ("break_cont_entry_fp", (const char*)frames[1].method_id);
            EXPECT_TRUE(truncated);
            return;
        }
        if (undecodable_return) {
            assertCarrier(depth);
            EXPECT_FALSE(truncated);
            return;
        }
        if (invalid_exported_size || native_unknown_spill) {
            ASSERT_EQ(2, depth);
            ASSERT_EQ(BCI_ERROR, frames[1].bci);
            EXPECT_STREQ("break_cont_entry_fp", (const char*)frames[1].method_id);
            EXPECT_TRUE(truncated);
            return;
        }
        if (leaf_native_prefix) {
            assertCarrier(depth);
            EXPECT_EQ(tracked_child, truncated); // the tracked child is sampled inside enterSpecial
            return;
        }
        ASSERT_EQ(1, depth);
        if (test_case == EntryCase::NativeNonPointerFp || test_case == EntryCase::BlobNonPointerFp ||
                test_case == EntryCase::InvalidPc || test_case == EntryCase::MisalignedSp ||
                test_case == EntryCase::OutOfBoundsSp || test_case == EntryCase::InvalidFrameSize ||
                test_case == EntryCase::UnsupportedPrologue || test_case == EntryCase::ExceptionMoveWithoutBranch ||
                test_case == EntryCase::ExceptionBranchWithoutMove || test_case == EntryCase::UnsupportedInterpretedEntry ||
                test_case == EntryCase::LeafSpillUnknownSequence) {
            ASSERT_EQ(BCI_ERROR, frames[0].bci);
            EXPECT_STREQ(test_case == EntryCase::MisalignedSp || test_case == EntryCase::OutOfBoundsSp ||
                         test_case == EntryCase::InvalidFrameSize || test_case == EntryCase::UnsupportedPrologue ||
                         test_case == EntryCase::UnsupportedInterpretedEntry || test_case == EntryCase::LeafSpillUnknownSequence
                         ? "break_cont_entry_fp" : "break_cont_carrier_sp",
                         (const char*)frames[0].method_id);
            EXPECT_TRUE(truncated);
        } else if (test_case == EntryCase::CompiledUnreadableConstMethod) {
            // Method::id() reads the ConstMethod with a plain load; the fault ends the walk.
            ASSERT_EQ(BCI_ERROR, frames[0].bci);
            EXPECT_STREQ("break_not_walkable", (const char*)frames[0].method_id);
            EXPECT_TRUE(truncated);
        } else if (test_case == EntryCase::CompiledNonPointerFp || unwalkable_carrier) {
            EXPECT_EQ(FrameType::encode(FRAME_JIT_COMPILED, 0), frames[0].bci);
            EXPECT_EQ(JMETHODID_NOT_WALKABLE, frames[0].method_id);
            EXPECT_TRUE(truncated);
        } else {
            ASSERT_EQ(BCI_NATIVE_FRAME, frames[0].bci)
                    << (frames[0].bci == BCI_ERROR ? (const char*)frames[0].method_id : "unexpected frame type");
            EXPECT_STREQ("continuation_carrier", (const char*)frames[0].method_id);
            if (truncated_out != nullptr) EXPECT_TRUE(truncated); // a sampled enterSpecial PC may precede thaw
        }
    }

    void assertCarrier(int depth) {
        ASSERT_EQ(2, depth);
        EXPECT_EQ(BCI_NATIVE_FRAME, frames[0].bci);
        EXPECT_EQ(BCI_NATIVE_FRAME, frames[1].bci);
        EXPECT_STREQ("continuation_sampled_leaf", (const char*)frames[0].method_id);
        EXPECT_STREQ("continuation_carrier", (const char*)frames[1].method_id);
    }

    static std::array<unsigned char, 8> barrierInstructions() {
#ifdef __aarch64__
        return {0x88, 0x03, 0x40, 0xf9, 0x1f, 0x01, 0x00, 0x91}; // ldr x8, [x28]; mov sp, x8
#else
        return {0x49, 0x8b, 0xa7, 0, 0, 0, 0, 0x90}; // mov rsp, [r15 + 0]
#endif
    }

    int discoverBarrierOffset(const unsigned char* code, size_t size, uint64_t thread_size) {
        ScopedValue<const void*> barrier(_cont_return_barrier, code);
        ScopedValue<const void*> low(_code_heap_low, code);
        ScopedValue<const void*> high(_code_heap_high, code == nullptr ? nullptr : code + size);
        ScopedValue<uint64_t> thread_type(TYPE_SIZE_NAME(VMJavaThread), thread_size);
        initContEntryThreadOffset();
        return VMStructs::contEntryThreadOffset();
    }

    // At the first return-barrier instruction there is no preceding Java frame
    // from which walkVM can obtain stack arguments. HotSpot's barrier loads the
    // ContinuationEntry from JavaThread before resetting SP (JDK 21 and 25).
    // Three stack arguments occupy four aligned words below that entry.
    enum class BarrierEntryCase {
        Valid, NullEntry, MisalignedEntry, EntryBelowSp, EntryAboveStack, InvalidFrameSize,
        UnreliableSampledFp, BadCarrierPc, BadCarrierFp, UnrecognizedBarrier
    };

    void assertCarrierFromSampledReturnBarrier(int stack_args, bool exported_entry,
                                              bool carrier_frames = true, bool native_prefix = false,
                                              BarrierEntryCase test_case = BarrierEntryCase::Valid) {
        ASSERT_TRUE(stack_args == 0 || stack_args == 3);
        alignas(16) uintptr_t stack[32]{};
        alignas(16) auto barrier_code = barrierInstructions();
        if (test_case == BarrierEntryCase::UnrecognizedBarrier) barrier_code[0] = 0;
        static_assert(offsetof(ThreadLayout, entry) == 0, "Barrier load names the thread's entry field");
        ScopedValue<const void*> barrier(_cont_return_barrier, barrier_code.data());
        ScopedValue<const void*> low(_code_heap_low, barrier_code.data());
        ScopedValue<const void*> high(_code_heap_high, barrier_code.data() + barrier_code.size());
        ScopedValue<char*> heap0(_code_heap[0], nullptr);
        ScopedValue<char*> heap1(_code_heap[1], nullptr);
        ScopedValue<char*> heap2(_code_heap[2], nullptr);
        ScopedValue<int> entry_offset(_cont_entry_offset, exported_entry ? offsetof(ThreadLayout, entry) : -1);
        ScopedValue<uint64_t> entry_size(TYPE_SIZE_NAME(VMContinuationEntry), exported_entry ? 64 : 0);
        VMTestAccessor::install(true, exported_entry ? 27 : 21);
        initContEntryThreadOffset();
        ASSERT_EQ(test_case == BarrierEntryCase::UnrecognizedBarrier ? -1 : 0, VMStructs::contEntryThreadOffset());
        entry_frame_size = 10; // 64-byte ContinuationEntry and saved FP/PC
        int barrier_sp_slot = native_prefix ? 2 : 0;
        int entry_slot = barrier_sp_slot + (stack_args == 0 ? 0 : 4);
        thread.entry = &stack[entry_slot];
        if (stack_args != 0) {
            stack[barrier_sp_slot] = 7;
            stack[barrier_sp_slot + 1] = 8;
            stack[barrier_sp_slot + 2] = 9;
        }
        // The empty ContinuationEntryPD occupies the first word; flags and
        // argsize are the two 32-bit fields in word four on these HotSpot builds.
        stack[entry_slot + 4] = ((uint64_t)stack_args << 32) | 1;
        stack[entry_slot + 8] = (uintptr_t)&stack[24];
        stack[entry_slot + 9] = (uintptr_t)CARRIER_PC;
        stack[entry_slot + 10] = (uintptr_t)&stack[26];
        stack[entry_slot + 11] = (uintptr_t)THREAD_ENTRY_PC;
        if (test_case == BarrierEntryCase::NullEntry) thread.entry = nullptr;
        if (test_case == BarrierEntryCase::MisalignedEntry) thread.entry = &stack[entry_slot + 1];
        if (test_case == BarrierEntryCase::EntryBelowSp) thread.entry = (void*)((uintptr_t)stack - 16);
        if (test_case == BarrierEntryCase::EntryAboveStack) thread.entry = (void*)(UINTPTR_MAX & ~(uintptr_t)15);
        if (test_case == BarrierEntryCase::InvalidFrameSize) entry_frame_size = 258;
        if (test_case == BarrierEntryCase::BadCarrierPc) stack[entry_slot + 9] = 1;
        if (test_case == BarrierEntryCase::BadCarrierFp) stack[entry_slot + 8] = 1;
        if (native_prefix) {
            stack[0] = (uintptr_t)&stack[entry_slot + 8];
            stack[1] = (uintptr_t)barrier_code.data();
        }

        ucontext_t context{};
#ifdef __APPLE__
        _STRUCT_MCONTEXT64 machine_context{};
        context.uc_mcontext = &machine_context;
#endif
#ifdef __aarch64__
#ifdef __APPLE__
        machine_context.__ss.__lr = (uintptr_t)barrier_code.data();
#else
        context.uc_mcontext.regs[30] = (uintptr_t)barrier_code.data();
#endif
#endif
        StackFrame frame(&context);
        frame.pc() = native_prefix ? (uintptr_t)LEAF_PC : (uintptr_t)barrier_code.data();
        frame.sp() = (uintptr_t)stack;
        frame.fp() = (uintptr_t)&stack[entry_slot + 8];
        if (test_case == BarrierEntryCase::UnreliableSampledFp) frame.fp() = 1;
        StackWalkFeatures features{};
        features.carrier_frames = carrier_frames;
        bool truncated = false;
        int depth = HotspotSupportTestAccessor::walk(&context, frames, features, MAX_DEPTH, &truncated);
        int carrier_index = native_prefix ? 1 : 0;
        ASSERT_EQ(carrier_index + 1, depth);
        if (native_prefix) EXPECT_STREQ("continuation_sampled_leaf", (const char*)frames[0].method_id);
        if (test_case != BarrierEntryCase::Valid && test_case != BarrierEntryCase::UnreliableSampledFp) {
            ASSERT_EQ(BCI_ERROR, frames[carrier_index].bci);
            EXPECT_STREQ(test_case == BarrierEntryCase::BadCarrierPc || test_case == BarrierEntryCase::BadCarrierFp
                    ? "break_cont_carrier_sp" : "break_cont_entry_fp", (const char*)frames[carrier_index].method_id);
            EXPECT_TRUE(truncated);
            return;
        }
        ASSERT_EQ(BCI_NATIVE_FRAME, frames[carrier_index].bci)
                << (frames[carrier_index].bci == BCI_ERROR ? (const char*)frames[carrier_index].method_id : "unexpected frame type");
        EXPECT_STREQ(carrier_frames ? "continuation_carrier" : "JVM Continuation", (const char*)frames[carrier_index].method_id);
        EXPECT_TRUE(truncated);
    }

    enum class JavaBarrierCase {
        Valid, MissingOffset, UnrecognizedBarrier, NullEntry, MisalignedEntry, EntryBelowSp,
        EntryAboveStack, InvalidFrameSize, BadCarrierFp, BadCarrierPc, ConsumedEntry,
        ExportedParent, ExportedNullParent
    };

    // The four-word Java frame returns to the barrier with an unreliable FP.
    // Expected save pairs are literal slots: old OSR padding puts them at 16/17,
    // while zero extension puts them at 12/13; no recovery helper positions them.
    void assertCarrierFromJavaReturnBarrier(bool osr, unsigned short arg_slots, bool old_layout,
                                           JavaBarrierCase test_case = JavaBarrierCase::Valid) {
        SCOPED_TRACE(static_cast<int>(test_case));
        alignas(16) uintptr_t stack[64]{};
        uintptr_t method_token = 0;
        jmethodID expected_method = reinterpret_cast<jmethodID>(&method_token);
        struct MethodIds { uintptr_t length; jmethodID id; } ids{1, expected_method};
        struct Holder { MethodIds* ids; } holder{&ids};
        struct Pool { Holder* holder; } pool{&holder};
        struct ConstMethod { Pool* constants; unsigned short idnum; unsigned short slots; } const_method{&pool, 0, arg_slots};
        struct Method { ConstMethod* const_method; } method{&const_method};
        struct NMethod {
            const char* name = "nmethod";
            int frame_size = 4;
            int size = sizeof(NMethod);
            short frame_complete = 0;
            const void* code_begin;
            const void* entry;
            Method* method;
            signed char level = 4;
            int entry_bci;
            int scopes[2] = {offsetof(NMethod, code), offsetof(NMethod, code)};
            uint32_t code[16]{};
        } wrapper;
        struct Blob { uintptr_t used = 1; NMethod nm; };
        static_assert(offsetof(Blob, nm) == sizeof(uintptr_t), "CodeHeap header precedes the blob");
        static_assert(sizeof(Blob) <= 512, "Java blob occupies one CodeHeap segment");
        alignas(16) unsigned char heap_memory[1024]{};
        Blob& blob = *new (heap_memory) Blob;
        blob.nm.code_begin = blob.nm.entry = blob.nm.code;
        blob.nm.method = &method;
        blob.nm.entry_bci = osr ? 0 : -1;
#ifdef __aarch64__
        for (uint32_t& instruction : blob.nm.code) instruction = 0xd503201f;
#else
        memset(blob.nm.code, 0x90, sizeof(blob.nm.code));
#endif
        const void* java_pc = reinterpret_cast<const char*>(blob.nm.code) + 16;
        auto prefix = barrierInstructions();
        if (test_case == JavaBarrierCase::UnrecognizedBarrier) prefix[0] = 0;
        unsigned char* barrier_pc = heap_memory + 512;
        memcpy(barrier_pc, prefix.data(), prefix.size());
        struct Heap { const void* low; const void* high; unsigned char* map; };
        unsigned char map[] = {0, 0xff}; // The barrier has no nmethod.
        Heap heap{heap_memory, heap_memory + sizeof(heap_memory), map};
        wrapper.frame_size = test_case == JavaBarrierCase::InvalidFrameSize ? 11 : 10;
        ScopedValue<int> memory(_code_heap_memory_offset, 0);
        ScopedValue<int> segmap(_code_heap_segmap_offset, offsetof(Heap, map));
        ScopedValue<int> low(_vs_low_offset, offsetof(Heap, low));
        ScopedValue<int> high(_vs_high_offset, offsetof(Heap, high));
        ScopedValue<int> shift(_code_heap_segment_shift, 9);
        ScopedValue<int> used(_heap_block_used_offset, 0);
        ScopedValue<int> name(_nmethod_name_offset, offsetof(NMethod, name));
        ScopedValue<int> frame_size(_frame_size_offset, offsetof(NMethod, frame_size));
        ScopedValue<int> size(_blob_size_offset, offsetof(NMethod, size));
        ScopedValue<int> complete(_frame_complete_offset, offsetof(NMethod, frame_complete));
        ScopedValue<int> code_offset(_code_offset, -1);
        ScopedValue<int> code_address(_code_address, offsetof(NMethod, code_begin));
        ScopedValue<int> entry_offset(_nmethod_entry_offset, -1);
        ScopedValue<int> entry_address(_nmethod_entry_address, offsetof(NMethod, entry));
        ScopedValue<int> method_offset(_nmethod_method_offset, offsetof(NMethod, method));
        ScopedValue<int> level(_nmethod_level_offset, offsetof(NMethod, level));
        ScopedValue<int> entry_bci(_nmethod_entry_bci_offset, offsetof(NMethod, entry_bci));
        ScopedValue<int> scopes(_scopes_pcs_offset, offsetof(NMethod, scopes));
        ScopedValue<int> immutable(_nmethod_immutable_offset, -1);
        ScopedValue<int> constmethod(_method_constmethod_offset, offsetof(Method, const_method));
        ScopedValue<int> constants(_constmethod_constants_offset, offsetof(ConstMethod, constants));
        ScopedValue<int> idnum(_constmethod_idnum_offset, offsetof(ConstMethod, idnum));
        ScopedValue<int> slots(_constmethod_stack_arg_slots_offset, offsetof(ConstMethod, slots));
        ScopedValue<int> pool_holder(_pool_holder_offset, offsetof(Pool, holder));
        ScopedValue<int> method_ids(_jmethod_ids_offset, offsetof(Holder, ids));
        bool exported = test_case == JavaBarrierCase::ExportedParent || test_case == JavaBarrierCase::ExportedNullParent;
        ScopedValue<int> cont_offset(_cont_entry_offset, exported ? 0 : -1);
        ScopedValue<int> parent_offset(_cont_entry_parent_offset, 0);
        ScopedValue<uint64_t> entry_size(TYPE_SIZE_NAME(VMContinuationEntry), exported ? 64 : 0);
        ScopedValue<uint64_t> type_size(TYPE_SIZE_NAME(VMNMethod), sizeof(NMethod));
        ScopedValue<uint64_t> method_size(TYPE_SIZE_NAME(VMMethod), sizeof(Method));
        ScopedValue<uint64_t> constmethod_size(TYPE_SIZE_NAME(VMConstMethod), sizeof(ConstMethod));
        ScopedValue<char*> heap0(_code_heap[0], reinterpret_cast<char*>(&heap));
        ScopedValue<char*> heap1(_code_heap[1], nullptr);
        ScopedValue<char*> heap2(_code_heap[2], nullptr);
        ScopedValue<const void*> heap_low(_code_heap_low, heap.low);
        ScopedValue<const void*> heap_high(_code_heap_high, heap.high);
        ScopedValue<VMNMethod*> entry_nm(_enter_special_nm, reinterpret_cast<VMNMethod*>(&wrapper));
        ScopedValue<const void*> barrier(_cont_return_barrier, barrier_pc);
        VMTestAccessor::install(true, exported ? 27 : 21);
        initContEntryThreadOffset();
        ASSERT_EQ(test_case == JavaBarrierCase::UnrecognizedBarrier ? -1 : 0, contEntryThreadOffset());
        if (test_case == JavaBarrierCase::MissingOffset) _cont_entry_thread_offset = -1;

        int entry_slot = old_layout ? 8 : 4;
        int saved_slot = old_layout ? 16 : 12;
        thread.entry = &stack[entry_slot];
        stack[2] = 1;
        stack[3] = reinterpret_cast<uintptr_t>(barrier_pc);
        stack[saved_slot] = reinterpret_cast<uintptr_t>(&stack[48]);
        stack[saved_slot + 1] = reinterpret_cast<uintptr_t>(CARRIER_PC);
        stack[saved_slot + 2] = reinterpret_cast<uintptr_t>(&stack[50]);
        stack[saved_slot + 3] = reinterpret_cast<uintptr_t>(THREAD_ENTRY_PC);
        if (test_case == JavaBarrierCase::NullEntry) thread.entry = nullptr;
        if (test_case == JavaBarrierCase::MisalignedEntry) thread.entry = &stack[entry_slot + 1];
        if (test_case == JavaBarrierCase::EntryBelowSp) thread.entry = &stack[2];
        if (test_case == JavaBarrierCase::EntryAboveStack) thread.entry = reinterpret_cast<void*>(UINTPTR_MAX & ~uintptr_t(15));
        if (test_case == JavaBarrierCase::BadCarrierFp) stack[saved_slot] = 1;
        if (test_case == JavaBarrierCase::BadCarrierPc) stack[saved_slot + 1] = 1;
        if (test_case == JavaBarrierCase::MissingOffset) thread.entry = nullptr;
        bool nested = test_case == JavaBarrierCase::ConsumedEntry || exported;
        if (nested) {
            ASSERT_TRUE(old_layout);
            stack[17] = reinterpret_cast<uintptr_t>(java_pc);
            stack[20] = 1;
            stack[21] = reinterpret_cast<uintptr_t>(barrier_pc);
            // Child entry 8 returns to Java SP 18, then barrier SP 22.
            // Only exported parent traversal can reach entry 26 and pair 34/35.
            stack[8] = test_case == JavaBarrierCase::ExportedParent ? reinterpret_cast<uintptr_t>(&stack[26]) : 0;
            stack[34] = reinterpret_cast<uintptr_t>(&stack[48]);
            stack[35] = reinterpret_cast<uintptr_t>(CARRIER_PC);
            stack[36] = reinterpret_cast<uintptr_t>(&stack[50]);
            stack[37] = reinterpret_cast<uintptr_t>(THREAD_ENTRY_PC);
        }
        ucontext_t context{};
#ifdef __APPLE__
        _STRUCT_MCONTEXT64 machine_context{};
        context.uc_mcontext = &machine_context;
#endif
        StackFrame frame(&context);
        frame.pc() = reinterpret_cast<uintptr_t>(java_pc);
        frame.sp() = reinterpret_cast<uintptr_t>(stack);
        frame.fp() = reinterpret_cast<uintptr_t>(&stack[2]);
        StackWalkFeatures features{};
        features.carrier_frames = true;
        auto java_before = Counters::getCounter(WALKVM_JAVA_FRAME_OK);
        auto barrier_before = Counters::getCounter(WALKVM_CONT_BARRIER_HIT);
        auto anchor_before = Counters::getCounter(WALKVM_ANCHOR_FALLBACK);
        bool truncated = false;
        int depth = HotspotSupportTestAccessor::walk(&context, frames, features, MAX_DEPTH, &truncated);
        int java_frames = nested ? 2 : 1;
        EXPECT_EQ(java_before + java_frames, Counters::getCounter(WALKVM_JAVA_FRAME_OK));
        EXPECT_EQ(barrier_before + java_frames, Counters::getCounter(WALKVM_CONT_BARRIER_HIT));
        EXPECT_EQ(anchor_before, Counters::getCounter(WALKVM_ANCHOR_FALLBACK));
        ASSERT_EQ(java_frames + 1, depth);
        for (int i = 0; i < java_frames; i++) {
            EXPECT_EQ(FrameType::encode(FRAME_JIT_COMPILED, 0), frames[i].bci);
            EXPECT_EQ(expected_method, frames[i].method_id);
        }
        EXPECT_TRUE(truncated);
        const char* error = nullptr;
        if (test_case == JavaBarrierCase::BadCarrierFp || test_case == JavaBarrierCase::BadCarrierPc) error = "break_cont_carrier_sp";
        else if (test_case == JavaBarrierCase::ExportedNullParent) error = "break_cont_entry_null";
        else if (test_case == JavaBarrierCase::MissingOffset) {
            if (osr && arg_slots > 0) error = "break_cont_entry_fp";
        } else if (test_case != JavaBarrierCase::Valid && test_case != JavaBarrierCase::ExportedParent) error = "break_cont_entry_fp";
        if (error != nullptr) {
            ASSERT_EQ(BCI_ERROR, frames[java_frames].bci);
            EXPECT_STREQ(error, reinterpret_cast<const char*>(frames[java_frames].method_id));
        } else {
            ASSERT_EQ(BCI_NATIVE_FRAME, frames[java_frames].bci)
                    << (frames[java_frames].bci == BCI_ERROR ? reinterpret_cast<const char*>(frames[java_frames].method_id) : "unexpected frame type");
            EXPECT_STREQ("continuation_carrier", reinterpret_cast<const char*>(frames[java_frames].method_id));
        }
    }

    bool old_hotspot;
    int old_version;
    pthread_key_t old_key;
    pthread_key_t owned_key = INVALID_KEY;
    jfieldID old_tid;
    const void *old_low, *old_high, *old_barrier, *old_return_pc;
    int old_entry_thread_offset;
    int old_entry_offset;
    int old_frame_size_offset;
    int old_anchor_offset, old_anchor_sp, old_anchor_fp, old_anchor_pc, old_vframe_offset;
    uint64_t old_anchor_size;
    VMNMethod* old_entry_nm;
    uint64_t old_entry_size;
    uint64_t old_thread_size;
    uint64_t old_java_thread_size;
};

FrameDesc* ContinuationWalkTest::leaf_row = nullptr;

TEST_F(ContinuationWalkTest, SpeculativeCrossingRetainsCarrierAndSerializesTruncation) {
    bool truncated = false;
    auto before = Counters::getCounter(WALKVM_CONT_SPECULATIVE_HIT);
    int depth = walk(true, &truncated);
    assertCarrier(depth);
    EXPECT_EQ(before + 1, Counters::getCounter(WALKVM_CONT_SPECULATIVE_HIT));
    ASSERT_TRUE(truncated);

    // A successful carrier walk may ultimately end at a Java Thread.run root.
    // Feed that resolved root and the actual walker's flag to the production
    // stack-pool header encoder, not a second copy of its completeness rule.
    CallTrace trace(truncated, depth, 42);
    MethodInfo root;
    root._type = FRAME_INTERPRETED;
    root._is_entry = true;
    Buffer buffer;
    RecordingTestAccessor::writeHeader(&buffer, &trace, &root);
    ASSERT_EQ(3, buffer.offset());
    EXPECT_EQ(42, (unsigned char)buffer.data()[0]);
    EXPECT_EQ(1, (unsigned char)buffer.data()[1]);
    EXPECT_EQ(depth, (unsigned char)buffer.data()[2]);
}

TEST_F(ContinuationWalkTest, VerifiedThawedCrossingRetainsCarrierWithoutTruncation) {
    _cont_entry_return_pc = BOUNDARY_PC;
    bool truncated = false;
    assertCarrier(walk(true, &truncated));
    EXPECT_FALSE(truncated);
}

TEST_F(ContinuationWalkTest, ThawedCrossingThroughFreezeThawRuntimeIsTruncated) {
    _cont_entry_return_pc = BOUNDARY_PC;
    CodeCache* library = Libraries::instance()->findLibraryByAddress(LEAF_PC);
    ASSERT_NE(nullptr, library);
    auto isLeaf = [](const char* name) { return strcmp(name, "continuation_sampled_leaf") == 0; };
    ASSERT_EQ(1, library->mark(isLeaf, MARK_CONT_RUNTIME));
    bool truncated = false;
    int depth = walk(true, &truncated);
    library->mark(isLeaf, 0);
    assertCarrier(depth);
    EXPECT_TRUE(truncated); // the sampled leaf stands in for an in-progress thaw
}

TEST_F(ContinuationWalkTest, VerifiedFrozenCrossingRetainsCarrierAndTruncates) {
    _cont_return_barrier = BOUNDARY_PC;
    // This fixture decodes no Java frames, so it cannot supply stack arguments
    // for SP-based recovery. Use the exported entry layout for this crossing;
    // the Java partial-thaw regressions exercise recovery without that layout.
    TYPE_SIZE_NAME(VMContinuationEntry) = 6 * sizeof(uintptr_t);
    bool truncated = false;
    assertCarrier(walk(true, &truncated, true));
    EXPECT_TRUE(truncated);
}

TEST_F(ContinuationWalkTest, FrozenBoundaryWithoutJavaFrameMetadataRejectsSpRecovery) {
    _cont_return_barrier = BOUNDARY_PC;
    bool truncated = false;
    ASSERT_EQ(2, walk(true, &truncated, true));
    EXPECT_EQ(BCI_ERROR, frames[1].bci);
    EXPECT_STREQ("break_cont_entry_fp", (const char*)frames[1].method_id);
    EXPECT_TRUE(truncated);
}

TEST_F(ContinuationWalkTest, FrozenBoundaryWithoutEntryMetadataRejectsFpFallback) {
    _cont_return_barrier = BOUNDARY_PC;
    _enter_special_nm = nullptr;
    bool truncated = false;
    ASSERT_EQ(2, walk(true, &truncated, true));
    EXPECT_EQ(BCI_ERROR, frames[1].bci);
    EXPECT_STREQ("break_cont_entry_fp", (const char*)frames[1].method_id);
    EXPECT_TRUE(truncated);
}

TEST_F(ContinuationWalkTest, SampledReturnBarrierWithoutStackArgumentsRetainsCarrier) {
    assertCarrierFromSampledReturnBarrier(0, false);
}

TEST_F(ContinuationWalkTest, SampledReturnBarrierWithStackArgumentsRetainsCarrier) {
    assertCarrierFromSampledReturnBarrier(3, false);
}

TEST_F(ContinuationWalkTest, NativeFrameLeadingToReturnBarrierWithoutJavaMetadataRetainsCarrier) {
    for (int stack_args : {0, 3}) assertCarrierFromSampledReturnBarrier(stack_args, false, true, true);
}

TEST_F(ContinuationWalkTest, SampledReturnBarrierWithExportedEntryRetainsCarrier) {
    for (bool native_prefix : {false, true}) {
        for (int stack_args : {0, 3}) assertCarrierFromSampledReturnBarrier(stack_args, true, true, native_prefix);
    }
}

TEST_F(ContinuationWalkTest, SampledReturnBarrierWithoutCarrierFramesKeepsTruncatedRoot) {
    for (bool native_prefix : {false, true}) {
        for (int stack_args : {0, 3}) assertCarrierFromSampledReturnBarrier(stack_args, false, false, native_prefix);
    }
}

TEST_F(ContinuationWalkTest, PositiveArgumentOsrOldLayoutRetainsCarrierThroughReturnBarrier) {
    assertCarrierFromJavaReturnBarrier(true, 6, true);
}

TEST_F(ContinuationWalkTest, PositiveArgumentOsrZeroExtensionRetainsCarrierThroughReturnBarrier) {
    assertCarrierFromJavaReturnBarrier(true, 6, false);
}

TEST_F(ContinuationWalkTest, InvocationArgumentsReachReturnBarrierWithoutInferredEntry) {
    assertCarrierFromJavaReturnBarrier(false, 6, true, JavaBarrierCase::MissingOffset);
}

TEST_F(ContinuationWalkTest, ZeroArgumentJavaFramesReachReturnBarrierWithoutInferredEntry) {
    for (bool osr : {false, true}) assertCarrierFromJavaReturnBarrier(osr, 0, false, JavaBarrierCase::MissingOffset);
}

TEST_F(ContinuationWalkTest, PositiveArgumentOsrRejectsUnavailableOrInvalidInferredEntry) {
    for (JavaBarrierCase test_case : {
            JavaBarrierCase::MissingOffset, JavaBarrierCase::UnrecognizedBarrier, JavaBarrierCase::NullEntry,
            JavaBarrierCase::MisalignedEntry, JavaBarrierCase::EntryBelowSp, JavaBarrierCase::EntryAboveStack,
            JavaBarrierCase::InvalidFrameSize}) {
        for (bool old_layout : {false, true}) assertCarrierFromJavaReturnBarrier(true, 6, old_layout, test_case);
    }
}

TEST_F(ContinuationWalkTest, PositiveArgumentOsrRejectsInvalidSavedCarrier) {
    for (JavaBarrierCase test_case : {JavaBarrierCase::BadCarrierFp, JavaBarrierCase::BadCarrierPc}) {
        for (bool old_layout : {false, true}) assertCarrierFromJavaReturnBarrier(true, 6, old_layout, test_case);
    }
}

TEST_F(ContinuationWalkTest, PositiveArgumentOsrDoesNotReplayConsumedInferredEntry) {
    assertCarrierFromJavaReturnBarrier(true, 6, true, JavaBarrierCase::ConsumedEntry);
}

TEST_F(ContinuationWalkTest, PositiveArgumentOsrFollowsExportedParentAtSecondReturnBarrier) {
    assertCarrierFromJavaReturnBarrier(true, 6, true, JavaBarrierCase::ExportedParent);
}

TEST_F(ContinuationWalkTest, PositiveArgumentOsrRejectsNullExportedParentAtSecondReturnBarrier) {
    assertCarrierFromJavaReturnBarrier(true, 6, true, JavaBarrierCase::ExportedNullParent);
}

TEST_F(ContinuationWalkTest, ReturnBarrierDecoderAcceptsGeneratedThreadLoad) {
#ifdef __aarch64__
    const unsigned char jdk21[] = {0x88, 0x9b, 0x42, 0xf9, 0x1f, 0x01, 0x00, 0x91};
    const unsigned char jdk25[] = {0x88, 0xd3, 0x42, 0xf9, 0x1f, 0x01, 0x00, 0x91};
    EXPECT_EQ(1328, HotspotStackFrame::continuationEntryThreadOffset(jdk21, sizeof(jdk21)));
    EXPECT_EQ(1440, HotspotStackFrame::continuationEntryThreadOffset(jdk25, sizeof(jdk25)));
#else
    const unsigned char wide[] = {0x49, 0x8b, 0xa7, 0x30, 0x05, 0, 0};
    const unsigned char short_disp[] = {0x49, 0x8b, 0x67, 0x70};
    const unsigned char no_disp[] = {0x49, 0x8b, 0x27};
    EXPECT_EQ(1328, HotspotStackFrame::continuationEntryThreadOffset(wide, sizeof(wide)));
    EXPECT_EQ(112, HotspotStackFrame::continuationEntryThreadOffset(short_disp, sizeof(short_disp)));
    EXPECT_EQ(0, HotspotStackFrame::continuationEntryThreadOffset(no_disp, sizeof(no_disp)));
#endif
}

#ifdef __x86_64__
TEST_F(ContinuationWalkTest, ReturnBarrierDecoderRejectsNegativeDisplacements) {
    const unsigned char disp8_max[] = {0x49, 0x8b, 0x67, 0x7f};
    const unsigned char disp8_negative[] = {0x49, 0x8b, 0x67, 0x80};
    const unsigned char disp32_max[] = {0x49, 0x8b, 0xa7, 0xff, 0xff, 0xff, 0x7f};
    const unsigned char disp32_negative[] = {0x49, 0x8b, 0xa7, 0, 0, 0, 0x80};
    EXPECT_EQ(0x7f, HotspotStackFrame::continuationEntryThreadOffset(disp8_max, sizeof(disp8_max)));
    EXPECT_EQ(-1, HotspotStackFrame::continuationEntryThreadOffset(disp8_negative, sizeof(disp8_negative)));
    EXPECT_EQ(0x7fffffff, HotspotStackFrame::continuationEntryThreadOffset(disp32_max, sizeof(disp32_max)));
    EXPECT_EQ(-1, HotspotStackFrame::continuationEntryThreadOffset(disp32_negative, sizeof(disp32_negative)));
}
#endif

TEST_F(ContinuationWalkTest, ReturnBarrierDecoderRejectsTruncatedOrUnknownInstructions) {
    auto code = barrierInstructions();
    EXPECT_EQ(-1, HotspotStackFrame::continuationEntryThreadOffset(nullptr, code.size()));
#ifdef __aarch64__
    constexpr size_t prefix_size = 8;
#else
    constexpr size_t prefix_size = 7;
#endif
    for (size_t size = 0; size < prefix_size; size++) {
        EXPECT_EQ(-1, HotspotStackFrame::continuationEntryThreadOffset(code.data(), size));
    }
#ifdef __aarch64__
    code[0] ^= 1; // wrong destination register
    EXPECT_EQ(-1, HotspotStackFrame::continuationEntryThreadOffset(code.data(), code.size()));
    code = barrierInstructions();
    code[1] ^= 1; // wrong JavaThread register
    EXPECT_EQ(-1, HotspotStackFrame::continuationEntryThreadOffset(code.data(), code.size()));
    code = barrierInstructions();
    code[4] ^= 1; // not mov sp, x8
#else
    code[0] = 0x48; // rdi rather than the r15 JavaThread base
    EXPECT_EQ(-1, HotspotStackFrame::continuationEntryThreadOffset(code.data(), code.size()));
    code = barrierInstructions();
    code[2] = 0xaf; // rbp rather than rsp
    EXPECT_EQ(-1, HotspotStackFrame::continuationEntryThreadOffset(code.data(), code.size()));
    code = barrierInstructions();
    code[6] = 0xff; // negative disp32
#endif
    EXPECT_EQ(-1, HotspotStackFrame::continuationEntryThreadOffset(code.data(), code.size()));
}

TEST_F(ContinuationWalkTest, TwoWordEntryPhaseUsesTheSavedFpSlot) {
    assertCarrierFromEntry(EntryPhase::AfterSave, EntryCase::SavedFpDiffersFromSampled);
}

TEST_F(ContinuationWalkTest, SignalRestoredEntryPcIsTruncatedWithoutDecoding) {
    assertCarrierFromEntry(EntryPhase::AfterSave, EntryCase::SignalRestoredEntry);
}

TEST_F(ContinuationWalkTest, SampledEntryWalksWithoutATruncationFlag) {
    assertCarrierFromEntry(EntryPhase::AfterSave, EntryCase::NullTruncated);
}

TEST_F(ContinuationWalkTest, ReturnBarrierDiscoveryRejectsMissingOrOutOfRangeMetadata) {
    auto code = barrierInstructions();
    EXPECT_EQ(0, discoverBarrierOffset(code.data(), code.size(), sizeof(ThreadLayout)));
    EXPECT_EQ(-1, discoverBarrierOffset(nullptr, 0, sizeof(ThreadLayout)));
    EXPECT_EQ(-1, discoverBarrierOffset(code.data(), code.size() - 1, sizeof(ThreadLayout)));
    EXPECT_EQ(-1, discoverBarrierOffset(code.data(), code.size(), sizeof(void*) - 1));
#ifdef __aarch64__
    code[1] = 7; // eight-byte offset
#else
    code[3] = 8;
#endif
    EXPECT_EQ(8, discoverBarrierOffset(code.data(), code.size(), 2 * sizeof(void*)));
    EXPECT_EQ(-1, discoverBarrierOffset(code.data(), code.size(), sizeof(void*)));
    code[0] = 0;
    EXPECT_EQ(-1, discoverBarrierOffset(code.data(), code.size(), 2 * sizeof(void*)));
    VMTestAccessor::install(true, 20);
    code = barrierInstructions();
    EXPECT_EQ(-1, discoverBarrierOffset(code.data(), code.size(), sizeof(ThreadLayout)));
}

#ifdef __x86_64__
TEST_F(ContinuationWalkTest, ReturnBarrierDiscoveryRejectsAMisalignedOffset) {
    auto code = barrierInstructions();
    code[3] = 12; // in range, but not a word-aligned JavaThread field
    EXPECT_EQ(-1, discoverBarrierOffset(code.data(), code.size(), 32 * sizeof(void*)));
    code[3] = 16;
    EXPECT_EQ(16, discoverBarrierOffset(code.data(), code.size(), 32 * sizeof(void*)));
}
#endif

TEST_F(ContinuationWalkTest, SampledReturnBarrierRejectsInvalidEntryAndCarrierMetadata) {
    for (BarrierEntryCase test_case : {
            BarrierEntryCase::NullEntry, BarrierEntryCase::MisalignedEntry, BarrierEntryCase::EntryBelowSp,
            BarrierEntryCase::EntryAboveStack, BarrierEntryCase::InvalidFrameSize,
            BarrierEntryCase::BadCarrierPc, BarrierEntryCase::BadCarrierFp, BarrierEntryCase::UnrecognizedBarrier}) {
        for (int stack_args : {0, 3}) assertCarrierFromSampledReturnBarrier(stack_args, false, true, false, test_case);
    }
}

TEST_F(ContinuationWalkTest, SampledReturnBarrierDoesNotRequireSampledFp) {
    for (int stack_args : {0, 3}) {
        assertCarrierFromSampledReturnBarrier(stack_args, false, true, false, BarrierEntryCase::UnreliableSampledFp);
    }
}

TEST_F(ContinuationWalkTest, ExportedEntryLayoutRetainsCarrierAndTruncates) {
    TYPE_SIZE_NAME(VMContinuationEntry) = 2 * sizeof(uintptr_t);
    bool truncated = false;
    assertCarrier(walk(true, &truncated));
    EXPECT_TRUE(truncated);
}

TEST_F(ContinuationWalkTest, FrozenBoundaryWithoutCarrierFramesTruncates) {
    _cont_return_barrier = BOUNDARY_PC;
    bool truncated = false;
    ASSERT_EQ(2, walk(false, &truncated, true));
    EXPECT_STREQ("JVM Continuation", (const char*)frames[1].method_id);
    EXPECT_TRUE(truncated);
}

TEST_F(ContinuationWalkTest, FrozenRootDoesNotReplayJavaAnchor) {
    _cont_return_barrier = BOUNDARY_PC;
    auto before = Counters::getCounter(WALKVM_ANCHOR_FALLBACK);
    bool truncated = false;
    EXPECT_EQ(1, walk(false, &truncated, true, true, MAX_DEPTH, true));
    EXPECT_STREQ("JVM Continuation", (const char*)frames[0].method_id);
    EXPECT_TRUE(truncated);
    EXPECT_EQ(before, Counters::getCounter(WALKVM_ANCHOR_FALLBACK));
}

TEST_F(ContinuationWalkTest, ThawedRootDoesNotReplayJavaAnchor) {
    _cont_entry_return_pc = BOUNDARY_PC;
    auto before = Counters::getCounter(WALKVM_ANCHOR_FALLBACK);
    bool truncated = false;
    EXPECT_EQ(1, walk(false, &truncated, false, true, MAX_DEPTH, true));
    EXPECT_STREQ("JVM Continuation", (const char*)frames[0].method_id);
    EXPECT_FALSE(truncated);
    EXPECT_EQ(before, Counters::getCounter(WALKVM_ANCHOR_FALLBACK));
}

TEST_F(ContinuationWalkTest, CarrierWalkDoesNotReplayJavaAnchor) {
    for (bool frozen : {false, true}) {
        _cont_return_barrier = frozen ? BOUNDARY_PC : nullptr;
        _cont_entry_return_pc = frozen ? nullptr : BOUNDARY_PC;
        TYPE_SIZE_NAME(VMContinuationEntry) = (frozen ? 6 : 2) * sizeof(uintptr_t);
        auto before = Counters::getCounter(WALKVM_ANCHOR_FALLBACK);
        bool truncated = false;
        EXPECT_EQ(1, walk(true, &truncated, frozen, true, MAX_DEPTH, true));
        EXPECT_STREQ("continuation_carrier", (const char*)frames[0].method_id);
        EXPECT_EQ(frozen, truncated);
        EXPECT_EQ(before, Counters::getCounter(WALKVM_ANCHOR_FALLBACK));
    }
}

TEST_F(ContinuationWalkTest, VerifiedThawedBoundaryPreservesExistingTruncation) {
    _cont_entry_return_pc = BOUNDARY_PC;
    bool truncated = true;
    assertCarrier(walk(true, &truncated));
    EXPECT_TRUE(truncated);
}

TEST_F(ContinuationWalkTest, SpeculativeCarrierFailureIsTruncated) {
    bool truncated = false;
    ASSERT_EQ(2, walk(true, &truncated, false, false));
    EXPECT_EQ(BCI_ERROR, frames[1].bci);
    EXPECT_STREQ("break_cont_carrier_sp", (const char*)frames[1].method_id);
    EXPECT_TRUE(truncated);
}

TEST_F(ContinuationWalkTest, SpeculativeCrossingAcceptsNullTruncationPointer) {
    assertCarrier(walk(true, nullptr));
}

TEST_F(ContinuationWalkTest, EntryNMethodWithCompleteFrameRetainsCarrier) {
    assertCarrierFromEntry(EntryPhase::Complete);
}

TEST_F(ContinuationWalkTest, EntryNMethodBeforeStackAllocationRetainsCarrier) {
    assertCarrierFromEntry(EntryPhase::BeforeAllocation);
}

TEST_F(ContinuationWalkTest, EntryNMethodAfterStackDeallocationRetainsCarrier) {
    assertCarrierFromEntry(EntryPhase::AfterDeallocation);
}

TEST_F(ContinuationWalkTest, EntryNMethodBeforeSavingRegistersRetainsCarrier) {
    assertCarrierFromEntry(EntryPhase::BeforeSave);
}

TEST_F(ContinuationWalkTest, EntryNMethodAfterSavingBeforeSettingFpRetainsCarrier) {
    assertCarrierFromEntry(EntryPhase::AfterSave);
}

TEST_F(ContinuationWalkTest, EntryNMethodBeforeRestoringSpRetainsCarrier) {
    assertCarrierFromEntry(EntryPhase::BeforeSpRestore);
}

TEST_F(ContinuationWalkTest, EntryNMethodAfterRestoringRegistersRetainsCarrier) {
    assertCarrierFromEntry(EntryPhase::AfterRestore);
}

TEST_F(ContinuationWalkTest, VerifiedReturnPcDoesNotRequireSampledFp) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::ReturnPc);
}

TEST_F(ContinuationWalkTest, SignalRestoredEntryPcIsTruncatedWithoutCarrierFrames) {
    assertCarrierFromEntry(EntryPhase::AfterSave, EntryCase::SignalRestoredEntryWithoutCarrierFrames);
}

TEST_F(ContinuationWalkTest, SignalRestoredEntryPcAtDepthZeroIsNotDecoded) {
    assertCarrierFromEntry(EntryPhase::AfterSave, EntryCase::SignalRestoredEntryAtDepthZero);
}

TEST_F(ContinuationWalkTest, ThawStubReturningToEntryIsTruncated) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::ReturnPcFromThawStub);
}

TEST_F(ContinuationWalkTest, ThawStubUnwoundByFrameSizeIsTruncated) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::ThawStubFrameSizeFallback);
}

TEST_F(ContinuationWalkTest, ThawStubAfterItsReturnPcPopRetainsCarrier) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::ThawStubInteriorNativePrefix);
}

TEST_F(ContinuationWalkTest, LateEntryWrapperLookupIsPublished) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::ReturnPcLazyEntryNMethod);
}

TEST_F(ContinuationWalkTest, SampledEntryRootIsTruncatedWithoutCarrierFrames) {
    for (EntryPhase phase : {EntryPhase::BeforeSave, EntryPhase::Complete, EntryPhase::AfterRestore}) {
        assertCarrierFromEntry(phase, EntryCase::SampledEntryWithoutCarrierFrames);
    }
}

TEST_F(ContinuationWalkTest, CompiledCarrierAcceptsNonPointerSavedFp) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::CompiledNonPointerFp);
}

TEST_F(ContinuationWalkTest, CompiledCarrierWithNullMethodKeepsAnUnwalkableFrame) {
    // No SafeAccess handler: any member call on the null Method* faults in every build.
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::CompiledNullMethod);
}

TEST_F(ContinuationWalkTest, CompiledCarrierSkipsTheStackArgumentProbeWithoutSlots) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::CompiledNoStackArgSlots);
}

TEST_F(ContinuationWalkTest, CompiledCarrierWithUnreadableConstMethodEndsTheWalk) {
    ProfilerFaultHandlersScope handlers;
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::CompiledUnreadableConstMethod);
}

TEST_F(ContinuationWalkTest, NativeCarrierRejectsNonPointerSavedFp) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::NativeNonPointerFp);
}

TEST_F(ContinuationWalkTest, NonNMethodCarrierRejectsNonPointerSavedFp) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::BlobNonPointerFp);
}

TEST_F(ContinuationWalkTest, EntryNMethodRejectsInvalidCarrierPc) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::InvalidPc);
}

TEST_F(ContinuationWalkTest, EntryNMethodRejectsMisalignedSp) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::MisalignedSp);
}

TEST_F(ContinuationWalkTest, EntryNMethodRejectsOutOfBoundsSp) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::OutOfBoundsSp);
}

TEST_F(ContinuationWalkTest, EntryNMethodRejectsInvalidFrameSize) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::InvalidFrameSize);
}

TEST_F(ContinuationWalkTest, EntryNMethodAfterAllocationBeforePublicationRetainsCarrier) {
    assertCarrierFromEntry(EntryPhase::AfterAllocation);
}

TEST_F(ContinuationWalkTest, EntryNMethodRejectsUnsupportedPrologue) {
    assertCarrierFromEntry(EntryPhase::BeforeAllocation, EntryCase::UnsupportedPrologue);
}

TEST_F(ContinuationWalkTest, InterpretedEntryRetainsCarrierBeforeCompiledEntry) {
    for (EntryPhase phase : {EntryPhase::BeforeSave, EntryPhase::AfterSave,
            EntryPhase::BeforeAllocation, EntryPhase::AfterAllocation, EntryPhase::Complete}) {
        assertCarrierFromEntry(phase, EntryCase::InterpretedEntry);
    }
}

TEST_F(ContinuationWalkTest, InterpretedEntryRejectsUnsupportedPrologue) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::UnsupportedInterpretedEntry);
}

#ifdef __x86_64__
TEST_F(ContinuationWalkTest, ExceptionResolverReturnPcRecoversUnlinkedExportedEntry) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionNativePrefixExportedNull);
}

TEST_F(ContinuationWalkTest, ExceptionResolverReturnPcRecoversCarrierInsteadOfExportedParent) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionNativePrefixExportedParent);
}

TEST_F(ContinuationWalkTest, X64ExceptionCleanupRetainsCarrierAtEveryInstruction) {
    for (int pc : {80, 85, 92, 97, 104, 109, 116, 120}) {
        SCOPED_TRACE(pc);
        assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionSample, pc);
    }
}

TEST_F(ContinuationWalkTest, X64ExceptionRestoredFpAndExceptionSpillRetainCarrier) {
    for (int pc : {121, 124, 128, 129, 135, 159, 164, 167, 168}) {
        SCOPED_TRACE(pc);
        assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionSample, pc);
    }
}

TEST_F(ContinuationWalkTest, X64ExceptionFinalJumpUsesReturnPcInRdx) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionSample, 169);
}

TEST_F(ContinuationWalkTest, X64ExceptionSampleDoesNotRequirePublishedEntry) {
    for (int pc : {80, 109, 116, 120, 121, 129, 164, 168, 169}) {
        SCOPED_TRACE(pc);
        assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionSampleExportedNull, pc);
    }
}

TEST_F(ContinuationWalkTest, X64ExceptionSampleDoesNotFollowPublishedParent) {
    for (int pc : {116, 120, 121, 129, 164, 168, 169}) {
        SCOPED_TRACE(pc);
        assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionSampleExportedParent, pc);
    }
}

TEST_F(ContinuationWalkTest, X64ExceptionResolverReturnUsesReconstructedFpWithoutMetadata) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionNativePrefix);
}

TEST_F(ContinuationWalkTest, X64ExceptionFarResolverCallRetainsCarrier) {
    for (int pc : {121, 124, 128, 129, 135, 166, 176, 178, 181, 182, 183}) {
        SCOPED_TRACE(pc);
        assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionFarCall, pc);
    }
}

TEST_F(ContinuationWalkTest, X64ExceptionFarResolverReturnUsesReconstructedFp) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionFarCallNativePrefix, 178);
}

TEST_F(ContinuationWalkTest, X64ExceptionActualJdk21ByteTestRetainsCarrier) {
    for (int pc : {121, 124, 128, 129, 133, 157, 162, 165, 166, 167}) {
        SCOPED_TRACE(pc);
        assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionByteTest, pc);
    }
}

TEST_F(ContinuationWalkTest, X64ExceptionActualJdk21ResolverReturnRetainsCarrier) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionByteTestNativePrefix, 162);
}

TEST_F(ContinuationWalkTest, X64ExceptionInvalidAlignmentBranchIsRejected) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionBadBranch, 169);
}

TEST_F(ContinuationWalkTest, X64ExceptionTailCannotReadPastCodeBlob) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionTruncatedCode, 169);
}

TEST_F(ContinuationWalkTest, X64ExceptionInteriorInstructionPcIsRejected) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionInteriorPc, 170);
}

TEST_F(ContinuationWalkTest, X64ExceptionResolverReturnMustMatchCallBoundary) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionInteriorReturnPc, 165);
}

TEST_F(ContinuationWalkTest, X64ExceptionMalformedTailRemainsRejected) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionMalformed, 169);
}

TEST_F(ContinuationWalkTest, X64ExceptionOlderReturnPcCannotBorrowSampledRdx) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionReturnPcAfterPop, 169);
}

TEST_F(ContinuationWalkTest, X64ExceptionFinalJumpRejectsInvalidReturnPc) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::X64ExceptionInvalidCarrierPc, 169);
}

#endif

TEST_F(ContinuationWalkTest, EntryReturnPcUsesExportedEntryWhenPhaseDecodingRejects) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::ReturnPcUndecodableFrameExported);
}

TEST_F(ContinuationWalkTest, UndecodedReturnUsesEntryPublishedAtSp) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::ReturnInsideEntryPublishedAtSp);
}

TEST_F(ContinuationWalkTest, UndecodedReturnRejectsUnlinkedEntry) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::ReturnInsideEntryUnlinked);
}

TEST_F(ContinuationWalkTest, ReturnBarrierInteriorRetainsContinuationAncestry) {
    for (EntryCase test_case : {EntryCase::BarrierInterior, EntryCase::BarrierInteriorRoot, EntryCase::BarrierInteriorNativePrefix}) {
        assertCarrierFromEntry(EntryPhase::Complete, test_case);
    }
}

TEST_F(ContinuationWalkTest, SampledEntryDoesNotFollowExportedParentDuringTransitions) {
    for (EntryPhase phase : {EntryPhase::BeforeSave, EntryPhase::AfterSave, EntryPhase::BeforeAllocation,
                            EntryPhase::AfterAllocation, EntryPhase::Complete, EntryPhase::BeforeSpRestore,
                            EntryPhase::AfterDeallocation, EntryPhase::AfterRestore}) {
        assertCarrierFromEntry(phase, EntryCase::ExportedParentEntry);
    }
}

#ifdef __aarch64__
TEST_F(ContinuationWalkTest, EntryVmLeafSpillRetainsCarrier) {
    for (EntryCase test_case : {EntryCase::LeafSpillBeforeSave, EntryCase::LeafSpillMove,
            EntryCase::LeafSpillCall, EntryCase::LeafSpillRestore, EntryCase::LeafSpillAfterRestore}) {
        assertCarrierFromEntry(EntryPhase::Complete, test_case);
    }
}

TEST_F(ContinuationWalkTest, EntryVmLeafSpillRequiresRecognizedSequence) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::LeafSpillUnknownSequence);
}

TEST_F(ContinuationWalkTest, EntryVmLeafSpillWithNativePrefixRequiresRecognizedSequence) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::LeafSpillNativePrefixUnknownSequence);
}

TEST_F(ContinuationWalkTest, EntryVmLeafSpillAcceptsGeneratedConstantLoads) {
    for (EntryCase test_case : {EntryCase::LeafSpillOneMove, EntryCase::LeafSpillMovn,
            EntryCase::LeafSpillLogicalImmediate, EntryCase::LeafSpillFourMoves}) {
        assertCarrierFromEntry(EntryPhase::Complete, test_case);
    }
}

TEST_F(ContinuationWalkTest, EntryVmLeafSpillWithNativePrefixRetainsCarrier) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::LeafSpillNativePrefix);
}

TEST_F(ContinuationWalkTest, EntryVmLeafSpillWithNativePrefixIgnoresUnlinkedExportedEntry) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::LeafSpillNativePrefixExportedNull);
}

TEST_F(ContinuationWalkTest, EntryVmLeafSpillWithNativePrefixIgnoresExportedParent) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::LeafSpillNativePrefixExportedParent);
}

TEST_F(ContinuationWalkTest, EntryVmLeafSpillWithExportedMetadataAdvancesTrackedChildToParent) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::LeafSpillNativePrefixExportedTrackedChild);
}

TEST_F(ContinuationWalkTest, EntryVmLeafSpillRetainsCarrierWhileTheLayoutTableIsUnpublished) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::LeafSpillNativePrefixTableBuilding);
}

TEST_F(ContinuationWalkTest, EntryVmLeafSpillRejectsInconsistentExportedFrameSize) {
    assertCarrierFromEntry(EntryPhase::Complete, EntryCase::LeafSpillNativePrefixExportedInvalidSize);
}

TEST_F(ContinuationWalkTest, ExceptionExitAfterRestoringRegistersRetainsCarrier) {
    for (EntryCase test_case : {EntryCase::ExceptionMove, EntryCase::ExceptionBranch}) {
        assertCarrierFromEntry(EntryPhase::AfterRestore, test_case);
    }
}

TEST_F(ContinuationWalkTest, AuthenticatedExceptionExitAfterRestoringRegistersRetainsCarrier) {
    for (EntryCase test_case : {EntryCase::AuthenticatedExceptionMove, EntryCase::AuthenticatedExceptionBranch}) {
        assertCarrierFromEntry(EntryPhase::AfterRestore, test_case);
    }
}

TEST_F(ContinuationWalkTest, ExceptionExitRequiresBothGeneratedInstructions) {
    for (EntryCase test_case : {EntryCase::ExceptionMoveWithoutBranch, EntryCase::ExceptionBranchWithoutMove}) {
        assertCarrierFromEntry(EntryPhase::AfterRestore, test_case);
    }
}

TEST_F(ContinuationWalkTest, SampledEntryWithPointerAuthenticationRetainsCarrier) {
    for (EntryPhase phase : {EntryPhase::BeforeSave, EntryPhase::AfterSave, EntryPhase::BeforeAllocation,
                            EntryPhase::AfterAllocation, EntryPhase::Complete, EntryPhase::BeforeSpRestore,
                            EntryPhase::AfterDeallocation, EntryPhase::AfterRestore}) {
        assertCarrierFromEntry(phase, EntryCase::PointerAuthentication);
    }
}
TEST_F(ContinuationWalkTest, NativeWrapperPhasesRetainCaller) {
    for (EntryPhase phase : {EntryPhase::BeforeSave, EntryPhase::AfterSave, EntryPhase::BeforeAllocation,
                            EntryPhase::Complete, EntryPhase::BeforeSpRestore, EntryPhase::AfterDeallocation,
                            EntryPhase::AfterRestore}) {
        SCOPED_TRACE(static_cast<int>(phase));
        assertCarrierFromEntry(phase, EntryCase::NativeWrapper);
    }
    assertCarrierFromEntry(EntryPhase::AfterRestore, EntryCase::NativeWrapperBranch);
    assertCarrierFromEntry(EntryPhase::AfterRestore, EntryCase::NativeWrapperReturn);
    assertCarrierFromEntry(EntryPhase::AfterRestore, EntryCase::NativeWrapperReturnPc);
}

#endif

} // namespace
