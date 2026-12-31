/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#if defined(__linux__)

#include "codeCache.h"
#include "libraryPatcher.h"
#include "libraryPatcherTestAccessor.h"
#include "vmEntry.h"

#include <memory>
#include <vector>

#include <dlfcn.h>
#include <link.h>
#include <pthread.h>
#include <string.h>

class VMTestAccessor {
public:
  class ScopedZing {
    const bool previous;

  public:
    explicit ScopedZing(bool enabled) : previous(VM::_zing) { VM::_zing = enabled; }
    ~ScopedZing() { VM::_zing = previous; }
    ScopedZing(const ScopedZing&) = delete;
    ScopedZing& operator=(const ScopedZing&) = delete;
  };
};

namespace {

// Stands in for the profiler's own library file after dd-trace-java's
// LibraryLoader extracts it and unlinks it: the mapping is still live, but the
// path no longer resolves, so realpath() returns nullptr.
const char* const kUnlinkedPath =
    "/tmp/ddprof_bits/pid_1/scratch/libjavaProfiler-dd-tmp-unlinked.so";

// An address range that cannot overlap any real mapping of this binary.
const void* const kForeignMin = (const void*)0x1000;
const void* const kForeignMax = (const void*)0x2000;

// Stands in for the real pthread_create that a library's GOT slot holds before
// the profiler patches it.
void* fake_original_pthread_create(void* arg) { return arg; }

// What a freshly bound GOT slot holds: the loader's pthread_create. A value that
// is neither this nor inside the library is another interposer's wrapper.
void* real_pthread_create() { return reinterpret_cast<void*>(&pthread_create); }

const void* anchorMin() {
  return (const char*)LibraryPatcherTestAccessor::selfAnchor() - 0x1000;
}

const void* anchorMax() {
  return (const char*)LibraryPatcherTestAccessor::selfAnchor() + 0x1000;
}

} // namespace

// The regression test for the self-patching crash: a cache that covers our own
// code must be recognised as ours even when its path cannot be resolved.
//
// Before the fix the only self-check was realpath(name) == profiler path. The
// profiler's library is extracted to a temp file and unlinked once loaded, so
// realpath() returned nullptr, the check reported "not self", and the profiler
// patched its own pthread_create GOT slot. pthread_create_hook() calls
// pthread_create() through that same slot, so it then called itself until the
// thread stack was exhausted — SIGSEGV, and no hs_err, since reporting a crash
// also needs stack.
TEST(LibraryPatcherSelfCheck, RecognisesSelfWhenItsLibraryFileWasUnlinked) {
  CodeCache lib(kUnlinkedPath, -1, anchorMin(), anchorMax());

  EXPECT_TRUE(LibraryPatcherTestAccessor::isProfilerLibrary(&lib));
}

// The address range is what identifies us, not the mere fact that a path failed
// to resolve: a library that is genuinely not ours stays patchable even if its
// own path is unresolvable (deleted or replaced on upgrade, say).
TEST(LibraryPatcherSelfCheck, DoesNotRecogniseForeignLibraryWithUnresolvablePath) {
  CodeCache lib(kUnlinkedPath, -1, kForeignMin, kForeignMax);

  EXPECT_FALSE(LibraryPatcherTestAccessor::isProfilerLibrary(&lib));
}

// Identity is decided by the mapping alone, so a library that is not ours stays
// patchable whatever its path says — including a perfectly resolvable one. This
// pins the contract against a future reintroduction of name matching, which is
// what failed here in the first place.
TEST(LibraryPatcherSelfCheck, DoesNotRecogniseUnrelatedResolvablePath) {
  CodeCache lib("/proc/self/cmdline", -1, kForeignMin, kForeignMax);

  EXPECT_FALSE(LibraryPatcherTestAccessor::isProfilerLibrary(&lib));
}

// A cache with no known address range (min/max default to
// NO_MIN_ADDRESS/NO_MAX_ADDRESS, for which contains() is always false) is not
// us. Naming our own library must not change that, now that the name plays no
// part in the decision.
TEST(LibraryPatcherSelfCheck, DoesNotRecogniseCacheWithUnknownAddressRange) {
  Dl_info info;
  ASSERT_NE(0, dladdr(LibraryPatcherTestAccessor::selfAnchor(), &info));

  CodeCache lib(info.dli_fname);

  EXPECT_FALSE(LibraryPatcherTestAccessor::isProfilerLibrary(&lib));
}

