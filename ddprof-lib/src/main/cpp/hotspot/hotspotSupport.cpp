/*
 * Copyright The async-profiler authors
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cctype>
#include <cinttypes>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include "asyncSampleMutex.h"
#include "faultInjection.h"
#include "frames.h"
#include "guards.h"
#include "hotspot/contBoundary.h"
#include "hotspot/contEntryTable.h"
#include "hotspot/hotspotSupport.h"
#include "hotspot/frozenStackWalker.h"
#include "hotspot/jitCodeCache.h"
#include "hotspot/klassTraceId.h"
#include "hotspot/vmStructs.inline.h"
#include "jvmSupport.inline.h"
#include "jvmThread.h"
#include "profiler.h"
#include "signalSafety.h"
#include "dwarfStep.inline.h"
#include "stackWalker.inline.h"
#include "threadLocal.h"
#include "threadLocalData.inline.h"

using StackWalkValidation::inDeadZone;
using StackWalkValidation::aligned;
using StackWalkValidation::MAX_FRAME_SIZE;

// Initialize once, they survive on profiler restart
static jobject JAVA_PLATFORM_CLASSLOADER = nullptr;
static jobject JAVA_APPLICATION_CLASSLOADER = nullptr;

void HotspotSupport::initClassloaderInfo(JNIEnv* jni) {
    if (JAVA_APPLICATION_CLASSLOADER != nullptr &&
        (JAVA_PLATFORM_CLASSLOADER != nullptr || VM::hotspot_version() == 8)) {
        return;
    }

    jclass classLoaderClass = jni->FindClass("java/lang/ClassLoader");
    if (classLoaderClass == nullptr) {
        jni->ExceptionClear();
        return;
    }

    jmethodID getSysLoaderMethod = jni->GetStaticMethodID(classLoaderClass,
                                                          "getSystemClassLoader",
                                                          "()Ljava/lang/ClassLoader;");
    if (getSysLoaderMethod == nullptr) {
        jni->ExceptionClear();
    }

    jmethodID getPlatformLoaderMethod = jni->GetStaticMethodID(classLoaderClass,
                                                          "getPlatformClassLoader",
                                                          "()Ljava/lang/ClassLoader;");
    // JDK8 does not have platform class loader
    if (getPlatformLoaderMethod == nullptr) {
        jni->ExceptionClear();
    }

    if (getSysLoaderMethod != nullptr) {
        jobject ret = jni->CallStaticObjectMethod(classLoaderClass, getSysLoaderMethod);
        if (ret != nullptr) {
            JAVA_APPLICATION_CLASSLOADER = jni->NewGlobalRef(ret);
            jni->DeleteLocalRef(ret);
        }
    }

    if (getPlatformLoaderMethod != nullptr) {
        jobject ret = jni->CallStaticObjectMethod(classLoaderClass, getPlatformLoaderMethod);
        if (ret != nullptr) {
            JAVA_PLATFORM_CLASSLOADER = jni->NewGlobalRef(ret);
            jni->DeleteLocalRef(ret);
        }
    }

    if (jni->ExceptionCheck()) {
        jni->ExceptionClear();
    }

    jni->DeleteLocalRef(classLoaderClass);
}

static bool isAddressInCode(const void *pc, bool include_stubs = true) {
  if (CodeHeap::contains(pc)) {
    return CodeHeap::findNMethod<DIRECT_ACCESS>(pc) != NULL &&
           (include_stubs || !JitCodeCache::isCallStub(pc));
  } else {
    return Profiler::instance()->libraries()->findLibraryByAddress(pc) != NULL;
  }
}

// Inside walkVM's sigsetjmp window. A compiled frame's Method* may be null, so
// there is nothing to read; a non-null one is read with a plain load.
static jmethodID compiledMethodId(VMMethod* method) {
    return method != nullptr ? method->id<DIRECT_ACCESS>() : JMETHODID_NOT_WALKABLE;
}

// Called only inside walkVM's sigsetjmp window: an unreadable Method* faults
// there and ends the walk.
static jmethodID getMethodId(VMMethod* method) {
    if (!inDeadZone(method) && aligned((uintptr_t)method)) {
        return method->validatedId<DIRECT_ACCESS>();
    }
    return JMETHODID_NOT_WALKABLE;
}

/**
 * Converts a BCI_* frame type value to the corresponding EventType enum value.
 *
 * This conversion is necessary because Datadog's implementation uses BCI_* values
 * (from ASGCT_CallFrameType) directly as event type identifiers, while upstream
 * HotspotSupport::walkVM() expects EventType enum values for its logic.
 *
 * BCI_* values are special frame types with negative values (except BCI_CPU=0)
 * that indicate non-standard frame information in call traces. EventType values
 * are positive enum indices used for event categorization in the upstream code.
 *
 * @param bci_type A BCI_* value (e.g., BCI_CPU, BCI_WALL, BCI_ALLOC)
 * @return The corresponding EventType enum value
 */
inline EventType eventTypeFromBCI(jint bci_type) {
    switch (bci_type) {
        case BCI_CPU:
            return EXECUTION_SAMPLE;  // CPU samples map to execution samples
        case BCI_WALL:
            return WALL_CLOCK_SAMPLE;
        case BCI_ALLOC:
            return ALLOC_SAMPLE;
        case BCI_ALLOC_OUTSIDE_TLAB:
            return ALLOC_OUTSIDE_TLAB;
        case BCI_LIVENESS:
            return LIVE_OBJECT;
        case BCI_LOCK:
            return LOCK_SAMPLE;
        case BCI_PARK:
            return PARK_SAMPLE;
        case BCI_NATIVE_MALLOC:
            return MALLOC_SAMPLE;
        case BCI_NATIVE_SOCKET:
            return SOCKET_SAMPLE;
        default:
            // For unknown or invalid BCI types, default to EXECUTION_SAMPLE
            // This maintains backward compatibility and prevents undefined behavior
            return EXECUTION_SAMPLE;
    }
}

static bool hasTheSameMethod(ASGCT_CallFrame& frame, jmethodID method_id, const VMMethod* method) {
    if (FrameType::isRawPointer(frame.bci)) {
        return HotspotSupport::rawFrameMethod(frame.bci, frame.method) == method;
    } else {
        return frame.method_id == method_id;
    }
}

static void fillFrameTypes(ASGCT_CallFrame *frames, int num_frames, VMNMethod *nmethod) {
  if (nmethod->isNMethod() && nmethod->isAlive()) {
    VMMethod *method = nmethod->method<DIRECT_ACCESS>();
    if (method == NULL) {
      return;
    }

    jmethodID current_method_id = method->id<DIRECT_ACCESS>();
    if (!isValidJMethodID(current_method_id)) {
      return;
    }

    // Mark current_method as COMPILED and frames above current_method as
    // INLINED
    for (int i = 0; i < num_frames; i++) {
      // method_id == nullptr, also means method == nullptr
      if (frames[i].method_id == NULL || frames[i].bci <= BCI_NATIVE_FRAME) {
        break;
      }
      if (hasTheSameMethod(frames[i], current_method_id, method)) {
        int level = nmethod->level();
        frames[i].bci = FrameType::encode(
            level >= 1 && level <= 3 ? FRAME_C1_COMPILED : FRAME_JIT_COMPILED,
            frames[i].bci);
        for (int j = 0; j < i; j++) {
          frames[j].bci = FrameType::encode(FRAME_INLINED, frames[j].bci);
        }
        break;
      }
    }
  } else if (nmethod->isInterpreter()) {
    // Mark the first Java frame as INTERPRETED
    for (int i = 0; i < num_frames; i++) {
      if (frames[i].bci > BCI_NATIVE_FRAME) {
        frames[i].bci = FrameType::encode(FRAME_INTERPRETED, frames[i].bci);
        break;
      }
    }
  }
}

// Fill the frame with raw method pointer, as partial mode stores it.
static void fillFrameRaw(ASGCT_CallFrame& frame, FrameTypeId type, int bci, const VMMethod* method) {
    NO_INJECTION_ASSERT(method != nullptr);
    frame.bci = FrameType::encode(type, bci, true /*raw method pointer*/);
    frame.method = static_cast<const void*>(method);
}

// Fill the frame with raw method pointer and its lazy-mode tag (see frame.h
// for where the tag bits go, HotspotSupport::TRACE_ID_TAG for what they hold).
static void fillFrameRawTagged(ASGCT_CallFrame& frame, FrameTypeId type, int bci, const VMMethod* method,
                               uint32_t tag) {
    NO_INJECTION_ASSERT(method != nullptr);
    frame.bci = FrameType::encodeRaw(type, bci, tag);
    frame.method = FrameType::tagPointer(method, tag);
}

void HotspotSupport::fillJavaFrame(ASGCT_CallFrame& frame, FrameTypeId type, int bci,
                                   jmethodID method_id, const VMMethod* method) {
    if (method_id == JMETHODID_NOT_WALKABLE) {
        // The Method* failed validation while walking (bad pointer chain or
        // faulted load). Preserve only the sentinel; retaining the Method*
        // would defer a dereference of invalid metadata until the dump thread
        // resolves the frame.
        fillFrame(frame, type, bci, method_id);
    } else if (method_id != nullptr) {
        fillFrame(frame, type, bci, method_id);
    } else if (!Profiler::instance()->forceJmethodID()) {
        // fjmethodid=false: the user opted into the raw Method* path. nullptr
        // means no jmethodID is available — either the klass was deliberately
        // not primed (ids == NULL) or the cache was shrunk by a redefine
        // (num >= len). In both cases the raw Method* is the designed
        // resolution path; the deferred-dereference race at dump time is
        // inherent to this mode.
        NO_INJECTION_ASSERT(method != nullptr);
        // Every raw frame is resolved by its untagged Method* (and keyed by
        // it in Lookup::makeRawKey), both of which assume the address bits
        // above 2^48 are clear; this check is the one place that ensures it.
        uint32_t tag;
        if (!FrameType::canTagPointer(method)) {
            Counters::increment(WALKVM_RAW_FRAME_UNTAGGABLE);
            fillFrame(frame, type, bci, JMETHODID_NOT_WALKABLE);
        } else if (JVMSupport::getLoadState() != JVMSupport::Lazy_loaded) {
            fillFrameRaw(frame, type, bci, method);
        } else {
            // Written first: the caller already counted this slot, and a fault in
            // lazyFrameTag()'s plain loads lands in the walk's pad with it kept.
            // Such a frame counts only in STACKWALK_LONGJMP_RECOVERED.
            fillFrame(frame, type, bci, JMETHODID_NOT_WALKABLE);
            if (lazyFrameTag(method, &tag)) {
                fillFrameRawTagged(frame, type, bci, method, tag);
            } else {
                // fjmethodid=lazy, but the holder is null or the trace ID offset unknown.
                // Without a tag the frame could be mistaken for one of a later class
                // at the same address, so keep it structurally but resolve it as unknown.
                Counters::increment(WALKVM_RAW_FRAME_UNTAGGABLE);
            }
        }
    } else {
        // fjmethodid=true: all jmethodIDs should be preloaded, so nullptr is
        // unexpected — a transient invalidation window or a missed preload.
        // Use the sentinel rather than deferring a raw Method* dereference to
        // the dump thread, where the metadata may have been reclaimed.
        fillFrame(frame, type, bci, JMETHODID_NOT_WALKABLE);
    }
}

// JVM_ACC_IS_HIDDEN_CLASS (Klass::_access_flags, JDK 15+).
static constexpr uint32_t JVM_ACC_IS_HIDDEN_CLASS = 0x04000000;

// The klass behind a vtable receiver oop may be an ArrayKlass; isAnonymous()
// must only run on an InstanceKlass, whose _misc_flags offset lies past the
// ArrayKlass layout. The name Symbol's leading '[' is the discriminator.
// Returns 1 for an array name, 0 otherwise, and -1 when the Symbol could not
// be read (the caller must then skip the misc-flags read entirely: on an
// ArrayKlass it would read past the klass layout and SafeAccess only guards
// against the fault, not against garbage).
static int receiverNameArrayState(VMSymbol* name) {
    if (VMSymbol::lengthOffset() < 0 || VMSymbol::bodyOffset() < 0) {
        return -1;
    }
    uint16_t len = 0;
    if (!SafeAccess::safeCopy(&len, (const char*)name + VMSymbol::lengthOffset(),
                              sizeof(len))) {
        return -1;
    }
    char first = 0;
    if (len == 0 || !SafeAccess::safeCopy(&first, (const char*)name + VMSymbol::bodyOffset(), 1)) {
        return -1;
    }
    return first == '[' ? 1 : 0;
}

NOADDRSANITIZE VMSymbol* HotspotSupport::captureVtableReceiver(HotspotStackFrame& frame, uintptr_t pc,
                                              uintptr_t sp, uintptr_t fp, StackWalkFeatures features,
                                              jint* out_bci) {
    if (!features.vtable_target || !VMStructs::hasClassNames()
            || frame.pc() != pc || frame.sp() != sp || frame.fp() != fp) {
        return nullptr;
    }
    uintptr_t receiver = frame.jarg0();
    if (receiver == 0) {
        return nullptr;
    }
    // SafeAccess although every caller is inside a sigsetjmp window: the receiver
    // is raw register content, and a fault must drop only the receiver frame,
    // not end the walk.
    VMKlass* klass = VMKlass::fromOop(receiver);
    if (klass == nullptr) {
        return nullptr;
    }
    VMSymbol* name = klass->name<SAFE_ACCESS>();
    if (name == nullptr) {
        return nullptr;
    }
    if (out_bci != nullptr) {
        // Unknown unless VMStructs can decide below; the dump then falls back
        // to the name-based hidden heuristic.
        *out_bci = BCI_VTABLE_RECEIVER;
    }
    // Everything below is SafeAccess-only: this runs in the signal handler.
    // The array/anon reads only feed the 11-16 verdicts; skip them on other
    // versions so a vtable sample pays no extra SafeAccess reads on 8, 17+.
    int version = VM::hotspot_version();
    bool anonymous_readable = false;
    bool anonymous = false;
    if (version >= 11 && version <= 16) {
        int array_state = receiverNameArrayState(name);
        if (array_state == 1) {
            // Array klasses are never VM anonymous: treat the verdict as
            // readable-false so a clear hidden access bit lands on ORDINARY.
            anonymous_readable = true;
        } else if (array_state == 0) {
            anonymous_readable = klass->isAnonymous(&anonymous);
            if (anonymous_readable && anonymous) {
                // JDK 11-16 VM anonymous classes: the receiver frame would need a
                // JVMTI-provided name the signal handler must not fetch, and the
                // raw Klass::_name mislabels ordinary classes; drop the frame.
                Counters::increment(VTABLE_RECEIVER_ANON_DROPPED);
                return nullptr;
            }
        }
    }
    if (out_bci != nullptr) {
        if (version >= 15 && version <= 23) {
            uint32_t flags = 0;
            if (klass->accessFlags(&flags)) {
                if ((flags & JVM_ACC_IS_HIDDEN_CLASS) != 0) {
                    *out_bci = BCI_VTABLE_RECEIVER_HIDDEN;
                } else if (version <= 16) {
                    // Same rule as tryIsHiddenKlass(): the anonymous bit is part
                    // of the 15-16 verdict; unreadable keeps the unknown state
                    // instead of an authoritative ORDINARY.
                    *out_bci = anonymous_readable && !anonymous
                        ? BCI_VTABLE_RECEIVER_ORDINARY
                        : BCI_VTABLE_RECEIVER;
                } else {
                    *out_bci = BCI_VTABLE_RECEIVER_ORDINARY;
                }
            }
        } else if (version <= 14 && anonymous_readable) {
            // JDK 11-14: hidden == anonymous, and anonymous receivers were
            // dropped above; a readable not-anonymous verdict is authoritative
            // ORDINARY. Without it the unknown state's name heuristic would
            // flag an ordinary class whose name happens to end in /<digits>.
            *out_bci = BCI_VTABLE_RECEIVER_ORDINARY;
        }
    }
    return name;
}

static ucontext_t empty_ucontext{};

#ifdef NDEBUG
static const bool CONT_UNWIND_DISABLED = false;
#else
// DEBUG-only: when set, both continuation-unwind detection branches
// (cont_entry_return_pc for fully-thawed VTs, cont_returnBarrier for VTs
// with frozen frames) are skipped, reproducing pre-fix behaviour.
// Used by negative integration tests to verify that carrier frames are not
// visible and walk-error sentinels do appear without the fix.
// NOTE: the env var is evaluated once at library load time; it must be set
// in the environment before the profiler agent is attached.
static const bool CONT_UNWIND_DISABLED = (std::getenv("DDPROF_DISABLE_CONT_UNWIND") != nullptr);
#endif


