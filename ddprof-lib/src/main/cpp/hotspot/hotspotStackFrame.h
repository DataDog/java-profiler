/*
 * Copyright The async-profiler authors
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _HOTSPOT_HOTSPOTSTACKFRAME_H
#define _HOTSPOT_HOTSPOTSTACKFRAME_H

#include "counters.h"
#include "stackFrame.h"
#include "hotspot/vmStructs.h"

// AArch64-only precomputed stub unwind metadata (hotspot/stubUnwindInfo.h);
// always null on other architectures, where the definition never exists and
// the pointer is only ever defaulted.
class StubUnwindInfo;

class HotspotStackFrame : public StackFrame {
public:
    explicit HotspotStackFrame(void* ucontext): StackFrame(ucontext) {
    }

    class RegisterSnapshot : public StackFrame::RegisterSnapshot {
        private:
            // volatile: saveJavaAnchor() mutates these (called from
            // getJavaTraceAsync(), reached through
            // HotspotSupport::withUcontextFaultRecovery()'s work(ctx_snapshot))
            // between that function's sigsetjmp() and a possible siglongjmp()
            // out of a recovered fault; restore() then reads them back at the
            // landing pad to decide whether/how to restore the JavaThread
            // anchor. Per the setjmp/longjmp rules (C11 7.13.2.1p3, inherited
            // by C++), a non-volatile automatic local modified in that window
            // has an indeterminate value after longjmp -- the same hazard
            // ResolvedMethod::_long_method_name (hotspotSupport.h) guards
            // against for an analogous fault-recovery readback.
            VMJavaFrameAnchor* volatile _anchor;
            const void* volatile        _anchor_pc;
        public:
            explicit RegisterSnapshot(void* ucontext) : StackFrame::RegisterSnapshot(ucontext),
                _anchor(nullptr), _anchor_pc(nullptr) {
            }

            virtual ~RegisterSnapshot() {
                restore();
            }

            void saveJavaAnchor(VMJavaFrameAnchor* anchor, const void* pc) {
                assert(anchor != nullptr);
                _anchor = anchor;
                _anchor_pc = pc;
            }

            virtual void restore() override {
                StackFrame::RegisterSnapshot::restore();
                if (_anchor != nullptr) {
                    // Safe store, cannot fault
                    bool ret = _anchor->setLastJavaPC<true /*safe store*/>(_anchor_pc);
                    assert(ret && "Failed to restore lastJavaPC");
                    if (!ret) {
                        Counters::increment(ANCHOR_RESTORE_FAILED);
                    }
                    _anchor = nullptr;
                }
        }
    };

    // UNWIND HELPER CONTRACT
    //
    // On success each of these replaces `pc` with the sender's *raw* return
    // address -- the address control returns to, exactly as it sat in the
    // stack slot or the link register. None of them applies the attribution
    // adjustment; that is the caller's decision, because only the caller
    // knows what it is about to do with the address.
    //
    // Returning the raw address on every architecture and every branch lets a
    // caller rely on one meaning without knowing the target. Some consumers
    // need the genuine return address: isContReturnBarrier,
    // isContEntryReturnPc and isEntryFrame compare it for equality against
    // known addresses, so a value already reduced by one never matches.
    // Consumers that symbolize derive the attribution address from the raw one
    // (see attributionPC in stackWalker.inline.h); applying the adjustment
    // inside a helper would make that a second subtraction.
    //
    // unwindHelperContract_ut.cpp pins this.
    //
    // The overloads below without explicit registers write the sender into the
    // real ucontext for an AsyncGetCallTrace retry, which has no WalkPc to
    // apply the attribution adjustment afterwards. On x86_64 HotSpot
    // attributes the recovered caller to the instruction the pc points at, so
    // the raw return address would select the bytecode after the call; step
    // back into the call here. aarch64 passes the raw return address to
    // AsyncGetCallTrace unchanged.
    bool unwindCompiled(VMNMethod* nm) {
        bool ok = unwindCompiled(nm, pc(), sp(), fp());
        return ok && stepIntoCallForAsgct();
    }

    bool unwindStub(instruction_t* entry, const char* name) {
        bool ok = unwindStub(entry, name, pc(), sp(), fp());
        return ok && stepIntoCallForAsgct();
    }

    bool unwindStub(instruction_t* entry, const char* name, const StubUnwindInfo* info) {
        bool ok = unwindStub(entry, name, pc(), sp(), fp(), info);
        return ok && stepIntoCallForAsgct();
    }

    // info carries precomputed per-PC unwind phases for aarch64 runtime stubs
    // (see hotspot/stubUnwindInfo.h); when null or without an applicable
    // phase, the legacy name-based heuristics below apply unchanged. x64
    // ignores it.
    bool unwindStub(instruction_t* entry, const char* name, uintptr_t& pc, uintptr_t& sp,
                    uintptr_t& fp, const StubUnwindInfo* info = nullptr);

    // TODO: this function will be removed once `vm` becomes the default stack walking mode
    bool unwindCompiled(VMNMethod* nm, uintptr_t& pc, uintptr_t& sp, uintptr_t& fp);

    bool unwindPrologue(VMNMethod* nm, uintptr_t& pc, uintptr_t& sp, uintptr_t& fp);
    bool unwindEpilogue(VMNMethod* nm, uintptr_t& pc, uintptr_t& sp, uintptr_t& fp);

    // The enterSpecial fields the decoders below use, read once: decoding every
    // offset of the wrapper then makes no VMStructs reads.
    struct ContinuationEntryCode {
        const char* blob;
        const char* end;
        const char* code;
        const char* entry;
        const char* frame_complete;
        int frame_words;
#ifdef __x86_64__
        const unsigned char* normal_exit; // add rsp of the normal epilogue, or null
        int normal_exit_size;             // bytes from normal_exit through ret
#endif
        explicit ContinuationEntryCode(VMNMethod* nm);
        bool contains(const void* p) const { return p >= blob && p < end; }
        bool validFrameWords() const { return frame_words >= 4 && frame_words <= 256 && (frame_words & 1) == 0; }
    };

    // Stack words from a sampled enterSpecial PC to the carrier SP, or -1 when unknown.
    // Two or more words include the saved FP/PC; fewer leave PC in LR (arm64, 0) or at
    // SP (x64, 1). Only for sampled PCs: a return PC's instruction has not executed.
    static int continuationEntryFrameWords(const ContinuationEntryCode& c, const void* pc);

