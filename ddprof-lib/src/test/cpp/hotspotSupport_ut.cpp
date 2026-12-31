/*
 * Copyright 2026, Datadog, Inc.
 */

#include <gtest/gtest.h>
#include <cstddef>
#include <cstring>
#include <functional>
#include <vector>
#include <sys/mman.h>
#include <unistd.h>
#include "../../main/cpp/asyncSampleMutex.h"
#include "../../main/cpp/jvmSupport.h"
#include "../../main/cpp/jvmThread.h"
#include "../../main/cpp/os.h"
#include "../../main/cpp/profiler.h"
#include "../../main/cpp/hotspot/hotspotSupport.h"
#include "../../main/cpp/gtest_crash_handler.h"
#include "../../main/cpp/hotspot/vmStructs.inline.h"
#include "../../main/cpp/libraries.h"
#include "../../main/cpp/stackWalker.h"
#include "../../main/cpp/stackWalker.inline.h"
#include "../../main/cpp/threadLocalData.inline.h"
#include "protectedWindowTestSupport.h"
#include "safeAccessTestSupport.h"
#include <new>
#include <signal.h>
#include <ucontext.h>

static constexpr char HOTSPOT_SUPPORT_TEST_NAME[] = "HotspotSupportTest";
class HotspotSupportGlobalSetup {
public:
    HotspotSupportGlobalSetup()  { installGtestCrashHandler<HOTSPOT_SUPPORT_TEST_NAME>(); }
    ~HotspotSupportGlobalSetup() { restoreDefaultSignalHandlers(); }
};
static HotspotSupportGlobalSetup hotspot_support_global_setup;

// Existing friend seam for receiver capture, ASGCT recovery and method-ID loading.
class HotspotSupportTestAccessor {
public:
    static VMSymbol* captureVtableReceiver(HotspotStackFrame& frame, uintptr_t pc,
                                          uintptr_t sp, uintptr_t fp, StackWalkFeatures features,
                                          jint* out_bci = nullptr) {
        return HotspotSupport::captureVtableReceiver(frame, pc, sp, fp, features, out_bci);
    }

    // Inside a window, as withUcontextFaultRecovery() runs it; a fault fails the test.
    static int getJavaTraceAsync(void* context, ASGCT_CallFrame* frames, int max_depth,
                                 StackContext* java_ctx, bool* truncated = nullptr) {
        HotspotStackFrame::RegisterSnapshot snapshot(context);
        volatile int depth = -1;
        EXPECT_TRUE(runInProtectedWindow(ProfiledThread::current(), [&] {
            depth = HotspotSupport::getJavaTraceAsync(context, frames, max_depth, java_ctx, truncated, snapshot);
        }));
        return depth;
    }

    static int getJavaTraceAsyncWithRecovery(void* context, ASGCT_CallFrame* frames, int max_depth,
                                             StackContext* java_ctx, bool* truncated) {
        volatile int depth = 0;
        return HotspotSupport::withUcontextFaultRecovery(
            context, ProfiledThread::current(), truncated, depth,
            [&](HotspotStackFrame::RegisterSnapshot& snapshot) {
                depth = HotspotSupport::getJavaTraceAsync(context, frames, max_depth, java_ctx, truncated, snapshot);
            });
    }

    static int walkVM(void* context, ASGCT_CallFrame* frames, int max_depth,
                      StackWalkFeatures features, bool seeded_from_anchor,
                      bool* truncated = nullptr) {
        HotspotStackFrame frame(context);
        return HotspotSupport::walkVM(context, frames, max_depth, features, EXECUTION_SAMPLE,
                                      reinterpret_cast<const void*>(frame.pc()), seeded_from_anchor,
                                      frame.sp(), frame.fp(), 0, truncated, seeded_from_anchor);
    }

    static bool loadMethodIDsIfNeededImpl(jvmtiEnv *jvmti, JNIEnv *jni, jclass klass, bool load_all) {
        return HotspotSupport::loadMethodIDsIfNeededImpl(jvmti, jni, klass, load_all);
    }
};

// ---------------------------------------------------------------------------
// Mock JVMTI infrastructure. With load_all=true, loadMethodIDsIfNeededImpl()
// skips its hidden-class/system-classloader checks entirely and calls
// patchClassLoaderData() (a no-op here, since VM::hotspot_version() defaults
// to 0 -- not 8 -- in this gtest binary with no live JVM attached) followed
// by JVMSupport::loadMethodIDsImpl(), whose only JVMTI calls are
// GetClassMethods and Deallocate.
// ---------------------------------------------------------------------------
static int g_get_class_methods_calls = 0;

static jvmtiError JNICALL mock_GetClassMethods_ok(jvmtiEnv*, jclass, jint* method_count_ptr, jmethodID** methods_ptr) {
    g_get_class_methods_calls++;
    *method_count_ptr = 0;
    *methods_ptr = nullptr;
    return JVMTI_ERROR_NONE;
}
static jvmtiError JNICALL mock_Deallocate_noop(jvmtiEnv*, unsigned char*) {
    return JVMTI_ERROR_NONE;
}

class HotspotSupportLoadMethodIDsTest : public ::testing::Test {
protected:
    jvmtiInterface_1_ tbl{};
    _jvmtiEnv mock_jvmti{};

    void SetUp() override {
        g_get_class_methods_calls = 0;
        tbl = jvmtiInterface_1_{};
        tbl.GetClassMethods = &mock_GetClassMethods_ok;
        tbl.Deallocate = &mock_Deallocate_noop;
        mock_jvmti.functions = &tbl;
    }
};

TEST_F(HotspotSupportLoadMethodIDsTest, LoadAllSucceedsAndCallsGetClassMethodsOnce) {
    jclass fake_klass = reinterpret_cast<jclass>(0x1);

    bool result = HotspotSupportTestAccessor::loadMethodIDsIfNeededImpl(
        &mock_jvmti, /*jni=*/nullptr, fake_klass, /*load_all=*/true);

    EXPECT_TRUE(result);
    EXPECT_EQ(1, g_get_class_methods_calls)
        << "the <clinit> resolve() fallback must go through this exact path "
           "(load_all=true), which is what now applies patchClassLoaderData() "
           "before allocating jmethodIDs";
}

// Model an uncompressed oop -> Klass -> Symbol chain. These scoped overrides
// use the same VMStructs offsets as production, without requiring a live JVM.
class VMStructsTestAccessor {
    bool _has_class_names = VMStructs::_has_class_names;
    int _narrow_klass_shift = VMStructs::_narrow_klass_shift;
    int _oop_klass_offset = VMStructs::_oop_klass_offset;
    int _klass_name_offset = VMStructs::_klass_name_offset;
    uint64_t _klass_size = VMStructs::TYPE_SIZE_NAME(VMKlass);
    uint64_t _symbol_size = VMStructs::TYPE_SIZE_NAME(VMSymbol);
    std::vector<std::function<void()>> _restores;
public:
    VMStructsTestAccessor() {
        VMStructs::_has_class_names = true;
        VMStructs::_narrow_klass_shift = -1;
        VMStructs::_oop_klass_offset = sizeof(uintptr_t);
        VMStructs::_klass_name_offset = 0;
        VMStructs::TYPE_SIZE_NAME(VMKlass) = sizeof(uintptr_t);
        VMStructs::TYPE_SIZE_NAME(VMSymbol) = sizeof(uintptr_t);
    }
    ~VMStructsTestAccessor() {
        for (auto it = _restores.rbegin(); it != _restores.rend(); ++it) (*it)();
        VMStructs::_has_class_names = _has_class_names;
        VMStructs::_narrow_klass_shift = _narrow_klass_shift;
        VMStructs::_oop_klass_offset = _oop_klass_offset;
        VMStructs::_klass_name_offset = _klass_name_offset;
        VMStructs::TYPE_SIZE_NAME(VMKlass) = _klass_size;
        VMStructs::TYPE_SIZE_NAME(VMSymbol) = _symbol_size;
    }
    VMStructsTestAccessor(const VMStructsTestAccessor&) = delete;
    VMStructsTestAccessor& operator=(const VMStructsTestAccessor&) = delete;
    void disableClassNames() { VMStructs::_has_class_names = false; }

    // Field-offset and version overrides for the vtable-receiver tri-state tests.
    void setKlassNameOffset(int v) { set(VMStructs::_klass_name_offset, v); }
    void setKlassAccessFlagsOffset(int v) { set(VMStructs::_klass_access_flags_offset, v); }
    void setInstanceKlassMiscFlagsOffset(int v) { set(VMStructs::_instance_klass_misc_flags_offset, v); }
    void setSymbolLengthOffset(int v) { set(VMStructs::_symbol_length_offset, v); }
    void setSymbolBodyOffset(int v) { set(VMStructs::_symbol_body_offset, v); }
    void setMiscIsAnonymousConstants(int anonymous, int unsafe_anonymous) {
        set(VMStructs::_InstanceKlass__misc_is_anonymous, anonymous);
        set(VMStructs::_InstanceKlass__misc_is_unsafe_anonymous, unsafe_anonymous);
    }

    template<typename T> void set(T& field, T value) {
        T previous = field;
        _restores.emplace_back([&field, previous] { field = previous; });
        field = value;
    }

