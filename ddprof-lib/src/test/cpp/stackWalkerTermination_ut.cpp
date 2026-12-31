/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

// Truncation reporting of HotspotSupport::walkVM over synthetic frame chains
// deeper than max_depth, with walkFP/walkDwarf as the parity reference. No JVM
// is attached: VMStructs is not initialised, so CodeHeap::contains() is false
// and walkVM takes its native branch on every frame. A walk that reached the
// depth limit must report truncated=true also when the first recorded frame is
// unknown and the epilogue's dropUnknownLeaf() removes it.
//
// Frame layout used by all three walkers here: slot 0 holds the caller's fp,
// slot FRAME_PC_SLOT holds the return address. FrameDesc::default_frame reads
// the same two slots on x86_64 and Linux/aarch64; the test checks that
// instead of assuming it.

#include <gtest/gtest.h>
#include <cstdint>
#include <cstring>
#include <ucontext.h>
#include "arch.h"
#include "callTraceHashTable.h"
#include "codeCache.h"
#include "dwarf.h"
#include "event.h"
#include "flightRecorder.h"
#include "gtest_crash_handler.h"
#include "hotspot/hotspotSupport.h"
#include "libraries.h"
#include "os.h"
#include "profiler.h"
#include "stackFrame.h"
#include "stackWalker.h"
#include "stackWalker.inline.h"
#include "threadLocalData.inline.h"
#include "vmEntry.h"

// Friend of VM: walkVM asserts VM::isHotspot(), which only a JVM attach sets.
class VMTestAccessor {
  public:
    static bool getHotspot() { return VM::_hotspot; }
    static void setHotspot(bool v) { VM::_hotspot = v; }
};

// Friend of HotspotSupport: walkVM is private.
class HotspotSupportTestAccessor {
  public:
    static int walkVM(void* ucontext, ASGCT_CallFrame* frames, int max_depth,
                      StackWalkFeatures features, EventType event_type,
                      int lock_index, bool* truncated) {
        StackFrame frame(ucontext);
        return HotspotSupport::walkVM(ucontext, frames, max_depth, features,
                                      event_type, reinterpret_cast<const void*>(frame.pc()),
                                      false, frame.sp(), frame.fp(), lock_index, truncated,
                                      /*seeded_from_anchor=*/false);
    }
};

class RecordingTestAccessor {
  public:
    static void writeHeader(Buffer* buffer, const CallTrace* trace, const MethodInfo* root) {
        Recording::writeStackTraceHeader(buffer, trace, root);
    }
};