// The predicate dereferences nothing but the cache's bounds, so it is safe to
// call at any point — including before the profiler has started, which is when
// the patch sites used to compare against a not-yet-resolved profiler path.
TEST(LibraryPatcherSelfCheck, TreatsNullLibraryAsForeign) {
  EXPECT_FALSE(LibraryPatcherTestAccessor::isProfilerLibrary(nullptr));
}

// patch_library_unlocked() skips a cache it has already patched by comparing
// CodeCache addresses, and successive tests tend to place their cache at the
// same stack address. Start each test from an empty table so one cannot mask a
// failure in the next.
class LibraryPatcherPatching : public ::testing::Test {
protected:
  void SetUp() override { LibraryPatcherTestAccessor::forgetPatchTable(); }
  // Leaves no loader value, patch state or initialization behind for other suites.
  void TearDown() override { LibraryPatcherTestAccessor::forgetPatchTable(); }
};

// End to end through the patcher: given a cache that looks like the profiler's
// own unlinked library and does expose a pthread_create import, the slot must be
// left alone and nothing recorded in the patch table.
TEST_F(LibraryPatcherPatching, LeavesItsOwnPthreadCreateSlotUntouched) {
  void* const original = reinterpret_cast<void*>(&fake_original_pthread_create);
  void* slot = original;

  CodeCache lib(kUnlinkedPath, -1, anchorMin(), anchorMax(), nullptr,
                /* imports_patchable */ true);
  lib.addImport(&slot, "pthread_create");
  ASSERT_EQ(&slot, lib.findImport(im_pthread_create));

  int before = LibraryPatcherTestAccessor::patchedCount();
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_EQ(original, slot);
  EXPECT_EQ(before, LibraryPatcherTestAccessor::patchedCount());
}

TEST_F(LibraryPatcherPatching, LeavesOnlyZingJvmPthreadCreateSlotsUntouched) {
  struct TestCase {
    const char* name;
    bool zing;
    bool patch;
  };
  const TestCase cases[] = {
      {"/jdk/lib/libjvm.so", true, false},
      {"libjvm.so", true, false},
      {"/jdk/lib/libjvm.so", false, true},
      {"/jdk/lib/other-libjvm.so", true, true},
  };
  for (const TestCase& test : cases) {
    SCOPED_TRACE(test.name);
    VMTestAccessor::ScopedZing zing(test.zing);
    void* const original = real_pthread_create();
    void* jump_slot = original;
    void* glob_dat = original;
    CodeCache lib(test.name, -1, kForeignMin, kForeignMax, nullptr, true);
    lib.addImport(&jump_slot, "pthread_create");
    lib.addImport(&glob_dat, "pthread_create");
    ASSERT_EQ(&jump_slot, lib.findImport(im_pthread_create, PRIMARY));
    ASSERT_EQ(&glob_dat, lib.findImport(im_pthread_create, SECONDARY));

    LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

    EXPECT_EQ(test.patch, jump_slot != original);
    EXPECT_EQ(test.patch, glob_dat != original);
    EXPECT_EQ(test.patch ? 1 : 0, LibraryPatcherTestAccessor::patchedCount());
    LibraryPatcherTestAccessor::forgetPatchTable();
  }
}

// The counterpart, so the test above cannot pass by the patcher simply having
// stopped working: an identical cache that is not ours does get its slot
// redirected to the hook.
//
// pthread_create patches are persistent (never unpatched), so after calling
// unpatch_recording_hooks() the slot stays hooked and the entry count remains.
// This is by design: pthread_create patches survive stop/start cycles.
TEST_F(LibraryPatcherPatching, StillPatchesForeignPthreadCreateSlot) {
  void* const original = real_pthread_create();
  void* slot = original;

  CodeCache lib(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                /* imports_patchable */ true);
  lib.addImport(&slot, "pthread_create");

  int before = LibraryPatcherTestAccessor::patchedCount();
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_NE(original, slot);
  EXPECT_EQ(before + 1, LibraryPatcherTestAccessor::patchedCount());
  void* const hooked = slot;

  LibraryPatcher::unpatch_recording_hooks();

  // pthread_create patches are persistent - slot stays hooked and count unchanged
  EXPECT_EQ(hooked, slot);
  EXPECT_EQ(before + 1, LibraryPatcherTestAccessor::patchedCount());
}