    void useUncompressedKlass() {
        set(VMStructs::_compact_object_headers, false);
        set(VMStructs::_narrow_klass_shift, -1);
    }
    void useCompressedKlass(char* base, int shift) {
        set(VMStructs::_compact_object_headers, false);
        set(VMStructs::_narrow_klass_shift, shift);
        set(VMStructs::_narrow_klass_base, base);
    }
    // Models inflated marks as ObjectMonitor pointers until another inflated layout is set.
    void useCompactHeaders(char* base, int shift, long mark_klass_shift) {
        set(VMStructs::_compact_object_headers, true);
        set(VMStructs::_inflated_mark, VMStructs::InflatedMark::MonitorPointer);
        set(VMStructs::_narrow_klass_shift, shift);
        set(VMStructs::_markWord_klass_shift, mark_klass_shift);
        set(VMStructs::_narrow_klass_base, base);
    }
    void useInflatedMarkHeader() { set(VMStructs::_inflated_mark, VMStructs::InflatedMark::Header); }
    void useUnknownInflatedMark() { set(VMStructs::_inflated_mark, VMStructs::InflatedMark::Unknown); }
    using InflatedMark = VMStructs::InflatedMark;
    using BoolFlag = VMStructs::BoolFlag;
    static InflatedMark inflatedMarkFor(BoolFlag object_monitor_table, int hotspot_version) {
        return VMStructs::inflatedMarkFor(object_monitor_table, hotspot_version);
    }
    static uintptr_t monitorBit() { return VMStructs::MONITOR_BIT; }
    static uintptr_t lockMask() { return VMStructs::LOCK_MASK; }
};

class VMTestAccessor {
    bool _hotspot = VM::_hotspot;
    int _hotspot_version = VM::_hotspot_version;
public:
    VMTestAccessor() { VM::_hotspot = true; }
    ~VMTestAccessor() {
        VM::_hotspot = _hotspot;
        VM::_hotspot_version = _hotspot_version;
    }
    VMTestAccessor(const VMTestAccessor&) = delete;
    VMTestAccessor& operator=(const VMTestAccessor&) = delete;
    void setHotspotVersion(int v) { VM::_hotspot_version = v; }
    static JavaVM*& javaVM() { return VM::_vm; }
    static AsyncGetCallTrace& asgct() { return VM::_asyncGetCallTrace; }
};

class VtableReceiverCaptureTest : public ::testing::Test {
protected:
    VMTestAccessor _vm;
    VMStructsTestAccessor _layout;
    ucontext_t _ctx{};
#ifdef __APPLE__
    _STRUCT_MCONTEXT _mctx{};
#endif
    uintptr_t _symbol = 0;
    // Two slots of headroom keep a compressed base below the klass inside this array.
    void* _klass_area[3] = {nullptr, nullptr, &_symbol};
    void*& _klass = _klass_area[2];
    uintptr_t _oop[2] = {0, reinterpret_cast<uintptr_t>(&_klass)};
    uintptr_t _monitor = 0;
    StackWalkFeatures _features{};

    void SetUp() override {
#ifdef __APPLE__
        _ctx.uc_mcontext = &_mctx;
#endif
        HotspotStackFrame frame(&_ctx);
        frame.restore(0x1000, 0x2000, 0x3000);
        setReceiver(reinterpret_cast<uintptr_t>(_oop));
        _features.vtable_target = 1;
        ProfiledThread::initCurrentThread();
        ASSERT_NE(nullptr, ProfiledThread::current());
    }

    void TearDown() override {
        ProfiledThread::release();
    }

    void setReceiver(uintptr_t receiver) {
#if defined(__APPLE__) && defined(__aarch64__)
        _ctx.uc_mcontext->__ss.__x[1] = receiver;
#elif defined(__APPLE__) && defined(__x86_64__)
        _ctx.uc_mcontext->__ss.__rsi = receiver;
#elif defined(__aarch64__)
        _ctx.uc_mcontext.regs[1] = receiver;
#elif defined(__x86_64__)
        _ctx.uc_mcontext.gregs[REG_RSI] = receiver;
#endif
    }

    // Captures inside a window, like walkVM() and getJavaTraceAsync() do.
    VMSymbol* capture(uintptr_t pc = 0x1000, uintptr_t sp = 0x2000, uintptr_t fp = 0x3000,
                      jint* out_bci = nullptr) {
        HotspotStackFrame frame(&_ctx);
        VMSymbol* symbol = nullptr;
        EXPECT_TRUE(runInProtectedWindow(ProfiledThread::current(), [&] {
            symbol = HotspotSupportTestAccessor::captureVtableReceiver(frame, pc, sp, fp, _features, out_bci);
        }));
        return symbol;
    }

    static constexpr int kNarrowKlassShift = 3;
    static constexpr uintptr_t kNarrowKlass = 2;
    static constexpr long kMarkKlassShift = 32;
    // A displaced mark of 1 decodes, with a mark klass shift of 0, to narrow klass 1.
    static constexpr int kSentinelNarrowKlassShift = 4;
    static_assert((kNarrowKlass << kNarrowKlassShift) == 2 * sizeof(void*), "decodes to _klass");
    static_assert((uintptr_t{1} << kSentinelNarrowKlassShift) == 2 * sizeof(void*), "decodes to _klass");

    // Each names the SafeAccess read in fromOop that a fault page replaces. Without compact
    // headers the header read is the klass word; with them it is the mark word.
    enum class ReceiverLayout {
        UncompressedKlassWord, UncompressedKlass, CompressedKlassWord, CompressedKlass,
        CompactMarkWord, CompactKlass, CompactMonitor, CompactMonitorSentinel
    };
    struct ReceiverCase {
        ReceiverLayout kind;
        const char* name;
    };
    static constexpr ReceiverCase kReceiverCases[] = {
        {ReceiverLayout::UncompressedKlassWord, "uncompressed klass word"},
        {ReceiverLayout::UncompressedKlass, "uncompressed klass"},
        {ReceiverLayout::CompressedKlassWord, "compressed klass word"},
        {ReceiverLayout::CompressedKlass, "compressed klass"},
        {ReceiverLayout::CompactMarkWord, "compact mark word"},
        {ReceiverLayout::CompactKlass, "compact klass"},
        {ReceiverLayout::CompactMonitor, "compact monitor"},
        {ReceiverLayout::CompactMonitorSentinel, "compact monitor with sentinel mark"}};
    static_assert(sizeof(kReceiverCases) / sizeof(kReceiverCases[0])
                  == static_cast<size_t>(ReceiverLayout::CompactMonitorSentinel) + 1, "one case per layout");

    // Models `kind` in `layout` with every read readable. A non-null `fault_page` replaces
    // the read that `kind` names; the decoded klass lands 16 bytes into that page.
    void pointReceiverAt(VMStructsTestAccessor& layout, ReceiverLayout kind, void* fault_page) {
        char* fault = static_cast<char*>(fault_page);
        char* base = reinterpret_cast<char*>(_klass_area);
        uintptr_t receiver = reinterpret_cast<uintptr_t>(_oop);
        uintptr_t monitor = reinterpret_cast<uintptr_t>(fault != nullptr ? static_cast<void*>(fault) : &_monitor)
                            | VMStructsTestAccessor::monitorBit();
        _oop[0] = kNarrowKlass << kMarkKlassShift;
        _oop[1] = reinterpret_cast<uintptr_t>(&_klass);
        _monitor = kNarrowKlass << kMarkKlassShift;
        switch (kind) {
        case ReceiverLayout::UncompressedKlassWord:
            layout.useUncompressedKlass();
            if (fault != nullptr) receiver = reinterpret_cast<uintptr_t>(fault);
            break;
        case ReceiverLayout::UncompressedKlass:
            layout.useUncompressedKlass();
            if (fault != nullptr) _oop[1] = reinterpret_cast<uintptr_t>(fault);
            break;
        case ReceiverLayout::CompressedKlassWord:
            layout.useCompressedKlass(base, kNarrowKlassShift);
            _oop[1] = kNarrowKlass;
            if (fault != nullptr) receiver = reinterpret_cast<uintptr_t>(fault);
            break;
        case ReceiverLayout::CompressedKlass:
            layout.useCompressedKlass(fault != nullptr ? fault : base, kNarrowKlassShift);
            _oop[1] = kNarrowKlass;
            break;
        case ReceiverLayout::CompactMarkWord:
            layout.useCompactHeaders(base, kNarrowKlassShift, kMarkKlassShift);
            if (fault != nullptr) receiver = reinterpret_cast<uintptr_t>(fault);
            break;
        case ReceiverLayout::CompactKlass:
            layout.useCompactHeaders(fault != nullptr ? fault : base, kNarrowKlassShift, kMarkKlassShift);
            break;
        case ReceiverLayout::CompactMonitor:
            layout.useCompactHeaders(base, kNarrowKlassShift, kMarkKlassShift);
            _oop[0] = monitor;
            break;
        case ReceiverLayout::CompactMonitorSentinel:
            // Equal to safeFetch64's first error value, so fromOop needs its second read.
            layout.useCompactHeaders(base, kSentinelNarrowKlassShift, 0);
            _monitor = 1;
            _oop[0] = monitor;
            break;
        }
        setReceiver(receiver);
    }
};

TEST_F(VtableReceiverCaptureTest, CapturesRawSymbolFromInterruptedReceiver) {
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&_symbol), capture());
}

