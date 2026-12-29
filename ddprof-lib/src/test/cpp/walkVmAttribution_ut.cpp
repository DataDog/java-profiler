/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

// Gates the address split in Profiler::resolveNativeFrameForWalkVM, which
// HotspotSupport::walkVM relies on for every non-Java frame: range lookups
// (findLibraryByAddress/binarySearch) key off the attribution address so a
// call that is the last instruction of its caller still resolves to the
// caller, while the remote-symbolication pc_offset is derived from that same
// attribution address because its meaning is a cross-team wire contract.
//
// These use synthetic CodeCaches rather than the test binary's own symbols,
// so unlike returnAddressAttribution_ut.cpp they need no GNU-as/ELF-CFI asm
// and no reliance on updateSymbols() parsing the main executable -- they run
// on every platform this repo builds.

#include <gtest/gtest.h>
#include <cstdint>
#include <cstring>
#include <memory>
#include <ucontext.h>
#include <sys/mman.h>
#include "arch.h"
#include "codeCache.h"
#include "dwarf.h"
#include "dwarfStep.inline.h"
#include "event.h"
#include "gtest_crash_handler.h"
#include "hotspot/hotspotSupport.h"
#include "libraries.h"
#include "os.h"
#include "profiler.h"
#include "stackFrame.h"
#include "stackWalker.inline.h"
#include "threadLocalData.inline.h"
#include "vmEntry.h"
#include "protectedWindowTestSupport.h"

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
                      int lock_index, bool* truncated, bool seeded_from_anchor = false) {
        StackFrame frame(ucontext);
        return HotspotSupport::walkVM(ucontext, frames, max_depth, features,
                                      event_type, reinterpret_cast<const void *>(frame.pc()),
                                      false, frame.sp(), frame.fp(), lock_index, truncated,
                                      seeded_from_anchor);
    }

    // Seeds the walk independently of `ucontext`, which may be null, as the
    // register-less production callers do.
    static int walkVMFrom(void* ucontext, ASGCT_CallFrame* frames, int max_depth,
                          const void* pc, bool pc_is_return_address,
                          uintptr_t sp, uintptr_t fp) {
        StackWalkFeatures features{};
        return HotspotSupport::walkVM(ucontext, frames, max_depth, features,
                                      EXECUTION_SAMPLE, pc, pc_is_return_address, sp, fp,
                                      /*lock_index=*/0, /*truncated=*/nullptr);
    }
};

namespace {

// Far above anything the loader maps, so these never overlap a real library
// in the process-wide set they are published into.
const char* const kSymbolLibBase = (const char*)0x5a5a00000000ULL;
const char* const kBareLibBase   = (const char*)0x5a5b00000000ULL;
const size_t kLibSpan = 0x1000;

// Zero-gap pair: `second` starts on the byte immediately after `first` ends,
// which is exactly where a return address lands when the call is the last
// instruction of `first`.
const int kFirstOff  = 0x100;
const int kFuncLen   = 0x10;
const int kBoundary  = kFirstOff + kFuncLen;

// No symbol covers this, so resolution falls through to the library-relative
// packing path that carries pc_offset.
const int kUnnamedOff = 0x800;

// CodeCacheArray is append-only and the set is process-wide, so the caches are
// built and published exactly once however many fixtures ask for them.
void ensureSyntheticLibsRegistered() {
    static const bool registered = [] {
        static CodeCache symbol_lib("walkvm_attr_symbols", /*lib_index=*/-1,
                                    kSymbolLibBase, kSymbolLibBase + kLibSpan,
                                    /*image_base=*/kSymbolLibBase);
        symbol_lib.add(kSymbolLibBase + kFirstOff, kFuncLen, "walkvm_attr_first");
        symbol_lib.add(kSymbolLibBase + kBoundary, kFuncLen, "walkvm_attr_second");
        symbol_lib.sort();

        static CodeCache bare_lib("walkvm_attr_nosymbols", /*lib_index=*/-1,
                                  kBareLibBase, kBareLibBase + kLibSpan,
                                  /*image_base=*/kBareLibBase);

        bool ok = Libraries::instance()->addLibraryForTest(&symbol_lib);
        ok = Libraries::instance()->addLibraryForTest(&bare_lib) && ok;
        return ok;
    }();
    ASSERT_TRUE(registered);
}

class WalkVmAttributionTest : public ::testing::Test {
  protected:
    static void SetUpTestSuite() { ensureSyntheticLibsRegistered(); }

    void SetUp() override {
        ProfiledThread::initCurrentThread();
        ASSERT_NE(nullptr, ProfiledThread::current());
    }

    void TearDown() override { ProfiledThread::release(); }

