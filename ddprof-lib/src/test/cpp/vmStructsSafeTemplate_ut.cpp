/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include "../../main/cpp/codeCache.h"
#include "../../main/cpp/counters.h"
#include "../../main/cpp/hotspot/klassTraceId.h"
#include "../../main/cpp/hotspot/vmStructs.inline.h"
#include "../../main/cpp/profiler.h"
#include "../../main/cpp/stackWalker.inline.h"
#include "../../main/cpp/threadLocalData.inline.h"
#include "protectedWindowTestSupport.h"
#include "safeAccessTestSupport.h"

#include <cstdint>
#include <cstring>
#include <memory>

// The `template <MemoryAccess access>` contract: SAFE_ACCESS reads through SafeAccess and
// returns the fallback on a fault; DIRECT_ACCESS is a plain load that only a
// sigsetjmp window recovers, and debug builds assert that one is active.

class VMStructsLoads : VMStructs {
public:
    template <MemoryAccess access>
    static void* loadPtr(const void* addr, void* fallback) { return VMStructs::loadPtr<access>(addr, fallback); }
    template <MemoryAccess access>
    static int32_t load32(const void* addr, int32_t fallback) { return VMStructs::load32<access>(addr, fallback); }
    template <MemoryAccess access>
    static uint16_t loadU16(const void* addr, uint16_t fallback) { return VMStructs::loadU16<access>(addr, fallback); }

    // Points VMThread::osThreadState() at offset 0 of a fake thread and OSThread, restored on scope exit.
    class ScopedOsThreadOffsets {
        int _saved_thread = VMStructs::_thread_osthread_offset;
        int _saved_state = VMStructs::_osthread_state_offset;
    public:
        ScopedOsThreadOffsets() {
            VMStructs::_thread_osthread_offset = 0;
            VMStructs::_osthread_state_offset = 0;
        }
        ~ScopedOsThreadOffsets() {
            VMStructs::_thread_osthread_offset = _saved_thread;
            VMStructs::_osthread_state_offset = _saved_state;
        }
    };
};

class VMStructsSafeTemplateTest : public ::testing::Test {
protected:
    void SetUp() override {
        ProfiledThread::initCurrentThread();
        _pt = ProfiledThread::current();
        ASSERT_NE(nullptr, _pt);
        ASSERT_FALSE(_pt->isProtected());
        // Profiler's handler: SafeAccess faults resume with the fallback, any
        // other fault in a window siglongjmps to its landing pad. No address
        // range is set, so checkFault() recovers every pc.
        _handlers = std::make_unique<ProfilerFaultHandlersScope>();
        ASSERT_TRUE(_page.ok());
    }

    void TearDown() override {
        _handlers.reset();
        ProfiledThread::release();
    }

    void* guard() const { return _page.guardStart(); }

    ProfiledThread* _pt = nullptr;
    GuardedPage _page;
    std::unique_ptr<ProfilerFaultHandlersScope> _handlers;
};

TEST_F(VMStructsSafeTemplateTest, SafeLoadsReturnTheFallbackOnAFault) {
    void* fallback = reinterpret_cast<void*>(0x1234);
    EXPECT_EQ(fallback, VMStructsLoads::loadPtr<SAFE_ACCESS>(guard(), fallback));
    EXPECT_EQ(-7, VMStructsLoads::load32<SAFE_ACCESS>(guard(), -7));
    EXPECT_FALSE(vmReadableRange<SAFE_ACCESS>(guard(), sizeof(void*)));
    // A range that ends on the guard page is rejected too.
    EXPECT_FALSE(vmReadableRange<SAFE_ACCESS>(static_cast<char*>(guard()) - 4, sizeof(void*)));
    EXPECT_FALSE(_pt->isProtected());
}

// The walkers rely on this to treat a thread that is exiting as TERMINATED, not to fault.
TEST_F(VMStructsSafeTemplateTest, SafeOsThreadStateIsTerminatedWhenTheOsThreadIsUnreadable) {
    VMStructsLoads::ScopedOsThreadOffsets offsets;
    int readable_state = static_cast<int>(OSThreadState::RUNNABLE);
    void* readable_os_thread = &readable_state;
    VMThread* readable = reinterpret_cast<VMThread*>(&readable_os_thread);
    EXPECT_EQ(OSThreadState::RUNNABLE, readable->osThreadState<SAFE_ACCESS>());

    void* released_os_thread = guard();
    VMThread* released = reinterpret_cast<VMThread*>(&released_os_thread);
    EXPECT_EQ(OSThreadState::TERMINATED, released->osThreadState<SAFE_ACCESS>());
    EXPECT_FALSE(_pt->isProtected());
}

TEST_F(VMStructsSafeTemplateTest, SafeLoadsReadReadableMemory) {
    void* word = reinterpret_cast<void*>(0x5678);
    int32_t value = 42;
    EXPECT_EQ(word, VMStructsLoads::loadPtr<SAFE_ACCESS>(&word, nullptr));
    EXPECT_EQ(42, VMStructsLoads::load32<SAFE_ACCESS>(&value, -1));
    EXPECT_TRUE(vmReadableRange<SAFE_ACCESS>(&word, sizeof(word)));
}

