/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifdef __linux__

#include "signalFrame.h"

#ifdef __aarch64__
#include <signal.h>
#include <stddef.h>
#include <ucontext.h>
#include "arch.h"
#include "codeCache.h"
#include "safeAccess.h"
#include "stackWalker.h"
#include <sys/syscall.h>
#include <unistd.h>
#endif

static const void* trusted_restorer = nullptr;

void SignalFrame::trustRestorer(const void* restorer) {
    __atomic_store_n(&trusted_restorer, restorer, __ATOMIC_RELEASE);
}

const void* SignalFrame::trustedRestorer() {
    return __atomic_load_n(&trusted_restorer, __ATOMIC_ACQUIRE);
}

const void* SignalFrame::kernelRestorer(int signo, const void* handler) {
#ifdef __aarch64__
    KernelSigaction action{};
    // NULL is SIG_DFL, which runs no handler and so returns through no restorer.
    if (handler == nullptr || syscall(SYS_rt_sigaction, signo, nullptr, &action, sizeof(action.mask)) != 0 ||
        action.handler != handler || (action.flags & KERNEL_SA_RESTORER) == 0) {
        return nullptr;
    }
    return action.restorer;
#else
    return nullptr;
#endif
}

SignalFrame::Result SignalFrame::decode(const void* pc, uintptr_t sp, uintptr_t bottom,
                                        const CodeCache* library, SignalFrame& result) {
#ifdef __aarch64__
    if ((reinterpret_cast<uintptr_t>(pc) & 3) != 0) return Result::NOT_SIGNAL;
    auto* ip = const_cast<uint32_t*>(static_cast<const uint32_t*>(pc));
    // Outside the vDSO, decode only at the restorer the kernel reports for our handlers (musl's
    // __restore_rt), comparing before any read: reading code at every native pc costs a cache
    // miss per frame. Any other restorer keeps the CFI/FP walk.
    if (library == nullptr || !library->isVdso()) {
        auto* trusted = static_cast<const uint32_t*>(trustedRestorer());
        if (trusted == nullptr || (ip != trusted && ip != trusted + 1)) return Result::NOT_SIGNAL;
    }

    // Current kernels ship no CFI for __kernel_rt_sigreturn; a signal-frame row, where one
    // exists, is applied before this fallback. Match the exact mov w8/x8, #139; svc #0 pair
    // before interpreting the signal stack.
    uint32_t instruction = SafeAccess::safeFetch32(reinterpret_cast<int*>(ip), 0);
    bool trampoline = (instruction & 0x7fffffffU) == 0x52801168U &&
                      SafeAccess::safeFetch32(reinterpret_cast<int*>(ip + 1), 0) == 0xd4000001U;
    trampoline |= instruction == 0xd4000001U &&
                  (SafeAccess::safeFetch32(reinterpret_cast<int*>(ip - 1), 0) & 0x7fffffffU) == 0x52801168U;
    if (!trampoline) return Result::NOT_SIGNAL;

    // Linux arm64 rt_sigframe holds siginfo_t then ucontext_t, all below the interrupted SP.
    // Safefetch reads need no sanitizer exemption. The first check only skips the reads
    // when no frame fits; the interrupted SP check below decides.
    constexpr size_t frame_size = sizeof(siginfo_t) + sizeof(ucontext_t);
    if ((sp & 15) != 0 || sp >= bottom || bottom - sp <= frame_size) return Result::INVALID;
    auto* context = reinterpret_cast<ucontext_t*>(sp + sizeof(siginfo_t));
    uintptr_t interrupted_sp = SafeAccess::safeFetch64(reinterpret_cast<int64_t*>(&context->uc_mcontext.sp), 0);
    uintptr_t interrupted_fp = SafeAccess::safeFetch64(reinterpret_cast<int64_t*>(&context->uc_mcontext.regs[29]), 0);
    const void* interrupted_pc = stripPointer(reinterpret_cast<const void*>(
        SafeAccess::safeFetch64(reinterpret_cast<int64_t*>(&context->uc_mcontext.pc), 0)));
    if (interrupted_sp < sp + frame_size || interrupted_sp >= bottom || (interrupted_sp & 15) != 0 ||
        StackWalkValidation::inDeadZone(interrupted_pc) || (reinterpret_cast<uintptr_t>(interrupted_pc) & 3) != 0) {
        return Result::INVALID;
    }
    result.context = context;
    result.pc = interrupted_pc;
    result.sp = interrupted_sp;
    result.fp = interrupted_fp;
    result.lr = stripPointer(reinterpret_cast<const void*>(
        SafeAccess::safeFetch64(reinterpret_cast<int64_t*>(&context->uc_mcontext.regs[30]), 0)));
    return Result::RECOVERED;
#else
    return Result::NOT_SIGNAL;
#endif
}

#endif // __linux__