TEST_F(VtableReceiverCaptureTest, RejectsRecoveredCallerWithInterruptedArguments) {
    // Mimic java_ctx redirecting pc/sp/fp while the argument registers still
    // contain the interrupted leaf's receiver. Any changed coordinate rejects it.
    EXPECT_EQ(nullptr, capture(0x1004));
    EXPECT_EQ(nullptr, capture(0x1000, 0x2008));
    EXPECT_EQ(nullptr, capture(0x1000, 0x2000, 0x3010));
    HotspotStackFrame(&_ctx).restore(0x4000, 0x5000, 0x6000);
    EXPECT_EQ(nullptr, capture());
}

TEST_F(VtableReceiverCaptureTest, DisabledFeatureDoesNotReadRegisters) {
    _features.vtable_target = 0;
    HotspotStackFrame frame(nullptr);
    EXPECT_EQ(nullptr, HotspotSupportTestAccessor::captureVtableReceiver(frame, 0, 0, 0, _features));
}

TEST_F(VtableReceiverCaptureTest, MissingClassNamesDoesNotReadRegisters) {
    _layout.disableClassNames();
    HotspotStackFrame frame(nullptr);
    EXPECT_EQ(nullptr, HotspotSupportTestAccessor::captureVtableReceiver(frame, 0, 0, 0, _features));
}

TEST_F(VtableReceiverCaptureTest, NullReceiverKlassAndSymbolAreNotCaptured) {
    setReceiver(0);
    EXPECT_EQ(nullptr, capture());
    setReceiver(reinterpret_cast<uintptr_t>(_oop));
    _oop[1] = 0;
    EXPECT_EQ(nullptr, capture());
    _oop[1] = reinterpret_cast<uintptr_t>(&_klass);
    _klass = nullptr;
    EXPECT_EQ(nullptr, capture());
}

TEST_F(VtableReceiverCaptureTest, InflatedMarkLayoutFollowsUseObjectMonitorTable) {
    using InflatedMark = VMStructsTestAccessor::InflatedMark;
    using BoolFlag = VMStructsTestAccessor::BoolFlag;
    for (int version : {21, 24, 25, 26}) {
        SCOPED_TRACE(version);
        EXPECT_EQ(InflatedMark::Header, VMStructsTestAccessor::inflatedMarkFor(BoolFlag::True, version));
        EXPECT_EQ(InflatedMark::MonitorPointer, VMStructsTestAccessor::inflatedMarkFor(BoolFlag::False, version));
        EXPECT_EQ(InflatedMark::Unknown, VMStructsTestAccessor::inflatedMarkFor(BoolFlag::NotBool, version));
    }
    // A missing flag predates the table before JDK 24, is a failed lookup on 24 and 25, and
    // means the table is always used after 25.
    EXPECT_EQ(InflatedMark::MonitorPointer, VMStructsTestAccessor::inflatedMarkFor(BoolFlag::Absent, 23));
    EXPECT_EQ(InflatedMark::Unknown, VMStructsTestAccessor::inflatedMarkFor(BoolFlag::Absent, 24));
    EXPECT_EQ(InflatedMark::Unknown, VMStructsTestAccessor::inflatedMarkFor(BoolFlag::Absent, 25));
    EXPECT_EQ(InflatedMark::Header, VMStructsTestAccessor::inflatedMarkFor(BoolFlag::Absent, 26));
}

TEST_F(VtableReceiverCaptureTest, InflatedHeaderMarkKeepsItsKlassBits) {
    VMStructsTestAccessor layout;
    pointReceiverAt(layout, ReceiverLayout::CompactMarkWord, nullptr);
    layout.useInflatedMarkHeader();
    _oop[0] |= VMStructsTestAccessor::monitorBit();
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&_symbol), capture());
}

TEST_F(VtableReceiverCaptureTest, UnknownInflatedMarkIsNotDecoded) {
    VMStructsTestAccessor layout;
    // Each mark decodes to the klass in one known layout, so neither may be guessed.
    pointReceiverAt(layout, ReceiverLayout::CompactMonitor, nullptr);
    ASSERT_EQ(reinterpret_cast<VMSymbol*>(&_symbol), capture());
    layout.useUnknownInflatedMark();
    EXPECT_EQ(nullptr, capture());
    pointReceiverAt(layout, ReceiverLayout::CompactMarkWord, nullptr);
    layout.useInflatedMarkHeader();
    _oop[0] |= VMStructsTestAccessor::monitorBit();
    ASSERT_EQ(reinterpret_cast<VMSymbol*>(&_symbol), capture());
    layout.useUnknownInflatedMark();
    EXPECT_EQ(nullptr, capture());
}

// The capture records the receiver's hidden status in the frame bci: JDK 15-23
// reads the access flags (HIDDEN / ORDINARY); JDK 11-14 reads the anonymous
// misc bit (ORDINARY for a readable clear verdict, anonymous receivers are
// dropped); JDK 24+ and unreadable flags leave the unknown BCI_VTABLE_RECEIVER.
TEST_F(VtableReceiverCaptureTest, TriStateBciFromAccessFlags) {
    static constexpr uint32_t JVM_ACC_IS_HIDDEN_CLASS = 0x04000000;
    struct FakeSym { uint16_t len; char body[8]; };
    struct FakeKlass { void* name; uint32_t access_flags; uint16_t misc_flags; };
    FakeSym sym{5, {'a', 'p', 'p', '/', 'W'}};
    FakeKlass fk{&sym, 0, 0};
    _oop[1] = reinterpret_cast<uintptr_t>(&fk);
    _layout.setKlassNameOffset((int)offsetof(FakeKlass, name));
    _layout.setKlassAccessFlagsOffset((int)offsetof(FakeKlass, access_flags));
    _layout.setSymbolLengthOffset((int)offsetof(FakeSym, len));
    _layout.setSymbolBodyOffset((int)offsetof(FakeSym, body));
    _vm.setHotspotVersion(21);

    jint bci = 0;
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&sym), capture(0x1000, 0x2000, 0x3000, &bci));
    EXPECT_EQ(BCI_VTABLE_RECEIVER_ORDINARY, bci);

    fk.access_flags = JVM_ACC_IS_HIDDEN_CLASS;
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&sym), capture(0x1000, 0x2000, 0x3000, &bci));
    EXPECT_EQ(BCI_VTABLE_RECEIVER_HIDDEN, bci);

    // JDK 24+ cannot read the access flags -> unknown state; JDK 13 here has
    // no _misc_flags offset in this fixture, so the anonymous read fails and
    // the state stays unknown (the readable verdict is covered by
    // Jdk11To16AnonymousReceiverIsDropped).
    _vm.setHotspotVersion(24);
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&sym), capture(0x1000, 0x2000, 0x3000, &bci));
    EXPECT_EQ(BCI_VTABLE_RECEIVER, bci);
    _vm.setHotspotVersion(13);
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&sym), capture(0x1000, 0x2000, 0x3000, &bci));
    EXPECT_EQ(BCI_VTABLE_RECEIVER, bci);
    // The 11-14 gate's other boundary: JDK 11 and 14 with a readable
    // not-anonymous verdict also land on ORDINARY (misc offset still unset
    // here would be unknown, so read it via the drop-test layout by pointing
    // the offset at the fixture's misc field).
    _layout.setInstanceKlassMiscFlagsOffset((int)offsetof(FakeKlass, misc_flags));
    _layout.setMiscIsAnonymousConstants(1 << 5, -1);
    for (int v : {11, 14}) {
        _vm.setHotspotVersion(v);
        EXPECT_EQ(reinterpret_cast<VMSymbol*>(&sym), capture(0x1000, 0x2000, 0x3000, &bci));
        EXPECT_EQ(BCI_VTABLE_RECEIVER_ORDINARY, bci) << "version " << v;
    }

    // JDK 15-16 with an unreadable _misc_flags offset: the hidden access bit
    // still wins when set; when clear, the anonymous verdict is unknown, so
    // the state stays unknown instead of an authoritative ORDINARY (same rule
    // as tryIsHiddenKlass()).
    _vm.setHotspotVersion(16);
    _layout.setInstanceKlassMiscFlagsOffset(-1);
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&sym), capture(0x1000, 0x2000, 0x3000, &bci));
    EXPECT_EQ(BCI_VTABLE_RECEIVER_HIDDEN, bci);
    fk.access_flags = 0;
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&sym), capture(0x1000, 0x2000, 0x3000, &bci));
    EXPECT_EQ(BCI_VTABLE_RECEIVER, bci);
    // A readable misc bit restores the authoritative verdict.
    _layout.setInstanceKlassMiscFlagsOffset((int)offsetof(FakeKlass, misc_flags));
    _layout.setMiscIsAnonymousConstants(1 << 5, -1);
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&sym), capture(0x1000, 0x2000, 0x3000, &bci));
    EXPECT_EQ(BCI_VTABLE_RECEIVER_ORDINARY, bci);

    // An array receiver (name '[') counts as a readable non-anonymous
    // verdict: a clear hidden bit lands on ORDINARY even on JDK 15-16 where
    // the misc read would otherwise leave the state unknown.
    FakeSym array_sym{6, {'[', 'L', 'j', 'a', 'v', 'a'}};
    fk.name = &array_sym;
    fk.access_flags = 0;
    _layout.setInstanceKlassMiscFlagsOffset(-1);
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&array_sym), capture(0x1000, 0x2000, 0x3000, &bci));
    EXPECT_EQ(BCI_VTABLE_RECEIVER_ORDINARY, bci);

    // JDK 15 and 23 bound the authoritative capture range from both sides:
    // both must still produce a verdict from the access flags alone.
    fk.name = &sym;
    _layout.setInstanceKlassMiscFlagsOffset((int)offsetof(FakeKlass, misc_flags));
    _vm.setHotspotVersion(15);
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&sym), capture(0x1000, 0x2000, 0x3000, &bci));
    EXPECT_EQ(BCI_VTABLE_RECEIVER_ORDINARY, bci);
    fk.access_flags = JVM_ACC_IS_HIDDEN_CLASS;
    _vm.setHotspotVersion(23);
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&sym), capture(0x1000, 0x2000, 0x3000, &bci));
    EXPECT_EQ(BCI_VTABLE_RECEIVER_HIDDEN, bci);
}