TEST_F(VMStructsSafeTemplateTest, PlainLoadsInsideAWindowReadWithoutSafeAccess) {
    void* word = reinterpret_cast<void*>(0x5678);
    int32_t value = 42;
#ifdef DEBUG
    long long fetches = Counters::getCounter(SAFEFETCH_WHILE_PROTECTED);
#endif
    void* loaded = nullptr;
    int32_t loaded32 = 0;
    bool readable = false;
    ASSERT_TRUE(runInProtectedWindow(_pt, [&] {
        loaded = VMStructsLoads::loadPtr<DIRECT_ACCESS>(&word, nullptr);
        loaded32 = VMStructsLoads::load32<DIRECT_ACCESS>(&value, -1);
        readable = vmReadableRange<DIRECT_ACCESS>(&word, sizeof(word));
    }));
    EXPECT_EQ(word, loaded);
    EXPECT_EQ(42, loaded32);
    EXPECT_TRUE(readable);
#ifdef DEBUG
    EXPECT_EQ(fetches, Counters::getCounter(SAFEFETCH_WHILE_PROTECTED))
        << "a DIRECT_ACCESS load must not go through SafeAccess";
#endif
}

// The sanitizer builds abort on a checked misaligned load; walk-path plain loads
// read untrusted slots, so they must load instead of reporting from a signal handler.
TEST_F(VMStructsSafeTemplateTest, PlainLoadsReadMisalignedMemory) {
#ifndef ASAN_ENABLED
    GTEST_SKIP() << "only the sanitizer builds check alignment";
#endif
    alignas(16) unsigned char bytes[32] = {};
    for (size_t i = 0; i < sizeof(bytes); i++) {
        bytes[i] = static_cast<unsigned char>(i + 1);
    }
    const unsigned char* misaligned = bytes + 1;
    uintptr_t expected_ptr = 0;
    int32_t expected32 = 0;
    uint16_t expected16 = 0;
    memcpy(&expected_ptr, misaligned, sizeof(expected_ptr));
    memcpy(&expected32, misaligned, sizeof(expected32));
    memcpy(&expected16, misaligned, sizeof(expected16));
    void* ptr = nullptr;
    void* slot = nullptr;
    int32_t value32 = 0;
    uint16_t value16 = 0;
    ASSERT_TRUE(runInProtectedWindow(_pt, [&] {
        ptr = VMStructsLoads::loadPtr<DIRECT_ACCESS>(misaligned, nullptr);
        value32 = VMStructsLoads::load32<DIRECT_ACCESS>(misaligned, -1);
        value16 = VMStructsLoads::loadU16<DIRECT_ACCESS>(misaligned, 0);
        slot = loadStackSlot(reinterpret_cast<void**>(const_cast<unsigned char*>(misaligned)));
    }));
    EXPECT_EQ(expected_ptr, reinterpret_cast<uintptr_t>(ptr));
    EXPECT_EQ(expected32, value32);
    EXPECT_EQ(expected16, value16);
    EXPECT_EQ(expected_ptr, reinterpret_cast<uintptr_t>(slot));
}

TEST_F(VMStructsSafeTemplateTest, PlainLoadFaultReachesTheLandingPad) {
    for (int i = 0; i < 2; i++) {
        SCOPED_TRACE(i);
        volatile bool after_fault = false;
        // A volatile sink keeps release builds from dropping the unused load.
        volatile intptr_t sink = 0;
        bool completed = runInProtectedWindow(_pt, [&] {
            if (i == 0) {
                sink = (intptr_t)VMStructsLoads::loadPtr<DIRECT_ACCESS>(guard(), nullptr);
            } else {
                sink = VMStructsLoads::load32<DIRECT_ACCESS>(guard(), 0);
            }
            after_fault = true;
        });
        EXPECT_FALSE(completed) << "the fault must siglongjmp to the landing pad";
        EXPECT_FALSE(after_fault);
        EXPECT_FALSE(_pt->isProtected()) << "the landing pad must restore the previous context";
    }
}

// DIRECT_ACCESS range checks touch every page: a range that starts readable and
// ends on the guard page faults into the window rather than passing.
TEST_F(VMStructsSafeTemplateTest, PlainRangeCheckFaultsOnTheUnreadablePage) {
    volatile bool after_fault = false;
    bool completed = runInProtectedWindow(_pt, [&] {
        vmReadableRange<DIRECT_ACCESS>(static_cast<char*>(guard()) - 4, sizeof(void*));
        after_fault = true;
    });
    EXPECT_FALSE(completed);
    EXPECT_FALSE(after_fault);
    EXPECT_FALSE(_pt->isProtected());
}