// A library that both calls pthread_create through its PLT (JUMP_SLOT) and takes
// its address (GLOB_DAT) has two slots; a thread created through either must go
// through the hook, under a single entry.
TEST_F(LibraryPatcherPatching, PatchesBothPthreadCreateSlots) {
  void* const original = real_pthread_create();
  void* jump_slot = original;
  void* glob_dat = original;

  CodeCache lib(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                /* imports_patchable */ true);
  lib.addImport(&jump_slot, "pthread_create");
  lib.addImport(&glob_dat, "pthread_create");
  ASSERT_EQ(&glob_dat, lib.findImport(im_pthread_create, SECONDARY));

  int before = LibraryPatcherTestAccessor::patchedCount();
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_NE(original, jump_slot);
  EXPECT_EQ(jump_slot, glob_dat);
  EXPECT_EQ(before + 1, LibraryPatcherTestAccessor::patchedCount());
}

// With the entry table full, a further library is not recorded, so it is left
// unhooked rather than patched without a way to recheck it.
TEST_F(LibraryPatcherPatching, LeavesSlotUnhookedWhenEntryTableIsFull) {
  void* const original = real_pthread_create();
  void* slot = original;
  CodeCache lib(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                /* imports_patchable */ true);
  lib.addImport(&slot, "pthread_create");
  LibraryPatcherTestAccessor::setPatchedCount(MAX_NATIVE_LIBS);

  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_EQ(original, slot);
  EXPECT_EQ(MAX_NATIVE_LIBS, LibraryPatcherTestAccessor::patchedCount());
}

// A library with an entry is checked again on every patch pass. These cases
// patch once, then put a value back into the slot and patch again.
class LibraryPatcherRehook : public LibraryPatcherPatching {
protected:
  void* slot = real_pthread_create();
  CodeCache lib{kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                /* imports_patchable */ true};
  void* hooked = nullptr;

  void SetUp() override {
    LibraryPatcherPatching::SetUp();
    lib.addImport(&slot, "pthread_create");
    LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);
    hooked = slot;
    ASSERT_NE(real_pthread_create(), hooked);
  }
};

// Someone hooked the slot after us: taking it back would silently remove their
// interception on every recheck pass.
TEST_F(LibraryPatcherRehook, LeavesForeignHookInPlace) {
  void* foreign = reinterpret_cast<void*>(&fake_original_pthread_create);
  ASSERT_FALSE(lib.contains(foreign));
  slot = foreign;

  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_EQ(foreign, slot);
  EXPECT_EQ(1, LibraryPatcherTestAccessor::patchedCount());
}

// A reload with lazy binding: the fresh GOT points at the library's own PLT stub.
TEST_F(LibraryPatcherRehook, RehooksSlotHoldingOwnPltStub) {
  slot = (void*)((const char*)kForeignMin + 0x10);

  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_EQ(hooked, slot);
  EXPECT_EQ(1, LibraryPatcherTestAccessor::patchedCount());
}

// A reload with eager binding: the fresh GOT holds the real pthread_create.
TEST_F(LibraryPatcherRehook, RehooksSlotHoldingRealPthreadCreate) {
  slot = (void*)&pthread_create;

  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_EQ(hooked, slot);
  EXPECT_EQ(1, LibraryPatcherTestAccessor::patchedCount());
}

namespace {
typedef int (*create_fn)(pthread_t*, const pthread_attr_t*, void* (*)(void*), void*);

void* return_argument(void* arg) { return arg; }
} // namespace

// The patched slot holds the production hook, whose wrapper ends the thread with
// pthread_exit(): it must pass the routine's result on to pthread_join().
TEST_F(LibraryPatcherRehook, HookedThreadJoinsWithRoutineResult) {
  create_fn create = reinterpret_cast<create_fn>(hooked);
  int sentinel = 0;
  pthread_t thread;

  ASSERT_EQ(0, create(&thread, nullptr, return_argument, &sentinel));
  void* result = nullptr;
  ASSERT_EQ(0, pthread_join(thread, &result));

  EXPECT_EQ(&sentinel, result);
}