// JDK 11-16 VM-anonymous receivers are dropped: the signal handler cannot
// fetch their per-class identity, and the raw Klass::_name would mislabel
// ordinary classes.
TEST_F(VtableReceiverCaptureTest, Jdk11To16AnonymousReceiverIsDropped) {
    static constexpr uint16_t MISC_IS_UNSAFE_ANONYMOUS = 1 << 5;
    struct FakeSym { uint16_t len; char body[8]; };
    struct FakeKlass { void* name; uint32_t access_flags; uint16_t misc_flags; };
    FakeSym sym{5, {'a', 'p', 'p', '/', 'W'}};
    FakeKlass fk{&sym, 0, 0};
    _oop[1] = reinterpret_cast<uintptr_t>(&fk);
    _layout.setKlassNameOffset((int)offsetof(FakeKlass, name));
    _layout.setInstanceKlassMiscFlagsOffset((int)offsetof(FakeKlass, misc_flags));
    _layout.setSymbolLengthOffset((int)offsetof(FakeSym, len));
    _layout.setSymbolBodyOffset((int)offsetof(FakeSym, body));
    // JDK 11-14 exports InstanceKlass::_misc_is_anonymous.
    _layout.setMiscIsAnonymousConstants(1 << 5, -1);
    _vm.setHotspotVersion(13);

    jint bci = 0;
    long long dropped = Counters::getCounter(VTABLE_RECEIVER_ANON_DROPPED);
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&sym), capture(0x1000, 0x2000, 0x3000, &bci));
    // A readable not-anonymous verdict is authoritative ORDINARY: the unknown
    // state's name heuristic would flag an ordinary class named app/123.
    EXPECT_EQ(BCI_VTABLE_RECEIVER_ORDINARY, bci);
    EXPECT_EQ(dropped, Counters::getCounter(VTABLE_RECEIVER_ANON_DROPPED));

    fk.misc_flags = MISC_IS_UNSAFE_ANONYMOUS;
    EXPECT_EQ(nullptr, capture(0x1000, 0x2000, 0x3000, &bci));
    EXPECT_EQ(dropped + 1, Counters::getCounter(VTABLE_RECEIVER_ANON_DROPPED));

    // An array receiver (name '[') skips the InstanceKlass-only misc-flags read
    // and is never dropped; its readable non-anonymous verdict lands on
    // ORDINARY too.
    FakeSym array_sym{6, {'[', 'L', 'j', 'a', 'v', 'a'}};
    fk.name = &array_sym;
    fk.misc_flags = MISC_IS_UNSAFE_ANONYMOUS;
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&array_sym), capture(0x1000, 0x2000, 0x3000, &bci));
    EXPECT_EQ(BCI_VTABLE_RECEIVER_ORDINARY, bci);
    EXPECT_EQ(dropped + 1, Counters::getCounter(VTABLE_RECEIVER_ANON_DROPPED));
}

TEST_F(VtableReceiverCaptureTest, MarkedCompactHeaderIsNotDecoded) {
    VMStructsTestAccessor layout;
    // Header mode would decode the marked header's upper bits as klass bits.
    pointReceiverAt(layout, ReceiverLayout::CompactMarkWord, nullptr);
    layout.useInflatedMarkHeader();
    ASSERT_EQ(reinterpret_cast<VMSymbol*>(&_symbol), capture());
    _oop[0] |= VMStructsTestAccessor::lockMask();
    EXPECT_EQ(nullptr, capture());
    // Pointer mode would fetch from (mark ^ MONITOR_BIT), one byte into this planted header.
    alignas(8) unsigned char forwardee[2 * sizeof(uintptr_t)] = {};
    uintptr_t header = kNarrowKlass << kMarkKlassShift;
    memcpy(forwardee + 1, &header, sizeof(header));
    pointReceiverAt(layout, ReceiverLayout::CompactMonitor, nullptr);
    _oop[0] = reinterpret_cast<uintptr_t>(forwardee) | VMStructsTestAccessor::lockMask();
    EXPECT_EQ(nullptr, capture());
}

TEST_F(VtableReceiverCaptureTest, ZeroNarrowKlassIsNotDecodedAgainstTheBase) {
    VMStructsTestAccessor layout;
    pointReceiverAt(layout, ReceiverLayout::CompressedKlass, nullptr);
    ASSERT_EQ(reinterpret_cast<VMSymbol*>(&_symbol), capture());
    // A faulting or null klass word reads as 0; the base itself is readable here.
    layout.useCompressedKlass(reinterpret_cast<char*>(&_klass), kNarrowKlassShift);
    _oop[1] = 0;
    EXPECT_EQ(nullptr, capture());
}

class ProfilerTestAccessor {
public:
    static CStack& cstack() { return Profiler::instance()->_cstack; }
    static StackWalkFeatures& features() { return Profiler::instance()->_features; }
    static int& safeMode() { return Profiler::instance()->_safe_mode; }
};

class JVMThreadTestAccessor {
    pthread_key_t _old_key = JVMThread::key();
    jfieldID _old_tid = JVMThread::_tid;
    pthread_key_t _key = INVALID_KEY;
public:
    bool install(void* thread) {
        if (pthread_key_create(&_key, nullptr) != 0) return false;
        if (pthread_setspecific(_key, thread) != 0) return false;
        JVMThread::_jvm_thread._key = _key;
        JVMThread::_tid = reinterpret_cast<jfieldID>(1);
        return true;
    }
    ~JVMThreadTestAccessor() {
        JVMThread::_jvm_thread._key = _old_key;
        JVMThread::_tid = _old_tid;
        if (_key != INVALID_KEY) pthread_key_delete(_key);
    }
    JVMThreadTestAccessor() = default;
    JVMThreadTestAccessor(const JVMThreadTestAccessor&) = delete;
    JVMThreadTestAccessor& operator=(const JVMThreadTestAccessor&) = delete;
};

namespace {

std::vector<int> asgct_budgets;
std::vector<uintptr_t> asgct_pcs;
bool asgct_retry_fails = false;
int asgct_initial_error = ticks_unknown_Java;

void stubAsgct(ASGCT_CallTrace* trace, jint max_depth, void* context) {
    asgct_budgets.push_back(max_depth);
    asgct_pcs.push_back(StackFrame(context).pc());
    if (asgct_budgets.size() == 1 || asgct_retry_fails) {
        trace->num_frames = asgct_initial_error;
    } else {
        ASSERT_GT(max_depth, 0);
        trace->frames[0].bci = 0;
        trace->frames[0].method_id = reinterpret_cast<jmethodID>(0x1230);
        trace->num_frames = 1;
    }
}

jint JNICALL stubGetEnv(JavaVM*, void** env, jint) {
    *env = reinterpret_cast<JNIEnv*>(1);
    return JNI_OK;
}

} // namespace