#ifdef __x86_64__
    struct ContinuationEntryLayout {
        int words;      // words from the current SP to the carrier SP
        bool saved_fp;  // otherwise use the current (possibly unwound) FP
    };

    // Code-only decoding of the generated exception exit. Unlike the ordinary
    // entry layout, its exception spill is not a saved FP. The PC is the last
    // stack word, or (zero words) interrupted RDX. Return-address mode accepts
    // only resolver call returns, never a phase requiring interrupted registers.
    static bool continuationEntryExceptionLayout(const ContinuationEntryCode& c, const void* pc,
                                                 bool return_address, ContinuationEntryLayout& layout);
#endif

#ifdef __aarch64__
    // Temporary SP adjustment from the entry's VM-leaf call, or -1 when a spill is
    // live but its call sequence is unknown. Reads code only, so it also applies to
    // return PCs recovered while unwinding native frames.
    static int continuationEntrySpillWords(const ContinuationEntryCode& c, const void* pc);
    static int continuationEntrySpillWords(VMNMethod* nm, const void* pc) {
        return continuationEntrySpillWords(ContinuationEntryCode(nm), pc);
    }
#endif

    // Decodes only the return-barrier prefix that loads JavaThread::_cont_entry
    // into SP. Called during initialization on a bounded copy of the code.
    // Returns -1 for unknown instructions; the caller must validate the offset
    // against the exported JavaThread size before publishing it to walkers.
    static int continuationEntryThreadOffset(const unsigned char* code, size_t size);

    static bool unwindAtomicStub(const StackFrame& frame, const void*& pc);

private:
    bool stepIntoCallForAsgct() {
#if defined(__x86_64__)
        pc() -= 1;
#endif
        return true;
    }
};

#endif // _HOTSPOT_HOTSPOTSTACKFRAME_H