// Another interposer's wrapper was in the slot before our first patch. Taking it
// would bypass the wrapper for the process lifetime, since the hook is never
// unpatched.
TEST_F(LibraryPatcherPatching, LeavesForeignWrapperInPlaceOnFirstPatch) {
  void* const foreign = reinterpret_cast<void*>(&fake_original_pthread_create);
  void* slot = foreign;
  CodeCache lib(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                /* imports_patchable */ true);
  lib.addImport(&slot, "pthread_create");
  ASSERT_FALSE(lib.contains(foreign));

  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);
  EXPECT_EQ(foreign, slot);
  // Recorded as pending, so later passes find the entry instead of treating the
  // library as new each time.
  EXPECT_EQ(1, LibraryPatcherTestAccessor::patchedCount());
  EXPECT_EQ(1, LibraryPatcherTestAccessor::entryPending(&lib));

  LibraryPatcher::unpatch_recording_hooks();  // stop
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);  // start
  EXPECT_EQ(foreign, slot);
  EXPECT_EQ(1, LibraryPatcherTestAccessor::patchedCount());
  EXPECT_EQ(1, LibraryPatcherTestAccessor::entryPending(&lib));
}

// The rule is per slot: the slot that holds the loader's binding is hooked, the
// one that holds a wrapper is not, and the entry stays pending.
TEST_F(LibraryPatcherPatching, HooksOnlySlotsHoldingLoaderBinding) {
  void* const foreign = reinterpret_cast<void*>(&fake_original_pthread_create);
  void* jump_slot = real_pthread_create();
  void* glob_dat = foreign;
  CodeCache lib(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                /* imports_patchable */ true);
  lib.addImport(&jump_slot, "pthread_create");
  lib.addImport(&glob_dat, "pthread_create");

  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_NE(real_pthread_create(), jump_slot);
  EXPECT_EQ(foreign, glob_dat);
  EXPECT_EQ(1, LibraryPatcherTestAccessor::patchedCount());
  EXPECT_EQ(1, LibraryPatcherTestAccessor::entryPending(&lib));
}

// A preloaded interposer is what the loader resolves, so a slot holding it is
// hooked on the first patch like one holding the libc function.
TEST_F(LibraryPatcherPatching, PatchesSlotHoldingPreloadedInterposerOnFirstPatch) {
  void* const interposer = reinterpret_cast<void*>(&fake_original_pthread_create);
  LibraryPatcherTestAccessor::setLoaderPthreadCreate(interposer);
  void* slot = interposer;
  CodeCache lib(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                /* imports_patchable */ true);
  lib.addImport(&slot, "pthread_create");

  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_NE(interposer, slot);
  EXPECT_EQ(1, LibraryPatcherTestAccessor::patchedCount());
  EXPECT_EQ(0, LibraryPatcherTestAccessor::entryPending(&lib));
}

// A non-PIE executable that takes &pthread_create owns the canonical address,
// which dlsym(RTLD_DEFAULT) returns, while PLT calls bind to the definition
// after it. A slot holding that second binding is hooked too.
TEST_F(LibraryPatcherPatching, PatchesSlotHoldingPltBindingOnFirstPatch) {
  void* const plt_binding = reinterpret_cast<void*>(&fake_original_pthread_create);
  LibraryPatcherTestAccessor::setNextPthreadCreate(plt_binding);
  ASSERT_NE(plt_binding, LibraryPatcherTestAccessor::loaderPthreadCreate());
  void* slot = plt_binding;
  CodeCache lib(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                /* imports_patchable */ true);
  lib.addImport(&slot, "pthread_create");

  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_NE(plt_binding, slot);
  EXPECT_EQ(1, LibraryPatcherTestAccessor::patchedCount());
  EXPECT_EQ(0, LibraryPatcherTestAccessor::entryPending(&lib));
}