// Modeled thread, CodeHeap and object layouts plus mocked GetEnv/ASGCT calls
// drive the production walkers' receiver capture, prefix insertion and unwinding.
class AsgctVtableReceiverTest : public VtableReceiverCaptureTest,
                               protected VMStructs, public ::testing::WithParamInterface<bool> {
protected:
    struct Anchor { uintptr_t sp; uintptr_t fp; const void* pc; };
    struct Thread { uintptr_t state; Anchor anchor; } _thread{};
    struct Blob {
        const char* name;
        instruction_t code[8];
        int size;
        int code_offset;
        int frame_size;
        void* method;
        signed char state;
        const void* entry;
    };
    struct alignas(256) Block { uintptr_t used; Blob blob; };
    // Runtime-stub registration is append-only, so the registered code outlives every fixture.
    static Block _blocks[2];
    struct Heap { void* low; void* high; void* map; } _heap{};
    unsigned char _segmap[2]{};
    JVMThreadTestAccessor _jvm_thread;
    JNIInvokeInterface_ _invoke{};
    JavaVM_ _java_vm{};
    uintptr_t _stack[8]{};
    ASGCT_CallFrame _frames[5]{};

public:
    static void SetUpTestSuite() {
        for (Block& block : _blocks) {
            block.used = 1;
            block.blob.name = "vtable chunks test";
            block.blob.size = sizeof(Blob);
            block.blob.code_offset = offsetof(Blob, code);
            block.blob.entry = block.blob.code;
#ifdef __aarch64__
            block.blob.code[0] = 0xd65f03c0; // ret: unwind to the saved link register
#else
            block.blob.code[0] = 0xc3; // ret: unwind to the return-address slot
#endif
        }
        JitCodeCache::DynamicCodeGenerated(nullptr, "vtable chunks test",
                                           _blocks[0].blob.code, sizeof(Blob::code));
    }

protected:
    void SetUp() override {
        VtableReceiverCaptureTest::SetUp();
        ProfiledThread::initCurrentThread();
        ASSERT_NE(nullptr, ProfiledThread::current());
        ProfiledThread::current()->setJavaThread(true);
        ASSERT_TRUE(_jvm_thread.install(&_thread));
        _invoke.GetEnv = stubGetEnv;
        _java_vm.functions = &_invoke;
        _layout.set(VMTestAccessor::javaVM(), &_java_vm);
        _layout.set(VMTestAccessor::asgct(), &stubAsgct);
        _layout.set(ProfilerTestAccessor::cstack(), CSTACK_DWARF);
        _layout.set(ProfilerTestAccessor::features(), _features);
        _layout.set(ProfilerTestAccessor::safeMode(), 0);
        _layout.set(TYPE_SIZE_NAME(VMThread), uint64_t(sizeof(Thread)));
        _layout.set(TYPE_SIZE_NAME(VMJavaFrameAnchor), uint64_t(sizeof(Anchor)));
        _layout.set(TYPE_SIZE_NAME(VMNMethod), uint64_t(sizeof(Blob)));
        _layout.set(_thread_state_offset, offset(offsetof(Thread, state)));
        _layout.set(_thread_anchor_offset, offset(offsetof(Thread, anchor)));
        _layout.set(_anchor_sp_offset, offset(offsetof(Anchor, sp)));
        _layout.set(_anchor_fp_offset, offset(offsetof(Anchor, fp)));
        _layout.set(_anchor_pc_offset, offset(offsetof(Anchor, pc)));
        _layout.set(_has_method_structs, true);
        _layout.set(_code_heap_low, static_cast<const void*>(_blocks));
        _layout.set(_code_heap_high, static_cast<const void*>(_blocks + 2));
        _layout.set(_code_heap[0], reinterpret_cast<char*>(&_heap));
        _layout.set(_code_heap[1], static_cast<char*>(nullptr));
        _layout.set(_code_heap[2], static_cast<char*>(nullptr));
        _layout.set(_code_heap_memory_offset, offset(0));
        _layout.set(_code_heap_segmap_offset, offset(offsetof(Heap, map)));
        _layout.set(_code_heap_segment_shift, offset(8));
        _layout.set(_heap_block_used_offset, offset(0));
        _layout.set(_vs_low_offset, offset(offsetof(Heap, low)));
        _layout.set(_vs_high_offset, offset(offsetof(Heap, high)));
        _layout.set(_nmethod_name_offset, offset(offsetof(Blob, name)));
        _layout.set(_blob_size_offset, offset(offsetof(Blob, size)));
        _layout.set(_code_offset, offset(offsetof(Blob, code_offset)));
        _layout.set(_frame_size_offset, offset(offsetof(Blob, frame_size)));
        _heap = {_blocks, _blocks + 2, _segmap};
        ASSERT_EQ(reinterpret_cast<VMNMethod*>(&_blocks[GetParam() ? 0 : 1].blob),
                  CodeHeap::findNMethod<SAFE_ACCESS>(reinterpret_cast<const void*>(leafPC())));
        const void* stub_start = nullptr;
        const char* stub_name = nullptr;
        ASSERT_EQ(GetParam(), JitCodeCache::findRuntimeStub(reinterpret_cast<const void*>(leafPC()),
                                                          &stub_start, &stub_name));
        _thread.state = _thread_in_Java;
        _thread.anchor = {reinterpret_cast<uintptr_t>(_stack), 0, _blocks[0].blob.code};
        _stack[0] = callerAddress();
        asgct_retry_fails = false;
        _layout.set(asgct_initial_error, static_cast<int>(ticks_unknown_Java));
    }

    void TearDown() override {
        ProfiledThread::release();
    }

    uintptr_t leafPC() { return reinterpret_cast<uintptr_t>(_blocks[GetParam() ? 0 : 1].blob.code); }
    uintptr_t callerAddress() { return reinterpret_cast<uintptr_t>(_blocks[0].blob.code + 2); }
    uintptr_t retryPC() {
#ifdef __x86_64__
        return callerAddress() - 1;
#else
        return callerAddress();
#endif
    }

    void prepareWalk() {
        asgct_budgets.clear();
        asgct_pcs.clear();
        for (ASGCT_CallFrame& frame : _frames) {
            frame.bci = 12345;
            frame.method_id = reinterpret_cast<jmethodID>(0x5670);
        }
        HotspotStackFrame(&_ctx).restore(leafPC(), reinterpret_cast<uintptr_t>(_stack), 0);
#if defined(__APPLE__) && defined(__aarch64__)
        _ctx.uc_mcontext->__ss.__lr = callerAddress();
#elif defined(__aarch64__)
        _ctx.uc_mcontext.regs[30] = callerAddress();
#endif
    }

    int walk(int max_depth, StackContext java_ctx = {}, bool* truncated = nullptr) {
        prepareWalk();
        return HotspotSupportTestAccessor::getJavaTraceAsync(&_ctx, _frames, max_depth, &java_ctx, truncated);
    }

    void expectCanary(int index) {
        EXPECT_EQ(12345, _frames[index].bci);
        EXPECT_EQ(reinterpret_cast<jmethodID>(0x5670), _frames[index].method_id);
    }
};

AsgctVtableReceiverTest::Block AsgctVtableReceiverTest::_blocks[2]{};