__attribute__((no_sanitize("address"))) int HotspotSupport::walkVM(void* ucontext, ASGCT_CallFrame* frames, int max_depth,
                        StackWalkFeatures features, EventType event_type, int lock_index, bool* truncated) {
    // callerPC/callerSP/callerFP describe whichever frame evaluates them --
    // they are __builtin_return_address/__builtin_frame_address underneath --
    // so they have to be read here, in the function whose caller the walk is
    // meant to start from. Moving them into a helper seeds the walk one frame
    // too deep wherever that helper is not inlined, which is precisely the
    // debug and sanitizer builds: the walk then burns a profiler frame before
    // reaching the MARK_JAVA_PROFILER boundary, and a shallow malloc/socket
    // sample can run out of depth before it gets there. Keep them inline.
    if (ucontext == NULL) {
        return walkVM(nullptr, frames, max_depth, features, event_type,
                      callerPC(), CALLER_PC_IS_RETURN_ADDRESS,
                      (uintptr_t)callerSP(), (uintptr_t)callerFP(), lock_index, truncated);
    }
    HotspotStackFrame frame(ucontext);
    return walkVM(ucontext, frames, max_depth, features, event_type,
                  (const void*)frame.pc(), /*pc_is_return_address=*/false,
                  frame.sp(), frame.fp(), lock_index, truncated);
}