namespace {

constexpr char TEST_NAME[] = "StackWalkerTerminationTest";

// Far above anything the loader maps. A cache without symbols and without a
// build id: pcs inside it resolve to BCI_NATIVE_FRAME_REMOTE with a packed
// pc_offset, pcs outside any library stay unknown (method_id == NULL).
const char* const kLibBase = (const char*)0x5a6000000000ULL;
const size_t kLibSpan = 0x10000;

// Not covered by any library: drives walkVM's FP-chain fallback.
const char* const kNoLibBase = (const char*)0x5a7000000000ULL;

constexpr int kMaxDepth = 8;
constexpr size_t kWords = 1024;
constexpr size_t kStride = 4;  // words between planted frames

enum class Walker { FP, DWARF, VM };

const char* walkerName(Walker w) {
    switch (w) {
        case Walker::FP: return "walkFP";
        case Walker::DWARF: return "walkDwarf";
        case Walker::VM: return "walkVM";
    }
    return "?";
}

void ensureLibRegistered() {
    static const bool registered = [] {
        static CodeCache lib("termination_nosymbols", /*lib_index=*/-1,
                             kLibBase, (const char*)((uintptr_t)kLibBase + kLibSpan),
                             /*image_base=*/kLibBase);
        return Libraries::instance()->addLibraryForTest(&lib);
    }();
    ASSERT_TRUE(registered);
}

// uintptr_t arithmetic: neither base points into a C++ object, so pointer
// arithmetic on them would be undefined even though the result is only
// compared or planted, never dereferenced.
const void* pcAt(const char* base, int i) {
    return (const void*)((uintptr_t)base + 0x100 + (uintptr_t)i * 0x10);
}

uintptr_t* frameAt(uintptr_t* scratch, int i) { return &scratch[16 + i * kStride]; }

void plant(uintptr_t* frame, uintptr_t next_fp, const void* pc) {
    frame[0] = next_fp;
    frame[FRAME_PC_SLOT] = (uintptr_t)pc;
}

// Static on purpose: the walkers bound the chain by their own stack frame
// (bottom = &local + MAX_WALK_SIZE, 1 MB) and by MAX_FRAME_SIZE above the
// planted sp, so the chain must live in the image's low memory, not in a
// gtest fixture, which new-allocates on the malloc heap far above the stack.
uintptr_t scratch[kWords];

class StackWalkerTerminationTestBase {
  protected:
    void setUpCommon() {
        // Full sigaction snapshots, saved before anything is installed: the
        // teardown restore must put back the flags and mask the binary ran
        // with (e.g. ASan's), not just a handler pointer. macOS's
        // replaceSigbusHandler rewrites both SIGBUS and SIGSEGV, so the two
        // saves must happen before either install.
        for (int i = 0; i < kSignalCount; i++) {
            ASSERT_EQ(0, sigaction(kWatchedSignals[i], nullptr, &_orig_actions[i]));
        }
        _handlers_saved = true;
        // The gtest handler must precede the profiler handlers: during the
        // walks SIGSEGV/SIGBUS belong to Profiler's crash protection, and a
        // gtest install afterwards would _exit on the first walk fault.
        installGtestCrashHandler<TEST_NAME>();
        OS::replaceSigsegvHandler(Profiler::segvHandler);
        OS::replaceSigbusHandler(Profiler::busHandler);
        ensureLibRegistered();
        ProfiledThread::initCurrentThread();
        ASSERT_NE(nullptr, ProfiledThread::current());
        _orig_hotspot = VMTestAccessor::getHotspot();
        VMTestAccessor::setHotspot(true);
        memset(scratch, 0, sizeof(scratch));
        // A walk that does not terminate kills the binary through the default
        // SIGALRM action instead of hanging the run.
        alarm(20);
        _setup_done = true;
    }

    void tearDownCommon() {
        alarm(0);
        if (_handlers_saved) {
            for (int i = 0; i < kSignalCount; i++) {
                sigaction(kWatchedSignals[i], &_orig_actions[i], nullptr);
            }
            _handlers_saved = false;
        }
        if (_setup_done) {
            VMTestAccessor::setHotspot(_orig_hotspot);
            ProfiledThread::release();
        }
        _setup_done = false;
    }