// A non-PIE executable that takes &pthread_create, with a preloaded interposer:
// RTLD_NEXT from the profiler finds libc, but PLT slots bind to the interposer.
// The profiler's own PLT slot supplies it once bound, so others' are hooked.
TEST_F(LibraryPatcherPatching, CapturesPltBindingPastPreloadedInterposer) {
  void* const canonical = reinterpret_cast<void*>(static_cast<uintptr_t>(0x3000));
  void* const interposer = reinterpret_cast<void*>(&fake_original_pthread_create);
  CodeCache self(kUnlinkedPath, -1, anchorMin(), anchorMax(), nullptr,
                 /* imports_patchable */ true);
  ASSERT_FALSE(self.contains(interposer));
  LibraryPatcherTestAccessor::setLoaderPthreadCreate(canonical);
  LibraryPatcherTestAccessor::setNextPthreadCreate(real_pthread_create());
  LibraryPatcherTestAccessor::setAwaitingPltBinding(true);
  // In the order the ELF parser adds them: the lazy JUMP_SLOT, then GLOB_DAT.
  void* jump_slot = const_cast<void*>(LibraryPatcherTestAccessor::selfAnchor());
  void* glob_dat = canonical;
  self.addImport(&jump_slot, "pthread_create");
  self.addImport(&glob_dat, "pthread_create");

  LibraryPatcherTestAccessor::capturePltBinding(&self);
  ASSERT_EQ(real_pthread_create(), LibraryPatcherTestAccessor::nextPthreadCreate());
  ASSERT_TRUE(LibraryPatcherTestAccessor::awaitingPltBinding());

  jump_slot = interposer;
  LibraryPatcherTestAccessor::capturePltBinding(&self);
  ASSERT_EQ(interposer, LibraryPatcherTestAccessor::nextPthreadCreate());
  EXPECT_FALSE(LibraryPatcherTestAccessor::awaitingPltBinding());
  EXPECT_EQ(interposer, jump_slot);  // the capture reads the profiler's slots only
  EXPECT_EQ(canonical, glob_dat);

  void* slot = interposer;
  CodeCache lib(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                /* imports_patchable */ true);
  lib.addImport(&slot, "pthread_create");
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_NE(interposer, slot);
  EXPECT_EQ(0, LibraryPatcherTestAccessor::entryPending(&lib));
}

// A null slot is not a binding. The first bound value is kept: a later write to
// that slot is not the loader's.
TEST_F(LibraryPatcherPatching, CapturesOnlyFirstBoundPltSlotValue) {
  void* const next = real_pthread_create();
  void* const bound = reinterpret_cast<void*>(&fake_original_pthread_create);
  void* const rewritten = reinterpret_cast<void*>(static_cast<uintptr_t>(0x5000));
  LibraryPatcherTestAccessor::setLoaderPthreadCreate(reinterpret_cast<void*>(static_cast<uintptr_t>(0x3000)));
  LibraryPatcherTestAccessor::setNextPthreadCreate(next);
  LibraryPatcherTestAccessor::setAwaitingPltBinding(true);
  void* jump_slot = nullptr;
  CodeCache self(kUnlinkedPath, -1, anchorMin(), anchorMax(), nullptr,
                 /* imports_patchable */ true);
  self.addImport(&jump_slot, "pthread_create");

  LibraryPatcherTestAccessor::capturePltBinding(&self);
  EXPECT_EQ(next, LibraryPatcherTestAccessor::nextPthreadCreate());

  jump_slot = bound;
  LibraryPatcherTestAccessor::capturePltBinding(&self);
  EXPECT_EQ(bound, LibraryPatcherTestAccessor::nextPthreadCreate());

  jump_slot = rewritten;
  LibraryPatcherTestAccessor::capturePltBinding(&self);
  EXPECT_EQ(bound, LibraryPatcherTestAccessor::nextPthreadCreate());
}

// Only the profiler's own slot is trusted, and only while the capture is
// awaited: where the executable does not own the global binding, it never is.
TEST_F(LibraryPatcherPatching, CapturesPltBindingOnlyFromProfilerWhileAwaited) {
  void* const next = real_pthread_create();
  void* const bound = reinterpret_cast<void*>(&fake_original_pthread_create);
  LibraryPatcherTestAccessor::setLoaderPthreadCreate(reinterpret_cast<void*>(static_cast<uintptr_t>(0x3000)));
  LibraryPatcherTestAccessor::setNextPthreadCreate(next);
  void* foreign_slot = bound;
  CodeCache foreign(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                    /* imports_patchable */ true);
  foreign.addImport(&foreign_slot, "pthread_create");
  void* self_slot = bound;
  CodeCache self(kUnlinkedPath, -1, anchorMin(), anchorMax(), nullptr,
                 /* imports_patchable */ true);
  self.addImport(&self_slot, "pthread_create");

  LibraryPatcherTestAccessor::setAwaitingPltBinding(true);
  LibraryPatcherTestAccessor::capturePltBinding(&foreign);
  EXPECT_EQ(next, LibraryPatcherTestAccessor::nextPthreadCreate());

  LibraryPatcherTestAccessor::setAwaitingPltBinding(false);
  LibraryPatcherTestAccessor::capturePltBinding(&self);
  EXPECT_EQ(next, LibraryPatcherTestAccessor::nextPthreadCreate());
}