class UnreadablePage {
    size_t _size = static_cast<size_t>(getpagesize());
    void* _addr = mmap(nullptr, _size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
public:
    UnreadablePage() = default;
    ~UnreadablePage() {
        if (_addr != MAP_FAILED) munmap(_addr, _size);
    }
    UnreadablePage(const UnreadablePage&) = delete;
    UnreadablePage& operator=(const UnreadablePage&) = delete;
    void* addr() const { return _addr; }
};

// The receiver capture keeps SAFE_ACCESS inside the window: a readable Klass whose name
// points at a PROT_NONE page drops only the receiver, without reaching the landing pad.
TEST_F(VtableReceiverCaptureTest, UnreadableReceiverNameIsDroppedWithoutEndingTheWalk) {
    UnreadablePage page;
    ASSERT_NE(MAP_FAILED, page.addr());
    ProfilerFaultHandlersScope handlers;
    _klass = page.addr();
    EXPECT_EQ(nullptr, capture()) << "capture() also fails if the fault reached the landing pad";
}

// load_then_cast<SAFE_ACCESS> reads the slot itself through SafeAccess, so an unreadable
// slot yields nullptr outside any window.
TEST_F(VtableReceiverCaptureTest, SafeLoadThenCastReturnsNullForAnUnreadableSlot) {
    UnreadablePage page;
    ASSERT_NE(MAP_FAILED, page.addr());
    // A plain slot load crashes under this handler instead of resuming in place.
    ScopedSafeAccessHandler handler("SafeLoadThenCastReturnsNullForAnUnreadableSlot");
    EXPECT_EQ(nullptr, VMSymbol::load_then_cast<SAFE_ACCESS>(page.addr()));
}

TEST_F(VtableReceiverCaptureTest, SafeLoadThenCastReadsAReadableSlot) {
    EXPECT_EQ(reinterpret_cast<VMSymbol*>(&_symbol), VMSymbol::load_then_cast<SAFE_ACCESS>(&_klass));
}

TEST_P(AsgctVtableReceiverTest, VmReceiverPrefixReservesTheStubAtShallowDepth) {
    // Keep the native-transition anchor empty so the walk stays on the interrupted leaf.
    _thread.anchor = {};
    for (bool track_truncation : {false, true}) {
        for (int budget : {0, 1, 2}) {
            SCOPED_TRACE(testing::Message() << "track_truncation=" << track_truncation << " budget=" << budget);
            prepareWalk();
            bool truncated = false;
            ASSERT_EQ(budget, HotspotSupportTestAccessor::walkVM(&_ctx, _frames, budget, _features, false,
                                                                 track_truncation ? &truncated : nullptr));
            EXPECT_TRUE(asgct_budgets.empty());
            if (budget == 2) {
                EXPECT_EQ(BCI_VTABLE_RECEIVER, _frames[0].bci);
                EXPECT_EQ(reinterpret_cast<jmethodID>(&_symbol), _frames[0].method_id);
            }
            if (budget > 0) {
                EXPECT_EQ(BCI_NATIVE_FRAME, _frames[budget - 1].bci);
                EXPECT_STREQ("vtable chunks test", reinterpret_cast<const char*>(_frames[budget - 1].method_id));
            }
            if (track_truncation) {
                // The walk writes the caller stub one slot past max_depth before the final clamp.
                EXPECT_TRUE(truncated);
                EXPECT_EQ(BCI_NATIVE_FRAME, _frames[budget].bci);
                EXPECT_STREQ("vtable chunks test", reinterpret_cast<const char*>(_frames[budget].method_id));
                expectCanary(budget + 1);
            } else {
                expectCanary(budget);
            }
        }
    }
}

TEST_P(AsgctVtableReceiverTest, VmAnchorSeededReturnAddressDoesNotCaptureInterruptedArguments) {
    for (int budget : {1, 2}) {
        SCOPED_TRACE(budget);
        prepareWalk();
        _thread.anchor = {reinterpret_cast<uintptr_t>(_stack), 0, reinterpret_cast<const void*>(leafPC())};
        ASSERT_EQ(budget, HotspotSupportTestAccessor::walkVM(&_ctx, _frames, budget, _features, true));
        EXPECT_EQ(BCI_NATIVE_FRAME, _frames[0].bci);
        EXPECT_STREQ("vtable chunks test", reinterpret_cast<const char*>(_frames[0].method_id));
        if (budget == 2) {
            EXPECT_EQ(BCI_ERROR, _frames[1].bci);
            EXPECT_STREQ("break_unwind_stub_failed", reinterpret_cast<const char*>(_frames[1].method_id));
        }
        EXPECT_TRUE(asgct_budgets.empty());
        expectCanary(budget);
    }
}

// DEBUG only: SafeAccess counts SAFEFETCH_WHILE_PROTECTED only in debug builds.
#ifdef DEBUG
// walkVM reads the thread, anchor, code heap, metadata and native marks with
// plain loads inside its window. The anchor-seeded walk skips the receiver
// capture, the one read that keeps SafeAccess.
TEST_P(AsgctVtableReceiverTest, VmWalkIssuesNoSafeFetchInsideItsWindow) {
    prepareWalk();
    _thread.anchor = {reinterpret_cast<uintptr_t>(_stack), 0, reinterpret_cast<const void*>(leafPC())};
    long long before = Counters::getCounter(SAFEFETCH_WHILE_PROTECTED);
    ASSERT_EQ(2, HotspotSupportTestAccessor::walkVM(&_ctx, _frames, 2, _features, true));
    EXPECT_EQ(before, Counters::getCounter(SAFEFETCH_WHILE_PROTECTED));
}
#endif

// A compiled frame whose Method* slot is null gets an unknown-method frame;
// walkVM must not read through the null pointer, which would end the walk in a fault.
TEST_P(AsgctVtableReceiverTest, VmCompiledFrameWithNullMethodDoesNotFault) {
    if (GetParam()) {
        GTEST_SKIP() << "needs the CodeHeap-only nmethod blob";
    }
    ProfilerFaultHandlersScope handlers;
    _thread.anchor = {};
    _layout.set(TYPE_SIZE_NAME(VMMethod), uint64_t(sizeof(void*)));
    _layout.set(_nmethod_method_offset, offset(offsetof(Blob, method)));
    _layout.set(_nmethod_state_offset, offset(offsetof(Blob, state)));
    // The blob size lies past every code pc, so the frame reads as incomplete.
    _layout.set(_frame_complete_offset, offset(offsetof(Blob, size)));
    // The aarch64 prologue unwinder offsets entry(): a null entry is UB (UBSan aborts).
    // An offset of -1 selects the pre-JDK23 entry-address path, so entry() reads Blob::entry.
    _layout.set(_nmethod_entry_offset, offset(-1));
    _layout.set(_nmethod_entry_address, offset(offsetof(Blob, entry)));
    // Any zero word reads as "no vframe array", i.e. not in deoptimization.
    _layout.set(_thread_vframe_offset, offset(offsetof(Thread, anchor) + offsetof(Anchor, fp)));
    _layout.set(_blocks[1].blob.name, static_cast<const char*>("nmethod"));
    _layout.set(_blocks[1].blob.method, static_cast<void*>(nullptr));
    auto* nmethod = reinterpret_cast<VMNMethod*>(&_blocks[1].blob);
    ASSERT_TRUE(nmethod->isNMethod());
    prepareWalk();
    long long recovered = Counters::getCounter(STACKWALK_LONGJMP_RECOVERED);
    int depth = HotspotSupportTestAccessor::walkVM(&_ctx, _frames, 3, _features, false);
    EXPECT_EQ(recovered, Counters::getCounter(STACKWALK_LONGJMP_RECOVERED)) << "the null Method* was read";
    ASSERT_GE(depth, 1);
    EXPECT_EQ(JMETHODID_NOT_WALKABLE, _frames[0].method_id);
}

TEST_P(AsgctVtableReceiverTest, CompiledPrefixSaturationDoesNotRetryWithZeroBudget) {
    struct Klass { jmethodID* ids; };
    struct Pool { Klass* holder; };
    struct ConstMethod { Pool* constants; uint32_t idnum; };
    struct Method { ConstMethod* const_method; };
    jmethodID ids[] = {reinterpret_cast<jmethodID>(1), reinterpret_cast<jmethodID>(0x4560)};
    Klass klass{ids};
    Pool pool{&klass};
    ConstMethod const_method{&pool, 0};
    Method method{&const_method};
    _layout.set(TYPE_SIZE_NAME(VMMethod), uint64_t(sizeof(Method)));
    _layout.set(_method_constmethod_offset, offset(offsetof(Method, const_method)));
    _layout.set(_constmethod_constants_offset, offset(offsetof(ConstMethod, constants)));
    _layout.set(_constmethod_idnum_offset, offset(offsetof(ConstMethod, idnum)));
    _layout.set(_pool_holder_offset, offset(offsetof(Pool, holder)));
    _layout.set(_jmethod_ids_offset, offset(offsetof(Klass, ids)));
    _layout.set(_nmethod_method_offset, offset(offsetof(Blob, method)));
    _layout.set(_nmethod_state_offset, offset(offsetof(Blob, state)));
    _layout.set(_blocks[1].blob.name, static_cast<const char*>("nmethod"));
    _layout.set(_blocks[1].blob.method, static_cast<void*>(&method));
    ProfilerTestAccessor::safeMode() = POP_METHOD;
    auto* nmethod = reinterpret_cast<VMNMethod*>(&_blocks[1].blob);
    ASSERT_TRUE(nmethod->isNMethod());
    ASSERT_TRUE(nmethod->isAlive());
    ASSERT_EQ(ids[1], nmethod->method<SAFE_ACCESS>()->id<SAFE_ACCESS>());

    // The registered-stub case redirects java_ctx into the unregistered compiled blob.
    StackContext java_ctx{};
    java_ctx.pc = _blocks[1].blob.code;
    java_ctx.sp = reinterpret_cast<uintptr_t>(_stack);
    for (bool initial : {false, true}) {
        SCOPED_TRACE(initial);
        bool truncated = initial;
        ASSERT_EQ(1, walk(1, java_ctx, &truncated));
        EXPECT_TRUE(truncated);
        EXPECT_EQ(0, _frames[0].bci);
        EXPECT_EQ(ids[1], _frames[0].method_id);
        EXPECT_EQ(std::vector<int>({1}), asgct_budgets);
        EXPECT_EQ(std::vector<uintptr_t>({reinterpret_cast<uintptr_t>(java_ctx.pc)}), asgct_pcs);
        expectCanary(1);
    }
    ASSERT_EQ(1, walk(1, java_ctx));
    EXPECT_EQ(ids[1], _frames[0].method_id);
    EXPECT_EQ(std::vector<int>({1}), asgct_budgets);
    expectCanary(1);
}

TEST_P(AsgctVtableReceiverTest, CallStubEndsTheTraceAsTruncated) {
    // A context restored at a signal frame can stand in HotSpot's call_stub.
    alignas(16) static instruction_t call_stub[4] = {};
#ifdef __aarch64__
    for (instruction_t& insn : call_stub) insn = 0xd503201f;  // nop
#endif
    JitCodeCache::DynamicCodeGenerated(nullptr, "call_stub", call_stub, sizeof(call_stub));
    StackContext java_ctx{};
    java_ctx.pc = call_stub;
    java_ctx.sp = reinterpret_cast<uintptr_t>(_stack);
    bool truncated = false;
    ASSERT_EQ(1, walk(3, java_ctx, &truncated));
    EXPECT_EQ(BCI_ERROR, _frames[0].bci);
    EXPECT_STREQ("call_stub", reinterpret_cast<const char*>(_frames[0].method_id));
    EXPECT_TRUE(asgct_pcs.empty());
    EXPECT_TRUE(truncated);

    // So can the sampled pc itself.
    prepareWalk();
    HotspotStackFrame(&_ctx).restore(reinterpret_cast<uintptr_t>(call_stub), reinterpret_cast<uintptr_t>(_stack), 0);
    StackContext no_java_ctx{};
    truncated = false;
    ASSERT_EQ(1, HotspotSupportTestAccessor::getJavaTraceAsync(&_ctx, _frames, 3, &no_java_ctx, &truncated));
    EXPECT_EQ(BCI_ERROR, _frames[0].bci);
    EXPECT_STREQ("call_stub", reinterpret_cast<const char*>(_frames[0].method_id));
    EXPECT_TRUE(asgct_pcs.empty());
    EXPECT_TRUE(truncated);
}

TEST_P(AsgctVtableReceiverTest, NotWalkableJavaAlsoCapturesReceiverBeforeRetry) {
    asgct_initial_error = ticks_not_walkable_Java;
    ASSERT_EQ(3, walk(3));
    EXPECT_EQ(BCI_VTABLE_RECEIVER, _frames[0].bci);
    EXPECT_EQ(reinterpret_cast<jmethodID>(&_symbol), _frames[0].method_id);
    EXPECT_EQ(BCI_NATIVE_FRAME, _frames[1].bci);
    EXPECT_STREQ("vtable chunks test", reinterpret_cast<const char*>(_frames[1].method_id));
    EXPECT_EQ(reinterpret_cast<jmethodID>(0x1230), _frames[2].method_id);
    EXPECT_EQ(std::vector<int>({3, 1}), asgct_budgets);
    EXPECT_EQ(std::vector<uintptr_t>({leafPC(), retryPC()}), asgct_pcs);
    expectCanary(3);
}

TEST_P(AsgctVtableReceiverTest, UnreadableReceiverMemoryDropsOnlyTheAsgctReceiverFrame) {
    UnreadablePage bad_page;
    ASSERT_NE(MAP_FAILED, bad_page.addr());
    ProfilerFaultHandlersScope handlers;
    ProfiledThread* thread = ProfiledThread::current();
    auto walk_with_recovery = [&]() {
        prepareWalk();
        bool truncated = false;
        StackContext java_ctx{};
        AsyncSampleMutex mutex(thread);
        if (!mutex.acquired()) {
            ADD_FAILURE() << "AsyncSampleMutex was not acquired";
            return -1;
        }
        int depth = HotspotSupportTestAccessor::getJavaTraceAsyncWithRecovery(
            &_ctx, _frames, 3, &java_ctx, &truncated);
        EXPECT_FALSE(truncated);
        return depth;
    };
    for (const ReceiverCase& receiver_case : kReceiverCases) {
        ReceiverLayout kind = receiver_case.kind;
        SCOPED_TRACE(receiver_case.name);
        VMStructsTestAccessor layout;
        // Readable memory first, so every other capture gate is shown to pass.
        pointReceiverAt(layout, kind, nullptr);
        ASSERT_EQ(3, walk_with_recovery());
        EXPECT_EQ(BCI_VTABLE_RECEIVER, _frames[0].bci);
        pointReceiverAt(layout, kind, bad_page.addr());
        ASSERT_EQ(2, walk_with_recovery());
        EXPECT_EQ(BCI_NATIVE_FRAME, _frames[0].bci);
        EXPECT_STREQ("vtable chunks test", reinterpret_cast<const char*>(_frames[0].method_id));
        EXPECT_EQ(reinterpret_cast<jmethodID>(0x1230), _frames[1].method_id);
        EXPECT_EQ(std::vector<int>({3, 2}), asgct_budgets);
        expectCanary(2);
    }
}

#ifdef DEBUG
// The vtable receiver probe before the ASGCT retry is optional, so it reads the
// candidate's range through SafeAccess: an unreadable nmethod skips the receiver
// instead of ending the walk before the retry.
TEST_P(AsgctVtableReceiverTest, VtableProbeReadsTheCandidateThroughSafeAccess) {
    // A non-vtable leaf: the receiver capture, which also uses SafeAccess, stays off.
    _layout.set(_blocks[GetParam() ? 0 : 1].blob.name, static_cast<const char*>("other test stub"));
    auto fetches_with_probe = [&](bool vtable_target) {
        ProfilerTestAccessor::features().vtable_target = vtable_target;
        long long before = Counters::getCounter(SAFEFETCH_WHILE_PROTECTED);
        walk(3);
        return Counters::getCounter(SAFEFETCH_WHILE_PROTECTED) - before;
    };
    long long without_probe = fetches_with_probe(false);
    long long with_probe = fetches_with_probe(true);
    EXPECT_GT(with_probe, without_probe) << "the probe read the candidate with a plain load";
}
#endif

TEST_P(AsgctVtableReceiverTest, UnreadableReceiverMemoryDropsOnlyTheVmReceiverFrame) {
    UnreadablePage bad_page;
    ASSERT_NE(MAP_FAILED, bad_page.addr());
    ProfilerFaultHandlersScope handlers;
    // Keep the native-transition anchor empty so the walk stays on the interrupted leaf.
    _thread.anchor = {};
    for (const ReceiverCase& receiver_case : kReceiverCases) {
        ReceiverLayout kind = receiver_case.kind;
        SCOPED_TRACE(receiver_case.name);
        VMStructsTestAccessor layout;
        pointReceiverAt(layout, kind, nullptr);
        prepareWalk();
        ASSERT_EQ(2, HotspotSupportTestAccessor::walkVM(&_ctx, _frames, 2, _features, false));
        EXPECT_EQ(BCI_VTABLE_RECEIVER, _frames[0].bci);
        pointReceiverAt(layout, kind, bad_page.addr());
        prepareWalk();
        // The leaf stub and its caller stub fill the budget; a recovered fault would end the walk.
        ASSERT_EQ(2, HotspotSupportTestAccessor::walkVM(&_ctx, _frames, 2, _features, false));
        EXPECT_EQ(BCI_NATIVE_FRAME, _frames[0].bci);
        EXPECT_EQ(BCI_NATIVE_FRAME, _frames[1].bci);
        expectCanary(2);
    }
}

TEST_P(AsgctVtableReceiverTest, CapturesReceiverBeforeUnwindingAndReservesRetrySlot) {
    ASSERT_EQ(3, walk(3));
    EXPECT_EQ(BCI_VTABLE_RECEIVER, _frames[0].bci);
    EXPECT_EQ(reinterpret_cast<jmethodID>(&_symbol), _frames[0].method_id);
    EXPECT_EQ(BCI_NATIVE_FRAME, _frames[1].bci);
    EXPECT_STREQ("vtable chunks test", reinterpret_cast<const char*>(_frames[1].method_id));
    EXPECT_EQ(reinterpret_cast<jmethodID>(0x1230), _frames[2].method_id);
    EXPECT_EQ(std::vector<int>({3, 1}), asgct_budgets);
    EXPECT_EQ(std::vector<uintptr_t>({leafPC(), retryPC()}), asgct_pcs);
    EXPECT_EQ(leafPC(), HotspotStackFrame(&_ctx).pc());
    expectCanary(3);
}

TEST_P(AsgctVtableReceiverTest, SignalRestoredLinkRegisterDrivesTheStubRetry) {
#ifndef __aarch64__
    GTEST_SKIP() << "x64 keeps return addresses on the stack, not in a link register";
#else
    // walkDwarf exported a context restored at a signal frame; the sampled context still
    // holds the handler's LR, which the stub unwind must not follow.
    const uintptr_t handler_lr = 0x5a5f00000908ULL;
    StackContext java_ctx{};
    java_ctx.set(reinterpret_cast<const void*>(leafPC()), reinterpret_cast<uintptr_t>(_stack), 0, callerAddress());
    prepareWalk();
    HotspotStackFrame(&_ctx).setLink(handler_lr);
    ASSERT_EQ(3, HotspotSupportTestAccessor::getJavaTraceAsync(&_ctx, _frames, 3, &java_ctx));
    EXPECT_EQ(reinterpret_cast<jmethodID>(0x1230), _frames[2].method_id);
    EXPECT_EQ(std::vector<uintptr_t>({leafPC(), retryPC()}), asgct_pcs);
    EXPECT_EQ(handler_lr, HotspotStackFrame(&_ctx).link()) << "the snapshot restores the sampled LR";
    expectCanary(3);
#endif
}

TEST_P(AsgctVtableReceiverTest, DepthBudgetsDoNotWritePastThePrefixOrRetryLimit) {
    for (int budget : {0, 1, 2}) {
        SCOPED_TRACE(budget);
        ASSERT_EQ(budget, walk(budget));
        expectCanary(budget);
        if (budget == 0) {
            EXPECT_TRUE(asgct_budgets.empty());
        } else {
            EXPECT_EQ(BCI_NATIVE_FRAME, _frames[0].bci);
            EXPECT_STREQ("vtable chunks test", reinterpret_cast<const char*>(_frames[0].method_id));
            EXPECT_EQ(budget == 1 ? std::vector<int>({1}) : std::vector<int>({2, 1}), asgct_budgets);
        }
    }
}

TEST_P(AsgctVtableReceiverTest, CapacityStoppedStubPrefixReportsTruncation) {
    for (int error : {ticks_unknown_Java, ticks_not_walkable_Java}) {
        SCOPED_TRACE(error);
        asgct_initial_error = error;
        for (int safe_mode : {0, static_cast<int>(POP_STUB)}) {
            SCOPED_TRACE(safe_mode);
            ProfilerTestAccessor::safeMode() = safe_mode;
            for (bool initial : {false, true}) {
                SCOPED_TRACE(initial);
                bool truncated = initial;
                ASSERT_EQ(1, walk(1, {}, &truncated));
                EXPECT_TRUE(truncated);
                EXPECT_EQ(BCI_NATIVE_FRAME, _frames[0].bci);
                EXPECT_STREQ("vtable chunks test", reinterpret_cast<const char*>(_frames[0].method_id));
                EXPECT_EQ(std::vector<int>({1}), asgct_budgets);
                EXPECT_EQ(std::vector<uintptr_t>({leafPC()}), asgct_pcs);
                expectCanary(1);
            }
        }
    }
}

TEST_P(AsgctVtableReceiverTest, SuccessfulRecoveryAndZeroBudgetPreserveTruncation) {
    for (bool initial : {false, true}) {
        SCOPED_TRACE(initial);
        for (int budget : {0, 2, 3}) {
            SCOPED_TRACE(budget);
            bool truncated = initial;
            ASSERT_EQ(budget, walk(budget, {}, &truncated));
            EXPECT_EQ(initial, truncated);
            if (budget == 0) {
                EXPECT_TRUE(asgct_budgets.empty());
            } else {
                EXPECT_EQ(0, _frames[budget - 1].bci);
                EXPECT_EQ(reinterpret_cast<jmethodID>(0x1230), _frames[budget - 1].method_id);
                EXPECT_EQ(std::vector<int>({budget, 1}), asgct_budgets);
                EXPECT_EQ(std::vector<uintptr_t>({leafPC(), retryPC()}), asgct_pcs);
            }
            expectCanary(budget);
        }
    }
}

TEST_P(AsgctVtableReceiverTest, FailedRetryLeavesRoomForTheErrorFrame) {
    asgct_retry_fails = true;
    ASSERT_EQ(3, walk(3));
    EXPECT_EQ(BCI_VTABLE_RECEIVER, _frames[0].bci);
    EXPECT_EQ(BCI_NATIVE_FRAME, _frames[1].bci);
    EXPECT_EQ(BCI_ERROR, _frames[2].bci);
    EXPECT_STREQ("unknown_Java", reinterpret_cast<const char*>(_frames[2].method_id));
    EXPECT_EQ(std::vector<int>({3, 1}), asgct_budgets);
    expectCanary(3);
}

TEST_P(AsgctVtableReceiverTest, RedirectedJavaContextDoesNotReuseInterruptedReceiver) {
    StackContext java_ctx{};
    java_ctx.pc = _blocks[GetParam() ? 1 : 0].blob.code;
    java_ctx.sp = reinterpret_cast<uintptr_t>(_stack);
    ASSERT_EQ(2, walk(3, java_ctx));
    EXPECT_EQ(BCI_NATIVE_FRAME, _frames[0].bci);
    EXPECT_EQ(reinterpret_cast<jmethodID>(0x1230), _frames[1].method_id);
    EXPECT_EQ(std::vector<int>({3, 2}), asgct_budgets);
    expectCanary(2);
}

TEST_P(AsgctVtableReceiverTest, NativeStacksDisabledOmitsReceiverAndStub) {
    ProfilerTestAccessor::cstack() = CSTACK_NO;
    ASSERT_EQ(1, walk(3));
    EXPECT_EQ(reinterpret_cast<jmethodID>(0x1230), _frames[0].method_id);
    EXPECT_EQ(std::vector<int>({3, 3}), asgct_budgets);
    expectCanary(1);
}

TEST_P(AsgctVtableReceiverTest, CaptureGatesPreserveTheStubAndRetry) {
    ProfilerTestAccessor::features().vtable_target = 0;
    ASSERT_EQ(2, walk(3));
    EXPECT_EQ(BCI_NATIVE_FRAME, _frames[0].bci);
    EXPECT_EQ(reinterpret_cast<jmethodID>(0x1230), _frames[1].method_id);
    EXPECT_EQ(std::vector<int>({3, 2}), asgct_budgets);
    expectCanary(2);

    ProfilerTestAccessor::features().vtable_target = 1;
    _layout.disableClassNames();
    ASSERT_EQ(2, walk(3));
    EXPECT_EQ(BCI_NATIVE_FRAME, _frames[0].bci);
    EXPECT_EQ(reinterpret_cast<jmethodID>(0x1230), _frames[1].method_id);
    EXPECT_EQ(std::vector<int>({3, 2}), asgct_budgets);
    expectCanary(2);
}

TEST_P(AsgctVtableReceiverTest, NonVtableStubDoesNotReadTheReceiver) {
    _layout.set(_blocks[GetParam() ? 0 : 1].blob.name, static_cast<const char*>("other test stub"));
    setReceiver(1); // Not a readable oop; a non-vtable stub must not inspect it.
    ASSERT_EQ(2, walk(3));
    EXPECT_EQ(BCI_NATIVE_FRAME, _frames[0].bci);
    EXPECT_EQ(reinterpret_cast<jmethodID>(0x1230), _frames[1].method_id);
    EXPECT_EQ(std::vector<int>({3, 2}), asgct_budgets);
    expectCanary(2);
}

TEST_P(AsgctVtableReceiverTest, UnknownJavaSafeModeDoesNotInsertAStubPrefix) {
    ProfilerTestAccessor::safeMode() = UNKNOWN_JAVA;
    ASSERT_EQ(1, walk(3));
    EXPECT_EQ(BCI_ERROR, _frames[0].bci);
    EXPECT_EQ(std::vector<int>({3}), asgct_budgets);
    expectCanary(1);
}

INSTANTIATE_TEST_SUITE_P(RuntimeAndCodeHeapStubs, AsgctVtableReceiverTest,
                        ::testing::Bool(), [](const ::testing::TestParamInfo<bool>& info) {
                            return info.param ? "RegisteredRuntimeStub" : "CodeHeapOnlyStub";
                        });

#if defined(__linux__) && defined(__aarch64__)
namespace {
// Linux arm64 vDSO restorer: nop; mov x8, #139 (rt_sigreturn); svc #0; nop.
alignas(16) uint32_t restorer_code[] = {0xd503201f, 0xd2801168, 0xd4000001, 0xd503201f};
alignas(16) instruction_t libjvm_code[4] = {};
} // namespace

// walkDwarf resumes at the context a signal frame restores: an atomic stub there
// unwinds through the restored LR, and a Java frame there exports it to the Java walk.
class SignalRestoredJitTest : public ::testing::Test, protected VMStructs {
protected:
    struct Blob { const char* name; instruction_t code[4]; };
    struct alignas(256) Block { uintptr_t used; Blob blob; };
    struct Heap { void* low; void* high; void* map; };
    static constexpr size_t context_size = sizeof(siginfo_t) + sizeof(ucontext_t);