    // Inside a window, as walkVM() calls it.
    static Profiler::NativeFrameResolution resolve(const char* pc, bool pc_is_ra) {
        Profiler::NativeFrameResolution resolution(static_cast<const char*>(nullptr), 0);
        EXPECT_TRUE(runInProtectedWindow(ProfiledThread::current(), [&] {
            resolution = Profiler::instance()->resolveNativeFrameForWalkVM(
                (uintptr_t)pc, pc_is_ra, /*lock_index=*/0);
        }));
        return resolution;
    }
};

// The defect this fix addresses: at a zero-gap boundary the raw return
// address names the following function, and only the attribution address
// still names the caller that actually made the call.
TEST_F(WalkVmAttributionTest, ReturnAddressAtZeroGapBoundaryResolvesToTheCaller) {
    const char* boundary = kSymbolLibBase + kBoundary;

    Profiler::NativeFrameResolution exact = resolve(boundary, /*pc_is_ra=*/false);
    ASSERT_EQ(BCI_NATIVE_FRAME, exact.bci);
    ASSERT_NE(nullptr, exact.method_name);
    EXPECT_STREQ("walkvm_attr_second", exact.method_name)
        << "an exact pc on the first byte of a function resolves to that function";

    Profiler::NativeFrameResolution as_ra = resolve(boundary, /*pc_is_ra=*/true);
    ASSERT_EQ(BCI_NATIVE_FRAME, as_ra.bci);
    ASSERT_NE(nullptr, as_ra.method_name);
    EXPECT_STREQ("walkvm_attr_first", as_ra.method_name)
        << "the same address flagged as a return address must resolve to the caller, "
        << "not to whatever happens to follow it";
}

// Inside a function the adjustment must be invisible -- it only ever moves the
// lookup by one byte, so it may not reclassify a pc that is nowhere near a
// boundary.
TEST_F(WalkVmAttributionTest, AddressInsideAFunctionResolvesTheSameEitherWay) {
    const char* inside = kSymbolLibBase + kFirstOff + kFuncLen / 2;

    Profiler::NativeFrameResolution exact = resolve(inside, /*pc_is_ra=*/false);
    Profiler::NativeFrameResolution as_ra = resolve(inside, /*pc_is_ra=*/true);

    ASSERT_NE(nullptr, exact.method_name);
    ASSERT_NE(nullptr, as_ra.method_name);
    EXPECT_STREQ("walkvm_attr_first", exact.method_name);
    EXPECT_STREQ("walkvm_attr_first", as_ra.method_name);
}

// The wire contract: the emitted offset is the attribution address minus the
// image base, the same address the lookups used, so an off-process symbolizer
// can resolve it without knowing how the frame was recovered -- and must not
// adjust it again.
TEST_F(WalkVmAttributionTest, PcOffsetUsesTheAttributionAddress) {
    const char* pc = kBareLibBase + kUnnamedOff;

    Profiler::NativeFrameResolution exact = resolve(pc, /*pc_is_ra=*/false);
    Profiler::NativeFrameResolution as_ra = resolve(pc, /*pc_is_ra=*/true);

    ASSERT_EQ(BCI_NATIVE_FRAME_REMOTE, exact.bci);
    ASSERT_EQ(BCI_NATIVE_FRAME_REMOTE, as_ra.bci);

    uintptr_t exact_off = Profiler::RemoteFramePacker::unpackPcOffset(exact.packed_remote_frame);
    uintptr_t as_ra_off = Profiler::RemoteFramePacker::unpackPcOffset(as_ra.packed_remote_frame);

    EXPECT_EQ((uintptr_t)kUnnamedOff, exact_off)
        << "an exact pc is already the instruction to symbolize, so it is emitted as-is";
    EXPECT_EQ((uintptr_t)kUnnamedOff - 1, as_ra_off)
        << "a return address is emitted as the address the call was made from, "
        << "so the symbolizer resolves the caller without adjusting anything itself";
}

// ===========================================================================
// walkVM end to end, over its native path.
//
// VMStructs is never initialised here, and its code-heap bounds keep their
// inverted defaults (NO_MIN_ADDRESS above NO_MAX_ADDRESS), so
// CodeHeap::contains() is false for every address and walkVM takes the
// non-Java branch on every frame. That is the native resolution and DWARF
// unwind this change touches, and it needs no JVM: walkVM reads its VMThread
// through JVMThread::isInitialized(), which is false here, so the walk uses
// the same NULL handling it would on a thread the JVM has not attached.
// ===========================================================================

constexpr char WALKVM_TEST_NAME[] = "WalkVmNativePathTest";

// Plants one synthetic linked frame so the walk steps off the ucontext leaf
// onto a caller whose pc comes out of a return-address slot -- the only way
// the per-frame flag is observable from outside. Slot offsets are read back
// from the fallback frame descriptor rather than restated, so this follows
// whatever layout the walker itself uses on this architecture.
//
// `sender_fp` terminates the walk one frame further up. It cannot be 0, which
// is the obvious choice and is wrong on Linux/aarch64: there
// default_frame has cfa_off == 0 and EMPTY_FRAME_SIZE == 0, so the step runs
//
//     sp = defaultSenderSP(sp, fp)
//
// and defaultSenderSP returns `fp` on Linux (it returns sp + 16 on Apple).
// A zero fp therefore becomes a zero sp, which trips the `sp < prev_sp` check
// *in the same step that recovered the caller's pc* -- the walk stops before
// the caller frame is ever recorded and the depth comes back 1 instead of 2.
// The same fixture passes on Apple aarch64, where defaultSenderSP ignores fp,
// and on x86_64, where EMPTY_FRAME_SIZE > 0 keeps that branch out of it.
//
// So point it at a higher, still-plausible slot in the caller's scratch and
// let the walk stop there instead: those slots are zeroed, so the frame above
// terminates on its own pc (dead zone on x86_64, the same sp check on aarch64)
// after the caller has been recorded.
void plantCallerFrame(uintptr_t frame_fp, uintptr_t sender_fp,
                      const void* return_address) {
    // Must be the descriptor the walker will actually get, which for a cache
    // carrying no DWARF table is CodeCache::_default_frame -- always
    // FrameDesc::default_frame, not fallback_default_frame(), which differs
    // from it on Apple aarch64 and would put these two stores in the wrong
    // slots.
    const FrameDesc& f = FrameDesc::default_frame;
    uintptr_t next_sp = frame_fp + (f.cfa >> 8);
    *(uintptr_t*)(next_sp + f.fp_off) = sender_fp;
    *(const void**)(next_sp + f.pc_off) = return_address;
}

class WalkVmNativePathTest : public ::testing::Test {
  protected:
    static constexpr int kMaxDepth = 8;