__attribute__((no_sanitize("address"))) int HotspotSupport::walkVM(void* ucontext, ASGCT_CallFrame* frames, int max_depth,
                        StackWalkFeatures features, EventType event_type,
                        const void* entry_pc, bool pc_is_return_address,
                        uintptr_t sp, uintptr_t fp, int lock_index, bool* truncated,
                        bool seeded_from_anchor, bool* deopt_recovered) {

    // VMStructs is only available for hotspot JVM
    assert(VM::isHotspot());

    ProfiledThread* prof_thread = ProfiledThread::acquireCurrent();
    if (prof_thread == nullptr) {
        Counters::increment(SAMPLES_DROPPED_THREAD_LOCAL);
        return 0;
    }
    
    // reset=false: the buffer only needs clearing after a failure was actually
    // recorded into it (done below, right after merging into UnwindStats), not
    // on every walk — clear() memsets ~288 KiB and this runs on the hot sample
    // path in DEBUG/ASan/TSan builds.
    DEBUG_ONLY(UnwindFailures* unwindFailures = prof_thread->unwindFailures(false);)

    // A register-less walk reads its other registers from empty_ucontext; only
    // `leaf` tells the DWARF step whether LR belongs to the walk.
    HotspotStackFrame frame(ucontext != nullptr ? ucontext : &empty_ucontext);
    LeafLink leaf = LeafLink::fromContext(ucontext);
    uintptr_t bottom = (uintptr_t)&frame + MAX_WALK_SIZE;

    Profiler* profiler = Profiler::instance();
    int bcp_offset = InterpreterFrame::bcp_offset();


    sigjmp_buf crash_protection_ctx;
    // Chaining sigjmp_buf
    // A non-signal-based-sampler can be interrupted by signal based sampler,
    // then we end up with multiple HotspotSupport::walkVM() calls on stack,
    // each one sets up sigjmp_buf, they need to be chained to jump back to
    // correct location.
    JmpCtxScope jmp_scope(prof_thread);
    // Should be preserved across sigsetjmp/siglongjmp
    volatile int depth = 0;
    // Set around FrozenStackWalker::append so a fault it recovers still counts as failed.
    volatile bool frozen_append_active = false;
    int actual_max_depth = truncated ? max_depth + 1 : max_depth;

    if (sigsetjmp(crash_protection_ctx, ::CRASH_PROTECTION_SAVEMASK) != 0) {
        // checkFault() does a siglongjmp from inside segvHandler, bypassing
        // segvHandler's SignalHandlerScope destructor.  Compensate.
        SIGNAL_HANDLER_UNWIND_AFTER_LONGJMP();
        jmp_scope.restore();
        // Synchronous allocation samples can retry with JVMTI even when the
        // fault leaves no room for an error marker at the depth limit.
        if (!seeded_from_anchor && depth < max_depth) {
            fillFrame(frames[depth++], BCI_ERROR, "break_not_walkable");
        }
        if (frozen_append_active) Counters::increment(WALKVM_FROZEN_FAILED);
#ifdef DEBUG
        if (unwindFailures) {
            UnwindStats::recordFailures(unwindFailures);
            unwindFailures->clear();
        }
#endif // DEBUG
        if (truncated != nullptr) {
            *truncated = true;
            if (depth > max_depth) depth = max_depth;
        }
        return seeded_from_anchor ? 0 : depth;
    }

    jmp_scope.install(&crash_protection_ctx);
    // JVMThread::current() asserts its thread-local key is live, which only a
    // JVM attach sets up. Only the Java-frame paths below need a VMThread --
    // the native walk does not -- so ask whether one exists rather than
    // requiring it. With a JVM attached this is always true and nothing
    // changes; without one, the walk degrades to the NULL handling every use
    // below already has, and WALKVM_NO_VMTHREAD still records that it did.
    // The VMThread reads below are plain loads: a fault on a partly mapped
    // thread ends the walk at the landing pad.
    VMThread* vm_thread = JVMThread::isInitialized() ? VMThread::current() : nullptr;
    if (vm_thread == NULL) {
        Counters::increment(WALKVM_NO_VMTHREAD);
    } else {
        Counters::increment(WALKVM_VMTHREAD_OK);
    }

    bool fp_chain_fallback = false;
    int fp_chain_depth = 0;

    VMJavaFrameAnchor* anchor = NULL;
    if (vm_thread != NULL) {
        anchor = vm_thread->anchor<DIRECT_ACCESS>();
        if (anchor == NULL) {
            Counters::increment(WALKVM_ANCHOR_NULL);
        }
    }

    // The walking pc and whether it came out of a return-address slot travel
    // together, so a newly added pc source has to say which it is instead of
    // inheriting whatever the previous frame happened to set. Range-based
    // lookups -- findLibraryByAddress, findFrameDesc, the DW_REG_PLT
    // stub-offset test -- go through attribution(), otherwise a call that is
    // the last instruction of its caller selects whatever follows the caller.
    // Exact-address consumers (isContReturnBarrier, isContEntryReturnPc,
    // isEntryFrame), the DW_PC_OFFSET arithmetic and the no-progress guard
    // read raw().
    WalkPc walk_pc;
    walk_pc.setSeed(entry_pc, pc_is_return_address);

    // The previous frame's pc, kept for the MARK_THREAD_ENTRY check, with the
    // same distinction attached.
    WalkPc prev_native_walk_pc;
    bool have_prev_native_pc = false;

    // Last ContinuationEntry crossed; advanced via parent() for nested continuations.
    VMContinuationEntry* cont_entry = nullptr;
    unsigned int continuation_depth = 0;
    int continuation_stack_args = -1;
    VMNMethod* continuation_entry_nm = VMStructs::enterSpecialNMethod();

    // Saved anchor data — preserved across anchor consumption so inline
    // recovery can redirect even after the anchor pointer has been set to NULL.
    // Recovery is one-shot: once attempted, we do not retry to avoid
    // ping-ponging between CodeHeap and unmapped native regions.
    const void* saved_anchor_pc = NULL;
    uintptr_t saved_anchor_sp = 0;
    uintptr_t saved_anchor_fp = 0;
    // Frozen-recovery origin tracking (see walkThroughContinuation): the
    // first mounted Java frame the walk verified, whether the freeze/thaw
    // runtime was crossed, and whether an anchor jump skipped native frames.
    const void* java_origin_pc = NULL;
    bool cont_runtime_seen = false;
    bool native_prefix_skipped = false;
    // Called after a Java frame is emitted, so a frame an anchor redirect
    // abandons can never become the origin.
    auto recordJavaOrigin = [&](const void* pc, VMNMethod* origin_nm) {
        if (java_origin_pc == NULL && origin_nm != NULL
                && (origin_nm->isInterpreter() || origin_nm->isNMethod())) java_origin_pc = pc;
    };
    bool anchor_recovery_used = false;

    // Set once the MARK_JAVA_PROFILER hook boundary is found for a
    // malloc/socket sample — mirrors skip_hook_prefix/skipping in
    // Profiler::convertNativeTrace so the same "boundary never found"
    // condition is observable from walkVM.
    bool hook_boundary_found = false;

    // Show extended frame types and stub frames for execution-type events
    bool details = event_type <= SOCKET_SAMPLE || features.mixed;

    if (details && vm_thread != NULL && VMThread::isJavaThread<DIRECT_ACCESS>(vm_thread)) {
        anchor = vm_thread->anchor<DIRECT_ACCESS>();
    }

    static const char* CONT_ROOT_FRAME = "JVM Continuation";

    // Crosses a continuation boundary of the given kind (hotspot/contBoundary.h) toward the carrier;
    // completeness, frozen-caller recovery and layout rules are in doc/architecture/JvmSupportLayer.md.
    // Returns false to stop the walk; use_thread_entry reads the thread's entry, as thaw moved SP.
    auto walkThroughContinuation = [&](ContBoundary kind, bool use_thread_entry = false,
                                       bool recover_frozen = true) -> bool {
        // Crossing the continuation consumes its Java anchor. Replaying that
        // anchor would append frames from below the boundary a second time.
        anchor = NULL;
        saved_anchor_sp = 0;
        if (!contBoundaryProvesComplete(kind)) {
            bool was_truncated = truncated != nullptr && *truncated;
            // A recovered fault can bypass append's return and the rest of this
            // lambda. Keep the partial trace truncated unless recovery completes.
            if (truncated != nullptr) *truncated = true;
            // Only a verified return barrier identifies frozen callers safely.
            if (kind == ContBoundary::Frozen && recover_frozen) {
                // Substitute the first verified mounted Java frame's PC when the
                // native prefix was fully walked, the freeze/thaw runtime was
                // not crossed and its symbols classify; else keep entry_pc.
                const void* frozen_origin =
                        cont_runtime_seen || native_prefix_skipped || !VM::contRuntimeClassifiable()
                                || java_origin_pc == NULL ? entry_pc : java_origin_pc;
                frozen_append_active = true;
                // Keep append's plain loads between the flag stores, also if it gets inlined.
                __atomic_signal_fence(__ATOMIC_SEQ_CST);
                FrozenRecovery recovery = FrozenStackWalker::append(vm_thread, frozen_origin, continuation_depth,
                                                                    frames, depth, actual_max_depth, details);
                __atomic_signal_fence(__ATOMIC_SEQ_CST);
                frozen_append_active = false;
                if (recovery == FrozenRecovery::Recovered) {
                    Counters::increment(WALKVM_FROZEN_RECOVERED);
                    if (truncated != nullptr) *truncated = was_truncated;
                } else {
                    Counters::increment(recovery == FrozenRecovery::Declined ? WALKVM_FROZEN_DECLINED
                                                                             : WALKVM_FROZEN_FAILED);
                }
            }
        }
        bool in_entry_nm = continuation_entry_nm != nullptr
                && CodeHeap::findNMethod<DIRECT_ACCESS>(walk_pc.raw()) == continuation_entry_nm;
        bool exact_entry_pc = !walk_pc.isReturnAddress() && in_entry_nm;
        // Only at the interrupted pc/sp do frame's registers describe enterSpecial; depth
        // does not tell, since some native frames are unwound without being recorded.
        bool sampled_entry = exact_entry_pc && leaf.owns(walk_pc, sp);
        // A remount samples enterSpecial before thaw while its callers are still frozen,
        // so no PC sampled inside it proves the stack complete, its exception exit included.
        if (exact_entry_pc && truncated != nullptr) *truncated = true;
        // Crossed freeze/thaw runtime frames mean a transition was in progress, so older
        // callers may still be frozen at any boundary kind, the entry return PC included.
        if (cont_runtime_seen && truncated != nullptr) *truncated = true;
        continuation_depth++;
        if (depth >= actual_max_depth) return false;
        if (!features.carrier_frames) {
            fillFrame(frames[depth++], BCI_NATIVE_FRAME, CONT_ROOT_FRAME);
            return false;
        }
        // Any other exact PC was restored at a signal frame left undecoded: the phase decoders
        // would read another context's registers, not those interrupted inside enterSpecial.
        if (exact_entry_pc && !sampled_entry) {
            fillFrame(frames[depth++], BCI_ERROR, "break_cont_entry_fp");
            return false;
        }

        uintptr_t carrier_fp, carrier_sp;
        const void* carrier_pc;
        bool valid_carrier_sp;
        int words = sampled_entry ? ContEntryTable::frameWords(continuation_entry_nm, walk_pc.raw()) : -1;
        bool saved_fp = words >= 2;
        bool exception_entry = false;
#ifdef __x86_64__
        // A return to the exact entry return PC precedes cleanup, so its entry is still
        // published; it keeps the metadata recovery below without phase decoding.
        if (sampled_entry || (in_entry_nm && !VMStructs::isContEntryReturnPc(walk_pc.raw()))) {
            if (!sampled_entry) words = ContEntryTable::frameWords(continuation_entry_nm, walk_pc.raw());
            if (words < 0) {
                HotspotStackFrame::ContinuationEntryLayout layout;
                if (!ContEntryTable::exceptionLayout(continuation_entry_nm, walk_pc.raw(), !sampled_entry, layout)) {
                    // enterSpecial publishes its entry at SP, and cleanup unlinks it, so
                    // the exported chain remains valid for an undecoded return only then.
                    VMContinuationEntry* next_entry = sampled_entry ? nullptr
                            : cont_entry != nullptr ? cont_entry->parent<DIRECT_ACCESS>() : vm_thread->contEntry<DIRECT_ACCESS>();
                    if (next_entry == nullptr || reinterpret_cast<uintptr_t>(next_entry) != sp) {
                        fillFrame(frames[depth++], BCI_ERROR, "break_cont_entry_fp");
                        return false;
                    }
                } else {
                    exception_entry = true;
                    words = layout.words;
                    saved_fp = layout.saved_fp;
                }
            }
        }
#endif
        if (sampled_entry || exception_entry) {
            // Publication/removal of JavaThread::_cont_entry happens inside
            // enterSpecial. At these PCs it can describe the parent, and SP
            // need not include the complete ContinuationEntry allocation.
            // Exception resolver returns use reconstructed SP/FP, not sampled
            // registers; their PC still resides in the last live stack word.
            if (words < 0 || !StackWalkValidation::isValidFP(sp) ||
                sp > UINTPTR_MAX - words * sizeof(uintptr_t)) {
                fillFrame(frames[depth++], BCI_ERROR, "break_cont_entry_fp");
                return false;
            }
            carrier_sp = sp + words * sizeof(uintptr_t);
            if ((carrier_sp & 15) != 0 || carrier_sp >= bottom) {
                fillFrame(frames[depth++], BCI_ERROR, "break_cont_entry_fp");
                return false;
            }
            valid_carrier_sp = true; // zero words is valid before saving/after restoring FP/LR
            if (saved_fp) {
                void** saved = reinterpret_cast<void**>(INJECT_FAULT_ADDRESS_UNLIKELY(carrier_sp - 2 * sizeof(uintptr_t)));
                carrier_fp = reinterpret_cast<uintptr_t>(loadStackSlot(saved));
                carrier_pc = loadStackSlot(saved + 1);
                if (VMContinuationEntry::type_size() > 0) {
                    VMContinuationEntry* published = vm_thread->contEntry<DIRECT_ACCESS>();
                    if (published != nullptr && published->entryFP() == (uintptr_t)saved) cont_entry = published;
                }
            } else {
                carrier_fp = fp;
#ifdef __x86_64__
                // Zero words occurs only after pop rdx at an interrupted jump.
                // The decoder never permits that phase for an older return PC.
                carrier_pc = words == 0 ? (const void*)frame.arg2()
#else
                carrier_pc = words == 0 ? (const void*)frame.link()
#endif
                        : loadStackSlot(reinterpret_cast<void**>(INJECT_FAULT_ADDRESS_UNLIKELY(carrier_sp - sizeof(uintptr_t))));
            }
        } else {
            uintptr_t entry_fp;
            VMContinuationEntry* recovered_entry = nullptr;
            VMNMethod* entry_nm = continuation_entry_nm;
            uintptr_t spill_bytes = 0;
#ifdef __aarch64__
            if (kind != ContBoundary::Frozen && in_entry_nm) {
                // An unknown spill (-1) wraps to an offset that the overflow check below rejects.
                spill_bytes = ContEntryTable::spillWords(entry_nm, walk_pc.raw()) * sizeof(uintptr_t);
            }
#endif
            if (spill_bytes != 0) {
                // Exception cleanup unlinks the entry before resolving its
                // handler. The recognized spill still lies below its live frame.
                entry_fp = sp > UINTPTR_MAX - spill_bytes ? 0 : entry_nm->continuationEntryFP(sp + spill_bytes, 0);
                if (VMContinuationEntry::type_size() > 0 && entry_fp != 0) {
                    VMContinuationEntry* entry = (VMContinuationEntry*)(sp + spill_bytes);
                    if (entry->entryFP() != entry_fp) entry_fp = 0;
                    else recovered_entry = entry;
                }
            } else if (VMContinuationEntry::type_size() > 0) {
                // Exported entries form a chain for nested continuations.
                cont_entry = (cont_entry != nullptr) ? cont_entry->parent<DIRECT_ACCESS>() : vm_thread->contEntry<DIRECT_ACCESS>();
                if (cont_entry == nullptr) {
                    Counters::increment(WALKVM_CONT_ENTRY_NULL);
                    fillFrame(frames[depth++], BCI_ERROR, "break_cont_entry_null");
                    return false;
                }
                // Inside enterSpecial the live entry sits at SP. Once cleanup unlinks it,
                // the chain names the parent, whose entry FP is not this frame's.
                if (in_entry_nm && reinterpret_cast<uintptr_t>(cont_entry) != sp) {
                    fillFrame(frames[depth++], BCI_ERROR, "break_cont_entry_fp");
                    return false;
                }
                entry_fp = cont_entry->entryFP();
            } else {
                bool known_boundary = VMStructs::isContReturnBarrier(walk_pc.raw())
                        || VMStructs::isContEntryReturnPc(walk_pc.raw())
                        || in_entry_nm;
                int entry_offset = VMStructs::contEntryThreadOffset();
                if (entry_nm != nullptr && kind == ContBoundary::Frozen &&
                        (continuation_stack_args < 0 || use_thread_entry)) {
                    // Sampled barriers and positive-argument OSR frames lack a
                    // reliable argument extension. Use the entry loaded by the
                    // JVM's validated barrier prefix instead of guessing padding.
                    uintptr_t entry_sp = entry_offset < 0 ? 0 :
                            (uintptr_t)SafeAccess::loadPtr((void**)((char*)vm_thread + entry_offset), nullptr);
                    entry_fp = entry_sp >= sp && entry_sp < bottom ? entry_nm->continuationEntryFP(entry_sp, 0) : 0;
                } else if (entry_nm != nullptr && known_boundary) {
                    // Fast thaw does not repair FP links. Recover the entry from SP,
                    // stack-argument padding and enterSpecial's generated frame size.
                    entry_fp = entry_nm->continuationEntryFP(sp, kind == ContBoundary::Frozen ? continuation_stack_args : 0);
                } else {
                    entry_fp = contBoundaryEntryFpIsCurrentFp(kind) ? fp : 0;
                }
            }

            if (!StackWalkValidation::isValidFP(entry_fp) || entry_fp < sp ||
                entry_fp >= bottom || bottom - entry_fp <= (FRAME_PC_SLOT + 1) * sizeof(void*)) {
                fillFrame(frames[depth++], BCI_ERROR, "break_cont_entry_fp");
                return false;
            }
            // The next nested crossing must advance from the recovered entry,
            // even if an earlier crossing left the cursor at its child.
            if (recovered_entry != nullptr) cont_entry = recovered_entry;
            // Range-check before dereferencing; crash protection handles stale memory.
            void** saved = reinterpret_cast<void**>(INJECT_FAULT_ADDRESS_UNLIKELY(entry_fp));
            carrier_fp = reinterpret_cast<uintptr_t>(loadStackSlot(saved));
            carrier_pc = loadStackSlot(saved + FRAME_PC_SLOT);
            carrier_sp = entry_fp + (FRAME_PC_SLOT + 1) * sizeof(void*);
            valid_carrier_sp = StackWalkValidation::isValidSP(carrier_sp, sp, bottom);
        }
        carrier_pc = stripPointer(carrier_pc);
        // Compiled carrier code can use FP as a general-purpose register.
        // Its sender is recovered from nmethod frame metadata instead.
        bool valid_carrier_fp = StackWalkValidation::isValidFP(carrier_fp);
        if (!valid_carrier_fp) {
            VMNMethod* carrier_nm = CodeHeap::findNMethod<DIRECT_ACCESS>(carrier_pc);
            valid_carrier_fp = carrier_nm != nullptr && carrier_nm->isNMethod();
        }
        if (!valid_carrier_fp ||
            StackWalkValidation::inDeadZone(carrier_pc) ||
            !valid_carrier_sp) {
            fillFrame(frames[depth++], BCI_ERROR, "break_cont_carrier_sp");
            return false;
        }
        sp = carrier_sp;
        fp = carrier_fp;
        // Read out of the carrier frame's saved-pc slot.
        walk_pc.setReturnAddress(carrier_pc);
        return true;
    };

    unwind_loop:

    // Walk until the bottom of the stack or until the first Java frame
    while (depth < actual_max_depth) {
        if (CodeHeap::contains(walk_pc.raw())) {
            Counters::increment(WALKVM_HIT_CODEHEAP);
            if (fp_chain_fallback) {
                Counters::increment(WALKVM_FP_CHAIN_REACHED_CODEHEAP);
                fp_chain_fallback = false;
                fp_chain_depth = 0;
            }
            // If we're in JVM-generated code but don't have a VMThread, we cannot safely
            // walk the Java stack because crash protection is not set up.
            //
            // This can occur during JNI attach/detach transitions: when a thread detaches,
            // pthread_setspecific() clears the VMThread TLS, but if a profiling signal arrives
            // while PC is still in JVM stubs (JavaCalls, method entry/exit), we see CodeHeap
            // code without VMThread context.
            //
            // Without vm_thread, crash protection via sigsetjmp/siglongjmp cannot work
            // (checkFault() needs vm_thread->exception() to siglongjmp). Any memory dereference in interpreter
            // frame handling or NMethod validation would crash the process with unrecoverable SEGV.
            //
            // The missing VMThread is a timing issue during thread lifecycle.
            if (vm_thread == NULL) {
                Counters::increment(WALKVM_CODEH_NO_VM);
                fillFrame(frames[depth++], BCI_ERROR, "break_no_vmthread");
                break;
            }
            have_prev_native_pc = false; // we are in JVM code, no previous 'native' PC
            // Detect both continuation boundary PCs by exact-PC match before the
            // nmethod dispatch below (findNMethod would otherwise classify them
            // as ordinary stub/nmethod blobs).
            // cont_returnBarrier: bottom thawed frame returns here when frozen
            //   frames remain in the StackChunk (blocking/remounted VT).
            // cont_entry_return_pc: bottom thawed frame returns here when the
            //   continuation is fully thawed (CPU-bound VT, never yielded).
            if (!CONT_UNWIND_DISABLED && VMStructs::isContReturnBarrier(walk_pc.raw())) {
                Counters::increment(WALKVM_CONT_BARRIER_HIT);
                if (walkThroughContinuation(CONT_BOUNDARY_AT_RETURN_BARRIER)) continue;
                break;
            }
            if (!CONT_UNWIND_DISABLED && VMStructs::isContEntryReturnPc(walk_pc.raw())) {
                Counters::increment(WALKVM_ENTER_SPECIAL_HIT);
                if (walkThroughContinuation(CONT_BOUNDARY_AT_ENTRY_RETURN_PC)) continue;
                break;
            }
            VMNMethod* nm = CodeHeap::findNMethod<DIRECT_ACCESS>(walk_pc.raw());
            if (nm == NULL) {
                // On JDK 21+ builds, the continuation entry PC may be absent
                // from vmStructs OR resolved but pointing to the wrong address
                // (some distributions expose the symbol at the wrong address, so
                // the exact-PC check above never fires).  Attempt a continuation
                // walk whenever we see an unknown nmethod after collecting Java
                // frames.  The crossing is UNVERIFIED: nothing here proves
                // whether frozen frames remain in the StackChunk.  The walk uses
                // the thawed layout guess (entry_fp = fp); the lambda's fp/sp
                // validation emits BCI_ERROR on mismatch.  The sample is always
                // marked truncated, because only a verified fully-thawed
                // boundary proves completeness (a possible false positive is
                // preferred over silently dropping frozen callers).
                // A frozen continuation reached here can fail carrier recovery
                // because the unverified crossing uses the thawed layout guess.
                if (!CONT_UNWIND_DISABLED
                        && features.carrier_frames
                        && VM::hotspot_version() >= 21
                        && depth > 0
                        && vm_thread != NULL && vm_thread->isCarryingVirtualThread<DIRECT_ACCESS>()) {
                    Counters::increment(WALKVM_CONT_SPECULATIVE_HIT);
                    static_assert(!contBoundaryProvesComplete(CONT_BOUNDARY_AT_SPECULATIVE_UNKNOWN_NM),
                                  "speculative continuation crossing must mark the sample truncated");
                    if (walkThroughContinuation(CONT_BOUNDARY_AT_SPECULATIVE_UNKNOWN_NM)) continue;
                    break;
                }
                if (anchor == NULL) {
                    // Add an error frame only if we cannot recover
                    fillFrame(frames[depth++], BCI_ERROR, "unknown_nmethod");
                }
                break;
            }

            // Always prefer JavaFrameAnchor when it is available,
            // since it provides reliable SP and FP.
            // Do not treat the topmost stub as Java frame.
            // Exception: when VT carrier-frame unwinding is active, skip the anchor
            // redirect — it can bypass the continuation boundary by jumping directly
            // into carrier frames, causing walkThroughContinuation to never fire.
            // The continuation mechanism finds carrier frames on its own.
            bool anchor_eligible = anchor != NULL && (seeded_from_anchor || depth > 0 || !nm->isStub());
            bool cont_unwind_active = features.carrier_frames && !CONT_UNWIND_DISABLED
                && vm_thread != NULL && vm_thread->isCarryingVirtualThread<DIRECT_ACCESS>();
            if (anchor_eligible && !cont_unwind_active) {
                Counters::increment(WALKVM_ANCHOR_CONSUMED);
                // Preserve anchor data before consumption — getFrame() is read-only
                // but we set anchor=NULL below, losing the pointer for later recovery.
                if (saved_anchor_sp == 0) {
                    saved_anchor_pc = anchor->lastJavaPC();
                    saved_anchor_sp = anchor->lastJavaSP();
                    saved_anchor_fp = anchor->lastJavaFP();
                }
                const void* prev_pc = walk_pc.raw();
                uintptr_t prev_sp = sp, prev_fp = fp;
                const void* anchor_pc = prev_pc;
                if (anchor->getFrame(anchor_pc, sp, fp)) {
                    // getFrame() redirects pc to lastJavaPC(), a return address.
                    walk_pc.setReturnAddress(anchor_pc);
                    // A cursor-changing redirect jumps to the anchor frame,
                    // leaving the native frames below it unvisited; an
                    // identical cursor is a pure correction of the same frame.
                    if (java_origin_pc == NULL
                            && (walk_pc.raw() != prev_pc || sp != prev_sp || fp != prev_fp)) {
                        native_prefix_skipped = true;
                    }
                    if (!nm->contains(walk_pc.raw())) {
                        anchor = NULL;
                        continue;  // NMethod has changed as a result of correction
                    }
                }
                anchor = NULL;
            } else if (anchor_eligible && cont_unwind_active) {
                // Clear the anchor without redirecting so it doesn't corrupt fp
                // for the continuation boundary walk.
                anchor = NULL;
            }

            if (nm->isInterpreter()) {
                continuation_stack_args = 0;
                if (vm_thread != NULL && vm_thread->inDeopt<DIRECT_ACCESS>()) {
                    fillFrame(frames[depth++], BCI_ERROR, "break_deopt");
                    break;
                }

                bool is_plausible_interpreter_frame = StackWalkValidation::isPlausibleInterpreterFrame(fp, sp, bcp_offset);
                if (is_plausible_interpreter_frame) {
                    VMMethod* method = ((VMMethod**)INJECT_FAULT_ADDRESS_UNLIKELY(fp))[InterpreterFrame::method_offset];
                    jmethodID method_id = getMethodId(method);
                    if (method_id != JMETHODID_NOT_WALKABLE) {
                        Counters::increment(WALKVM_JAVA_FRAME_OK);
                        const char* bytecode_start = method->bytecode();
                        const char* bcp = ((const char**)fp)[bcp_offset];
                        int bci = bytecode_start == NULL || bcp < bytecode_start ? 0 : bcp - bytecode_start;
                        HotspotSupport::fillJavaFrame(frames[depth++], FRAME_INTERPRETED, bci, method_id, method);
                        recordJavaOrigin(walk_pc.raw(), nm);
                        sp = ((uintptr_t*)fp)[InterpreterFrame::sender_sp_offset];
                        walk_pc.setReturnAddress(stripPointer(((void**)fp)[FRAME_PC_SLOT]));
                        fp = *(uintptr_t*)INJECT_FAULT_ADDRESS_UNLIKELY(fp);
                        continue;
                    }
                }

                if (!seeded_from_anchor && !walk_pc.isReturnAddress() && frame.isInterruptedPC(walk_pc.raw())) {
                    VMMethod* method = (VMMethod*)frame.method();
                    jmethodID method_id = getMethodId(method);
                    if (method_id != JMETHODID_NOT_WALKABLE) {
                        Counters::increment(WALKVM_JAVA_FRAME_OK);
                        HotspotSupport::fillJavaFrame(frames[depth++], FRAME_INTERPRETED, 0, method_id, method);
                        recordJavaOrigin(walk_pc.raw(), nm);
                        if (is_plausible_interpreter_frame) {
                            uintptr_t* fp_addr = (uintptr_t*)INJECT_FAULT_ADDRESS_UNLIKELY(fp);
                            walk_pc.setReturnAddress(stripPointer(((void**)fp_addr)[FRAME_PC_SLOT]));
                            sp = frame.senderSP();
                            fp = *fp_addr;
                        } else {
                            walk_pc.setReturnAddress(stripPointer(loadStackSlot(INJECT_FAULT_ADDRESS_LIKELY(reinterpret_cast<void**>(sp)))));
                            sp = frame.senderSP();
                        }
                        continue;
                    }
                }

                Counters::increment(WALKVM_BREAK_INTERPRETED);
                fillFrame(frames[depth++], BCI_ERROR, "break_interpreted");
                break;
            } else if (nm->isNMethod()) {
                // enterSpecial is the generated native nmethod that enters a
                // continuation (JDK 21+). It has no JavaCallWrapper, so isEntryFrame()
                // misses it: detect it by identity and cross to the carrier.
                if (!CONT_UNWIND_DISABLED && nm == continuation_entry_nm) {
                    Counters::increment(WALKVM_ENTER_SPECIAL_HIT);
                    if (walkThroughContinuation(CONT_BOUNDARY_AT_ENTER_SPECIAL_NM)) continue;
                    break;
                }
                // Check if deoptimization is in progress before walking compiled frames
                if (vm_thread != NULL && vm_thread->inDeopt<DIRECT_ACCESS>()) {
                    fillFrame(frames[depth++], BCI_ERROR, "break_deopt_compiled");
                    break;
                }

                Counters::increment(WALKVM_JAVA_FRAME_OK);
                int level = nm->level();
                FrameTypeId type = details && level >= 1 && level <= 3 ? FRAME_C1_COMPILED : FRAME_JIT_COMPILED;

                VMMethod* method = nm->method<DIRECT_ACCESS>();
                jmethodID method_id = compiledMethodId(method);
                HotspotSupport::fillJavaFrame(frames[depth++], type, 0, method_id, method);
                recordJavaOrigin(walk_pc.raw(), nm);

                // Prologue/epilogue unwinds can reach a return barrier without the frame-size step.
                if (features.carrier_frames && VMContinuationEntry::type_size() == 0) {
                    // Without the slots field there is nothing to read, so skip the per-frame probe.
                    VMConstMethod* const_method = method != nullptr && VMConstMethod::hasStackArgSlots()
                            ? VMConstMethod::cast_or_null<DIRECT_ACCESS>(method->readableConstMethod<DIRECT_ACCESS>()) : nullptr;
                    continuation_stack_args = const_method != nullptr ? const_method->stackArgWords() : -1;
                    // ConstMethod arguments do not determine an OSR frame's extension.
                    // Unknown selects validated thread-entry recovery at a frozen boundary.
                    if (continuation_stack_args > 0 && nm->mayBeOsr()) continuation_stack_args = -1;
                }

                if (nm->isFrameCompleteAt(walk_pc.raw())) {
                    const void* epilogue_pc = walk_pc.raw();
                    if (!seeded_from_anchor && !walk_pc.isReturnAddress() && frame.isInterruptedPC(walk_pc.raw()) && frame.unwindEpilogue(nm, reinterpret_cast<uintptr_t&>(epilogue_pc), sp, fp)) {
                        walk_pc.setReturnAddress(epilogue_pc);
                        continue;
                    }

                    // sp is the unextended sp: an interpreted callee's sender sp comes from fp[sender_sp_offset],
                    // and compiled frames keep sp == unextended sp, except at aarch64 JDK 8 MH call sites,
                    // whose deopt handler isDeoptPc() does not map (see there).
                    const void* scope_pc = nm->scopePc(walk_pc.raw(), sp);
                    if (scope_pc != walk_pc.raw()) {
                        Counters::increment(WALKVM_DEOPT_ORIGINAL_PC);
                        if (deopt_recovered != nullptr) {
                            *deopt_recovered = true;
                        }
                    }
                    int scope_offset = nm->findScopeOffset(scope_pc);
                    if (scope_offset > 0) {
                        depth--;
                        ScopeDesc scope(nm);
                        do {
                            scope_offset = scope.decode(scope_offset);
                            if (details) {
                                type = scope_offset > 0 ? FRAME_INLINED :
                                       level >= 1 && level <= 3 ? FRAME_C1_COMPILED : FRAME_JIT_COMPILED;
                            }
                            VMMethod* method = scope.method();
                            jmethodID method_id = compiledMethodId(method);
                            HotspotSupport::fillJavaFrame(frames[depth++], type, scope.bci(), method_id, method);
                        } while (scope_offset > 0 && depth < max_depth);
                    }

                    // Handle situations when sp is temporarily changed in the compiled code
                    frame.adjustSP(nm->entry(), walk_pc.raw(), sp);

                    // Validate NMethod metadata before using frameSize()
                    int frame_size = nm->frameSize();
                    if (frame_size <= 0 || frame_size > MAX_FRAME_SIZE_WORDS) {
                        fillFrame(frames[depth++], BCI_ERROR, "break_invalid_framesize");
                        break;
                    }

                    sp += frame_size * sizeof(void*);

                    // Verify alignment before dereferencing sp as pointer (secondary defense)
                    if (!aligned(sp)) {
                        fillFrame(frames[depth++], BCI_ERROR, "break_misaligned_sp");
                        break;
                    }
                    sp = (uintptr_t)INJECT_FAULT_ADDRESS_UNLIKELY(sp);
                    fp = ((uintptr_t*)sp)[-FRAME_PC_SLOT - 1];
                    // Saved return address of the caller frame.
                    walk_pc.setReturnAddress(stripPointer(((const void**)sp)[-FRAME_PC_SLOT]));
                    continue;
                } else if (!seeded_from_anchor) {
                    const void* prologue_pc = walk_pc.raw();
                    if (frame.unwindPrologue(nm, (uintptr_t&)prologue_pc, sp, fp)) {
                        walk_pc.setReturnAddress(prologue_pc);
                        continue;
                    }
                }

                Counters::increment(WALKVM_BREAK_COMPILED);
                fillFrame(frames[depth++], BCI_ERROR, "break_compiled");
                break;
            } else if (nm->isEntryFrame(walk_pc.raw()) && !features.mixed) {
                VMJavaFrameAnchor* next_anchor = VMJavaFrameAnchor::fromEntryFrame<DIRECT_ACCESS>(fp);
                if (next_anchor == NULL) {
                    fillFrame(frames[depth++], BCI_ERROR, "break_entry_frame");
                    break;
                }
                uintptr_t prev_sp = sp, prev_fp = fp;
                const void* prev_entry_pc = walk_pc.raw();
                const void* entry_frame_pc = walk_pc.raw();
                if (!next_anchor->getFrame(entry_frame_pc, sp, fp)) {
                    // End of Java stack
                    break;
                }
                // getFrame() redirects pc to lastJavaPC(), a return address.
                walk_pc.setReturnAddress(entry_frame_pc);
                if (java_origin_pc == NULL
                        && (walk_pc.raw() != prev_entry_pc || sp != prev_sp || fp != prev_fp)) {
                    // A cursor-changing redirect skips the frames below it.
                    native_prefix_skipped = true;
                }
                if (sp < prev_sp || sp >= bottom || !aligned(sp)) {
                    fillFrame(frames[depth++], BCI_ERROR, "break_entry_frame");
                    break;
                }
                continue;
            } else {
                // Reserve against max_depth: the truncation clamp drops the slot past it.
                if (nm->isVTableStub() && !walk_pc.isReturnAddress() && frame.isInterruptedPC(walk_pc.raw())
                        && depth + 1 < max_depth) {
                    jint receiver_bci = BCI_VTABLE_RECEIVER;
                    VMSymbol* symbol = captureVtableReceiver(frame, reinterpret_cast<uintptr_t>(walk_pc.raw()), sp, fp, features, &receiver_bci);
                    if (symbol != nullptr) {
                        // BCI_VTABLE_RECEIVER* stores a raw VMSymbol*, not a jmethodID.
                        // Lookup::resolveVTableReceiver uses SafeAccess at dump time.
                        fillFrame(frames[depth++], receiver_bci, symbol);
                    }
                }

                // At most one bounded shared-lock attempt returns the stub view
                // plus the precomputed aarch64 unwind info (null on x64). When
                // the lookup fails, the nmethod's own start and name are used.
                const void* start;
                const char* name;
                const StubUnwindInfo* stub_info = nullptr;
#ifdef __aarch64__
                if (!JitCodeCache::findRuntimeStubInfo(walk_pc.raw(), &start, &name, &stub_info)) {
                    start = nm->code();
                    name = nm->name();
                }
#else
                if (!JitCodeCache::findRuntimeStub(walk_pc.raw(), &start, &name)) {
                    start = nm->code();
                    name = nm->name();
                }
#endif

                // A native thaw call returns inside the barrier, after SP has
                // changed. Its registered start still identifies the boundary;
                // recover from JavaThread's entry rather than the interior SP.
                if (!CONT_UNWIND_DISABLED && VMStructs::isContReturnBarrier(start)) {
                    Counters::increment(WALKVM_CONT_BARRIER_HIT);
                    if (walkThroughContinuation(CONT_BOUNDARY_AT_RETURN_BARRIER, true)) continue;
                    break;
                }
                // cont_thaw runs with SP at the published entry (x64 has popped its return PC),
                // so recover the same way. The remount's callers stay frozen until the thaw copies them;
                // the stub never calls a Java frame, so heap recovery has no origin to verify.
                if (!CONT_UNWIND_DISABLED && VMStructs::isContThaw(start)) {
                    Counters::increment(WALKVM_CONT_THAW_HIT);
                    if (walkThroughContinuation(CONT_BOUNDARY_AT_THAW_STUB, true, false)) continue;
                    break;
                }

                if (details) {
                    fillFrame(frames[depth++], BCI_NATIVE_FRAME, name);
                }
                if (depth >= actual_max_depth) {
                    break;
                }

                // Thawed frames return to the entry return PC; a stub that does is the
                // remount's cont_thaw call, so the virtual thread's callers are still frozen.
                auto markThawInProgress = [&]() {
                    if (truncated != nullptr && VMStructs::isContEntryReturnPc(walk_pc.raw())) *truncated = true;
                };
                const void* stub_pc = walk_pc.raw();
                // Anchored stacks have complete frames and no interrupted registers.
                // Use metadata rather than heuristics that may read the context's LR.
                if (!seeded_from_anchor &&
                    frame.unwindStub((instruction_t*)start, name, (uintptr_t&)stub_pc, sp, fp, stub_info)) {
                    walk_pc.setReturnAddress(stub_pc);
                    markThawInProgress();
                    continue;
                }

                if ((depth > 0 || seeded_from_anchor) && nm->frameSize() > 0) {
                    Counters::increment(WALKVM_STUB_FRAMESIZE_FALLBACK);
                    // Validate NMethod metadata before using frameSize()
                    int frame_size = nm->frameSize();
                    if (frame_size <= 0 || frame_size > MAX_FRAME_SIZE_WORDS) {
                        fillFrame(frames[depth++], BCI_ERROR, "break_invalid_framesize");
                        break;
                    }

                    sp += frame_size * sizeof(void*);

                    // Verify alignment before dereferencing sp as pointer (secondary defense)
                    if (!aligned(sp)) {
                        fillFrame(frames[depth++], BCI_ERROR, "break_misaligned_sp");
                        break;
                    }

                    fp = ((uintptr_t*)sp)[-FRAME_PC_SLOT - 1];
                    // Saved return address of the caller frame.
                    walk_pc.setReturnAddress(stripPointer(((const void**)sp)[-FRAME_PC_SLOT]));
                    markThawInProgress();
                    continue;
                }

#ifdef DEBUG
                if (unwindFailures) {
                    unwindFailures->record(UNWIND_FAILURE_STUB, name);
                }
#endif // DEBUG
                // Unconditional (not DEBUG-only): previously this path fell through with
                // pc/sp/depth all unchanged, re-entering the enclosing
                // `while (depth < actual_max_depth)` in the same state -- an infinite loop
                // whenever a runtime-stub frame can't be unwound and the frameSize()
                // fallback above isn't available. Terminate the walk explicitly instead.
                fillFrame(frames[depth++], BCI_ERROR, "break_unwind_stub_failed");
                break;
            }
        } else {
            // Resolve native frame (may use remote symbolication if enabled)
            Profiler::NativeFrameResolution resolution = profiler->resolveNativeFrameForWalkVM((uintptr_t)walk_pc.raw(), walk_pc.isReturnAddress(), lock_index);
            if (resolution.mark == MARK_CONT_RUNTIME) {
                // In-progress freeze/thaw keeps its runtime frames between the
                // interrupted PC and the barrier; a completed one has returned
                // past them. The frame is processed as an ordinary native one.
                cont_runtime_seen = true;
            } else if (resolution.is_marked()) {
                if (resolution.mark == MARK_JAVA_PROFILER &&
                    isHookPrefixedSample(event_type)) {
                    // Discard frames captured above the malloc/socket hook boundary,
                    // excluding the hook's own frame, and resume from the real
                    // caller above it — mirrors the FP/DWARF skip-prefix logic in
                    // Profiler::convertNativeTrace.
                    hook_boundary_found = true;
                    depth = 0;
                } else if (resolution.mark == MARK_COMPILER_ENTRY && features.comp_task && vm_thread != NULL) {
                    // Insert current compile task as a pseudo Java frame
                    VMMethod* method = vm_thread->compiledMethod<DIRECT_ACCESS>();
                    if (method != nullptr) {
                        jmethodID method_id = method->id<DIRECT_ACCESS>();
                        if (method_id != JMETHODID_NOT_WALKABLE) {
                            HotspotSupport::fillJavaFrame(frames[depth++], FRAME_JIT_COMPILED, 0, method_id, method);
                        }
                    }
                } else if (resolution.mark == MARK_THREAD_ENTRY) {
                    // Thread entry point detected via pre-computed mark - this is the root frame
                    Counters::increment(THREAD_ENTRY_MARK_DETECTIONS);
                    break;
                } else {
                    // Other marks (VM runtime / interpreter) terminate the scan.
                    break;
                }
                goto dwarf_unwind;
            }
            const char* method_name = resolution.method_name;
            int frame_bci = resolution.bci;
            if (method_name == NULL && details && !anchor_recovery_used
                       && profiler->findLibraryByAddress(walk_pc.attribution()) == NULL) {
                // Try anchor recovery — prefer live anchor, fall back to saved data
                anchor_recovery_used = true;
                const void* recovery_pc = NULL;
                uintptr_t recovery_sp = 0;
                uintptr_t recovery_fp = 0;
                bool have_anchor_data = false;

                if (anchor) {
                    Counters::increment(WALKVM_ANCHOR_USED_INLINE);
                    recovery_fp = anchor->lastJavaFP();
                    recovery_sp = anchor->lastJavaSP();
                    recovery_pc = anchor->lastJavaPC();
                    have_anchor_data = true;
                } else if (saved_anchor_sp != 0) {
                    Counters::increment(WALKVM_SAVED_ANCHOR_USED);
                    recovery_fp = saved_anchor_fp;
                    recovery_sp = saved_anchor_sp;
                    recovery_pc = saved_anchor_pc;
                    have_anchor_data = true;
                    // Clear saved data after use — one-shot recovery
                    saved_anchor_sp = 0;
                } else {
                    Counters::increment(WALKVM_ANCHOR_INLINE_NO_ANCHOR);
                }

                if (have_anchor_data) {
                    // Try to read the Java method directly from the anchor's FP,
                    // treating it as an interpreter frame.
                    // In HotSpot, lastJavaFP is non-zero only for interpreter frames;
                    // compiled frames record FP=0 in the anchor.
                    if (StackWalkValidation::isPlausibleInterpreterFrame(recovery_fp, recovery_sp, bcp_offset)) {
                        VMMethod* method = ((VMMethod**)INJECT_FAULT_ADDRESS_UNLIKELY(recovery_fp))[InterpreterFrame::method_offset];
                        jmethodID method_id = getMethodId(method);
                        if (method_id != JMETHODID_NOT_WALKABLE) {
                            anchor = NULL;
                            have_prev_native_pc = false;
                            if (depth > 0 && depth + 1 < actual_max_depth) {
                                fillFrame(frames[depth++], BCI_ERROR, "[skipped frames]");
                            }
                            Counters::increment(WALKVM_JAVA_FRAME_OK);
                            const char* bytecode_start = method->bytecode();
                            const char* bcp = ((const char**)recovery_fp)[bcp_offset];
                            int bci = bytecode_start == NULL || bcp < bytecode_start ? 0 : bcp - bytecode_start;
                            HotspotSupport::fillJavaFrame(frames[depth++], FRAME_INTERPRETED, bci, method_id, method);
                            // The redirect to the anchor frame left the native
                            // callers below it unvisited, so frozen recovery keeps entry_pc.
                            if (java_origin_pc == NULL) native_prefix_skipped = true;
                            continuation_stack_args = 0;
                            sp = ((uintptr_t*)recovery_fp)[InterpreterFrame::sender_sp_offset];
                            walk_pc.setReturnAddress(stripPointer(((void**)recovery_fp)[FRAME_PC_SLOT]));
                            fp = *(uintptr_t*)recovery_fp;
                            continue;
                        }
                    }

                    // Fallback: redirect via recovery SP/FP/PC
                    sp = recovery_sp;
                    fp = recovery_fp;
                    // lastJavaPC() records where the Java frame resumes, i.e. a
                    // return address; so is the sp[-1] slot read just below.
                    walk_pc.setReturnAddress(recovery_pc);
                    if (walk_pc.raw() != NULL && !CodeHeap::contains(walk_pc.raw())
                            && sp != 0 && aligned(sp) && sp < bottom) {
                        walk_pc.setReturnAddress(((const void**)sp)[-1]);
                    }
                    if (sp != 0 && walk_pc.raw() != NULL) {
                        anchor = NULL;
                        if (sp >= bottom || !aligned(sp)) {
                            Counters::increment(WALKVM_ANCHOR_INLINE_BAD_SP);
                            fillFrame(frames[depth++], BCI_ERROR, "break_no_anchor");
                            break;
                        }
                        have_prev_native_pc = false;
                        if (depth > 0) {
                            fillFrame(frames[depth++], BCI_ERROR, "[skipped frames]");
                        }
                        // The redirect to the anchor frame left the native
                        // callers below it unvisited.
                        if (java_origin_pc == NULL) native_prefix_skipped = true;
                        continue;
                    }
                    Counters::increment(WALKVM_ANCHOR_INLINE_NO_SP);
                }
                // Check previous frame for thread entry points (Rust, libc/pthread)
                // Only check marks for traditionally-resolved frames; packed remote
                // frames store an integer in the method_name union, not a valid pointer.
                if (have_prev_native_pc) {
                    Profiler::NativeFrameResolution prev_resolution = profiler->resolveNativeFrameForWalkVM(
                        (uintptr_t)prev_native_walk_pc.raw(), prev_native_walk_pc.isReturnAddress(), lock_index);
                    if (prev_resolution.bci != BCI_NATIVE_FRAME_REMOTE) {
                        const char* prev_method_name = prev_resolution.method_name;
                        if (prev_method_name != NULL) {
                            char prev_mark = NativeFunc::read_mark<DIRECT_ACCESS>(prev_method_name);
                            if (prev_mark == MARK_THREAD_ENTRY) {
                                Counters::increment(THREAD_ENTRY_MARK_DETECTIONS);
                                break;
                            }
                        }
                    }
                }
                // Fall through to DWARF section — when findLibraryByAddress(pc)
                // returns NULL, default_frame uses FP-chain walking (DW_REG_FP)
                // which can bridge symbol-less gaps in libjvm.so.
                Counters::increment(WALKVM_FP_CHAIN_ATTEMPT);
                fp_chain_fallback = true;
                if (++fp_chain_depth > actual_max_depth) {
                    break;
                }
                goto dwarf_unwind;
            }
            fillFrame(frames[depth++], frame_bci, (void*)method_name);
        }

        dwarf_unwind:
        // Snapshotted before the step rather than mid-way through it as the
        // inlined copy used to: nothing between here and that point mutates
        // walk_pc, and a stop leaves the loop, so the only reader -- the
        // MARK_THREAD_ENTRY check on the next iteration -- sees the same value.
        prev_native_walk_pc = walk_pc;
        have_prev_native_pc = true;

        if (!advanceDwarfFrame(walk_pc, sp, fp, bottom, leaf, frame, profiler,
                               truncated)) {
            break;
        }
    }

    // If we did not meet Java frame but current thread has JavaFrameAnchor set,
    // try to read the interpreter frame directly from the anchor's FP.
    // In HotSpot, lastJavaFP != 0 reliably indicates an interpreter frame.
    if (anchor != NULL) {
        // No Java-frame iteration ran (the first one consumes the anchor), so
        // the native frames below the anchor were never visited.
        native_prefix_skipped = true;
        uintptr_t anchor_fp = anchor->lastJavaFP();
        uintptr_t anchor_sp = anchor->lastJavaSP();
        if (anchor_sp == 0) {
            Counters::increment(WALKVM_ANCHOR_NOT_IN_JAVA);
            goto done;
        }
        if (StackWalkValidation::isPlausibleInterpreterFrame(anchor_fp, anchor_sp, bcp_offset)) {
            VMMethod* method = ((VMMethod**)anchor_fp)[InterpreterFrame::method_offset];
            jmethodID method_id = getMethodId(method);
            if (method_id != JMETHODID_NOT_WALKABLE) {
                Counters::increment(WALKVM_ANCHOR_FALLBACK);
                Counters::increment(WALKVM_JAVA_FRAME_OK);
                anchor = NULL;
                while (depth > 0 && frames[depth - 1].method_id == NULL) depth--;
                if (depth < actual_max_depth) {
                    const char* bytecode_start = method->bytecode();
                    const char* bcp = ((const char**)anchor_fp)[bcp_offset];
                    int bci = bytecode_start == NULL || bcp < bytecode_start ? 0 : bcp - bytecode_start;
                    HotspotSupport::fillJavaFrame(frames[depth++], FRAME_INTERPRETED, bci, method_id, method);
                    continuation_stack_args = 0;
                    sp = ((uintptr_t*)anchor_fp)[InterpreterFrame::sender_sp_offset];
                    walk_pc.setReturnAddress(stripPointer(((void**)anchor_fp)[FRAME_PC_SLOT]));
                    fp = *(uintptr_t*)anchor_fp;
                    if (sp != 0 && sp < bottom && aligned(sp)) {
                        goto unwind_loop;
                    }
                }
            }
        }
        // Fallback: redirect via anchor frame and sp[-1]
        const void* fallback_pc = walk_pc.raw();
        if (anchor != NULL && anchor->getFrame(fallback_pc, sp, fp)) {
            // Both the anchor's lastJavaPC() and the sp[-1] slot are return addresses.
            walk_pc.setReturnAddress(fallback_pc);
            if (!CodeHeap::contains(walk_pc.raw()) && sp != 0 && aligned(sp) && sp < bottom) {
                walk_pc.setReturnAddress(((const void**)sp)[-1]);
            }
            Counters::increment(WALKVM_ANCHOR_FALLBACK);
            anchor = NULL;
            while (depth > 0 && frames[depth - 1].method_id == NULL) depth--;
            if (sp != 0 && sp < bottom && aligned(sp)) {
                goto unwind_loop;
            }
        } else if (anchor != NULL) {
            Counters::increment(WALKVM_ANCHOR_FALLBACK_FAIL);
        }
    }

    done:
    jmp_scope.disarm();

    // Captured before dropUnknownLeaf(): a walk that reached the limit records
    // max_depth + 1 frames, and dropping the unknown leaf brings the depth back
    // to max_depth, which a post-drop check alone cannot see.
    const bool reached_depth_limit = depth > max_depth;

    // Drop unknown leaf frame - it provides no useful information and breaks
    // aggregation by lumping unrelated samples under a single "unknown" entry
    depth = StackWalkValidation::dropUnknownLeaf(frames, depth);

    if (depth == 0) {
        Counters::increment(WALKVM_DEPTH_ZERO);
    }

    if (isHookPrefixedSample(event_type) && !hook_boundary_found) {
        // The malloc/socket hook boundary was never found in this walk;
        // mirrors Profiler::convertNativeTrace's NATIVE_TRACE_HOOK_PREFIX_NOT_FOUND.
        Counters::increment(NATIVE_TRACE_HOOK_PREFIX_NOT_FOUND);
    }

    if (truncated) {
        if (reached_depth_limit) {
            *truncated = true;
            if (depth > max_depth) depth = max_depth;
        } else if (depth > 0 && frames[depth - 1].bci == BCI_ERROR) {
            // root frame is error; best guess is that the trace is truncated
            *truncated = true;
        }
    }

#ifdef DEBUG
    if (unwindFailures && !unwindFailures->empty()) {
        UnwindStats::recordFailures(unwindFailures);
        unwindFailures->clear();
    }
#endif // DEBUG

    return depth;
}

