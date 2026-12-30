/*
 * Copyright The async-profiler authors
 * Copyright 2026 Datadog, Inc
 * SPDX-License-Identifier: Apache-2.0
 */

#ifdef __aarch64__

#include <errno.h>
#include <string.h>
#include <sys/syscall.h>
#include "stackFrame.h"
#include "safeAccess.h"
#include "counters.h"


#ifdef __APPLE__
#  define REG(l, m)  _ucontext->uc_mcontext->__ss.__##m
#else
#  define REG(l, m)  _ucontext->uc_mcontext.l
#endif


uintptr_t& StackFrame::pc() {
    return (uintptr_t&)REG(pc, pc);
}

uintptr_t& StackFrame::sp() {
    return (uintptr_t&)REG(sp, sp);
}

uintptr_t& StackFrame::fp() {
    return (uintptr_t&)REG(regs[29], fp);
}

uintptr_t& StackFrame::retval() {
    return (uintptr_t&)REG(regs[0], x[0]);
}

NOADDRSANITIZE uintptr_t StackFrame::link() const {
    return (uintptr_t)REG(regs[30], lr);
}

void StackFrame::setLink(uintptr_t value) {
    if (_ucontext != nullptr) {
        REG(regs[30], lr) = value;
    }
}

NOADDRSANITIZE uintptr_t StackFrame::arg0() const {
    return (uintptr_t)REG(regs[0], x[0]);
}

NOADDRSANITIZE uintptr_t StackFrame::arg1() const {
    return (uintptr_t)REG(regs[1], x[1]);
}

NOADDRSANITIZE uintptr_t StackFrame::arg2() const {
    return (uintptr_t)REG(regs[2], x[2]);
}

NOADDRSANITIZE uintptr_t StackFrame::arg3() const {
    return (uintptr_t)REG(regs[3], x[3]);
}

uintptr_t StackFrame::jarg0() const {
    return arg1();
}

NOADDRSANITIZE uintptr_t StackFrame::method() const {
    return (uintptr_t)REG(regs[12], x[12]);
}

NOADDRSANITIZE uintptr_t StackFrame::senderSP() const {
    return (uintptr_t)REG(regs[19], x[19]);
}

void StackFrame::ret() {
    pc() = link();
}

static bool isPostIndexPairPop(instruction_t insn) {
    return (insn & 0xffff83e0U) == 0xa8c103e0U; // ldp ..., [sp], #16
}

static bool isNonFramePair(instruction_t insn) {
    // FP/LR saves are part of the fixed frame, not outgoing arguments.
    return (insn & 31) < 29 && ((insn >> 10) & 31) < 29;
}

// Returns the temporary `stp ..., [sp, #-16]!` preceding a call whose return PC is `pop_ip`,
// allowing only far_call's address setup between push and call, or 0 if none matches.
NOSANALIGSANITIZE static instruction_t findCallArgumentPush(const instruction_t* entry,
                                                            const instruction_t* pop_ip) {
    if (pop_ip <= entry) return 0;
    bool direct_call = (pop_ip[-1] & 0xfc000000U) == 0x94000000U; // bl
    bool indirect_call = (pop_ip[-1] & 0xfffffc1fU) == 0xd63f0000U; // blr
    if (!direct_call && !indirect_call) return 0;

    unsigned int call_reg = (pop_ip[-1] >> 5) & 31;
    for (int back = 2; back <= 5 && pop_ip - entry >= back; back++) {
        instruction_t insn = pop_ip[-back];
        if ((insn & 0xffff83e0U) == 0xa9bf03e0U) { // stp ..., [sp, #-16]!
            return isNonFramePair(insn) ? insn : 0;
        }
        bool address_setup = (insn & 0xff80001fU) == (0xd2800000U | call_reg) // movz
                || (insn & 0xff80001fU) == (0xf2800000U | call_reg) // movk
                || (insn & 0x9f00001fU) == (0x90000000U | call_reg) // adrp
                || (insn & 0xffc003ffU) == (0x91000000U | call_reg << 5 | call_reg); // add
        if (!indirect_call || !address_setup) return 0;
    }
    return 0;
}

// Matches C1 object-arraycopy's inner argument pop followed by `cbnz` and matching outer pops
// on both branch paths; forward probes use SafeAccess because adjustSP has no nmethod end bound.
NOSANALIGSANITIZE static bool isC1ArraycopyInnerPop(const instruction_t* pop_ip, instruction_t push) {
    instruction_t pop = pop_ip[0];
    if (!isPostIndexPairPop(pop) || ((push ^ pop) & 0x7c1fU) != 0) return false;
    instruction_t branch = SafeAccess::safeFetch32(
        reinterpret_cast<int*>(const_cast<instruction_t*>(pop_ip + 1)), 0);
    int offset = (static_cast<int32_t>(branch << 8) >> 13) * 4;
    return (branch & 0x7f00001fU) == (0x35000000U | (pop & 31)) && offset >= 4 && offset <= 1024 &&
           SafeAccess::safeFetch32(reinterpret_cast<int*>(const_cast<instruction_t*>(pop_ip + 2)), 0) == static_cast<int32_t>(pop) &&
           SafeAccess::safeFetch32(reinterpret_cast<int*>(reinterpret_cast<uintptr_t>(pop_ip + 1) + offset), 0) == static_cast<int32_t>(pop);
}