    void SetUp() override {
        installGtestCrashHandler<WALKVM_TEST_NAME>();
        ensureSyntheticLibsRegistered();
        ProfiledThread::initCurrentThread();
        ASSERT_NE(nullptr, ProfiledThread::current());

        _orig_hotspot = VMTestAccessor::getHotspot();
        VMTestAccessor::setHotspot(true);

        // walkVM dereferences the synthetic frame chain directly; keep a real
        // fault recoverable rather than taking the whole binary down.
        _orig_segv = OS::replaceSigsegvHandler(Profiler::segvHandler);
        _orig_bus = OS::replaceSigbusHandler(Profiler::busHandler);
    }

    void TearDown() override {
        OS::replaceSigsegvHandler(_orig_segv);
        OS::replaceSigbusHandler(_orig_bus);
        VMTestAccessor::setHotspot(_orig_hotspot);
        ProfiledThread::release();
        restoreDefaultSignalHandlers();
    }

    // Drives walkVM from a leaf pc with `caller_ra` planted in the caller's
    // return-address slot. EXECUTION_SAMPLE keeps `details` on so native
    // frames carry their resolved names.
    int walk(const void* leaf_pc, const void* caller_ra,
             ASGCT_CallFrame* frames, int max_depth, bool seeded_from_anchor = false,
             bool* truncated = nullptr) {
        static uintptr_t scratch[64];
        memset(scratch, 0, sizeof(scratch));
        uintptr_t frame_fp = (uintptr_t)&scratch[16];
        // Above frame_fp, word-aligned, and with its own slots inside scratch
        // so the frame that terminates the walk is itself readable.
        plantCallerFrame(frame_fp, (uintptr_t)&scratch[32], caller_ra);

        // A zeroed ucontext_t is only usable as-is on Linux, where uc_mcontext
        // is embedded by value. On Darwin it is a pointer, so StackFrame's very
        // first register access dereferences NULL -- and with the profiler's
        // SIGSEGV handler installed that faults in a loop rather than crashing.
        // Give it real storage to point at.
        ucontext_t uc{};
#ifdef __APPLE__
        _STRUCT_MCONTEXT64 mc{};
        uc.uc_mcontext = &mc;
#endif
        StackFrame frame(&uc);
        frame.pc() = (uintptr_t)leaf_pc;
        frame.sp() = frame_fp;
        frame.fp() = frame_fp;
        StackWalkFeatures features{};
        return HotspotSupportTestAccessor::walkVM(&uc, frames, max_depth, features,
                                                  EXECUTION_SAMPLE, /*lock_index=*/0,
                                                  truncated, seeded_from_anchor);
    }

    static const char* nameOf(const ASGCT_CallFrame& f) {
        return f.bci == BCI_NATIVE_FRAME ? (const char*)f.method_id : nullptr;
    }