// call_stub is unsafe to walk; a sample standing in it ends with a call_stub frame,
// truncated because the Java frames below call_stub are not walked.
static bool reportCallStub(const void* pc, ASGCT_CallFrame* frames, bool* truncated) {
  if (!JitCodeCache::isCallStub(pc)) return false;
  frames->bci = BCI_ERROR;
  frames->method_id = (jmethodID) "call_stub";
  if (truncated != nullptr) *truncated = true;
  return true;
}

int HotspotSupport::getJavaTraceAsync(void *ucontext, ASGCT_CallFrame *frames,
                                int max_depth, StackContext *java_ctx,
                                bool *truncated, HotspotStackFrame::RegisterSnapshot& ctx_snapshot) {
  if (max_depth <= 0) {
    return 0;
  }
  // Workaround for JDK-8132510: it's not safe to call GetEnv() inside a signal
  // handler since JDK 9, so we do it only for threads already registered in
  // ThreadLocalStorage
  VMThread *vm_thread = VMThread::current();
  if (vm_thread == NULL || !vm_thread->isThreadAccessible()) {
    Counters::increment(AGCT_NOT_REGISTERED_IN_TLS);
    return 0;
  }

  JNIEnv *jni = VM::jni();
  if (jni == NULL) {
    // Not a Java thread
    Counters::increment(AGCT_NOT_JAVA);
    return 0;
  }

  HotspotStackFrame frame(ucontext);
  // ctx_snapshot (passed in by the caller) snapshotted pc/sp/fp and LR before this
  // function starts feeding them to HotSpot's own AsyncGetCallTrace below (it
  // mutates them in place via frame.restore() / frame.unwindStub() /
  // frame.unwindCompiled() to try alternate frames), so they can be put back
  // once AGCT is done. It's the same instance withUcontextFaultRecovery()
  // restores on a recovered fault -- see its own comment -- which is also why
  // any JavaThread anchor mutation below must be recorded on it via
  // saveJavaAnchor() rather than tracked locally. None of this function's own
  // return paths need to call ctx_snapshot.restore() themselves: it's a local
  // of withUcontextFaultRecovery, and RegisterSnapshot's destructor
  // unconditionally restores on scope exit -- covering every return here,
  // the same way it covers a recovered fault.
  if (ucontext != NULL) {
    if (reportCallStub((const void *)ctx_snapshot.pc(), frames, truncated)) return 1;

    if (!VMStructs::isSafeToWalk(ctx_snapshot.pc())) {
      frames->bci = BCI_NATIVE_FRAME;
      CodeBlob *codeBlob =
          VMStructs::libjvm()->findBlobByAddress((const void *)ctx_snapshot.pc());
      if (codeBlob) {
        frames->method_id = (jmethodID)codeBlob->_name;
      } else {
        frames->method_id = (jmethodID) "unknown_unwalkable";
      }
      return 1;
    }
  }
  // Ported from upstream async-profiler (Profiler::getJavaTraceAsync in
  // src/profiler.cpp): when ucontext is NULL — as it is for malloc hooks,
  // which run outside any signal context — skip the PC-dependent pre-checks
  // and fall through to ASGCT. ASGCT then resolves the top Java frame from
  // JavaThread::last_Java_sp / last_Java_pc, which the JVM populates on every
  // Java → native transition.

  JVMJavaThreadState state = vm_thread->state<DIRECT_ACCESS>();
  bool in_java = (state == _thread_in_Java || state == _thread_in_Java_trans);
  if (in_java && java_ctx->sp != 0) {
    // A context restored at a signal frame can stand in call_stub too.
    if (reportCallStub(java_ctx->pc, frames, truncated)) return 1;
    // skip ahead to the Java frames before calling AGCT.
    frame.restore((uintptr_t)java_ctx->pc, java_ctx->sp, java_ctx->fp);
    // ASGCT retries read frame.link(); ctx_snapshot restores the signal context's own LR.
    if (java_ctx->lr != 0) frame.setLink(java_ctx->lr);
  } else if (state != _thread_uninitialized) {
    VMJavaFrameAnchor* a = vm_thread->anchor<DIRECT_ACCESS>();
    if (a == nullptr || a->lastJavaSP() == 0) {
      // we haven't found the top Java frame ourselves, and the lastJavaSP wasn't
      // recorded either when not in the Java state, lastJava ucontext will be
      // used by AGCT
      Counters::increment(AGCT_NATIVE_NO_JAVA_CONTEXT);
      return 0;
    }
  }
  bool blocked_in_vm = (state == _thread_blocked || state == _thread_blocked_trans);
  // avoid unwinding during deoptimization
  // SafeAccess: a thread in JavaThread::exit may have released its OSThread, and a fault
  // would drop the sample instead of reading TERMINATED.
  if (blocked_in_vm && vm_thread->osThreadState<SAFE_ACCESS>() == OSThreadState::RUNNABLE) {
    Counters::increment(AGCT_BLOCKED_IN_VM);
    return 0;
  }

  // AsyncGetCallTrace writes to ASGCT_CallFrame array
  ASGCT_CallTrace trace = {jni, 0, frames};
  JVMSupport::jvmAsyncGetCallTrace(&trace, max_depth, ucontext);

  if (trace.num_frames > 0) {
    return trace.num_frames;
  }

  int safe_mode = Profiler::instance()->safe_mode();
  CStack cstack = Profiler::instance()->cstackMode();
  
  if ((trace.num_frames == ticks_unknown_Java ||
       trace.num_frames == ticks_not_walkable_Java) &&
      !(safe_mode & UNKNOWN_JAVA) && ucontext != NULL) {
    VMSymbol* receiver_symbol = nullptr;
    jint receiver_bci = BCI_VTABLE_RECEIVER;
    StackWalkFeatures features = Profiler::instance()->stackWalkFeatures();
    if (cstack != CSTACK_NO && max_depth >= 3 && features.vtable_target) {
      // Optional probe before the ASGCT retry: the candidate's range check uses SafeAccess,
      // so an unreadable nmethod skips the receiver instead of losing the retry. The
      // segmap walk and isVTableStub() stay plain loads that the window recovers.
      VMNMethod* leaf = CodeHeap::findNMethod<SAFE_ACCESS>(reinterpret_cast<const void*>(frame.pc()));
      if (leaf != nullptr && leaf->isVTableStub()) {
        // A java_ctx redirect leaves the interrupted argument registers behind.
        // Only matching pc/sp/fp can use them as the leaf stub's receiver;
        // unwindStub changes that context for the ASGCT retry.
        receiver_symbol = captureVtableReceiver(frame, ctx_snapshot.pc(), ctx_snapshot.sp(), ctx_snapshot.fp(), features, &receiver_bci);
      }
    }
    const void* stub_start;
    const char* stub_name;
    const StubUnwindInfo* stub_info = nullptr;
#ifdef __aarch64__
    if (JitCodeCache::findRuntimeStubInfo((const void *)frame.pc(), &stub_start, &stub_name, &stub_info)) {
#else
    if (JitCodeCache::findRuntimeStub((const void *)frame.pc(), &stub_start, &stub_name)) {
#endif
      if (cstack != CSTACK_NO) {
        if (receiver_symbol != nullptr) {
          max_depth -= makeFrame(trace.frames++, receiver_bci, reinterpret_cast<jmethodID>(receiver_symbol));
        }
        max_depth -= makeFrame(trace.frames++, BCI_NATIVE_FRAME, stub_name);
        if (max_depth == 0) {
          // ASGCT failed and the prefix leaves no room for recovery or its error.
          if (truncated != nullptr) *truncated = true;
          return trace.frames - frames;
        }
      }
      if (!(safe_mode & POP_STUB) &&
          frame.unwindStub((instruction_t *)stub_start, stub_name, stub_info) &&
          isAddressInCode((const void *)frame.pc())) {
        JVMSupport::jvmAsyncGetCallTrace(&trace, max_depth, ucontext);
      }
    } else if (VMStructs::hasMethodStructs()) {
      VMNMethod *nmethod = CodeHeap::findNMethod<DIRECT_ACCESS>((const void *)frame.pc());
      if (nmethod != NULL && nmethod->isNMethod() && nmethod->isAlive()) {
        VMMethod *method = nmethod->method<DIRECT_ACCESS>();
        if (method != NULL) {
          jmethodID method_id = method->id<DIRECT_ACCESS>();
          if (isValidJMethodID(method_id)) {
            max_depth -= makeFrame(trace.frames++, 0, method_id);
            if (max_depth == 0) {
              if (truncated != nullptr) *truncated = true;
              return trace.frames - frames;
            }
          }
          if (!(safe_mode & POP_METHOD) && frame.unwindCompiled(nmethod) &&
              isAddressInCode((const void *)frame.pc())) {
            JVMSupport::jvmAsyncGetCallTrace(&trace, max_depth, ucontext);
          }
          if ((safe_mode & PROBE_SP) && trace.num_frames < 0) {
            if (isValidJMethodID(method_id)) {
              trace.frames--;
            }
            for (int i = 0; trace.num_frames < 0 && i < PROBE_SP_LIMIT; i++) {
              frame.sp() = frame.sp() + sizeof(void*);
              JVMSupport::jvmAsyncGetCallTrace(&trace, max_depth, ucontext);
            }
          }
        }
      } else if (nmethod != NULL) {
        if (cstack != CSTACK_NO) {
          if (receiver_symbol != nullptr) {
            max_depth -= makeFrame(trace.frames++, receiver_bci, reinterpret_cast<jmethodID>(receiver_symbol));
          }
          max_depth -=
              makeFrame(trace.frames++, BCI_NATIVE_FRAME, nmethod->name());
          if (max_depth == 0) {
            if (truncated != nullptr) *truncated = true;
            return trace.frames - frames;
          }
        }
        if (!(safe_mode & POP_STUB) &&
            frame.unwindStub(NULL, nmethod->name()) &&
            isAddressInCode((const void *)frame.pc())) {
          JVMSupport::jvmAsyncGetCallTrace(&trace, max_depth, ucontext);
        }
      }
    }
  } else if (trace.num_frames == ticks_unknown_not_Java &&
             !(safe_mode & LAST_JAVA_PC)) {
    VMJavaFrameAnchor* anchor = vm_thread->anchor<DIRECT_ACCESS>();
    if (anchor == NULL) {
      return 0;
    }
    uintptr_t sp = anchor->lastJavaSP();
    const void* pc = anchor->lastJavaPC();
    if (sp != 0 && pc == NULL) {
      // We have the last Java frame anchor, but it is not marked as walkable.
      // Make it walkable here.
      // sp comes straight from the anchor with no validation; fault-inject it
      // so the unguarded dereference below exercises the sigsetjmp/siglongjmp
      // recovery path installed by the caller (withUcontextFaultRecovery) instead of only
      // ever running against a known-good sp.
      pc = *(const void**)INJECT_FAULT_ADDRESS_UNLIKELY((const void**)sp - 1);
      ctx_snapshot.saveJavaAnchor(anchor, NULL);
      anchor->setLastJavaPC<DIRECT_ACCESS>(pc);

      VMNMethod *m = CodeHeap::findNMethod<DIRECT_ACCESS>(pc);
      const Libraries* libs = Profiler::instance()->libraries();

      if (m != NULL) {
        // AGCT fails if the last Java frame is a Runtime Stub with an invalid
        // _frame_complete_offset. In this case we patch _frame_complete_offset
        // manually
        if (!m->isNMethod() && m->frameSize() > 0 &&
            m->frameCompleteOffset() == -1) {
          m->setFrameCompleteOffset(0);
        }
        JVMSupport::jvmAsyncGetCallTrace(&trace, max_depth, ucontext);
      } else if (libs->findLibraryByAddress(pc) != NULL) {
        JVMSupport::jvmAsyncGetCallTrace(&trace, max_depth, ucontext);
      }
    }
  } else if (trace.num_frames == ticks_not_walkable_not_Java &&
             !(safe_mode & LAST_JAVA_PC)) {
    VMJavaFrameAnchor* anchor = vm_thread->anchor<DIRECT_ACCESS>();
    if (anchor == NULL) {
      return 0;
    }
    uintptr_t sp = anchor->lastJavaSP();
    const void* pc = anchor->lastJavaPC();
    if (sp != 0 && pc != NULL) {
      // Similar to the above: last Java frame is set,
      // but points to a Runtime Stub with an invalid _frame_complete_offset
      VMNMethod *m = CodeHeap::findNMethod<DIRECT_ACCESS>(pc);
      if (m != NULL && !m->isNMethod() && m->frameSize() > 0 &&
          m->frameCompleteOffset() == -1) {
        m->setFrameCompleteOffset(0);
        JVMSupport::jvmAsyncGetCallTrace(&trace, max_depth, ucontext);
      }
    }
  } else if (trace.num_frames == ticks_GC_active && !(safe_mode & GC_TRACES)) {
    VMJavaFrameAnchor* anchor = vm_thread->anchor<DIRECT_ACCESS>();
    if (anchor == NULL || anchor->lastJavaSP() == 0) {
      // Do not add 'GC_active' for threads with no Java frames, e.g. Compiler
      // threads
      return 0;
    }
  }

  if (trace.num_frames > 0) {
    return trace.num_frames + (trace.frames - frames);
  }

  const char *err_string = Profiler::asgctError(trace.num_frames);
  if (err_string == NULL) {
    // No Java stack, because thread is not in Java context
    return 0;
  }

  Profiler::instance()->incFailure(-trace.num_frames);
  trace.frames->bci = BCI_ERROR;
  trace.frames->method_id = (jmethodID)err_string;
  return trace.frames - frames + 1;
}

int HotspotSupport::asyncJavaTraceWithPostProcessing(void* ucontext, ASGCT_CallFrame* frames,
                                                      int max_depth, StackContext* java_ctx,
                                                      bool* truncated, ProfiledThread* prof_thread) {
  // getJavaTraceAsync() dereferences VMThread/anchor state directly, calls
  // into HotSpot's own AsyncGetCallTrace, and mutates the real ucontext's
  // pc/sp/fp and LR (and, via saveJavaAnchor(), the JavaThread anchor) in place
  // while doing so, with no crash protection of its own. withUcontextFaultRecovery()
  // installs a jmp ctx around just that path, so a SIGSEGV there (except
  // inside HotSpot's own AsyncGetCallTrace call) is caught by
  // Profiler::checkFault() and recovered instead of crashing the process --
  // see its own comment for why it also restores the ucontext.
  // Both guards deliberately outlive withUcontextFaultRecovery(): a recovered
  // siglongjmp bypasses destructors for objects in its callback.  Keeping the
  // JIT protection guard here ensures macOS arm64 restores the sampled
  // thread's W^X state when this function returns from the recovery branch.
  // WxRestoreOnRecoveryTest pins this guard layout on macOS arm64.
  AsyncSampleMutex mutex(prof_thread);
  if (!mutex.acquired()) {
    return 0;
  }
  JitWriteProtection jit(false);
  volatile int partial = 0;
  return withUcontextFaultRecovery(ucontext, prof_thread, truncated, partial, [&](HotspotStackFrame::RegisterSnapshot& ctx_snapshot) {
      partial = getJavaTraceAsync(ucontext, frames, max_depth, java_ctx, truncated, ctx_snapshot);
      if (partial > 0 && java_ctx->pc != NULL && VMStructs::hasMethodStructs()) {
          VMNMethod* nmethod = CodeHeap::findNMethod<DIRECT_ACCESS>(java_ctx->pc);
          if (nmethod != NULL) {
              fillFrameTypes(frames, partial, nmethod);
          }
      }
      if (partial > 0 && VM::hotspot_version() >= 21 && partial < max_depth) {
          VMThread* carrier = VMThread::current();
          if (carrier != nullptr && carrier->isCarryingVirtualThread<DIRECT_ACCESS>()) {
              frames[partial].bci = BCI_NATIVE_FRAME;
              frames[partial].method_id = (jmethodID) "JVM Continuation";
              LP64_ONLY(frames[partial].padding = 0;)
              partial++;
          }
      }
  });
}

int HotspotSupport::walkJavaStack(StackWalkRequest& request) {
  CStack cstack = Profiler::instance()->cstackMode();
  StackWalkFeatures features = Profiler::instance()->stackWalkFeatures();
  void* ucontext = request.ucontext;
  ASGCT_CallFrame* frames = request.frames;
  int max_depth = request.max_depth;
  StackContext* java_ctx = request.java_ctx;
  bool* truncated = request.truncated;
  u32 lock_index = request.lock_index;

  ProfiledThread* prof_thread = ProfiledThread::acquireCurrent();
  if (prof_thread == nullptr) {
    Counters::increment(SAMPLES_DROPPED_THREAD_LOCAL);
    return 0;
  }

  // walkVM() mutates none of the real ucontext's pc/sp/fp -- it unwinds
  // through its own local pc/sp/fp copies -- and installs its own
  // sigsetjmp/siglongjmp crash protection (chained with any pre-existing jmp
  // ctx, see the comment in walkVM), so a fault during it is caught by
  // walkVM's own recovery branch, never propagated here. It's dispatched
  // directly, with no withUcontextFaultRecovery() wrapper: constructing that
  // wrapper's RegisterSnapshot would be pure overhead on this path -- pc/sp/fp
  // reads into uc_mcontext with nothing to ever restore. asyncJavaTraceWithPostProcessing()
  // (see its own comment) is the getJavaTraceAsync() counterpart, wrapped
  // because that path does mutate the ucontext with no crash protection of
  // its own.
  //
  // isHookPrefixedSample()/BCI_CPU/BCI_WALL samples share the exact same
  // walkVM-vs-async dispatch, just gated on different event types, so they're
  // collapsed into one branch here rather than duplicated per event type.
  if (features.mixed) {
    return walkVM(ucontext, frames, max_depth, features, eventTypeFromBCI(request.event_type), lock_index, truncated);
  }
  if (isHookPrefixedSample(request.event_type) || request.event_type == BCI_CPU || request.event_type == BCI_WALL) {
    if (cstack >= CSTACK_VM) {
      return walkVM(ucontext, frames, max_depth, features, eventTypeFromBCI(request.event_type), lock_index, truncated);
    }
    return asyncJavaTraceWithPostProcessing(ucontext, frames, max_depth, java_ctx, truncated, prof_thread);
  }
  return 0;
}

bool HotspotSupport::isSafeAllocationStack(const ASGCT_CallFrame* frames, int depth) {
  if (!StackWalkValidation::isCompleteWalk(frames, depth)) {
    return false;
  }
  for (int i = 0; i < depth; i++) {
    // Untagged Method* frames cannot distinguish redefined or reused metadata.
    // Allocation traces may survive many chunks through liveness tracking.
    if (FrameType::isRawPointer(frames[i].bci) &&
        (FrameType::rawTag(frames[i].bci, frames[i].method) & TRACE_ID_TAG) == 0) {
      return false;
    }
  }
  return true;
}

int HotspotSupport::walkCurrentJavaStack(StackWalkRequest& request) {
  ASGCT_CallFrame* frames = request.frames;
  int max_depth = request.max_depth;
  jint event_type = request.event_type;
  int lock_index = request.lock_index;
  bool* truncated = request.truncated;
  ProfiledThread* prof_thread = ProfiledThread::acquireCurrent();
  if (prof_thread == nullptr) {
    return 0;
  }
  // VMStructs anchor reads can fault before walkVM installs its landing pad.
  // JVMTI callbacks keep this thread's anchor stable while it is inspected.
  sigjmp_buf crash_protection_ctx;
  JmpCtxScope jmp_scope(prof_thread);
  if (sigsetjmp(crash_protection_ctx, ::CRASH_PROTECTION_SAVEMASK) != 0) {
    // checkFault() does a siglongjmp from inside segvHandler, bypassing
    // segvHandler's SignalHandlerScope destructor.  Compensate.
    SIGNAL_HANDLER_UNWIND_AFTER_LONGJMP();
    jmp_scope.restore();
    return 0;
  }
  jmp_scope.install(&crash_protection_ctx);

  VMThread* vm_thread = VMThread::current();
  if (vm_thread == nullptr || !VMThread::isJavaThread<DIRECT_ACCESS>(vm_thread)) {
    return 0;
  }
  VMJavaFrameAnchor* anchor = vm_thread->anchor<DIRECT_ACCESS>();
  if (anchor == nullptr || anchor->lastJavaSP() == 0) {
    return 0;
  }
  const void* pc = anchor->lastJavaPC();
  uintptr_t sp = anchor->lastJavaSP();
  uintptr_t fp = anchor->lastJavaFP();
  if (!aligned(sp)) {
    return 0;
  }
  if (pc == nullptr) {
    // Not made walkable: the return address into the last Java frame sits
    // just below its sp, as in HotSpot's JavaFrameAnchor::make_walkable().
    pc = stripPointer(((const void**)sp)[-1]);
  }
  // Allocation stacks are Java-only, like the GetStackTrace frames they replace:
  // cstack=vmx's mixed mode would add the native frames below the Java stack.
  StackWalkFeatures features = Profiler::instance()->stackWalkFeatures();
  features.mixed = 0;
  features.carrier_frames = 0;
  // walkVM() chains its own crash protection onto the previous context.
  jmp_scope.disarm();
  // The anchor pc is where the last Java frame resumes, i.e. a return address.
  int depth = walkVM(nullptr, frames, max_depth, features, eventTypeFromBCI(event_type),
                     pc, /*pc_is_return_address=*/true, sp, fp, lock_index, truncated,
                     /*seeded_from_anchor=*/true, request.deopt_recovered);
  // Unlike a signal-time walk, this thread can still be walked by GetStackTrace,
  // which gets the whole stack: prefer that over a walk that lost frames.
  return isSafeAllocationStack(frames, depth) ? depth : 0;
}

static void patchClassLoaderData(JNIEnv* /*jni*/, jclass klass) {
  bool needs_patch = VM::hotspot_version() == 8;
  if (needs_patch) {
    // Workaround for JVM bug https://bugs.openjdk.org/browse/JDK-8062116
    // Preallocate space for jmethodIDs at the beginning of the list (rather than at the end)
    // This is relevant only for JDK 8 - later versions do not have this bug
    if (VMStructs::hasClassLoaderData()) {
      // fromJavaClass_or_null: the fabricated jfieldID must not enter JNI
      // (field-access-watch probe aborts on it); null just skips the patch.
      VMKlass *vmklass = VMKlass::fromJavaClass_or_null(klass);
      if (vmklass == nullptr) {
        return;
      }
      int method_count = vmklass->methodCount();
      if (method_count > 0) {
        VMClassLoaderData *cld = vmklass->classLoaderData<SAFE_ACCESS>();
        cld->lock();
        for (int i = 0; i < method_count; i += MethodList::SIZE) {
          *cld->methodList() = new MethodList(*cld->methodList());
        }
        cld->unlock();
      }
    }
  }
}

constexpr const char LAMBDA_PREFIX[] = "Ljava/lang/invoke/LambdaForm$";
constexpr const size_t LAMBDA_PREFIX_LEN = sizeof(LAMBDA_PREFIX) - 1;

constexpr const char FFM_PREFIX[] = "Ljdk/internal/foreign/abi/";
constexpr const size_t FFM_PREFIX_LEN = sizeof(FFM_PREFIX) - 1;

constexpr const char* LAMBDA_FORMS[] = {"$$Lambda.", "$$Lambda$", ".lambda$"};

static bool isLambdaClass(const char* signature) {
    if (strncmp(signature, LAMBDA_PREFIX, LAMBDA_PREFIX_LEN) == 0 ||
        strncmp(signature, FFM_PREFIX, FFM_PREFIX_LEN) == 0) {
        return true;
    }

    size_t count = sizeof(LAMBDA_FORMS) / sizeof(LAMBDA_FORMS[0]);
    for (size_t index = 0; index < count; index++) {
        if (strstr(signature, LAMBDA_FORMS[index]) != nullptr) {
            return true;
        }
    }
    return false;
}

static bool isSystemClassLoader(JNIEnv* jni, jobject cl) {
    return cl == nullptr ||                         // bootstrap class loader
           jni->IsSameObject(cl, JAVA_PLATFORM_CLASSLOADER) ||       // platform class loader
           jni->IsSameObject(cl, JAVA_APPLICATION_CLASSLOADER);      // application class loader (system class loader)
}

static bool isHiddenClass(jvmtiEnv *jvmti, jclass clazz) {
    jint modifiers = 0;
    if (jvmti->GetClassModifiers(clazz, &modifiers) == JVMTI_ERROR_NONE &&
        JVMSupport::isHidden(modifiers)) {
        return true;
    }
    return false;
}

// Access flags do not reliably mark HotSpot hidden classes: there is no
// class-level hidden bit and a Lookup.defineHiddenClass class need not be
// synthetic. Hidden/anonymous classes carry a VM-injected "/0x..." name
// suffix (see Lookup::getPackage); '/' is illegal in a normal binary class
// name, so this reliably identifies the unloadable classes we must keep on
// the jmethodID path.
static bool isHiddenClassBySignature(const char* signature) {
    const char* slash = strrchr(signature, '/');
    return slash != nullptr && slash[1] >= '0' && slash[1] <= '9';
}

bool HotspotSupport::loadMethodIDsIfNeededImpl(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass, bool load_all) {
    if (!load_all) {
        jobject cl = nullptr;
        // Hidden/lambda classes can be unloaded, fallback to use jmethodIDs, so preload them.
        if (!isHiddenClass(jvmti, klass) &&
            jvmti->GetClassLoader(klass, &cl) == JVMTI_ERROR_NONE &&
            isSystemClassLoader(jni, cl)) {
            char* signature_ptr = nullptr;
            if (jvmti->GetClassSignature(klass, &signature_ptr, nullptr) == JVMTI_ERROR_NONE) {
                // Lambda classes, even loaded by bootstrap class loader, can be unloaded,
                // fallback to jmethodID
                if (!isLambdaClass(signature_ptr) && !isHiddenClassBySignature(signature_ptr)) {
                    if (cl != nullptr) {
                        jni->DeleteLocalRef(cl);
                    }
                    jvmti->Deallocate((unsigned char*)signature_ptr);
                    return false;
                }
            }
            if (signature_ptr != nullptr) {
                jvmti->Deallocate((unsigned char*)signature_ptr);
            }
        }
        if (cl != nullptr) {
            jni->DeleteLocalRef(cl);
        }
    }
    patchClassLoaderData(jni, klass);
    return JVMSupport::loadMethodIDsImpl(jvmti, jni, klass);
}

KlassRegistry HotspotSupport::_klass_registry;
bool HotspotSupport::_lazy_used = false;
int HotspotSupport::_untracked_redefinition_calls = 0;
bool HotspotSupport::_redefinitions_untracked = false;
const jclass* HotspotSupport::_dump_jclasses = nullptr;
int HotspotSupport::_dump_jclass_count = 0;
const void** HotspotSupport::_dump_classes = nullptr;
jclass* HotspotSupport::_dump_class_mirrors = nullptr;
size_t HotspotSupport::_dump_classes_capacity = 0;

bool HotspotSupport::canResolveLazily() {
    return VMStructs::hasKlassMethods();
}

bool HotspotSupport::initLazyResolution(JNIEnv* jni) {
    bool calibrated = KlassTraceId::calibrate(jni);
    // Counters are reset on every profiler start, and a calibration found
    // once is kept, so republish its result here.
    Counters::set(KLASS_TRACE_ID_OFFSET, calibrated ? KlassTraceId::offset() : -1);
    _klass_registry.publishCounters();
    TEST_LOG("Raw frame tags: %s", calibrated ? "klass trace id" : "unavailable, lazy mode off");
    if (!calibrated) {
        Log::warn("fjmethodid=lazy: could not locate the JFR class trace ID (a JVM without JFR?); "
                  "preloading jmethodIDs as with fjmethodid=false");
        return false;
    }
    // From here on every redefinition call that starts is tracked; the calls
    // already running are not, so no lazy frame may be sampled before they
    // end.
    __atomic_store_n(&_lazy_used, true, __ATOMIC_SEQ_CST);
    if (!awaitUntrackedRedefinitions(MAX_UNTRACKED_REDEFINITION_WAIT_NS)) {
        Log::warn("fjmethodid=lazy: class redefinitions that started before lazy mode are still running; "
                  "preloading jmethodIDs as with fjmethodid=false for this session");
        return false;
    }
    return true;
}

bool HotspotSupport::enterRedefinitionCall() {
    // Pairs with initLazyResolution(), both sequentially consistent: either
    // this call sees _lazy_used and its classes are marked, or
    // initLazyResolution() sees the count and waits for the call to end.
    __atomic_add_fetch(&_untracked_redefinition_calls, 1, __ATOMIC_SEQ_CST);
    if (__atomic_load_n(&_lazy_used, __ATOMIC_SEQ_CST)) {
        __atomic_sub_fetch(&_untracked_redefinition_calls, 1, __ATOMIC_SEQ_CST);
        return false;
    }
    return true;
}

void HotspotSupport::exitRedefinitionCall(bool untracked) {
    if (untracked) {
        __atomic_sub_fetch(&_untracked_redefinition_calls, 1, __ATOMIC_SEQ_CST);
    }
}

bool HotspotSupport::awaitUntrackedRedefinitions(u64 max_wait_ns) {
    u64 deadline = OS::nanotime() + max_wait_ns;
    while (__atomic_load_n(&_untracked_redefinition_calls, __ATOMIC_SEQ_CST) != 0) {
        if (OS::nanotime() >= deadline) {
            return false;
        }
        OS::sleep(1000000);  // 1 ms
    }
    return true;
}

bool HotspotSupport::lazyFrameTag(const VMMethod* method, uint32_t* tag) {
    uint64_t id;
    if (!KlassTraceId::read<DIRECT_ACCESS>(method->holderOrNull<DIRECT_ACCESS>(), &id)) {
        return false;
    }
    *tag = TRACE_ID_TAG | ((uint32_t)id & TAG_VALUE_MASK);
    return true;
}

bool HotspotSupport::isInstanceClass(jvmtiEnv *jvmti, jclass klass) {
    jint status = 0;
    // GetClassStatus also returns JVMTI_ERROR_INVALID_CLASS for an object
    // that is not a class.
    return klass != nullptr && jvmti->GetClassStatus(klass, &status) == JVMTI_ERROR_NONE &&
           (status & (JVMTI_CLASS_STATUS_ARRAY | JVMTI_CLASS_STATUS_PRIMITIVE)) == 0;
}

// JVMTI allows RedefineClasses/RetransformClasses with a Java exception
// pending, but JNI forbids most calls then. The redefinition hooks set such an
// exception aside while they work, and throw it again before the original
// function runs or returns to its caller.
class PendingExceptionScope {
    JNIEnv* _jni;
    jthrowable _pending;

public:
    explicit PendingExceptionScope(JNIEnv* jni) : _jni(jni), _pending(jni->ExceptionOccurred()) {
        if (_pending != nullptr) {
            _jni->ExceptionClear();
        }
    }
    ~PendingExceptionScope() {
        if (_pending != nullptr) {
            _jni->ExceptionClear();
            _jni->Throw(_pending);
            _jni->DeleteLocalRef(_pending);
        }
    }
    PendingExceptionScope(const PendingExceptionScope&) = delete;
    PendingExceptionScope& operator=(const PendingExceptionScope&) = delete;
};

void HotspotSupport::beforeClassRedefinition(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass) {
    // Before lazy mode there is nothing to mark for; a call that is still
    // running when lazy mode starts holds up that start instead
    // (enterRedefinitionCall()).
    if (!__atomic_load_n(&_lazy_used, __ATOMIC_ACQUIRE) || !isInstanceClass(jvmti, klass)) {
        return;
    }
    PendingExceptionScope pending(jni);
    // The hook may receive another agent's global reference of the class.
    // Re-resolve it into a fresh local reference through JNI so the mirror
    // read in fromJavaClass_or_null() sees a plain handle slot regardless of
    // how the caller's reference is encoded. Allocation failure falls through
    // to the untracked safeguard below: the call is still forwarded to JVMTI.
    jclass mirror = reinterpret_cast<jclass>(jni->NewLocalRef(klass));
    // Only redefined classes are registered, so the mark has a place to live.
    // An entry stays after a call JVMTI rejects (without a lasting mark), and
    // is purged when the table next grows after its class is unloaded.
    const void* vm_klass = mirror == nullptr
        ? nullptr
        : VMKlass::fromJavaClass_or_null(mirror);
    if (mirror != nullptr) {
        jni->DeleteLocalRef(mirror);
    }
    if (vm_klass != nullptr && _klass_registry.add(jni, vm_klass, klass) &&
        _klass_registry.beginRedefinition(vm_klass)) {
        Counters::increment(KLASS_REGISTRY_REDEFINITIONS_MARKED);
    } else {
        // Nothing can tell this class's frames apart any more, so refuse
        // every lazy frame from now on. Deliberately never reset: raw frames
        // sampled before the redefinition can outlive any session boundary.
        Counters::increment(KLASS_REGISTRY_ADD_FAILED);
        // Sequentially consistent, pairing with the fence in resolveLazily():
        // a resolution that misses this store read everything before it.
        __atomic_store_n(&_redefinitions_untracked, true, __ATOMIC_SEQ_CST);
    }
}

void HotspotSupport::afterClassRedefinition(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass, bool succeeded) {
    if (!__atomic_load_n(&_lazy_used, __ATOMIC_ACQUIRE) || !isInstanceClass(jvmti, klass)) {
        return;
    }
    PendingExceptionScope pending(jni);
    // See beforeClassRedefinition(): resolve through a fresh local reference
    // first, the caller's reference may be a tagged global handle.
    jclass mirror = reinterpret_cast<jclass>(jni->NewLocalRef(klass));
    // The caller holds `klass` throughout the call, so the class cannot have
    // been unloaded, and its Klass* still names the entry begin marked. A
    // null mirror (handle allocation failure) skips the end: the begin/end
    // counter can then go unbalanced, which fails safe by over-refusing that
    // class's raw frames.
    _klass_registry.endRedefinition(
        mirror == nullptr ? nullptr : VMKlass::fromJavaClass_or_null(mirror), succeeded);
    if (mirror != nullptr) {
        jni->DeleteLocalRef(mirror);
    }
    // The class's raw frames are refused from now on, so give its later
    // frames jmethodIDs. After a failed call nothing changed: its frames
    // stay raw and resolvable.
    if (succeeded && JVMSupport::getLoadState() == JVMSupport::Lazy_loaded) {
        loadMethodIDsIfNeededImpl(jvmti, jni, klass, true /* load all */);
    }
}

bool HotspotSupport::registerClass(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass) {
    // Nothing to do at ClassPrepare: each dump pins the classes it resolves
    // frames of (beginDump()).
    return true;
}

bool HotspotSupport::isDumpClass(const void* klass, jclass* out_mirror) {
    if (out_mirror != nullptr) {
        *out_mirror = nullptr;
    }
    if (_dump_classes == nullptr) {
        buildDumpClasses();
    }
    if (_dump_classes == nullptr || klass == nullptr) {
        return false;
    }
    size_t mask = _dump_classes_capacity - 1;
    for (size_t i = klassSlot(klass, _dump_classes_capacity); ; i = (i + 1) & mask) {
        if (_dump_classes[i] == klass) {
            if (out_mirror != nullptr && _dump_class_mirrors != nullptr) {
                *out_mirror = _dump_class_mirrors[i];
            }
            return true;
        }
        if (_dump_classes[i] == nullptr) {
            return false;
        }
    }
}

void HotspotSupport::beginDump(JNIEnv* jni, const jclass* classes, int count) {
    endDump();
    if (!__atomic_load_n(&_lazy_used, __ATOMIC_ACQUIRE) || classes == nullptr || count <= 0) {
        return;
    }
    _dump_jclasses = classes;
    _dump_jclass_count = count;
}

void HotspotSupport::buildDumpClasses() {
    if (_dump_jclasses == nullptr) {
        return;  // not in a dump
    }
    u64 start = OS::nanotime();
    const int count = _dump_jclass_count;
    size_t capacity = 1024;
    while (capacity < (size_t)count * 2) {
        capacity <<= 1;
    }
    // mmap rather than malloc: at hundreds of thousands of classes this is
    // megabytes, allocated and freed every dump, which would fragment the
    // malloc arenas. Zero-filled.
    const void** table = (const void**)OS::safeAlloc(capacity * sizeof(const void*));
    if (table == nullptr) {
        _dump_jclasses = nullptr;  // every lazy frame of this dump resolves as unknown
        return;
    }
    // JDK 11-16 only: resolveLazily() queries JVMTI GetClassSignature() on the
    // mirror of every VM anonymous class it resolves, for its exact signature.
    jclass* mirrors = nullptr;
    if (VM::hotspot_version() >= 11 && VM::hotspot_version() <= 16) {
        mirrors = (jclass*)OS::safeAlloc(capacity * sizeof(jclass));
        if (mirrors == nullptr) {
            // The table still works; anonymous classes fall back to the
            // /0x<addr> name suffix.
            Counters::increment(LAZY_DUMP_MIRRORS_UNAVAILABLE);
        }
    }
    size_t mask = capacity - 1;
    long long beyond_tag_range = 0;
    for (int c = 0; c < count; c++) {
        // fromJavaClass_or_null() skips classes it cannot read safely; a
        // skipped class just leaves its lazy frames unknown.
        const void* klass = VMKlass::fromJavaClass_or_null(_dump_jclasses[c]);
        if (klass == nullptr) {
            continue;
        }
        uint64_t trace_id;
        if (KlassTraceId::read<SAFE_ACCESS>(klass, &trace_id) && trace_id > TAG_VALUE_MASK) {
            beyond_tag_range++;
        }
        for (size_t i = klassSlot(klass, capacity); ; i = (i + 1) & mask) {
            if (table[i] == klass) {
                break;
            }
            if (table[i] == nullptr) {
                table[i] = klass;
                if (mirrors != nullptr) {
                    mirrors[i] = _dump_jclasses[c];
                }
                break;
            }
        }
    }
    // Two classes' 25-bit trace-ID tags can only collide once their IDs are at
    // least 2^25 apart, so while no loaded class has an ID this large no stale
    // frame can be matched to a newer class by its tag.
    Counters::set(KLASS_TRACE_ID_BEYOND_TAG_RANGE, beyond_tag_range);
    Counters::set(LAZY_DUMP_CLASSES, count);
    Counters::set(LAZY_DUMP_PIN_NS, (long long)(OS::nanotime() - start));
    _dump_classes_capacity = capacity;
    _dump_classes = table;
    _dump_class_mirrors = mirrors;
}

void HotspotSupport::endDump() {
    if (_dump_classes != nullptr) {
        OS::safeFree(_dump_classes, _dump_classes_capacity * sizeof(const void*));
    }
    if (_dump_class_mirrors != nullptr) {
        OS::safeFree(_dump_class_mirrors, _dump_classes_capacity * sizeof(jclass));
    }
    _dump_classes = nullptr;
    _dump_class_mirrors = nullptr;
    _dump_classes_capacity = 0;
    _dump_jclasses = nullptr;
    _dump_jclass_count = 0;
}

ResolvedMethod::ResolvedMethod() :
  _long_method_name(nullptr),
  _long_method_signature(nullptr),
  _long_klass_name(nullptr),
  _line_number_table(nullptr),
  _line_number_table_size(0),
  _is_thread_run(false),
  _is_hidden_class(false),
  _has_authoritative_hidden_class(false),
  _is_anonymous_class(false) {
  _method_name[0] = '\0';
  _method_signature[0] = '\0';
  _klass_name[0] = '\0';
}

void ResolvedMethod::release() {
  // Must be idempotent: resolve()'s fault-recovery path calls this explicitly
  // (siglongjmp bypasses ~ResolvedMethod()), and the destructor runs it again
  // on the same object later. Nulling out each pointer after freeing makes
  // the second call a no-op instead of a double free.
  if (_long_method_name != nullptr) {
    free(_long_method_name);
    _long_method_name = nullptr;
  }
  if (_long_method_signature != nullptr) {
    free(_long_method_signature);
    _long_method_signature = nullptr;
  }
  if (_long_klass_name != nullptr) {
    free(_long_klass_name);
    _long_klass_name = nullptr;
  }
  if (_line_number_table != nullptr) {
    free(_line_number_table);
    _line_number_table = nullptr;
  }
  _line_number_table_size = 0;
  _is_thread_run = false;
  _is_hidden_class = false;
  _has_authoritative_hidden_class = false;
  _is_anonymous_class = false;
}

bool ResolvedMethod::setName(char* short_name, char* volatile& long_name, size_t short_limit, VMSymbol* sym) {
  unsigned len = sym->length();  // raw u2 deref; PC stays inside this library
  // A method name, descriptor or class name is never empty; 0 means the Symbol
  // slot has been recycled. `>=` leaves room for the NUL.
  if (len == 0 || len >= MAX_SYMBOL_LEN) {
    return false;
  }

  char* dest = short_name;
  if (len >= short_limit) {
    long_name = (char*)malloc(len + 1);
    if (long_name == nullptr) {
        return false;   // caller bumps METHOD_RESOLVE_SYMBOL_UNREADABLE
    }
    dest = long_name;
  }

  if (SafeAccess::safeCopy(dest, sym->body(), len)) {
    dest[len] = '\0';
    return true;
  } else {
    return false;
  }
}

bool ResolvedMethod::setMethodName(VMSymbol* sym) {
  return setName(_method_name, _long_method_name, MAX_METHOD_NAME_LEN, sym);
}

bool ResolvedMethod::setMethodSignature(VMSymbol* sym) {
  return setName(_method_signature, _long_method_signature, MAX_SIGNATURE_LEN, sym);
}

bool ResolvedMethod::setKlassName(VMSymbol* sym) {
  return setName(_klass_name, _long_klass_name, MAX_KLASS_NAME_LEN, sym);
}

bool ResolvedMethod::setKlassNameStr(const char* name, size_t len) {
  if (len == 0 || len >= MAX_SYMBOL_LEN) {
    return false;
  }
  char* dest = _klass_name;
  if (len >= MAX_KLASS_NAME_LEN) {
    dest = static_cast<char*>(malloc(len + 1));
    if (dest == nullptr) {
      return false;
    }
  }
  memcpy(dest, name, len);
  dest[len] = '\0';
  if (dest != _klass_name) {
    free(_long_klass_name);
    _long_klass_name = dest;
  } else {
    free(_long_klass_name);
    _long_klass_name = nullptr;
  }
  return true;
}

void ResolvedMethod::useHiddenClassSignatureName() {
  char* name = _long_klass_name != nullptr ? _long_klass_name : _klass_name;
  JVMSupport::normalizeHiddenClassName(name, strlen(name));
}

bool ResolvedMethod::useAnonymousClassSignatureName(const void* klass) {
  char suffix[32];
  int suffix_len = snprintf(
      suffix, sizeof(suffix), "/0x%0*" PRIxPTR,
      static_cast<int>(sizeof(uintptr_t) * 2),
      reinterpret_cast<uintptr_t>(klass));
  if (suffix_len <= 0 || static_cast<size_t>(suffix_len) >= sizeof(suffix)) {
    return false;
  }
  const char* current = _long_klass_name != nullptr ? _long_klass_name : _klass_name;
  size_t current_len = strlen(current);
  size_t total_len = current_len + static_cast<size_t>(suffix_len);
  if (_long_klass_name == nullptr && total_len < MAX_KLASS_NAME_LEN) {
    memcpy(_klass_name + current_len, suffix, static_cast<size_t>(suffix_len) + 1);
    return true;
  }
  char* grown = static_cast<char*>(malloc(total_len + 1));
  if (grown == nullptr) {
    return false;
  }
  memcpy(grown, current, current_len);
  memcpy(grown + current_len, suffix, static_cast<size_t>(suffix_len) + 1);
  char* old = _long_klass_name;
  _long_klass_name = grown;
  free(old);
  return true;
}

// Compares a Symbol's contents with `expected` without touching the Symbol
// memory through libc (a fault inside memcmp() would have a pc outside this
// library and could not be recovered).
static bool symbolEquals(VMSymbol* sym, const char* expected, size_t expected_len) {
  static constexpr size_t MAX_COMPARE_LEN = 64;
  assert(expected_len <= MAX_COMPARE_LEN);
  if (sym == nullptr || sym->length() != expected_len) {
    return false;
  }
  char buf[MAX_COMPARE_LEN];
  return SafeAccess::safeCopy(buf, sym->body(), expected_len) &&
         memcmp(buf, expected, expected_len) == 0;
}

// Authoritative hidden/anonymous check via HotSpot VMStructs: JDK 15-23 reads
// Klass::_access_flags (JVM_ACC_IS_HIDDEN_CLASS; JDK 15-16 also treats VM
// anonymous classes as hidden); JDK 11-16 reads InstanceKlass::_misc_flags
// (InstanceKlass only). Returns false when it cannot decide (read failure),
// so callers keep the name fallback.
static bool tryIsHiddenKlass(VMKlass* klass, bool* out) {
  if (klass == nullptr) {
    return false;
  }
  int version = VM::hotspot_version();
  if (version >= 15 && version <= 23) {
    uint32_t flags = 0;
    if (!klass->accessFlags(&flags)) {
      return false;
    }
    if ((flags & JVM_ACC_IS_HIDDEN_CLASS) != 0) {
      *out = true;
      return true;
    }
    if (version <= 16) {
      // JDK 15-16: Unsafe.defineAnonymousClass classes carry no hidden access
      // flag; their _misc_is_unsafe_anonymous bit marks them. An unreadable
      // bit leaves the status unknown: claiming an authoritative false would
      // suppress the name fallback and could leave an anonymous frame visible.
      bool anonymous = false;
      if (!klass->isAnonymous(&anonymous)) {
        return false;
      }
      *out = anonymous;
      return true;
    }
    *out = false;
    return true;
  }
  if (version >= 11 && version <= 14) {
    return klass->isAnonymous(out);
  }
  return false;
}

bool HotspotSupport::tryIsHiddenClass(JNIEnv* jni, jclass cls, bool* out) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  int version = VM::hotspot_version();
  if (version < 11 || version > 23) {
    return false;
  }
  return tryIsHiddenKlass(VMKlass::fromJavaClass_or_null(cls), out);
}