// A binding the loader could not resolve is null and must not match a null
// slot, an unresolved weak import: hooking it would make it look resolved.
TEST_F(LibraryPatcherPatching, NeverHooksNullSlotEvenIfABindingIsNull) {
  LibraryPatcherTestAccessor::setLoaderPthreadCreate(nullptr);
  LibraryPatcherTestAccessor::setNextPthreadCreate(nullptr);
  void* slot = nullptr;
  CodeCache lib(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                /* imports_patchable */ true);
  lib.addImport(&slot, "pthread_create");

  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_EQ(nullptr, slot);
  EXPECT_EQ(1, LibraryPatcherTestAccessor::patchedCount());
  EXPECT_EQ(1, LibraryPatcherTestAccessor::entryPending(&lib));
}

// A reload resolved into a preloaded interposer (the sanitizer runtime, say) is
// not a later hook: it is hooked again, as on the first load.
TEST_F(LibraryPatcherRehook, RehooksSlotHoldingPreloadedInterposer) {
  void* const interposer = reinterpret_cast<void*>(&fake_original_pthread_create);
  LibraryPatcherTestAccessor::setLoaderPthreadCreate(interposer);
  slot = interposer;

  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_EQ(hooked, slot);
  EXPECT_EQ(0, LibraryPatcherTestAccessor::entryPending(&lib));
}

// Libraries left alone are recorded only up to MAX_UNHOOKED_ENTRIES: past it a
// foreign-only library takes no entry, and a library with a hookable slot still does.
TEST_F(LibraryPatcherPatching, UnhookedEntriesAreBoundedAndLeaveRoomForHookedOnes) {
  const int limit = LibraryPatcherTestAccessor::maxUnhookedEntries();
  void* const foreign = reinterpret_cast<void*>(&fake_original_pthread_create);
  std::vector<void*> slots(limit + 1, foreign);
  std::vector<std::unique_ptr<CodeCache>> libs;
  for (int i = 0; i <= limit; i++) {
    libs.emplace_back(new CodeCache(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                                    /* imports_patchable */ true));
    libs.back()->addImport(&slots[i], "pthread_create");
    LibraryPatcherTestAccessor::patchLibraryUnlocked(libs.back().get());
  }

  EXPECT_EQ(limit, LibraryPatcherTestAccessor::patchedCount());
  EXPECT_EQ(1, LibraryPatcherTestAccessor::entryPending(libs[limit - 1].get()));
  EXPECT_EQ(-1, LibraryPatcherTestAccessor::entryPending(libs[limit].get()));
  EXPECT_EQ(foreign, slots[limit]);

  // The bound counts entries never hooked, whether or not a full pass cleared
  // their pending flag, so entries of unloaded libraries keep counting.
  for (int i = 0; i < limit; i++) {
    LibraryPatcherTestAccessor::clearEntryPending(libs[i].get());
  }
  LibraryPatcherTestAccessor::patchLibraryUnlocked(libs[limit].get());
  EXPECT_EQ(-1, LibraryPatcherTestAccessor::entryPending(libs[limit].get()));

  // An entry that gets hooked no longer counts against the bound.
  slots[0] = real_pthread_create();
  LibraryPatcherTestAccessor::patchLibraryUnlocked(libs[0].get());
  ASSERT_NE(real_pthread_create(), slots[0]);
  LibraryPatcherTestAccessor::patchLibraryUnlocked(libs[limit].get());
  EXPECT_EQ(1, LibraryPatcherTestAccessor::entryPending(libs[limit].get()));

  void* hookable = real_pthread_create();
  CodeCache lib(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                /* imports_patchable */ true);
  lib.addImport(&hookable, "pthread_create");
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_NE(real_pthread_create(), hookable);
  EXPECT_EQ(limit + 2, LibraryPatcherTestAccessor::patchedCount());
}