    bool _orig_hotspot = false;
    SigAction _orig_segv = nullptr;
    SigAction _orig_bus = nullptr;
};

// The second frame store faults after depth++ at, below, or above the limit.
// Seeded allocation walks must return failure in all three cases for JVMTI retry.
class WalkVmSeededFaultTest : public WalkVmNativePathTest,
                              public ::testing::WithParamInterface<int> {
protected:
    void SetUp() override {
        WalkVmNativePathTest::SetUp();
        memory = mmap(nullptr, 2 * OS::page_size, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        ASSERT_NE(MAP_FAILED, memory);
        ASSERT_EQ(0, mprotect(static_cast<char *>(memory) + OS::page_size,
                              OS::page_size, PROT_NONE));
    }

    void TearDown() override {
        if (memory != MAP_FAILED) {
            munmap(memory, 2 * OS::page_size);
        }
        WalkVmNativePathTest::TearDown();
    }

    void *memory = MAP_FAILED;
};

TEST_P(WalkVmSeededFaultTest, FaultReturnsFailureRegardlessOfDepthLimit) {
    auto *frames = reinterpret_cast<ASGCT_CallFrame *>(
        static_cast<char *>(memory) + OS::page_size) - 1;
    bool truncated = false;
    int depth = walk(kSymbolLibBase + kFirstOff + 4, kSymbolLibBase + kBoundary + 4,
                     frames, GetParam(), true, &truncated);
    EXPECT_EQ(0, depth);
    EXPECT_EQ(BCI_NATIVE_FRAME, frames[0].bci);
    EXPECT_STREQ("walkvm_attr_first", nameOf(frames[0]));
    EXPECT_FALSE(ProfiledThread::current()->isProtected());
    EXPECT_EQ(0, getInSignalDepth());
}

INSTANTIATE_TEST_SUITE_P(DepthLimits, WalkVmSeededFaultTest, ::testing::Values(1, 2, 8));

class WalkVmSignalFaultTest : public WalkVmSeededFaultTest {};

TEST_P(WalkVmSignalFaultTest, FaultAtDepthLimitMarksTruncationAndClampsDepth) {
    auto* frames = reinterpret_cast<ASGCT_CallFrame*>(
        static_cast<char*>(memory) + OS::page_size) - 1;
    bool truncated = false;
    int depth = walk(kSymbolLibBase + kFirstOff + 4, kSymbolLibBase + kBoundary + 4,
                     frames, GetParam(), false, &truncated);
    EXPECT_TRUE(truncated);
    EXPECT_LE(depth, GetParam());
    EXPECT_FALSE(ProfiledThread::current()->isProtected());
    EXPECT_EQ(0, getInSignalDepth());
}

INSTANTIATE_TEST_SUITE_P(DepthLimits, WalkVmSignalFaultTest, ::testing::Values(1, 2));

// The point of threading the flag: the leaf pc comes from the ucontext and is
// exact, the frame above it comes out of a return-address slot. Both land on
// the same zero-gap boundary address, and they must resolve to different
// functions precisely because of that difference.
TEST_F(WalkVmNativePathTest, CallerFrameFromReturnSlotAttributesToTheCaller) {
    const char* boundary = kSymbolLibBase + kBoundary;
    ASGCT_CallFrame frames[kMaxDepth + 1];
    memset(frames, 0, sizeof(frames));

    int depth = walk(/*leaf_pc=*/boundary, /*caller_ra=*/boundary, frames, kMaxDepth);

    ASSERT_GE(depth, 2) << "expected the leaf plus the planted caller frame";

    EXPECT_STREQ("walkvm_attr_second", nameOf(frames[0]))
        << "the leaf pc came from the ucontext, so it is exact and names the "
        << "function starting at that byte";
    EXPECT_STREQ("walkvm_attr_first", nameOf(frames[1]))
        << "the caller pc came out of a return-address slot, so the same "
        << "address must attribute to the function that made the call";
}

}  // namespace

// ===========================================================================
// The CFA-register hole in walkVM's DWARF step.
//
// walkDwarf ends its cfa_reg chain with `else break`. walkVM instead
// pre-screens `cfa_reg == DW_REG_INVALID || cfa_reg > DW_REG_PLT` and then
// runs the same three arms with no else, so a register that is none of
// SP/FP/PLT and is <= DW_REG_PLT matches nothing and falls straight through
// without breaking: sp keeps the value it had on entry to the step, and the
// walk goes on to read the "caller's" fp and pc out of the *current* frame's
// slots.
//
// Reachable from real DWARF: DwarfParser takes the register straight off the
// wire (`cfa_reg = getLeb()` under DW_CFA_def_cfa / _def_cfa_register /
// _def_cfa_sf) and addRecord() only rejects it above 0xFF, so nothing
// narrows it to the three the walkers implement. A function whose CFA is
// based on any other register -- x86_64 DWARF numbers RBX 3, R12 12, and so
// on -- lands in the hole.
//
// These two tests are the same planted frame walked by each walker. walkDwarf
// stops at the leaf; walkVM currently does not, which is the divergence that
// has to be reconciled before the shared advanceDwarfFrame() can be a pure
// move.
// ===========================================================================

namespace {

const char* const kCfaHoleLibBase = (const char*)0x5a5c00000000ULL;

// A CFA register the walkers do not implement and that the pre-screen lets
// past: not DW_REG_SP/FP/PLT, not DW_REG_INVALID, and <= DW_REG_PLT.
// x86_64 DWARF numbers this one RBX.
const u32 kUnhandledCfaReg = 3;

const int kHoleLeafOff    = 0x100;
const int kHolePhantomOff = 0x200;
const int kHoleFuncLen    = 0x10;

// One past the phantom's last byte, so its attribution address (pc - 1) lands
// inside the phantom rather than in the gap ahead of it -- the same zero-gap
// shape the attribution tests above use.
const int kHolePlantedPcOff = kHolePhantomOff + kHoleFuncLen;

// Slot offsets for the planted frame. Both must be even: DW_PC_OFFSET is 1,
// so an odd fp_off would send the step down the DW_OP_breg arithmetic branch
// instead of the memory-slot one under test.
const int kHoleFpOff = 0x10;
const int kHolePcOff = 0x18;

// Non-zero so the aarch64 `cfa_off == 0` defaultSenderSP() branch stays out of
// this; the value is otherwise unused, because no cfa_reg arm claims it.
const int kHoleCfaOff = 0x10;

// The frame-pointer case. The fp handed to the walk is deliberately misaligned
// by one byte; this offset is chosen so that fp + cfa_off lands back on a
// word boundary. Without a check on fp itself the derived sp looks perfectly
// well-formed, so the `!aligned(sp)` test further down does not catch it and
// the walk proceeds off a frame pointer it should have rejected.
const int kFpGuardLeafOff = 0x300;
const int kFpGuardCfaOff = (int)sizeof(uintptr_t) - 1;

void ensureCfaHoleLibRegistered() {
    static const bool registered = [] {
        static CodeCache hole_lib("walkvm_cfa_hole", /*lib_index=*/-1,
                                  kCfaHoleLibBase, kCfaHoleLibBase + kLibSpan,
                                  /*image_base=*/kCfaHoleLibBase);
        hole_lib.setTextBase(kCfaHoleLibBase);
        hole_lib.add(kCfaHoleLibBase + kHoleLeafOff, kHoleFuncLen, "walkvm_cfa_hole_leaf");
        hole_lib.add(kCfaHoleLibBase + kHolePhantomOff, kHoleFuncLen, "walkvm_cfa_hole_phantom");
        hole_lib.add(kCfaHoleLibBase + kFpGuardLeafOff, kHoleFuncLen, "walkvm_fp_guard_leaf");
        hole_lib.sort();

        // Row 0 covers the leaf and carries the unhandled CFA register.
        // Row 1 covers everything above it with DW_REG_INVALID, so whichever
        // walker does step past row 0 stops on the next iteration instead of
        // running on through unplanted memory.
        FrameDesc rows[4];
        rows[0] = {(u32)kHoleLeafOff,
                   (u32)(kHoleCfaOff << 8) | kUnhandledCfaReg,
                   kHoleFpOff, kHolePcOff, 0};
        rows[1] = {(u32)(kHoleLeafOff + 0x80),
                   (u32)DW_REG_INVALID, kHoleFpOff, kHolePcOff, 0};
        // Frame-pointer rule, with an offset that re-aligns a deliberately
        // misaligned fp -- see kFpGuardCfaOff.
        rows[2] = {(u32)kFpGuardLeafOff,
                   (u32)(kFpGuardCfaOff << 8) | (u32)DW_REG_FP,
                   kHoleFpOff, kHolePcOff, 0};
        rows[3] = {(u32)(kFpGuardLeafOff + 0x80),
                   (u32)DW_REG_INVALID, kHoleFpOff, kHolePcOff, 0};
        FrameDesc* table = (FrameDesc*)malloc(sizeof(rows));
        memcpy(table, rows, sizeof(rows));
        // Before publication: setDwarfTable() asserts the cache is unpublished.
        hole_lib.setDwarfTable(table, 4);

        return Libraries::instance()->addLibraryForTest(&hole_lib);
    }();
    ASSERT_TRUE(registered);
}

// Lays out the frame both walkers are pointed at. The pc slot is filled at
// sp + kHolePcOff, i.e. in the frame the walker is standing in -- if a walker
// reads it, it did so without ever advancing sp off this frame.
uintptr_t plantHoleFrame(uintptr_t* scratch, size_t words, const void* planted_pc) {
    memset(scratch, 0, words * sizeof(uintptr_t));
    uintptr_t sp = (uintptr_t)&scratch[8];
    *(uintptr_t*)(sp + kHoleFpOff) = 0;  // unwalkable, so nothing chains past it
    *(const void**)(sp + kHolePcOff) = planted_pc;
    return sp;
}

}  // namespace

// Baseline: walkDwarf's `else break` is what the shared helper should keep.
TEST_F(WalkVmNativePathTest, WalkDwarfStopsOnAnUnhandledCfaRegister) {
    ensureCfaHoleLibRegistered();

    static uintptr_t scratch[64];
    const void* planted_pc = kCfaHoleLibBase + kHolePlantedPcOff;
    uintptr_t sp = plantHoleFrame(scratch, 64, planted_pc);

    ucontext_t uc{};
#ifdef __APPLE__
    _STRUCT_MCONTEXT64 mc{};
    uc.uc_mcontext = &mc;
#endif
    StackFrame frame(&uc);
    frame.pc() = (uintptr_t)(kCfaHoleLibBase + kHoleLeafOff);
    frame.sp() = sp;
    frame.fp() = sp;

    const void* callchain[kMaxDepth + 1];
    memset(callchain, 0, sizeof(callchain));
    StackContext java_ctx{};
    bool truncated = false;
    int depth = StackWalker::walkDwarf(&uc, callchain, kMaxDepth, &java_ctx, &truncated);

    EXPECT_EQ(1, depth)
        << "walkDwarf records the leaf and then breaks: the row's CFA register is "
        << "none of SP/FP/PLT, so there is no rule to derive the caller's sp from";
}

// The divergence. Same row, same planted frame, and walkVM keeps going --
// reading a pc out of the slot at the *leaf's* own sp, because no arm fired
// and nothing moved sp off this frame.
TEST_F(WalkVmNativePathTest, WalkVmAlsoStopsOnAnUnhandledCfaRegister) {
    ensureCfaHoleLibRegistered();

    static uintptr_t scratch[64];
    const void* planted_pc = kCfaHoleLibBase + kHolePlantedPcOff;
    uintptr_t sp = plantHoleFrame(scratch, 64, planted_pc);

    ucontext_t uc{};
#ifdef __APPLE__
    _STRUCT_MCONTEXT64 mc{};
    uc.uc_mcontext = &mc;
#endif
    StackFrame frame(&uc);
    frame.pc() = (uintptr_t)(kCfaHoleLibBase + kHoleLeafOff);
    frame.sp() = sp;
    frame.fp() = sp;

    ASGCT_CallFrame frames[kMaxDepth + 1];
    memset(frames, 0, sizeof(frames));
    StackWalkFeatures features{};
    int depth = HotspotSupportTestAccessor::walkVM(&uc, frames, kMaxDepth, features,
                                                   EXECUTION_SAMPLE, /*lock_index=*/0,
                                                   /*truncated=*/nullptr);

    ASSERT_GE(depth, 1);
    EXPECT_STREQ("walkvm_cfa_hole_leaf", nameOf(frames[0]))
        << "the leaf pc came from the ucontext and names the function it sits in";

    EXPECT_EQ(1, depth)
        << "walkVM must break on an unhandled CFA register exactly as walkDwarf does. "
        << "It currently does not: the pre-screen passes cfa_reg=" << kUnhandledCfaReg
        << " through, no SP/FP/PLT arm claims it, and with no else the step carries on "
        << "with sp unchanged -- so frame " << (depth > 1 ? 1 : 0) << " below was read "
        << "out of the leaf's own slots rather than the caller's: "
        << (depth > 1 && nameOf(frames[1]) ? nameOf(frames[1]) : "<none>");
}

// The other half of the reconcile, in the other direction: walkVM sanity-checks
// the frame pointer before deriving a CFA from it and walkDwarf did not. A
// misaligned fp whose offset re-aligns the result slips past every check that
// looks at sp, so only a check on fp itself stops the walk here.
TEST_F(WalkVmNativePathTest, WalkDwarfRejectsAMisalignedFramePointer) {
    ensureCfaHoleLibRegistered();

    static uintptr_t scratch[64];
    const void* planted_pc = kCfaHoleLibBase + kHolePlantedPcOff;
    uintptr_t sp = plantHoleFrame(scratch, 64, planted_pc);
    // Where the walk would land if it derived sp from the misaligned fp, so
    // that letting it through produces a visible second frame rather than a
    // silent stop somewhere further on.
    uintptr_t derived_sp = sp + 1 + kFpGuardCfaOff;
    *(uintptr_t*)(derived_sp + kHoleFpOff) = 0;
    *(const void**)(derived_sp + kHolePcOff) = planted_pc;

    ucontext_t uc{};
#ifdef __APPLE__
    _STRUCT_MCONTEXT64 mc{};
    uc.uc_mcontext = &mc;
#endif
    StackFrame frame(&uc);
    frame.pc() = (uintptr_t)(kCfaHoleLibBase + kFpGuardLeafOff);
    frame.sp() = sp;
    frame.fp() = sp + 1;  // misaligned by one byte

    const void* callchain[kMaxDepth + 1];
    memset(callchain, 0, sizeof(callchain));
    StackContext java_ctx{};
    bool truncated = false;
    int depth = StackWalker::walkDwarf(&uc, callchain, kMaxDepth, &java_ctx, &truncated);

    EXPECT_EQ(1, depth)
        << "walkDwarf must reject a misaligned frame pointer before deriving a CFA "
        << "from it. fp + " << kFpGuardCfaOff << " is word-aligned, so the sp checks "
        << "below see nothing wrong and the walk records a frame read through a "
        << "frame pointer that cannot be one";
}

// Friend of Profiler: convertNativeTrace and the remote switch are private.
class ProfilerTestAccessor {
  public:
    static void setRemoteSymbolication(bool enabled) {
        Profiler::instance()->_remote_symbolication = enabled;
    }
    static int convertNativeTrace(int native_frames, const void** callchain,
                                  ASGCT_CallFrame* frames) {
        return Profiler::instance()->convertNativeTrace(native_frames, callchain, frames,
                                                        /*lock_index=*/0,
                                                        /*skip_hook_prefix=*/false);
    }
};

namespace {

const char* const kMarkLibBase = reinterpret_cast<const char*>(0x5a5d00000000ULL);
const int kContRuntimeOff = 0x100;
const int kPlainCallerOff = 0x200;
const int kVmRuntimeOff = 0x300;
const int kAfterStopOff = 0x400;
const char* const kRemoteMarkLibBase = reinterpret_cast<const char*>(0x5a5f00000000ULL);
const char kRemoteBuildId[] = "walkvm-mark-build-id";

void addMarkedSymbols(CodeCache& lib, const char* base) {
    lib.add(base + kContRuntimeOff, kFuncLen, "walkvm_mark_cont_runtime");
    lib.add(base + kPlainCallerOff, kFuncLen, "walkvm_mark_plain_caller");
    lib.add(base + kVmRuntimeOff, kFuncLen, "walkvm_mark_vm_runtime");
    lib.add(base + kAfterStopOff, kFuncLen, "walkvm_mark_after_stop");
    lib.sort();
    lib.mark([](const char* n) { return strcmp(n, "walkvm_mark_cont_runtime") == 0; },
             MARK_CONT_RUNTIME);
    lib.mark([](const char* n) { return strcmp(n, "walkvm_mark_vm_runtime") == 0; },
             MARK_VM_RUNTIME);
}

void ensureMarkLibRegistered() {
    static const bool registered = [] {
        static CodeCache lib("walkvm_mark_symbols", /*lib_index=*/-1,
                             kMarkLibBase, kMarkLibBase + kLibSpan,
                             /*image_base=*/kMarkLibBase);
        addMarkedSymbols(lib, kMarkLibBase);
        static CodeCache remote_lib("walkvm_mark_remote", /*lib_index=*/-1,
                                    kRemoteMarkLibBase, kRemoteMarkLibBase + kLibSpan,
                                    /*image_base=*/kRemoteMarkLibBase);
        remote_lib.setBuildId(kRemoteBuildId, sizeof(kRemoteBuildId) - 1);
        addMarkedSymbols(remote_lib, kRemoteMarkLibBase);
        bool ok = Libraries::instance()->addLibraryForTest(&lib);
        return Libraries::instance()->addLibraryForTest(&remote_lib) && ok;
    }();
    ASSERT_TRUE(registered);
}

}  // namespace

class NativeFrameMarkTest : public ::testing::Test {
  protected:
    static void SetUpTestSuite() { ensureMarkLibRegistered(); }
};

// walkVM sets its freeze/thaw flag from the mark, then records the frame
// under its own symbol; only walk-control marks drop the name.
TEST_F(NativeFrameMarkTest, ContRuntimeMarkKeepsTheSymbolForWalkVM) {
    Profiler::NativeFrameResolution cont = Profiler::instance()->resolveNativeFrameForWalkVM(
            reinterpret_cast<uintptr_t>(kMarkLibBase + kContRuntimeOff + 4), /*pc_is_return_address=*/false, 0);
    EXPECT_EQ(MARK_CONT_RUNTIME, cont.mark);
    EXPECT_EQ(BCI_NATIVE_FRAME, cont.bci);
    EXPECT_STREQ("walkvm_mark_cont_runtime", cont.method_name);

    Profiler::NativeFrameResolution vm = Profiler::instance()->resolveNativeFrameForWalkVM(
            reinterpret_cast<uintptr_t>(kMarkLibBase + kVmRuntimeOff + 4), /*pc_is_return_address=*/false, 0);
    EXPECT_EQ(MARK_VM_RUNTIME, vm.mark);
    EXPECT_EQ(nullptr, vm.method_name);
}

// The FP/DWARF conversion walks through freeze/thaw frames and still stops at
// a walk-control mark.
TEST_F(NativeFrameMarkTest, NativeTraceContinuesThroughContRuntimeFrames) {
    const void* callchain[] = {kMarkLibBase + kContRuntimeOff + 4, kMarkLibBase + kPlainCallerOff + 4,
                               kMarkLibBase + kVmRuntimeOff + 4, kMarkLibBase + kAfterStopOff + 4};
    ASGCT_CallFrame frames[4]{};
    int depth = ProfilerTestAccessor::convertNativeTrace(4, callchain, frames);
    ASSERT_EQ(2, depth);
    EXPECT_EQ(BCI_NATIVE_FRAME, frames[0].bci);
    EXPECT_STREQ("walkvm_mark_cont_runtime", reinterpret_cast<const char*>(frames[0].method_id));
    EXPECT_EQ(BCI_NATIVE_FRAME, frames[1].bci);
    EXPECT_STREQ("walkvm_mark_plain_caller", reinterpret_cast<const char*>(frames[1].method_id));
}

// With remote symbolication the freeze/thaw frame is packed like an unmarked
// one, still reports its mark to walkVM, and does not end the FP/DWARF trace.
TEST_F(NativeFrameMarkTest, RemoteContRuntimeFramesArePackedAndWalkable) {
    ProfilerTestAccessor::setRemoteSymbolication(true);
    const char* cont_pc = kRemoteMarkLibBase + kContRuntimeOff + 4;
    Profiler::NativeFrameResolution cont = Profiler::instance()->resolveNativeFrameForWalkVM(
            reinterpret_cast<uintptr_t>(cont_pc), /*pc_is_return_address=*/false, 0);
    Profiler::NativeFrameResolution vm = Profiler::instance()->resolveNativeFrameForWalkVM(
            reinterpret_cast<uintptr_t>(kRemoteMarkLibBase + kVmRuntimeOff + 4), false, 0);
    const void* callchain[] = {cont_pc, kRemoteMarkLibBase + kPlainCallerOff + 4,
                               kRemoteMarkLibBase + kVmRuntimeOff + 4,
                               kRemoteMarkLibBase + kAfterStopOff + 4};
    ASGCT_CallFrame frames[4]{};
    int depth = ProfilerTestAccessor::convertNativeTrace(4, callchain, frames);
    ProfilerTestAccessor::setRemoteSymbolication(false);

    EXPECT_EQ(MARK_CONT_RUNTIME, cont.mark);
    EXPECT_FALSE(cont.is_marked());
    ASSERT_EQ(BCI_NATIVE_FRAME_REMOTE, cont.bci);
    EXPECT_EQ(static_cast<uintptr_t>(kContRuntimeOff + 4),
              Profiler::RemoteFramePacker::unpackPcOffset(cont.packed_remote_frame));
    EXPECT_EQ(0, Profiler::RemoteFramePacker::unpackMark(cont.packed_remote_frame));
    EXPECT_TRUE(vm.is_marked());
    EXPECT_EQ(BCI_NATIVE_FRAME, vm.bci);

    ASSERT_EQ(2, depth);
    EXPECT_EQ(BCI_NATIVE_FRAME_REMOTE, frames[0].bci);
    EXPECT_EQ(BCI_NATIVE_FRAME_REMOTE, frames[1].bci);
    EXPECT_EQ(0, Profiler::RemoteFramePacker::unpackMark(frames[0].packed_remote_frame));
}

// ===========================================================================
// Link-register recovery: a row with pc_off == DW_LINK_REGISTER (x30 not yet
// saved) takes its caller from LR only while the walk stands at the
// interrupted pc and sp of a real ucontext (LeafLink::owns()).
// ===========================================================================

namespace {

#if defined(__aarch64__)
void setLinkRegister(ucontext_t& uc, uintptr_t lr) {
#ifdef __APPLE__
    uc.uc_mcontext->__ss.__lr = lr;
#else
    uc.uc_mcontext.regs[30] = lr;
#endif
}
#endif

// A ucontext whose registers StackFrame can read on every platform.
struct ReadableContext {
    ucontext_t uc{};
#ifdef __APPLE__
    _STRUCT_MCONTEXT64 mc{};
#endif
    ReadableContext(const void* pc, uintptr_t sp) {
#ifdef __APPLE__
        uc.uc_mcontext = &mc;
#endif
        StackFrame frame(&uc);
        frame.pc() = reinterpret_cast<uintptr_t>(pc);
        frame.sp() = sp;
        frame.fp() = sp;
    }
    ReadableContext(const ReadableContext&) = delete;
    ReadableContext& operator=(const ReadableContext&) = delete;
};

const char* const kLrLibBase = reinterpret_cast<const char*>(0x5a5e00000000ULL);
const int kLrLeafOff   = 0x100;
const int kLrCallerOff = 0x200;
const int kLrFuncLen   = 0x10;
// Inside the caller, as the return address of a call it made.
const int kLrReturnOff = kLrCallerOff + 8;
// PAC/tag bits above the address, top byte included, which the walker must strip from LR.
const uintptr_t kLrTagBits = (0xa5ULL << 56) | (0x12ULL << 48);
// Non-zero, so the LR rule is checked against the pre-step sp, not the CFA.
const int kLrCfaOff = 16;

// Row 0: the leaf, CFA = SP + kLrCfaOff and the return address still in LR.
// Row 1: everything above it is DW_REG_INVALID, so the walk stops one frame up.
void ensureLrLibRegistered() {
    static const bool registered = [] {
        static CodeCache lr_lib("walkvm_lr", /*lib_index=*/-1,
                                kLrLibBase, kLrLibBase + kLibSpan,
                                /*image_base=*/kLrLibBase);
        lr_lib.setTextBase(kLrLibBase);
        lr_lib.add(kLrLibBase + kLrLeafOff, kLrFuncLen, "walkvm_lr_leaf");
        lr_lib.add(kLrLibBase + kLrCallerOff, kLrFuncLen, "walkvm_lr_caller");
        lr_lib.sort();

        FrameDesc rows[2];
        rows[0] = {static_cast<u32>(kLrLeafOff),
                   static_cast<u32>(DW_REG_SP) | static_cast<u32>(kLrCfaOff << 8), DW_SAME_FP,
                   DW_LINK_REGISTER, 0};
        rows[1] = {static_cast<u32>(kLrLeafOff + kLrFuncLen), static_cast<u32>(DW_REG_INVALID),
                   DW_SAME_FP, DW_LINK_REGISTER, 0};
        FrameDesc* table = static_cast<FrameDesc*>(malloc(sizeof(rows)));
        memcpy(table, rows, sizeof(rows));
        lr_lib.setDwarfTable(table, 2);
        return Libraries::instance()->addLibraryForTest(&lr_lib);
    }();
    ASSERT_TRUE(registered);
}

}  // namespace

TEST(LeafLinkTest, NullContextIsInvalidAndOwnsNothing) {
    LeafLink leaf = LeafLink::fromContext(nullptr);
    EXPECT_FALSE(leaf.valid);
    WalkPc walk_pc;
    walk_pc.setExactAddress(nullptr);
    EXPECT_FALSE(leaf.owns(walk_pc, 0))
        << "an invalid link must not match even a walk whose pc and sp equal its zeros";
}

TEST(LeafLinkTest, CapturesTheInterruptedRegisters) {
    static uintptr_t stack[4];
    const void* pc = kLrLibBase + kLrLeafOff;
    ReadableContext ctx(pc, reinterpret_cast<uintptr_t>(stack));
#if defined(__aarch64__)
    setLinkRegister(ctx.uc, reinterpret_cast<uintptr_t>(kLrLibBase + kLrReturnOff) | kLrTagBits);
#endif
    LeafLink leaf = LeafLink::fromContext(&ctx.uc);
    EXPECT_TRUE(leaf.valid);
    EXPECT_EQ(pc, leaf.pc);
    EXPECT_EQ(reinterpret_cast<uintptr_t>(stack), leaf.sp);
#if defined(__aarch64__)
    EXPECT_EQ(static_cast<const void*>(kLrLibBase + kLrReturnOff), leaf.lr);
#endif
}

class WalkVmLinkRegisterTest : public WalkVmNativePathTest {
  protected:
    void SetUp() override {
        WalkVmNativePathTest::SetUp();
        if (EMPTY_FRAME_SIZE > 0) {
            GTEST_SKIP() << "the return address is always on the stack here: "
                         << "EMPTY_FRAME_SIZE > 0 compiles the link-register rule out";
        }
        ensureLrLibRegistered();
        memset(_stack, 0, sizeof(_stack));
        _sp = reinterpret_cast<uintptr_t>(&_stack[16]);
    }