    VMTestAccessor _vm;
    VMStructsTestAccessor _layout;
    JVMThreadTestAccessor _jvm_thread;
    uintptr_t _thread[4]{};
    Block _block{};
    Heap _heap{};
    unsigned char _segmap[1]{};
    CodeCache _libjvm_cache{"libjvm-test", -1, reinterpret_cast<const char*>(libjvm_code),
                            reinterpret_cast<const char*>(libjvm_code + 4)};

    static void SetUpTestSuite() {
        // Library lookups are append-only, so the restorer's cache outlives every fixture.
        static CodeCache vdso("[vdso]", -1, reinterpret_cast<const char*>(restorer_code),
                              reinterpret_cast<const char*>(restorer_code + 4));
        static const bool registered = Libraries::instance()->addLibraryForTest(&vdso);
        ASSERT_TRUE(registered);
    }

    void SetUp() override {
        ProfiledThread::initCurrentThread();
        ASSERT_NE(nullptr, ProfiledThread::current());
        ASSERT_TRUE(_jvm_thread.install(_thread));
        _block.used = 1;
        _heap = {&_block, &_block + 1, _segmap};
        _layout.set(VMStructs::_libjvm, &_libjvm_cache);
        _layout.set(_code_heap_low, static_cast<const void*>(&_block));
        _layout.set(_code_heap_high, static_cast<const void*>(&_block + 1));
        _layout.set(_code_heap[0], reinterpret_cast<char*>(&_heap));
        _layout.set(_code_heap[1], static_cast<char*>(nullptr));
        _layout.set(_code_heap[2], static_cast<char*>(nullptr));
        _layout.set(_code_heap_memory_offset, offset(0));
        _layout.set(_code_heap_segmap_offset, offset(offsetof(Heap, map)));
        _layout.set(_code_heap_segment_shift, offset(8));
        _layout.set(_heap_block_used_offset, offset(0));
        _layout.set(_vs_low_offset, offset(offsetof(Heap, low)));
        _layout.set(_vs_high_offset, offset(offsetof(Heap, high)));
        _layout.set(_nmethod_name_offset, offset(offsetof(Blob, name)));
        _layout.set(TYPE_SIZE_NAME(VMNMethod), uint64_t(sizeof(Blob)));
    }