// Whether `klass` is java.lang.Thread or one of its subclasses, by walking
// the Klass::_super chain. Unknown (no _super offset) is reported as false.
static bool isThreadSubclass(VMKlass* klass) {
  static const char THREAD_CLASS[] = "java/lang/Thread";
  // Real hierarchies are far shallower; the cap only guards against a cycle
  // in stale metadata.
  static constexpr int MAX_DEPTH = 64;
  for (int depth = 0; klass != nullptr && depth < MAX_DEPTH; depth++) {
    if (symbolEquals(klass->name<DIRECT_ACCESS>(), THREAD_CLASS, sizeof(THREAD_CLASS) - 1)) {
      return true;
    }
    klass = klass->super_or_null<DIRECT_ACCESS>();
  }
  return false;
}

// Decodes the method's compressed line number table into a malloc'd
// jvmtiLineNumberEntry array, the same shape JVMTI GetLineNumberTable()
// produces. Returns false only if the table is present but implausible (a
// bci past the bytecode or too many entries), i.e. the metadata is stale; a
// method without a table returns true with no table attached.
static bool readLineNumberTable(VMConstMethod* const_method,
                                jvmtiLineNumberEntry* volatile& table, volatile int& table_size) {
  const unsigned char* compressed = const_method->compressedLineNumberTable();
  if (compressed == nullptr) {
    return true;
  }
  int code_size = const_method->codeSize();

  // Pass 1: validate and count, so the second pass can fill an exactly-sized
  // buffer. The bound is the one HotSpot's own ConstMethod::verify_on()
  // checks every entry against (bci <= code_size).
  int count = 0;
  VMLineNumberStream counter(compressed);
  while (counter.readPair()) {
    if (counter.bci() < 0 || counter.bci() > code_size ||
        ++count > ResolvedMethod::MAX_LINE_NUMBER_TABLE_ENTRIES) {
      return false;
    }
  }
  if (count == 0) {
    return true;
  }

  jvmtiLineNumberEntry* entries = (jvmtiLineNumberEntry*)malloc((size_t)count * sizeof(jvmtiLineNumberEntry));
  if (entries == nullptr) {
    Counters::increment(LINE_NUMBER_TABLE_ALLOC_FAILED);
    return true;  // keep the names; the frame just has no line numbers
  }
  // Owned by the ResolvedMethod from here on, so a fault in pass 2 still frees it.
  table = entries;

  // Pass 2 checks every entry again and that the stream still ends after
  // `count` of them: if it changed between the passes, the metadata is stale.
  VMLineNumberStream reader(compressed);
  for (int i = 0; i < count; i++) {
    if (!reader.readPair() || reader.bci() < 0 || reader.bci() > code_size) {
      return false;
    }
    entries[i].start_location = (jlocation)reader.bci();
    entries[i].line_number = (jint)reader.line();
  }
  if (reader.readPair()) {
    return false;
  }
  table_size = count;
  return true;
}

