/*
 * Copyright The async-profiler authors
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _DWARFSTEP_INLINE_H
#define _DWARFSTEP_INLINE_H

#include "codeCache.h"
#include "dwarf.h"
#include "faultInjection.h"
#include "profiler.h"
#include "safeAccess.h"
#include "signalFrame.h"
#include "stackFrame.h"
#include "stackWalker.inline.h"

// True when the frame's registers describe walk_pc: the sampled leaf, or a context
// restored at a signal frame. Only then may LR-based recovery read frame.link().
inline bool atInterruptedContext(StackFrame& frame, const WalkPc& walk_pc) {
    return !walk_pc.isReturnAddress() && frame.isInterruptedPC(walk_pc.raw());
}

// The LR a Java walk needs at walk_pc: a signal-restored context's own LR, else 0
// (keep the sampled one).
inline uintptr_t restoredLink(StackFrame& frame, const WalkPc& walk_pc, int depth) {
    return depth > 0 && atInterruptedContext(frame, walk_pc) ? frame.link() : 0;
}

// The interrupted frame's registers: the sampled ucontext, or a context restored at
// a signal frame. LR holds a return address only for that frame: once the walk has
// moved off it (or a stub unwind consumed LR), the value belongs to no frame.
struct LeafLink {
    const void* pc;
    uintptr_t sp;
    const void* lr;
    bool valid;

    // nullptr means the walk has no interrupted registers (seeded from
    // callerPC() or a JavaFrameAnchor); a non-null ucontext must be readable.
    static LeafLink fromContext(void* ucontext) {
        if (ucontext == nullptr) {
            return LeafLink{nullptr, 0, nullptr, false};
        }
        StackFrame frame(ucontext);
        // stripPointer: the raw link register carries PAC bits on aarch64.
        return LeafLink{reinterpret_cast<const void*>(frame.pc()), frame.sp(),
                        stripPointer(reinterpret_cast<const void*>(frame.link())), true};
    }

    // True when the walk still stands at the interrupted pc and sp.
    bool owns(const WalkPc& walk_pc, uintptr_t frame_sp) const {
        return valid && !walk_pc.isReturnAddress() && walk_pc.raw() == pc && frame_sp == sp;
    }
};

// One step of the DWARF unwind, shared by StackWalker::walkDwarf and
// HotspotSupport::walkVM.
//
// Advances sp/fp/walk_pc from the current frame to its caller. Returns false
// where the walk must stop -- an unusable CFA rule, an implausible sp or fp,
// or no forward progress -- and true when the caller may record another frame.
// A recognized Linux arm64 signal trampoline also replaces the frame view
// with the interrupted ucontext, preserving its LR and exact PC. Neither
// ucontext is modified.
// Recognized restorers without usable context/CFI, and CFA rules the walker
// cannot follow other than an outermost frame, stop with *truncated set when
// that optional result pointer is available.
// On a false return sp/fp/walk_pc may already have been partly updated; both
// callers stop the walk, so no caller observes that.
//
// always_inline is load-bearing, not an optimisation. AddressSanitizer
// instruments per function *after* inlining, so an inlined body takes its
// caller's sanitizer attribute: walkVM is no_sanitize("address") because it
// reads arbitrary stack memory while sampling, walkDwarf is deliberately
// instrumented, and both have been that way since before the two were split
// apart. Left out of line, this body would carry one attribute for both --
// either dropping walkDwarf's instrumentation or adding to walkVM the
// instrumentation it exists to avoid.
__attribute__((always_inline))
inline bool advanceDwarfFrame(WalkPc& walk_pc, uintptr_t& sp, uintptr_t& fp,
                              uintptr_t bottom, LeafLink& leaf, StackFrame& frame,
                              Profiler* profiler, bool* truncated = nullptr) {
    using StackWalkValidation::inDeadZone;
    using StackWalkValidation::aligned;
    using StackWalkValidation::MAX_FRAME_SIZE;

    // Past the leaf, `pc` is usually a return address, so row and symbol
    // selection go through the attribution address: a call that is the last
    // instruction of its caller would otherwise select the following
    // function's CFA row, derive a sender sp from it, and miss a
    // MARK_THREAD_ENTRY sitting on the caller. The raw pc is still what the
    // DW_PC_OFFSET arithmetic and the no-progress guard below operate on.
    const void* attribution_pc = walk_pc.attribution();
    uintptr_t prev_sp = sp;
    CodeCache* cc = profiler->findLibraryByAddress(attribution_pc);
    FrameDesc f = cc != NULL ? cc->findFrameDesc(attribution_pc) : FrameDesc::fallback_default_frame();
    if (!f.isSignalFrame()) {
        SignalFrame signal_frame;
        SignalFrame::Result result = SignalFrame::decode(walk_pc.raw(), sp, bottom, cc, signal_frame);
        if (result == SignalFrame::Result::INVALID) {
            if (truncated != nullptr) *truncated = true;
            return false;
        }
        if (result == SignalFrame::Result::RECOVERED) {
            sp = signal_frame.sp;
            fp = signal_frame.fp;
            walk_pc.setExactAddress(signal_frame.pc);
            frame = StackFrame(signal_frame.context);
            // The restored context's LR belongs to the walk while it stands at that pc and sp.
            leaf = LeafLink{signal_frame.pc, signal_frame.sp, signal_frame.lr, true};
            return true;
        }
    }

    u8 cfa_reg = (u8)f.cfa;
    int cfa_off = f.cfa >> 8;
    if (cfa_reg == DW_REG_SP) {
        sp = sp + cfa_off;
    } else if (cfa_reg == DW_REG_FP) {
        // Sanity-check FP before deriving CFA from it. A corrupted FP can
        // produce a phantom CFA and cause the walk to record spurious
        // frames before breaking. We cannot check fp < sp here because on
        // aarch64 the frame pointer is set to SP at function entry, which
        // is typically less than the previous CFA.
        if (fp >= bottom || !aligned(fp)) {
            return false;
        }
        sp = fp + cfa_off;
    } else if (cfa_reg == DW_REG_PLT) {
        // Which of the stub's two CFA rules applies depends on the position
        // within the 16-byte PLT stub, so it must be evaluated at the same
        // address the row above was selected at (attribution_pc). Mixing the
        // two would pair the row chosen for one stub offset with the CFA
        // doubling decided for another.
        sp += ((uintptr_t)attribution_pc & 15) >= 11 ? cfa_off * 2 : cfa_off;
    } else {
        // Only an outermost frame has no caller; any other rule the walker cannot
        // follow leaves callers unwalked.
        if (cfa_reg != DW_REG_OUTERMOST && truncated != nullptr) *truncated = true;
        return false;
    }

    // Check if the next frame is below on the current stack
    if (sp < prev_sp || sp >= prev_sp + MAX_FRAME_SIZE || sp >= bottom) {
        return false;
    }

    // Stack pointer must be word aligned
    if (!aligned(sp)) {
        return false;
    }

    const void* prev_pc = walk_pc.raw();
    if (f.fp_off & DW_PC_OFFSET) {
        // f.fp_off carries the offset of a DW_CFA_val_expression of the form
        // DW_OP_breg<PC> + K on the return-address register column
        // (DwarfParser::parseExpression). DW_OP_breg names the *register
        // value*, which is the raw walking pc, so the offset is applied to
        // that and not to the row-lookup address.
        walk_pc.setRecoveredPc((const char*)walk_pc.raw() + (f.fp_off >> 1),
                               f.isSignalFrame());
    } else {
        if (f.fp_off != DW_SAME_FP && f.fp_off < MAX_FRAME_SIZE && f.fp_off > -MAX_FRAME_SIZE) {
            uintptr_t fp_addr = sp + f.fp_off;
            if (!aligned(fp_addr)) {
                return false;
            }
            fp = (uintptr_t)SafeAccess::load(INJECT_FAULT_ADDRESS_LIKELY((void**)fp_addr));
        }

        if (EMPTY_FRAME_SIZE > 0 || f.pc_off != DW_LINK_REGISTER) {
            uintptr_t pc_addr = sp + f.pc_off;
            if (!aligned(pc_addr)) {
                return false;
            }
            walk_pc.setRecoveredPc(
                stripPointer(SafeAccess::load(INJECT_FAULT_ADDRESS_LIKELY((void**)pc_addr))),
                f.isSignalFrame());
        } else if (leaf.owns(walk_pc, prev_sp)) {
            walk_pc.setRecoveredPc(leaf.lr, f.isSignalFrame());
        } else {
            return false;
        }

        if (EMPTY_FRAME_SIZE == 0 && cfa_off == 0 && f.fp_off != DW_SAME_FP) {
            // AArch64 default_frame
            sp = defaultSenderSP(sp, fp);
            if (sp < prev_sp || sp >= bottom || !aligned(sp)) {
                return false;
            }
        }
    }

    if (inDeadZone(walk_pc.raw()) || (walk_pc.raw() == prev_pc && sp == prev_sp)) {
        return false;
    }

    return true;
}

#endif // _DWARFSTEP_INLINE_H