// A new library whose other slot already holds the hook counts as hooked: with
// the unhooked bound reached, it still takes an entry for its foreign slot.
TEST_F(LibraryPatcherPatching, AlreadyHookedSlotIsNotCountedAsUnhooked) {
  void* hook = real_pthread_create();
  CodeCache hooked_lib(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                       /* imports_patchable */ true);
  hooked_lib.addImport(&hook, "pthread_create");
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&hooked_lib);
  ASSERT_NE(real_pthread_create(), hook);

  const int limit = LibraryPatcherTestAccessor::maxUnhookedEntries();
  void* const foreign = reinterpret_cast<void*>(&fake_original_pthread_create);
  std::vector<void*> slots(limit, foreign);
  std::vector<std::unique_ptr<CodeCache>> libs;
  for (int i = 0; i < limit; i++) {
    libs.emplace_back(new CodeCache(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                                    /* imports_patchable */ true));
    libs.back()->addImport(&slots[i], "pthread_create");
    LibraryPatcherTestAccessor::patchLibraryUnlocked(libs.back().get());
  }
  ASSERT_EQ(limit + 1, LibraryPatcherTestAccessor::patchedCount());

  void* jump_slot = hook;
  void* glob_dat = foreign;
  CodeCache lib(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                /* imports_patchable */ true);
  lib.addImport(&jump_slot, "pthread_create");
  lib.addImport(&glob_dat, "pthread_create");
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_EQ(hook, jump_slot);
  EXPECT_EQ(foreign, glob_dat);
  EXPECT_EQ(limit + 2, LibraryPatcherTestAccessor::patchedCount());
  EXPECT_EQ(1, LibraryPatcherTestAccessor::entryPending(&lib));

  // A revisit that finds the hook clears unhooked, so a foreign-only library
  // fits again: only if neither lib nor libs[0] counts as unhooked.
  slots[0] = hook;
  LibraryPatcherTestAccessor::patchLibraryUnlocked(libs[0].get());
  void* newcomer_slot = foreign;
  CodeCache newcomer(kUnlinkedPath, -1, kForeignMin, kForeignMax, nullptr,
                     /* imports_patchable */ true);
  newcomer.addImport(&newcomer_slot, "pthread_create");
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&newcomer);
  EXPECT_EQ(1, LibraryPatcherTestAccessor::entryPending(&newcomer));
}

// A slot left alone marks the entry pending; the visit that hooks it again
// clears the flag.
TEST_F(LibraryPatcherRehook, ForeignHookMarksEntryPendingUntilRehooked) {
  ASSERT_EQ(0, LibraryPatcherTestAccessor::entryPending(&lib));
  slot = reinterpret_cast<void*>(&fake_original_pthread_create);
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);
  ASSERT_EQ(1, LibraryPatcherTestAccessor::entryPending(&lib));

  slot = real_pthread_create();
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_EQ(hooked, slot);
  EXPECT_EQ(0, LibraryPatcherTestAccessor::entryPending(&lib));
}

// A GOT the loader has not relocated holds a raw link-time offset, which lies
// below a real library's mapping. The same raw value at two visits is still
// pending, so the visit after relocation hooks it.
TEST_F(LibraryPatcherRehook, RepeatedUnrelocatedValueStaysPending) {
  void* const raw = reinterpret_cast<void*>(static_cast<uintptr_t>(0x3036));
  ASSERT_FALSE(lib.contains(raw));
  slot = raw;
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);
  EXPECT_EQ(raw, slot);
  EXPECT_EQ(1, LibraryPatcherTestAccessor::entryPending(&lib));

  slot = real_pthread_create();
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_EQ(hooked, slot);
}

// A null slot (not relocated yet, or an unresolved weak import) is left alone
// and keeps the entry pending.
TEST_F(LibraryPatcherRehook, NullSlotStaysUnhookedAndPending) {
  slot = nullptr;

  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);

  EXPECT_EQ(nullptr, slot);
  EXPECT_EQ(1, LibraryPatcherTestAccessor::entryPending(&lib));
}

// forgetPatchTable() resets the whole table, both bindings and the awaited
// capture, so one test's leftovers cannot reach the next.
TEST_F(LibraryPatcherRehook, ForgetPatchTableResetsEveryField) {
  slot = reinterpret_cast<void*>(&fake_original_pthread_create);
  LibraryPatcherTestAccessor::patchLibraryUnlocked(&lib);
  ASSERT_EQ(1, LibraryPatcherTestAccessor::entryPending(&lib));
  LibraryPatcherTestAccessor::setLoaderPthreadCreate(nullptr);
  LibraryPatcherTestAccessor::setNextPthreadCreate(real_pthread_create());
  LibraryPatcherTestAccessor::setAwaitingPltBinding(true);

  LibraryPatcherTestAccessor::forgetPatchTable();

  EXPECT_EQ(0, LibraryPatcherTestAccessor::patchedCount());
  EXPECT_EQ(-1, LibraryPatcherTestAccessor::entryPending(&lib));
  EXPECT_EQ(real_pthread_create(), LibraryPatcherTestAccessor::loaderPthreadCreate());
  EXPECT_EQ(nullptr, LibraryPatcherTestAccessor::nextPthreadCreate());
  EXPECT_FALSE(LibraryPatcherTestAccessor::awaitingPltBinding());
}