// Every step is a raw *(void**)(this + offset) whose target may have been
// freed by GC, class unloading or redefinition since the sample was taken, so
// this must run under protectedWalk(). It contains no JNI and no JVMTI, so the
// whole protected region stays inside this library, where
// Profiler::checkFault() can recover. Allocations it makes are owned by
// `result` as soon as they are made, so the landing pad can free them.
bool HotspotSupport::readMethod(const void* method, ResolvedMethod* result,
                                bool append_anon_suffix) {
  VMMethod* vm_method = VMMethod::cast_or_null<DIRECT_ACCESS>(method);
  if (vm_method == nullptr) {
    return false;
  }

  VMConstMethod* const_method = vm_method->constMethod_or_null<DIRECT_ACCESS>();
  if (const_method == nullptr) {
    return false;
  }

  VMConstantPool* const_pool = const_method->constants_or_null<DIRECT_ACCESS>();
  if (const_pool == nullptr) {
    return false;
  }

  VMSymbol* name_sym = const_method->name<DIRECT_ACCESS>();
  VMSymbol* sig_sym = const_method->signature<DIRECT_ACCESS>();
  VMKlass* klass = const_pool->holder_or_null<DIRECT_ACCESS>();

  if (name_sym == nullptr || sig_sym == nullptr || klass == nullptr) {
    return false;
  }

  VMSymbol* klass_sym = klass->name<DIRECT_ACCESS>();
  if (klass_sym == nullptr) {
    return false;
  }

  if (!result->setMethodName(name_sym) || !result->setMethodSignature(sig_sym) || !result->setKlassName(klass_sym)) {
    Counters::increment(METHOD_RESOLVE_SYMBOL_UNREADABLE);
    return false;
  }
  bool vm_hidden = false;
  bool has_vm_hidden = tryIsHiddenKlass(klass, &vm_hidden);
  int version = VM::hotspot_version();
  // JDK 11-16 VM anonymous classes (Unsafe.defineAnonymousClass and, pre-15,
  // every VM-generated class): their raw Klass::_name carries no per-class
  // suffix (ClassFileParser::mangle_hidden_class_name runs only for hidden
  // classes), so classes sharing it collide in _classes unless a suffix is
  // appended. The exact JVMTI-reported signature is applied in resolveLazily();
  // here it is only detected.
  bool vm_anonymous = false;
  bool has_vm_anonymous = false;
  if (version >= 11 && version <= 16) {
    has_vm_anonymous = klass->isAnonymous(&vm_anonymous);
  }
  // Match JVMTI GetClassSignature(): JDK 15+ hidden-class names replace
  // "+0x" with ".0x" (ClassFileParser::mangle_hidden_class_name). On JDK
  // 24+ the access flag is not exported, so the name shape is the only
  // signal and the JVMTI class pass produces the dot form; on 15-23 the
  // flags are readable, so an unreadable verdict leaves the name untouched
  // rather than renaming a possibly ordinary class. JDK 11-16 VM anonymous
  // classes append a per-class suffix instead (the exact JVMTI-reported
  // signature is applied in resolveLazily(); this is the partial-mode
  // fallback).
  if (append_anon_suffix && vm_anonymous) {
    if (!result->useAnonymousClassSignatureName(klass)) {
      Counters::increment(METHOD_RESOLVE_SYMBOL_UNREADABLE);
      return false;
    }
  } else if (version >= 15 &&
             (version >= 24 || (has_vm_hidden && vm_hidden))) {
    result->useHiddenClassSignatureName();
  }
  result->_is_anonymous_class = has_vm_anonymous && vm_anonymous;
  result->_has_authoritative_hidden_class = has_vm_hidden;
  if (has_vm_hidden) {
    result->_is_hidden_class = vm_hidden;
  } else if (result->_is_anonymous_class) {
    result->_is_hidden_class = true;
  } else {
    const char* kname = result->klassName();
    result->_is_hidden_class = JVMSupport::isHiddenClassName(kname, strlen(kname));
  }

  if (strcmp(result->methodName(), "run") == 0 && strcmp(result->methodSignature(), "()V") == 0) {
    result->_is_thread_run = isThreadSubclass(klass);
  }

  if (!readLineNumberTable(const_method, result->_line_number_table, result->_line_number_table_size)) {
    Counters::increment(LINE_NUMBER_TABLE_UNREADABLE);
    return false;
  }
  return true;
}