  private:
    // The five dispositions installGtestCrashHandler() replaces (no-op under
    // TSan); all are saved before the install and restored at teardown.
    static constexpr int kWatchedSignals[] = {SIGSEGV, SIGBUS, SIGABRT, SIGFPE, SIGILL};
    static constexpr int kSignalCount = 5;
    bool _setup_done = false;
    bool _handlers_saved = false;
    bool _orig_hotspot = false;
    struct sigaction _orig_actions[kSignalCount] {};
};

struct WalkResult {
    int depth;
    bool truncated;
};

WalkResult walk(Walker w, const void* leaf_pc, uintptr_t* start, int max_depth) {
    ucontext_t uc{};
#ifdef __APPLE__
    _STRUCT_MCONTEXT64 mc{};
    uc.uc_mcontext = &mc;
#endif
    StackFrame frame(&uc);
    frame.pc() = (uintptr_t)leaf_pc;
    frame.sp() = (uintptr_t)start;
    frame.fp() = (uintptr_t)start;

    WalkResult r{0, false};
    if (w == Walker::VM) {
        ASGCT_CallFrame frames[kWords];
        StackWalkFeatures features{};
        r.depth = HotspotSupportTestAccessor::walkVM(&uc, frames, max_depth, features,
                                                     EXECUTION_SAMPLE, 0, &r.truncated);
    } else {
        const void* callchain[kWords];
        StackContext java_ctx{};
        r.depth = w == Walker::FP
            ? StackWalker::walkFP(&uc, callchain, max_depth, &java_ctx, &r.truncated)
            : StackWalker::walkDwarf(&uc, callchain, max_depth, &java_ctx, &r.truncated);
    }
    return r;
}

class StackWalkerTerminationTest : public StackWalkerTerminationTestBase,
                                   public ::testing::TestWithParam<Walker> {
  protected:
    void SetUp() override { setUpCommon(); }
    void TearDown() override { tearDownCommon(); }
};

// Runs walkVM with an explicit frames buffer so tests can inspect it.
// ALLOC_SAMPLE keeps details off (event_type > SOCKET_SAMPLE), so an unknown
// leaf is recorded at frames[0] instead of being skipped by the anchor-recovery
// fall-through — the only way to reach the epilogue's dropUnknownLeaf() with a
// leaf in no library.
WalkResult walkVmBuffered(EventType event_type, const void* leaf_pc, uintptr_t* start,
                          int max_depth, ASGCT_CallFrame* frames) {
    ucontext_t uc{};
#ifdef __APPLE__
    _STRUCT_MCONTEXT64 mc{};
    uc.uc_mcontext = &mc;
#endif
    StackFrame frame(&uc);
    frame.pc() = (uintptr_t)leaf_pc;
    frame.sp() = (uintptr_t)start;
    frame.fp() = (uintptr_t)start;

    WalkResult r{0, false};
    StackWalkFeatures features{};
    r.depth = HotspotSupportTestAccessor::walkVM(&uc, frames, max_depth, features,
                                                 event_type, 0, &r.truncated);
    return r;
}

class StackWalkerTerminationVmTest : public StackWalkerTerminationTestBase,
                                     public ::testing::Test {
  protected:
    void SetUp() override { setUpCommon(); }
    void TearDown() override { tearDownCommon(); }
};

}  // namespace

// The planted layout is the one the DWARF step reads, not an assumption. The
// fallback descriptor applies to pcs outside every library, which several
// cases below rely on; advanceDwarfFrame() selects it there.
TEST(StackWalkerTerminationLayout, DefaultFrameReadsSlotZeroAndPcSlot) {
    const FrameDesc& f = FrameDesc::default_frame;
    ASSERT_EQ(DW_REG_FP, (int)(u8)f.cfa);
    int cfa_off = f.cfa >> 8;
    EXPECT_EQ(0, cfa_off + f.fp_off);
    EXPECT_EQ((int)(FRAME_PC_SLOT * sizeof(void*)), cfa_off + f.pc_off);

    const FrameDesc& fb = FrameDesc::fallback_default_frame();
    ASSERT_EQ(DW_REG_FP, (int)(u8)fb.cfa);
    int fb_cfa_off = fb.cfa >> 8;
    EXPECT_EQ(0, fb_cfa_off + fb.fp_off);
    EXPECT_EQ((int)(FRAME_PC_SLOT * sizeof(void*)), fb_cfa_off + fb.pc_off);
}

TEST_F(StackWalkerTerminationVmTest, OnlyUnsupportedReturnRuleTruncatesNativeJfrRoot) {
    if (!DWARF_SUPPORTED) GTEST_SKIP() << "DWARF unwinding is not supported on this architecture";
    static constexpr uintptr_t lib_base = 0x5a6100000000ULL;
    static constexpr unsigned range_start = 24; // FDE's PC field, with zero PC-relative offset.
    const unsigned char eh_frame[] = {
        12, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0x78, DW_REG_PC,
        0x0c, DW_REG_SP, 16,                         // DW_CFA_def_cfa: SP+16
        23, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0,
        0x80 | DW_REG_PC, 1,                        // DW_CFA_offset: saved RA at CFA-8
        0x44, 0x10, DW_REG_PC, 2, 0x70 | DW_REG_SP, 8, // Same slot, but an unsupported expression
        0x44, 0x07, DW_REG_PC,                      // DW_CFA_undefined: no caller
    };
    const char* frame_section = reinterpret_cast<const char*>(eh_frame);
    DwarfParser dwarf("termination_dwarf_rules", frame_section, frame_section, sizeof(eh_frame));
    static CodeCache lib("termination_dwarf_rules", -1, reinterpret_cast<const char*>(lib_base),
                         reinterpret_cast<const char*>(lib_base + kLibSpan));
    lib.setDwarfTable(dwarf.table(), dwarf.count());
    ASSERT_TRUE(Libraries::instance()->addLibraryForTest(&lib));
    ASSERT_EQ(4, dwarf.count()) << "the saved slot, expression, undefined rule and range end must be decoded";
    ASSERT_EQ(-8, lib.findFrameDesc(reinterpret_cast<const void*>(lib_base + range_start)).pc_off);

    MethodInfo root;
    root._type = FRAME_NATIVE;
    root._is_entry = false;
    for (Walker walker : {Walker::DWARF, Walker::VM}) {
        SCOPED_TRACE(walkerName(walker));
        for (unsigned advance : {4u, 8u}) {
            SCOPED_TRACE(advance);
            const void* pc = reinterpret_cast<const void*>(lib_base + range_start + advance);
            WalkResult result = walk(walker, pc, frameAt(scratch, 0), kMaxDepth);
            ASSERT_EQ(1, result.depth);
            CallTrace trace(result.truncated, result.depth, 1);
            Buffer buffer;
            RecordingTestAccessor::writeHeader(&buffer, &trace, &root);
            ASSERT_EQ(3, buffer.offset());
            EXPECT_EQ(advance == 4 ? 1 : 0, buffer.data()[1]);
        }
    }
}