// Both bindings are captured once, at initialization, because dlsym() must not
// run under the patch lock; the second only where the executable owns the first.
TEST_F(LibraryPatcherPatching, InitializeCapturesLoaderBindings) {
  void* const resolved = dlsym(RTLD_DEFAULT, "pthread_create");
  void* const next = dlsym(RTLD_NEXT, "pthread_create");
  ASSERT_NE(nullptr, resolved);
  ASSERT_NE(nullptr, next);
  LibraryPatcherTestAccessor::setLoaderPthreadCreate(reinterpret_cast<void*>(&fake_original_pthread_create));
  LibraryPatcherTestAccessor::setNextPthreadCreate(reinterpret_cast<void*>(&fake_original_pthread_create));

  LibraryPatcher::initialize_persistent();

  // dladdr() decides independently whether this binary owns `resolved`: it is
  // non-PIE and takes &pthread_create (in real_pthread_create()), or it is not.
  Dl_info resolved_info;
  Dl_info test_info;
  ASSERT_NE(0, dladdr(resolved, &resolved_info));
  ASSERT_NE(0, dladdr(reinterpret_cast<void*>(&fake_original_pthread_create), &test_info));
  bool owned_by_executable = resolved_info.dli_fbase == test_info.dli_fbase;
  EXPECT_EQ(resolved, LibraryPatcherTestAccessor::loaderPthreadCreate());
  EXPECT_EQ(owned_by_executable ? next : nullptr, LibraryPatcherTestAccessor::nextPthreadCreate());
  EXPECT_EQ(owned_by_executable, LibraryPatcherTestAccessor::awaitingPltBinding());
}

// The second binding is accepted only when the global one lies in the main
// executable (a non-PIE executable's canonical address). In this gtest binary a
// test function lies in the executable and libc's pthread_create does not.
TEST_F(LibraryPatcherPatching, PltBindingOnlyWhenExecutableOwnsGlobalBinding) {
  void* const next = reinterpret_cast<void*>(static_cast<uintptr_t>(0x5000));
  void* const in_executable = reinterpret_cast<void*>(&fake_original_pthread_create);
  void* const in_libc = dlsym(RTLD_NEXT, "pthread_create");
  ASSERT_NE(nullptr, in_libc);

  EXPECT_EQ(next, LibraryPatcherTestAccessor::pltBinding(in_executable, next));
  EXPECT_EQ(nullptr, LibraryPatcherTestAccessor::pltBinding(in_libc, next));
}

// The main executable's PT_LOAD segments are half-open: the last byte of the
// last one is inside, the byte after it is not.
TEST_F(LibraryPatcherPatching, PltBindingStopsAtExecutableSegmentEnd) {
  struct Span { uintptr_t end; } span = {0};
  dl_iterate_phdr(
      [](struct dl_phdr_info* info, size_t, void* data) -> int {
        Span* s = static_cast<Span*>(data);
        for (int i = 0; i < info->dlpi_phnum; i++) {
          const ElfW(Phdr)& phdr = info->dlpi_phdr[i];
          uintptr_t end = info->dlpi_addr + phdr.p_vaddr + phdr.p_memsz;
          if (phdr.p_type == PT_LOAD && end > s->end) {
            s->end = end;
          }
        }
        return 1;  // the main executable only
      },
      &span);
  ASSERT_NE(0u, span.end);
  void* const next = reinterpret_cast<void*>(static_cast<uintptr_t>(0x5000));

  EXPECT_EQ(next, LibraryPatcherTestAccessor::pltBinding(reinterpret_cast<void*>(span.end - 1), next));
  EXPECT_EQ(nullptr, LibraryPatcherTestAccessor::pltBinding(reinterpret_cast<void*>(span.end), next));
}

#endif // __linux__