// fjmethodid=lazy counterpart of readMethod(), under the same protection.
// Reads only what resolveLazily() needs to decide whether the Method* is
// still live: its holder Klass* and its idnum. Both come out of metadata that
// may have been freed and reused, so they are lookup keys, not facts --
// resolveLazily() validates them against a pinned class before anything else
// is read from the Method*.
static bool readMethodHolder(const void* method, VMMethod** out_vm_method,
                             const void** out_holder, int* out_idnum) {
  VMMethod* vm_method = VMMethod::cast_or_null<DIRECT_ACCESS>(method);
  if (vm_method == nullptr) {
    return false;
  }
  // The same constMethod -> constants -> pool holder walk the sampler does
  // when it tags the frame (lazyFrameTag()).
  const void* holder = vm_method->holderOrNull<DIRECT_ACCESS>();
  VMConstMethod* const_method = vm_method->constMethod_or_null<DIRECT_ACCESS>();
  if (holder == nullptr || const_method == nullptr) {
    return false;
  }
  *out_vm_method = vm_method;
  *out_holder = holder;
  *out_idnum = const_method->idnum();
  return true;
}

// Runs `walk` -- a metadata walk that may fault -- with a landing pad, and
// returns its result, or false if it faulted. On false, `result` is released,
// including anything `walk` allocated before a fault.
//
// Runs on the dump thread, not in a signal handler. Chained via JmpCtxScope:
// the dump thread can be interrupted by a sampling signal whose walkVM()
// installs its own context, so the previous landing pad must be reinstated on
// every exit path from this frame. No JNI or JVMTI may run inside `walk`: a
// fault in libjvm.so is not recoverable (checkFault() only recovers pcs in this
// library), and a fault in one of our own JVMTI callbacks it triggered would
// siglongjmp out of the callback with JVM locks held.
template <typename Walk>
static bool protectedWalk(ProfiledThread* prof_thread, ResolvedMethod& result, Walk walk) {
  bool ok = false;
  {
    sigjmp_buf crash_protection_ctx;
    JmpCtxScope jmp_scope(prof_thread);
    // The savemask is CRASH_PROTECTION_SAVEMASK; restore() below reapplies the mask
    // on macOS (see guards.h).
    if (sigsetjmp(crash_protection_ctx, ::CRASH_PROTECTION_SAVEMASK) != 0) {
      // checkFault() does a siglongjmp from inside segvHandler, bypassing
      // segvHandler's SignalHandlerScope destructor. Compensate, then restore()
      // the landing pad and mask before touching anything that could fault again.
      SIGNAL_HANDLER_UNWIND_AFTER_LONGJMP();
      jmp_scope.restore();
      result.release();
      Counters::increment(METHOD_RESOLVE_FAULT_RECOVERED);
      return false;
    }
    jmp_scope.install(&crash_protection_ctx);
    ok = walk();
  }
  if (!ok) {
    result.release();
  }
  return ok;
}