// A well-formed resolved chain much deeper than max_depth: clamped and flagged,
// identically on all three walkers. Baseline for the unresolved cases below.
TEST_P(StackWalkerTerminationTest, ChainDeeperThanMaxDepthIsTruncated) {
    const int n = 5 * kMaxDepth;
    for (int i = 0; i < n; i++) {
        plant(frameAt(scratch, i), (uintptr_t)frameAt(scratch, i + 1), pcAt(kLibBase, i + 1));
    }
    WalkResult r = walk(GetParam(), pcAt(kLibBase, 0), frameAt(scratch, 0), kMaxDepth);
    EXPECT_EQ(kMaxDepth, r.depth);
    EXPECT_TRUE(r.truncated);
}

// Every pc outside any library: walkVM takes its FP-chain fallback. The chain
// continues far past max_depth, so a bounded result that is not flagged
// truncated loses that fact; walkFP/walkDwarf flag the same chain.
TEST_P(StackWalkerTerminationTest, UnresolvedDeepChainIsBoundedAndFlagged) {
    const int n = 5 * kMaxDepth;
    for (int i = 0; i < n; i++) {
        plant(frameAt(scratch, i), (uintptr_t)frameAt(scratch, i + 1), pcAt(kNoLibBase, i + 1));
    }
    WalkResult r = walk(GetParam(), pcAt(kNoLibBase, 0), frameAt(scratch, 0), kMaxDepth);
    EXPECT_EQ(kMaxDepth, r.depth);
    EXPECT_TRUE(r.truncated) << "the chain continues past max_depth";
}

// Leaf resolves, callers do not. frames[0] is then a known frame, so
// dropUnknownLeaf() removes nothing and the limit check sees max_depth + 1.
TEST_P(StackWalkerTerminationTest, ResolvedLeafUnresolvedCallersIsFlagged) {
    const int n = 5 * kMaxDepth;
    for (int i = 0; i < n; i++) {
        plant(frameAt(scratch, i), (uintptr_t)frameAt(scratch, i + 1), pcAt(kNoLibBase, i + 1));
    }
    WalkResult r = walk(GetParam(), pcAt(kLibBase, 0), frameAt(scratch, 0), kMaxDepth);
    EXPECT_EQ(kMaxDepth, r.depth);
    EXPECT_TRUE(r.truncated);
}

INSTANTIATE_TEST_SUITE_P(AllWalkers, StackWalkerTerminationTest,
                         ::testing::Values(Walker::FP, Walker::DWARF, Walker::VM),
                         [](const ::testing::TestParamInfo<Walker>& info) {
                             return std::string(walkerName(info.param));
                         });