NOSANALIGSANITIZE void StackFrame::adjustSP(const void* entry, const void* pc, uintptr_t& sp) {
    const instruction_t* base = static_cast<const instruction_t*>(entry);
    const instruction_t* ip = static_cast<const instruction_t*>(pc);
    if (ip > base && (ip[-1] == 0xa9bf27ff || (ip - base >= 2 && ip[-1] == 0xd63f0100 && ip[-2] == 0xa9bf27ff))) {
        // When calling a leaf native from Java, JVM puts a dummy frame link onto the stack,
        // thus breaking the invariant: sender_sp == current_sp + frame_size.
        // Since JDK 21, there are more instructions between `blr` and `add`,
        // ignore them now for the sake of simplicity.
        //   stp  xzr, x9, [sp, #-16]!
        //   blr  x8
        //   ...
        //   add  sp, sp, #0x10
        sp += 16;
        return;
    }

    if (ip <= base) return;
    bool direct_call = (ip[-1] & 0xfc000000U) == 0x94000000U; // bl
    bool indirect_call = (ip[-1] & 0xfffffc1fU) == 0xd63f0000U; // blr
    bool pops_pair = isPostIndexPairPop(ip[0]);
    bool pops_single = (ip[0] & 0xffffffe0U) == 0xf84107e0U; // ldr ..., [sp], #16

    // C1 subtype-check callers and call_VM_leaf_base push 16 bytes before a call and pop
    // them at its return PC; C1 object-arraycopy also keeps an outer 16-byte array save.
    if (direct_call || indirect_call) {
        if (!pops_pair && !pops_single) return;
        instruction_t push = findCallArgumentPush(base, ip);
        if (push != 0) {
            sp += 16;
            if (pops_pair && isC1ArraycopyInnerPop(ip, push)) {
                sp += 16;
            }
            return;
        }
        if (!pops_pair) return;
    }

    // Interrupted in C1 object-arraycopy after the inner pop: the outer 16-byte save stays
    // live on the result branch and at either branch's pending restore.
    if ((ip[0] & 0x7f000000U) == 0x35000000U) { // cbnz
        if (isPostIndexPairPop(ip[-1])) {
            instruction_t push = findCallArgumentPush(base, ip - 1);
            if (push != 0 && isC1ArraycopyInnerPop(ip - 1, push)) {
                sp += 16;
            }
        }
        return;
    }
    if (!pops_pair || !isNonFramePair(ip[0])) return;

    unsigned int rt = ip[0] & 31;
    if (ip - base >= 2 && (ip[-1] & 0x7f00001fU) == (0x35000000U | rt)) {
        instruction_t push = findCallArgumentPush(base, ip - 2);
        if (push != 0 && isC1ArraycopyInnerPop(ip - 2, push)) {
            sp += 16;
            return;
        }
    }
    for (int back = 2; back <= 256 && ip - base >= back + 2; back++) {
        const instruction_t* branch_ip = ip - back;
        instruction_t branch = *branch_ip;
        if ((branch & 0x7f00001fU) != (0x35000000U | rt)) continue;
        if ((static_cast<int32_t>(branch << 8) >> 13) != back) continue;
        instruction_t push = findCallArgumentPush(base, branch_ip - 1);
        if (push != 0 && isC1ArraycopyInnerPop(branch_ip - 1, push)) {
            sp += 16;
            return;
        }
    }
}

bool StackFrame::skipFaultInstruction() {
    return false;
}

NOSANALIGSANITIZE bool StackFrame::checkInterruptedSyscall() {
#ifdef __APPLE__
    // We are not interested in syscalls that do not check error code, e.g. semaphore_wait_trap
    if (*(instruction_t*)pc() == 0xd65f03c0) {
        return true;
    }
    // If carry flag is set, the error code is in low byte of x0
    if (REG(pstate, cpsr) & (1 << 29)) {
        return (retval() & 0xff) == EINTR || (retval() & 0xff) == ETIMEDOUT;
    } else {
        return retval() == (uintptr_t)-EINTR;
    }
#else
    if (retval() == (uintptr_t)-EINTR) {
        // Workaround for JDK-8237858: restart the interrupted poll / epoll_wait manually
        uintptr_t nr = (uintptr_t)REG(regs[8], x[8]);
        if (nr == SYS_ppoll || (nr == SYS_epoll_pwait && (int)arg3() == -1)) {
            // Check against unreadable page for the loop below
            const uintptr_t max_distance = 24;
            if ((pc() & 0xfff) < max_distance && SafeAccess::load32((int32_t*)(pc() - max_distance)) == 0) {
                return true;
            }
            // Try to restore the original value of x0 saved in another register
            for (uintptr_t prev_pc = pc() - 4; pc() - prev_pc <= max_distance; prev_pc -= 4) {
                instruction_t insn = *(instruction_t*)prev_pc;
                unsigned int reg = (insn >> 16) & 31;
                if ((insn & 0xffe0ffff) == 0xaa0003e0 && reg >= 6) {
                    // mov x0, reg
                    REG(regs[0], x[0]) = REG(regs[reg], x[reg]);
                    pc() -= sizeof(instruction_t);
                    break;
                }
            }
        }
        return true;
    }
    return false;
#endif
}

bool StackFrame::isSyscall(instruction_t* pc) {
    // svc #0 or svc #80
    return (*pc & 0xffffefff) == 0xd4000001;
}

#endif // __aarch64__
