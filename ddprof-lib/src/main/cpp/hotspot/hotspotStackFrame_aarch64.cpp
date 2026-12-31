/*
 * Copyright The async-profiler authors
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifdef __aarch64__

#include <string.h>
#include "hotspot/hotspotStackFrame.h"
#include "hotspot/stubUnwindInfo.h"
// The VMNMethod accessors used below are inline in vmStructs.h and assert via crashProtectionActive()
// / cast_to(), both of which are defined in vmStructs.inline.h. Without this include, assertion-enabled
// builds (the gtest targets) leave those symbols unresolved at link time.
#include "hotspot/vmStructs.inline.h"

static inline bool isSTP(instruction_t insn) {
    // stp  xn, xm, [sp, #-imm]!
    // stp  dn, dm, [sp, #-imm]!
    return (insn & 0xffe003e0) == 0xa9a003e0 || (insn & 0xffe003e0) == 0x6da003e0;
}

// Check if this is a well-known leaf stub with a constant size frame
static inline bool isFixedSizeFrame(const char* name) {
    // Dispatch by the first character to optimize lookup
    switch (name[0]) {
        case 'i':
            return strncmp(name, "indexof_linear_", 15) == 0;
        case 'm':
            return strncmp(name, "md5_implCompress", 16) == 0;
        case 's':
            return strncmp(name, "sha256_implCompress", 19) == 0
                || strncmp(name, "string_indexof_linear_", 22) == 0
                || strncmp(name, "slow_subtype_check", 18) == 0;
        default:
            return false;
    }
}

// Check if this is a well-known leaf stub that does not change stack pointer
static inline bool isZeroSizeFrame(const char* name) {
    // Dispatch by the first character to optimize lookup
    switch (name[0]) {
        case 'I':
            return strcmp(name, "InlineCacheBuffer") == 0;
        case 'S':
            return strncmp(name, "SafeFetch", 9) == 0;
        case 'a':
            return strncmp(name, "atomic", 6) == 0;
        case 'b':
            return strncmp(name, "bigInteger", 10) == 0
                || strcmp(name, "base64_encodeBlock") == 0;
        case 'c':
            return strncmp(name, "copy_", 5) == 0
                || strncmp(name, "compare_long_string_", 20) == 0;
        case 'e':
            return strcmp(name, "encodeBlock") == 0;
        case 'f':
            return strcmp(name, "f2hf") == 0;
        case 'g':
            return strcmp(name, "ghash_processBlocks") == 0;
        case 'h':
            return strcmp(name, "hf2f") == 0;
        case 'i':
            return strncmp(name, "itable", 6) == 0;
        case 'l':
            return strcmp(name, "large_byte_array_inflate") == 0
                || strncmp(name, "lookup_secondary_supers_", 24) == 0;
        case 'm':
            return strncmp(name, "md5_implCompress", 16) == 0;
        case 's':
            return strncmp(name, "sha1_implCompress", 17) == 0
                || strncmp(name, "compare_long_string_same_encoding", 33) == 0
                || strcmp(name, "compare_long_string_LL") == 0
                || strcmp(name, "compare_long_string_UU") == 0;
        case 'u':
            return strcmp(name, "updateBytesAdler32") == 0;
        case 'v':
            return strncmp(name, "vtable", 6) == 0;
        case 'z':
            return strncmp(name, "zero_", 5) == 0;
        default:
            return false;
    }
}

static inline bool isEntryBarrier(instruction_t* ip) {
    // ldr  w9, [x28, #32]
    // cmp  x8, x9
    return ip[0] == 0xb9402389 && ip[1] == 0xeb09011f;
}

static inline bool isFrameComplete(instruction_t* entry, instruction_t* ip) {
    // Frame is fully constructed after sp is decremented by the frame size.
    // Check if there is such an instruction anywhere between
    // the method entry and the current instruction pointer.
    while (--ip >= entry) {
        if ((*ip & 0xff8003ff) == 0xd10003ff) {  // sub sp, sp, #frame_size
            return true;
        }
    }
    return false;
}


static inline bool isPollReturn(instruction_t* ip) {
    // JDK 17+
    //   add  sp, sp, #0x30
    //   ldr  x8, [x28, #832]
    //   cmp  sp, x8
    //   b.hi offset
    //   ret
    //
    // JDK 11
    //   add  sp, sp, #0x30
    //   ldr  x8, [x28, #264]
    //   ldr  wzr, [x8]
    //   ret
    //
    // JDK 8
    //   add  sp, sp, #0x30
    //   adrp x8, polling_page
    //   ldr  wzr, [x8]
    //   ret
    //
    if ((ip[0] & 0xffc003ff) == 0xf9400388 && (ip[-1] & 0xff8003ff) == 0x910003ff) {
        // ldr x8, preceded by add sp
        return true;
    } else if ((ip[0] & 0x9f00001f) == 0x90000008 && (ip[-1] & 0xff8003ff) == 0x910003ff) {
        // adrp x8, preceded by add sp
        return true;
    } else if (ip[0] == 0xeb2863ff && ip[2] == 0xd65f03c0) {
        // cmp sp, x8, followed by ret
        return true;
    } else if ((ip[0] & 0xff000010) == 0x54000000 && ip[1] == 0xd65f03c0) {
        // b.cond, followed by ret
        return true;
    } else if (ip[0] == 0xb940011f && ip[1] == 0xd65f03c0) {
        // ldr wzr, followed by ret
        return true;
    }
    return false;
}

 NOSANALIGSANITIZE bool HotspotStackFrame::unwindCompiled(VMNMethod* nm, uintptr_t& pc, uintptr_t& sp, uintptr_t& fp) {
    instruction_t* ip = (instruction_t*)pc;
    instruction_t* entry = (instruction_t*)nm->entry();
    if ((*ip & 0xffe07fff) == 0xa9007bfd) {
        // stp  x29, x30, [sp, #offset]
        // SP has been adjusted, but FP not yet stored in a new frame
        unsigned int offset = (*ip >> 12) & 0x1f8;
        sp += offset + 16;
        pc = link();
    } else if (ip > entry && ip[0] == 0x910003fd && ip[-1] == 0xa9bf7bfd) {
        // stp  x29, x30, [sp, #-16]!
        // mov  x29, sp
        sp += 16;
        pc = ((uintptr_t*)sp)[-1];
    } else if (ip > entry + 3 && !nm->isFrameCompleteAt(ip) &&
               (isEntryBarrier(ip) || isEntryBarrier(ip + 1))) {
        // Frame should be complete at this point
        sp += nm->frameSize() * sizeof(void*);
        fp = ((uintptr_t*)sp)[-2];
        pc = ((uintptr_t*)sp)[-1];
    } else {
        // Just try
        pc = link();
    }
    return true;
}

int HotspotStackFrame::continuationEntryThreadOffset(const unsigned char* code, size_t size) {
    if (code == nullptr || size < 8) return -1;
    uint32_t load = code[0] | (uint32_t(code[1]) << 8) | (uint32_t(code[2]) << 16) | (uint32_t(code[3]) << 24);
    uint32_t move = code[4] | (uint32_t(code[5]) << 8) | (uint32_t(code[6]) << 16) | (uint32_t(code[7]) << 24);
    // ldr x8, [x28, #offset]; mov sp, x8
    if ((load & 0xffc003ffU) != 0xf9400388U || move != 0x9100011fU) return -1;
    return ((load >> 10) & 0xfffU) * sizeof(uintptr_t);
}

HotspotStackFrame::ContinuationEntryCode::ContinuationEntryCode(VMNMethod* nm)
        : blob(reinterpret_cast<const char*>(nm)), end(blob + nm->size()), code(nm->code()),
          entry(static_cast<const char*>(nm->entry())), frame_complete(code + nm->frameCompleteOffset()),
          frame_words(nm->frameSize()) {}

int HotspotStackFrame::continuationEntryFrameWords(const ContinuationEntryCode& c, const void* pc) {
    int words = c.frame_words;
    instruction_t* ip = (instruction_t*)pc;
    instruction_t* entry = (instruction_t*)c.entry;
    if (!c.validFrameWords()) return -1;
    if (!c.contains(pc) || !c.contains(entry)) return -1;
    if (ip < entry) {
        // The interpreter-only adapter precedes the verified compiled entry.
        // Locate its own enter/setup sequence; the compiled frame-complete
        // offset does not describe this earlier entry.
        instruction_t* code = (instruction_t*)c.code;
        instruction_t* end = entry < code + 64 ? entry : code + 64;
        instruction_t* save = code;
        for (; save + 2 < end; save++) {
            if (save[0] == 0xa9bf7bfd && save[1] == 0x910003fd &&
                save[2] == (0xd10003ffU | ((words - 2) * sizeof(uintptr_t) << 10))) break;
        }
        if (save + 2 >= end || ip < save) return -1;
        entry = save;
    }

    if (static_cast<const char*>(pc) < c.frame_complete) {
        // MacroAssembler::enter may protect LR before saving FP/LR. Keep the
        // scan bounded, and require the generated save/mov/sub sequence.
        instruction_t* save = entry;
        // Up to four padding words, then stp/mov/sub: all must lie inside the nmethod.
        if (!c.contains(reinterpret_cast<const char*>(entry + 7) - 1)) return -1;
        for (int i = 0; i < 4; i++) {
            if (*save == 0xd503201f || *save == 0xd503245f || // nop, bti c
                *save == 0xd503231f || *save == 0xd503233f || // paciaz, paciasp
                *save == 0xf94003df) {                      // ldr xzr, [lr] (debug PAC check)
                save++;
            } else {
                break;
            }
        }
        if (save[0] != 0xa9bf7bfd || save[1] != 0x910003fd ||
            save[2] != (0xd10003ffU | ((words - 2) * sizeof(uintptr_t) << 10))) return -1;
        if (ip <= save) return 0;         // before stp FP/LR
        if (ip <= save + 2) return 2;     // after stp, before sub SP
        return words;                    // storage allocated, entry not yet published
    }

    if (*ip == 0xa8c17bfd) return 2;       // ldp FP/LR, [sp], #16: SP already restored
    if (*ip == 0xd65f03c0 ||              // ret
        *ip == 0xd503239f || *ip == 0xd50323bf || // autiaz, autiasp
        *ip == 0xd65f0bff || *ip == 0xd65f0fff || // retaa, retab
        (*ip == 0xf94003df && ip > entry &&
         (ip[-1] == 0xd503239f || ip[-1] == 0xd50323bf))) return 0;
    // gen_continuation_enter's exception exit executes mov x3, lr; br x1
    // after leave() has restored SP and FP/LR, including LR authentication.
    if ((*ip == 0xaa1e03e3 && c.contains(ip + 1) && ip[1] == 0xd61f0020) ||
        (*ip == 0xd61f0020 && ip > entry && ip[-1] == 0xaa1e03e3)) return 0;
    int spill = continuationEntrySpillWords(c, pc);
    return spill < 0 ? -1 : words + spill;
}

int HotspotStackFrame::continuationEntrySpillWords(const ContinuationEntryCode& c, const void* pc) {
    instruction_t* ip = (instruction_t*)pc;
    instruction_t* entry = (instruction_t*)c.entry;
    // call_VM_leaf_base spills x8/x12 while resolving the exception handler:
    // stp; load x8, target; blr x8; ldp. mov_immediate64 uses a logical
    // immediate or one to four wide moves. Until ldp executes,
    // the complete entry frame sits two words above the sampled SP.
    for (int distance = 1; distance <= 6 && ip - entry >= distance; distance++) {
        instruction_t* spill = ip - distance;
        if (spill[0] != 0xa9bf33e8) continue;
        instruction_t* call = spill + 1;
        for (int loads = 0; loads < 4 && c.contains(call); loads++, call++) {
            uint32_t move = *call & 0xff80001fU;
            bool valid = loads == 0 ? move == 0xd2800008 || move == 0x92800008 ||
                    (*call & 0xff8003ffU) == 0xb20003e8 : move == 0xf2800008;
            if (!valid) break;
        }
        // The executed stp moved SP; only the recognized call and ldp show where it is restored.
        if (call == spill + 1 || !c.contains(call + 1) || *call != 0xd63f0100 || call[1] != 0xa8c133e8) return -1;
        if (ip <= call + 1) return 2;
    }
    return 0;
}

NOSANALIGSANITIZE bool HotspotStackFrame::unwindPrologue(VMNMethod* nm, uintptr_t& pc, uintptr_t& sp, uintptr_t& fp) {
    // C1/C2 methods:
    //   {stack_bang}
    //   sub  sp, sp, #0x40
    //   stp  x29, x30, [sp, #48]
    //
    // Native wrappers:
    //   {stack_bang}
    //   stp  x29, x30, [sp, #-16]!
    //   mov  x29, sp
    //   sub  sp, sp, #0x50
    //
    instruction_t* ip = (instruction_t*)pc;
    instruction_t* entry = (instruction_t*)nm->entry();
    if (ip <= entry) {
        pc = link();
    } else if ((*ip & 0xffe07fff) == 0xa9007bfd) {
        // stp  x29, x30, [sp, #offset]
        // SP has been adjusted, but FP not yet stored in a new frame
        unsigned int offset = (*ip >> 12) & 0x1f8;
        sp += offset + 16;
        pc = link();
    } else if ((ip[0] == 0x910003fd && ip[-1] == 0xa9bf7bfd) ||
               (ip >= entry + 2 && ip[-2] == 0xa9bf7bfd && ip[-1] == 0x910003fd &&
                nm->frameSize() >= 2 && nm->frameSize() <= 512 && (nm->frameSize() & 1) == 0 &&
                ip[0] == (0xd10003ffU | ((nm->frameSize() - 2) * sizeof(uintptr_t) << 10)))) {
        // stp  x29, x30, [sp, #-16]!
        // mov  x29, sp
        // sub  sp, sp, #locals (not executed yet)
        fp = reinterpret_cast<uintptr_t*>(sp)[0];
        pc = reinterpret_cast<uintptr_t>(stripPointer(reinterpret_cast<const void*>(reinterpret_cast<uintptr_t*>(sp)[1])));
        sp += 16;
    } else if (ip <= entry + 16 && isFrameComplete(entry, ip)) {
        sp += nm->frameSize() * sizeof(void*);
        fp = ((uintptr_t*)sp)[-2];
        pc = ((uintptr_t*)sp)[-1];
    } else {
        pc = link();
    }
    return true;
}

NOSANALIGSANITIZE bool HotspotStackFrame::unwindEpilogue(VMNMethod* nm, uintptr_t& pc, uintptr_t& sp, uintptr_t& fp) {
    //  ldp  x29, x30, [sp, #32]
    //  add  sp, sp, #0x30
    //  {poll_return}
    //  ret
    instruction_t* ip = (instruction_t*)pc;
    const instruction_t* entry = static_cast<const instruction_t*>(nm->entry());
    // JNI wrappers use leave(), then test pending_exception before ret.
    // At ldp only the FP/LR save remains; after it SP and LR are restored.
    // Require the whole generated tail so a body load/branch cannot select LR.
    for (int distance = 1; distance <= 4 && ip - entry >= distance; distance++) {
        instruction_t* tail = ip - distance;
        if (!nm->contains(tail) || !nm->contains(reinterpret_cast<const char*>(tail + 1) + sizeof(instruction_t) - 1) ||
            tail[0] != 0x910003bf || tail[1] != 0xa8c17bfd) continue;
        instruction_t* check = tail + 2;
        if (!nm->contains(reinterpret_cast<const char*>(check) + sizeof(instruction_t) - 1)) continue;
        if (*check == 0xd503239f || *check == 0xd50323bf) check++; // autiaz/autiasp
        if (!nm->contains(reinterpret_cast<const char*>(check + 2) + sizeof(instruction_t) - 1) || ip > check + 1 ||
            (*check & 0xffc003ffU) != 0xf9400388 || // ldr x8, [x28, #offset]
            (check[1] & 0xff00001fU) != 0xb5000008 || // cbnz x8, forward_exception
            check[2] != 0xd65f03c0) continue;
        if (ip == tail + 1) {
            fp = reinterpret_cast<uintptr_t*>(sp)[0];
            pc = reinterpret_cast<uintptr_t>(stripPointer(reinterpret_cast<const void*>(reinterpret_cast<uintptr_t*>(sp)[1])));
            sp += 16;
        } else {
            // Linux signal delivery may overwrite the slots below restored SP.
            pc = reinterpret_cast<uintptr_t>(stripPointer(reinterpret_cast<const void*>(link())));
        }
        return true;
    }
    if (*ip == 0xd65f03c0 || isPollReturn(ip)) {  // ret
        pc = link();
        return true;
    }
    return false;
}
NOSANALIGSANITIZE bool HotspotStackFrame::unwindStub(instruction_t* entry, const char* name, uintptr_t& pc, uintptr_t& sp, uintptr_t& fp, const StubUnwindInfo* info) {
    // Precomputed metadata first (see stubUnwindInfo.h for the safety model);
    // a miss or an SU_UNSUPPORTED range falls through to the legacy
    // heuristics. entry == info->_start cross-checks the registry lookup
    // (keyed by the blob start) against the entry the caller passed.
    if (info != nullptr && entry != NULL && (const void*)entry == info->_start) {
        int64_t index = ((intptr_t)pc - (intptr_t)info->_start) / (int64_t)sizeof(instruction_t);
        if (index >= 0 && pc < (uintptr_t)info->_end) {
            const StubUnwindPhase* phase = info->findPhase((int)index);
            switch (phase->kind) {
                case SU_PC_TO_LR:
                    Counters::increment(WALKVM_STUB_INFO_HIT);
                    pc = link();
                    return true;
                case SU_SP_DELTA_LR:
                    Counters::increment(WALKVM_STUB_INFO_HIT);
                    sp += phase->arg;
                    pc = link();
                    return true;
                case SU_FP_PROLOGUE:
                    // The pc slot sits at a fixed offset from sp, derived from
                    // the stub's own code. Dereferencing is only sound when sp
                    // itself is in the sampled stack -- the same guard the
                    // SU_FP_FRAME case applies to fp.
                    if (!withinCurrentStack(sp)) {
                        break;
                    }
                    Counters::increment(WALKVM_STUB_INFO_HIT);
                    pc = ((uintptr_t*)sp)[phase->arg2 / (int)sizeof(uintptr_t)];
                    sp += phase->arg;
                    return true;
                case SU_FP_FRAME:
                    if (withinCurrentStack(fp)) {
                        uintptr_t new_fp = ((uintptr_t*)fp)[(phase->arg2 - 8) / (int)sizeof(uintptr_t)];
                        uintptr_t ret = ((uintptr_t*)fp)[phase->arg2 / (int)sizeof(uintptr_t)];
                        Counters::increment(WALKVM_STUB_INFO_HIT);
                        sp = fp + phase->arg;
                        fp = new_fp;
                        pc = ret;
                        return true;
                    }
                    break;
                case SU_UNSUPPORTED:
                    break;
            }
        }
        Counters::increment(WALKVM_STUB_INFO_FALLBACK);
    }

    instruction_t* ip = (instruction_t*)pc;
    if (ip == entry || *ip == 0xd65f03c0) {
        pc = link();
        return true;
    } else if (entry != NULL && entry[0] == 0xa9bf7bfd) {
        // The stub begins with
        //   stp  x29, x30, [sp, #-16]!
        //   mov  x29, sp
        if (ip == entry + 1) {
            sp += 16;
            pc = ((uintptr_t*)sp)[-1];
            return true;
        } else if (entry[1] == 0x910003fd && withinCurrentStack(fp)) {
            sp = fp + 16;
            fp = ((uintptr_t*)sp)[-2];
            pc = ((uintptr_t*)sp)[-1];
            return true;
        }
    } else if (entry != NULL && isSTP(entry[0]) && isFixedSizeFrame(name)) {
        // The stub begins with
        //   stp  xn, xm, [sp, #-imm]!
        int offset = int(entry[0] << 10) >> 25;
        sp = (intptr_t)sp - offset * 8;
        pc = link();
        return true;
    } else if (isZeroSizeFrame(name)) {
        // Should be done after isSTP check, since frame size may vary between JVM versions
        pc = link();
        return true;
    } else if (strcmp(name, "forward_copy_longs") == 0
            || strcmp(name, "backward_copy_longs") == 0
            // There is a typo in JDK 8
            || strcmp(name, "foward_copy_longs") == 0) {
        // These are called from arraycopy stub that maintains the regular frame link
        if (&pc == &this->pc() && withinCurrentStack(fp)) {
            // Unwind both stub frames for AsyncGetCallTrace
            sp = fp + 16;
            fp = ((uintptr_t*)sp)[-2];
            pc = ((uintptr_t*)sp)[-1] - sizeof(instruction_t);
        } else {
            // When cstack=vm, unwind stub frames one by one
            pc = link();
        }
        return true;
    }

    // Generic fallback: detect standard aarch64 frame prologue
    //   stp x29, x30, [sp, #-16]!  (0xa9bf7bfd)
    //   mov x29, sp                 (0x910003fd)
    // This catches JVM stubs not in the hardcoded whitelist.
    if (entry != NULL && withinCurrentStack(fp)) {
        for (int i = 0; i < 8 && entry + i < ip; i++) {
            if (entry[i] == 0xa9bf7bfd && i + 1 < 8 && entry + i + 1 < ip && entry[i + 1] == 0x910003fd) {
                sp = fp + 16;
                fp = ((uintptr_t*)sp)[-2];
                pc = ((uintptr_t*)sp)[-1];
                Counters::increment(WALKVM_STUB_GENERIC_UNWIND);
                return true;
            }
        }
    }

    return false;
}

bool HotspotStackFrame::unwindAtomicStub(const StackFrame& frame, const void*& pc) {
    // VM threads may call generated atomic stubs, which are not normally walkable
    const void* lr = (const void*)frame.link();
    if (VMStructs::libjvm()->contains(lr)) {
        VMNMethod* nm = CodeHeap::findNMethod<DIRECT_ACCESS>(pc);
        if (nm != NULL && strncmp(nm->name(), "Stub", 4) == 0) {
            pc = lr;
            return true;
        }
    }
    return false;
}

#endif // __aarch64__