// An unknown leaf is dropped by the epilogue; the max_depth frames kept after
// the drop are walked frames 2..max_depth+1, in order, and nothing is written
// past frames[max_depth]. Resolved callers carry packed remote pc_offsets,
// which pins the frame order and identity.
TEST_F(StackWalkerTerminationVmTest, UnknownLeafDropKeepsWalkedFramesInOrder) {
    const int n = 5 * kMaxDepth;
    for (int i = 0; i < n; i++) {
        plant(frameAt(scratch, i), (uintptr_t)frameAt(scratch, i + 1), pcAt(kLibBase, i + 1));
    }

    ASGCT_CallFrame frames[kWords];
    const jmethodID kSentinel = (jmethodID)0x1;
    for (size_t i = 0; i < kWords; i++) {
        frames[i].bci = BCI_ERROR;
        frames[i].method_id = kSentinel;
    }

    WalkResult r = walkVmBuffered(ALLOC_SAMPLE, pcAt(kNoLibBase, 0), frameAt(scratch, 0),
                                  kMaxDepth, frames);

    EXPECT_EQ(kMaxDepth, r.depth);
    EXPECT_TRUE(r.truncated) << "the chain continues past max_depth";
    for (int i = 0; i < kMaxDepth; i++) {
        ASSERT_EQ(BCI_NATIVE_FRAME_REMOTE, frames[i].bci) << "frame " << i;
        // Walked frame i+2 carries pc pcAt(kLibBase, i+1); the walk resolves
        // the attribution pc (return address minus one) and packs its offset
        // against the library's image base.
        uintptr_t expected_offset = (uintptr_t)attributionPC(pcAt(kLibBase, i + 1), true) - (uintptr_t)kLibBase;
        EXPECT_EQ(expected_offset,
                  Profiler::RemoteFramePacker::unpackPcOffset((unsigned long)frames[i].method_id))
            << "frame " << i;
    }
    // The stale slot past the kept frames still holds the last recorded frame
    // (walked frame max_depth + 1): this is what distinguishes "recorded and
    // dropped" from "never recorded" — a skipped leaf would shift every
    // recorded frame down one and leave a different pc here.
    EXPECT_EQ(BCI_NATIVE_FRAME_REMOTE, frames[kMaxDepth].bci);
    EXPECT_EQ((uintptr_t)attributionPC(pcAt(kLibBase, kMaxDepth), true) - (uintptr_t)kLibBase,
              Profiler::RemoteFramePacker::unpackPcOffset((unsigned long)frames[kMaxDepth].method_id));
    for (size_t i = kMaxDepth + 1; i < kWords; i++) {
        ASSERT_EQ(kSentinel, frames[i].method_id) << "slot " << i;
        ASSERT_EQ(BCI_ERROR, frames[i].bci) << "slot " << i;
    }
}

// Boundary: an unknown leaf on a stack that ends below the limit. The trace
// must stay complete — guards against over-flagging every unknown-leaf walk.
// The exact-limit boundary (max_depth + 1 recorded, dropped to max_depth) is
// pinned by UnknownLeafDropKeepsWalkedFramesInOrder and
// UnresolvedDeepChainIsBoundedAndFlagged; how many frames a null-terminated
// chain yields below the limit differs per platform (the step into the frame
// whose fp is 0 fails on Linux, records on macOS), so this case asserts the
// invariant, not an exact count.
TEST_F(StackWalkerTerminationVmTest, UnknownLeafBelowLimitIsNotFlagged) {
    const int n = kMaxDepth - 1;
    for (int i = 0; i < n; i++) {
        uintptr_t next = i + 1 < n ? (uintptr_t)frameAt(scratch, i + 1) : 0;
        plant(frameAt(scratch, i), next, pcAt(kNoLibBase, i + 1));
    }

    ASGCT_CallFrame frames[kWords];
    WalkResult r = walkVmBuffered(ALLOC_SAMPLE, pcAt(kNoLibBase, 0), frameAt(scratch, 0),
                                  kMaxDepth, frames);

    // How many of the planted frames the walk records before refusing the
    // step into the frame whose fp is 0 differs per platform; the invariant
    // under test does not: a walk that ends below the limit is not flagged.
    EXPECT_GE(r.depth, 1);
    EXPECT_LT(r.depth, kMaxDepth);
    EXPECT_FALSE(r.truncated) << "the stack ends before the limit";
}