    // Walks from the leaf with `ctx` as the sample's registers. The seed is
    // passed separately, as walkVM's register-less callers do.
    int walkFromLeaf(void* ctx, const void* seed_pc, bool seed_is_return_address,
                     uintptr_t seed_sp) {
        memset(_frames, 0, sizeof(_frames));
        return HotspotSupportTestAccessor::walkVMFrom(ctx, _frames, kMaxDepth, seed_pc,
                                                      seed_is_return_address, seed_sp,
                                                      seed_sp);
    }

    ReadableContext* leafContext(const void* pc, uintptr_t sp) {
        _ctx.reset(new ReadableContext(pc, sp));
#if defined(__aarch64__)
        setLinkRegister(_ctx->uc,
                        reinterpret_cast<uintptr_t>(kLrLibBase + kLrReturnOff) | kLrTagBits);
#endif
        return _ctx.get();
    }

    bool anyErrorFrame(int depth) const {
        for (int i = 0; i < depth; i++) {
            if (_frames[i].bci == BCI_ERROR) return true;
        }
        return false;
    }

    const void* leafPc() const { return kLrLibBase + kLrLeafOff; }

    uintptr_t _stack[64];
    uintptr_t _sp = 0;
    ASGCT_CallFrame _frames[kMaxDepth + 1];
    std::unique_ptr<ReadableContext> _ctx;
};

// Control: the interrupted leaf gets its caller from LR.
TEST_F(WalkVmLinkRegisterTest, InterruptedLeafUnwindsThroughLinkRegister) {
    ReadableContext* ctx = leafContext(leafPc(), _sp);
    int depth = walkFromLeaf(&ctx->uc, leafPc(), false, _sp);
    ASSERT_EQ(2, depth);
    EXPECT_STREQ("walkvm_lr_leaf", nameOf(_frames[0]));
    EXPECT_STREQ("walkvm_lr_caller", nameOf(_frames[1]));
}

// No registers at all: the walk must stop at the leaf without reading any.
TEST_F(WalkVmLinkRegisterTest, NullContextStopsAtTheLeafWithoutFaulting) {
    int depth = walkFromLeaf(nullptr, leafPc(), false, _sp);
    ASSERT_EQ(1, depth);
    EXPECT_STREQ("walkvm_lr_leaf", nameOf(_frames[0]));
    EXPECT_FALSE(anyErrorFrame(depth))
        << "a register read from the null context faulted inside the protected walk";
}

// A seed that is not the interrupted pc (an anchor or a hook boundary) does
// not own the sample's LR.
TEST_F(WalkVmLinkRegisterTest, SeedOtherThanTheInterruptedPcIgnoresLinkRegister) {
    ReadableContext* ctx = leafContext(kLrLibBase + kLrCallerOff, _sp);
    int depth = walkFromLeaf(&ctx->uc, leafPc(), false, _sp);
    EXPECT_EQ(1, depth) << "LR belongs to the interrupted pc, not to this seed";
}

// A pc recovered from a return address means LR was already spent on it.
TEST_F(WalkVmLinkRegisterTest, ReturnAddressSeedIgnoresLinkRegister) {
    const void* ra = static_cast<const char*>(leafPc()) + 4;
    ReadableContext* ctx = leafContext(ra, _sp);
    int depth = walkFromLeaf(&ctx->uc, ra, true, _sp);
    EXPECT_EQ(1, depth);
}

TEST_F(WalkVmLinkRegisterTest, SeedOnAnotherStackPointerIgnoresLinkRegister) {
    ReadableContext* ctx = leafContext(leafPc(), _sp + 16);
    int depth = walkFromLeaf(&ctx->uc, leafPc(), false, _sp);
    EXPECT_EQ(1, depth);
}