    void TearDown() override { ProfiledThread::release(); }

    const void* stubPc() const { return _block.blob.code; }
    static const void* libjvmReturn() { return libjvm_code + 2; }

    // Samples the vDSO restorer of a signal that interrupted the blob with LR in libjvm.
    int walk(const char* blob_name, const void** chain, StackContext& java_ctx, uintptr_t& interrupted_sp) {
        _block.blob.name = blob_name;
        alignas(16) unsigned char stack[context_size + 256]{};
        auto* saved = new (stack + sizeof(siginfo_t)) ucontext_t{};
        interrupted_sp = reinterpret_cast<uintptr_t>(stack + context_size);
        saved->uc_mcontext.pc = reinterpret_cast<uintptr_t>(stubPc());
        saved->uc_mcontext.sp = interrupted_sp;
        saved->uc_mcontext.regs[30] = reinterpret_cast<uintptr_t>(libjvmReturn());
        ucontext_t sampled{};
        sampled.uc_mcontext.pc = reinterpret_cast<uintptr_t>(restorer_code + 2);
        sampled.uc_mcontext.sp = reinterpret_cast<uintptr_t>(stack);
        return StackWalker::walkDwarf(&sampled, chain, 8, &java_ctx, nullptr);
    }
};

TEST_F(SignalRestoredJitTest, AtomicStubUnwindsThroughTheRestoredLinkRegister) {
    const void* chain[8]{};
    StackContext java_ctx{};
    uintptr_t interrupted_sp = 0;
    int depth = walk("StubRoutines::atomic test", chain, java_ctx, interrupted_sp);
    ASSERT_GE(depth, 2) << "the walk must not hand the stub to the Java walk";
    EXPECT_EQ(static_cast<const void*>(restorer_code + 2), chain[0]);
    EXPECT_EQ(attributionPC(libjvmReturn(), true), chain[1]);
}

TEST_F(SignalRestoredJitTest, JavaFrameExportsTheRestoredLinkRegister) {
    const void* chain[8]{};
    StackContext java_ctx{};
    uintptr_t interrupted_sp = 0;
    ASSERT_EQ(1, walk("compiled test", chain, java_ctx, interrupted_sp));
    EXPECT_EQ(stubPc(), java_ctx.pc);
    EXPECT_EQ(interrupted_sp, java_ctx.sp);
    EXPECT_EQ(reinterpret_cast<uintptr_t>(libjvmReturn()), java_ctx.lr);
}
#endif // __linux__ && __aarch64__