// A range that would wrap past UINTPTR_MAX is rejected before any page is touched.
TEST_F(VMStructsSafeTemplateTest, PlainRangeCheckRejectsAWrappingRange) {
    bool readable = true;
    ASSERT_TRUE(runInProtectedWindow(_pt, [&] {
        readable = vmReadableRange<DIRECT_ACCESS>(reinterpret_cast<const void*>(UINTPTR_MAX - 2), 8);
    })) << "the wrapping range was touched";
    EXPECT_FALSE(readable);
}

// A u16 field is only 2-byte aligned, and may end a mapped page: loadU16<DIRECT_ACCESS>
// reads exactly those 16 bits, so a field right before the guard page reads fine.
TEST_F(VMStructsSafeTemplateTest, U16LoadReadsOnlyTheField) {
    unsigned char* field = reinterpret_cast<unsigned char*>(guard()) - 2;
    field[0] = 0x34;
    field[1] = 0x12;
    uint16_t plain = 0;
    ASSERT_TRUE(runInProtectedWindow(_pt, [&] { plain = VMStructsLoads::loadU16<DIRECT_ACCESS>(field, 0); }))
        << "a read wider than the field ran into the guard page";
    EXPECT_EQ(0x1234, plain);
    alignas(8) unsigned char bytes[4] = {0x34, 0x12, 0x78, 0x56};
    EXPECT_EQ(0x1234, VMStructsLoads::loadU16<SAFE_ACCESS>(bytes, 0));
    // SafeAccess has no 16-bit fetch: its 4-byte read here faults to the fallback.
    EXPECT_EQ(0xFFFF, VMStructsLoads::loadU16<SAFE_ACCESS>(field, 0xFFFF));
}

TEST_F(VMStructsSafeTemplateTest, KlassTraceIdReadHonorsSafe) {
    struct RestoreOffset {
        int saved = KlassTraceId::offset();
        ~RestoreOffset() { KlassTraceId::setOffsetForTest(saved); }
    } restore;
    KlassTraceId::setOffsetForTest(8);
    uint64_t klass[2] = {0, (uint64_t{31337} << 16) | 0xab};

    uint64_t id = 0;
    EXPECT_TRUE(KlassTraceId::read<SAFE_ACCESS>(klass, &id));
    EXPECT_EQ(31337u, id);

    // The field lies on the guard page.
    const void* faulting_klass = static_cast<char*>(guard()) - 8;
    EXPECT_FALSE(KlassTraceId::read<SAFE_ACCESS>(faulting_klass, &id));

    id = 0;
    ASSERT_TRUE(runInProtectedWindow(_pt, [&] { EXPECT_TRUE(KlassTraceId::read<DIRECT_ACCESS>(klass, &id)); }));
    EXPECT_EQ(31337u, id);

    volatile bool after_fault = false;
    EXPECT_FALSE(runInProtectedWindow(_pt, [&] {
        KlassTraceId::read<DIRECT_ACCESS>(faulting_klass, &id);
        after_fault = true;
    }));
    EXPECT_FALSE(after_fault);
}

// read_mark<DIRECT_ACCESS> reads the mark inside a window. A walk can read a NativeFunc
// that a library unload freed: under ASan the plain load must not report from the walk.
TEST_F(VMStructsSafeTemplateTest, PlainReadMarkReadsLiveAndFreedNativeFuncs) {
    char* name = NativeFunc::create("plain_read_mark", 1);
    ASSERT_NE(nullptr, name);
    NativeFunc::set_mark(name, MARK_INTERPRETER);
    char mark = 0;
    ASSERT_TRUE(runInProtectedWindow(_pt, [&] { mark = NativeFunc::read_mark<DIRECT_ACCESS>(name); }));
    EXPECT_EQ(MARK_INTERPRETER, mark);
    NativeFunc::destroy(name);
#ifdef ASAN_ENABLED
    volatile char sink = 0;
    EXPECT_TRUE(runInProtectedWindow(_pt, [&] { sink = NativeFunc::read_mark<DIRECT_ACCESS>(name); }));
#endif
}

#ifdef DEBUG
using VMStructsSafeTemplateDeathTest = VMStructsSafeTemplateTest;

TEST_F(VMStructsSafeTemplateDeathTest, PlainAccessOutsideAWindowAborts) {
    void* word = nullptr;
    int32_t value = 0;
    uint64_t id = 0;
    KlassTraceId::setOffsetForTest(0);
    EXPECT_DEATH(VMStructsLoads::loadPtr<DIRECT_ACCESS>(&word, nullptr), "crashProtectionActive");
    EXPECT_DEATH(VMStructsLoads::load32<DIRECT_ACCESS>(&value, 0), "crashProtectionActive");
    EXPECT_DEATH(vmReadableRange<DIRECT_ACCESS>(&word, sizeof(word)), "crashProtectionActive");
    EXPECT_DEATH(KlassTraceId::read<DIRECT_ACCESS>(&word, &id), "crashProtectionActive");
    EXPECT_DEATH(VMSymbol::load_then_cast<DIRECT_ACCESS>(&word), "crashProtectionActive");
    KlassTraceId::setOffsetForTest(-1);
}
#endif