// Partial mode reaches here for classes it did not preload (those of the
// boot, platform and application loaders, which are never unloaded) and for
// methods a class's jmethodID cache does not cover after a redefinition;
// lazy mode reaches here for every class without a jmethodID and resolves it
// against the classes the current dump pins.
bool HotspotSupport::resolve(const void* tagged_method, int bci, ResolvedMethod& result) {
  assert(VM::isHotspot());
  NO_INJECTION_ASSERT(tagged_method != nullptr);
  // fillJavaFrame stores the sentinel without the raw flag, so this should
  // never reach the raw-pointer resolve path. Report it as unresolved so the
  // dump thread serializes it as the shared unknown method.
  if ((jmethodID)tagged_method == JMETHODID_NOT_WALKABLE) {
    return false;
  }
  // The frame says which mode sampled it, whatever mode the profiler is in
  // now: a lazy-mode frame (tag-kind bit set) carries the holder's trace ID,
  // a partial-mode frame is a plain Method*.
  const uint32_t tag = FrameType::rawTag(bci, tagged_method);
  const bool lazy = (tag & TRACE_ID_TAG) != 0;
  const void* method = rawFrameMethod(bci, tagged_method);

  // The Method* was captured at sample time; GC or class unloading may have
  // freed the metadata since, so every dereference can fault and runs under
  // protectedWalk(). acquireCurrent() rather than current() because
  // JNI_OnUnload reaches Profiler::stop() without priming TLS.
  ProfiledThread* prof_thread = ProfiledThread::acquireCurrent();
  if (prof_thread == nullptr) {
    // No landing pad available, so refuse to touch metadata that may be stale
    // rather than risk crashing. Reached only on an unprimed shutdown path or
    // when the thread-local pool is exhausted.
    Counters::increment(SAMPLES_DROPPED_THREAD_LOCAL);
    return false;
  }

  if (!lazy) {
    // A redefinition can free a replaced Method* and reuse its memory, and
    // partial mode keeps no redefinition marks to tell, so such a frame may
    // resolve to the method now at that address.
    return protectedWalk(prof_thread, result, [&] { return readMethod(method, &result); });
  }
  VMMethod* vm_method = nullptr;
  const void* holder = nullptr;
  int idnum = -1;
  if (!protectedWalk(prof_thread, result,
                     [&] { return readMethodHolder(method, &vm_method, &holder, &idnum); })) {
    Counters::increment(METHOD_RESOLVE_LAZY_UNREADABLE);
    return false;
  }
  return resolveLazily(prof_thread, vm_method, holder, idnum, tag & TAG_VALUE_MASK, result);
}
// Replaces the resolved klass name with the one JVMTI GetClassSignature()
// reports for `mirror` (InstanceKlass::signature_name(), e.g. "Lapp/Work/123;"
// stripped to "app/Work/123"). Runs on the dump thread, outside crash
// protection -- no VM memory is dereferenced, only JVMTI-allocated strings.
// Returns false (keeping the caller's name) when JVMTI cannot provide a
// usable signature.
static bool overrideWithJVMTISignature(jvmtiEnv* jvmti, jclass mirror,
                                       ResolvedMethod& result) {
  char* sig = nullptr;
  char* generic = nullptr;
  jvmtiError err = jvmti->GetClassSignature(mirror, &sig, &generic);
  bool ok = err == JVMTI_ERROR_NONE && sig != nullptr;
  size_t len = 0;
  if (ok) {
    len = strlen(sig);
    ok = len >= 3 && sig[0] == 'L' && sig[len - 1] == ';';
  }
  if (ok) {
    ok = result.setKlassNameStr(sig + 1, len - 2);
  }
  if (sig != nullptr) {
    jvmti->Deallocate(reinterpret_cast<unsigned char*>(sig));
  }
  if (generic != nullptr) {
    jvmti->Deallocate(reinterpret_cast<unsigned char*>(generic));
  }
  return ok;
}

// Runs on the dump thread between beginDump() and endDump(), so every class in
// _dump_classes stays loaded throughout. Nothing here dereferences vm_method
// until its holder is confirmed to be one of those classes and the method one
// of the holder's current methods; only the readMethod() call needs the
// landing pad, for a concurrent redefinition.
bool HotspotSupport::resolveLazily(ProfiledThread* prof_thread, VMMethod* vm_method,
                                   const void* holder, int idnum, uint32_t trace_id_bits,
                                   ResolvedMethod& result) {
  jclass mirror = nullptr;
  if (!isDumpClass(holder, &mirror)) {
    // The class was unloaded after the sample was taken, or `holder` was read
    // from a freed Method* and is garbage.
    Counters::increment(METHOD_RESOLVE_LAZY_UNLOADED);
    return false;
  }
  if (__atomic_load_n(&_redefinitions_untracked, __ATOMIC_ACQUIRE) ||
      _klass_registry.isRedefined(VM::jni(), holder)) {
    // The Method* may have been freed and reused within the class.
    Counters::increment(METHOD_RESOLVE_LAZY_REDEFINED);
    return false;
  }

  uint64_t trace_id = 0;
  if (!KlassTraceId::read<SAFE_ACCESS>(holder, &trace_id) || ((uint32_t)trace_id & TAG_VALUE_MASK) != trace_id_bits) {
    // The class at `holder` is a different load than the one sampled: its
    // memory was taken over after the sample.
    Counters::increment(METHOD_RESOLVE_LAZY_STALE);
    return false;
  }
  bool resolved = false;
  // A miss means the Method* was freed (and possibly its memory reused), or
  // it is an old version replaced by a redefinition. containsMethod() reads
  // through SafeAccess: the pinned class stays alive, but a concurrent
  // redefinition can free its old methods array and Method*s.
  bool not_scanned = false;
  if (!VMKlass::cast_raw(holder)->containsMethod<SAFE_ACCESS>(vm_method, idnum, &not_scanned)) {
    Counters::increment(not_scanned ? METHOD_RESOLVE_LAZY_CLASS_TOO_LARGE : METHOD_RESOLVE_LAZY_NOT_CURRENT);
  } else {
    // While the class is pinned its metadata stays allocated, except what a
    // concurrent redefinition frees; protectedWalk() covers that case, and
    // the mark check below rejects whatever it read.
    resolved = protectedWalk(prof_thread, result, [&] {
      // The exact JVMTI signature (if any) is applied below; do not append
      // the /0x<addr> fallback here.
      return readMethod(vm_method, &result, /*append_anon_suffix=*/false);
    });
  }
  // The class is marked before a redefinition swaps its methods. If the mark
  // is still absent now, every read above happened before that swap, so the
  // Method* we validated was the class's own; otherwise we cannot tell. A
  // redefinition that could not be marked sets _redefinitions_untracked
  // instead, so that is checked again too. The fence keeps the metadata reads
  // above from being reordered past that load.
  if (resolved) {
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
  }
  if (resolved && (__atomic_load_n(&_redefinitions_untracked, __ATOMIC_SEQ_CST) ||
                   _klass_registry.isRedefined(VM::jni(), holder))) {
    result.release();
    Counters::increment(METHOD_RESOLVE_LAZY_REDEFINED);
    return false;
  }
  if (resolved && result._is_anonymous_class) {
    // JDK 11-16 VM anonymous class: name it exactly as JVMTI
    // GetClassSignature() reports it (InstanceKlass::signature_name(),
    // e.g. "Lapp/Work/123;" stripped to "app/Work/123"), so lazy-mode
    // frames match the JVMTI-sourced class records and two anonymous
    // classes sharing Klass::_name stay distinct. JVMTI runs outside the
    // protected walk; the class is pinned for the whole dump.
    bool named = false;
    if (mirror != nullptr) {
      named = overrideWithJVMTISignature(VM::jvmti(), mirror, result);
    }
    if (!named) {
      resolved = result.useAnonymousClassSignatureName(holder);
    }
    if (resolved) {
      result._is_hidden_class = true;
      result._has_authoritative_hidden_class = true;
    } else {
      Counters::increment(METHOD_RESOLVE_SYMBOL_UNREADABLE);
    }
  }
  if (resolved) {
    Counters::increment(METHOD_RESOLVE_LAZY_RESOLVED);
    // For CI only: LazyTraceIdJfrValidationTest compares this with the class
    // ID JFR records for the same class.
    TEST_LOG("Lazy resolution of %s, trace id %llu", result.klassName(), (unsigned long long)trace_id);
  }
  return resolved;
}
