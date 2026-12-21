/*
 * Copyright The async-profiler authors
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _MALLOCTRACER_H
#define _MALLOCTRACER_H

#include <stdint.h>
#include "arch.h"
#include "arguments.h"
#include "codeCache.h"
#include "engine.h"
#include "event.h"
#include "mutex.h"
#include "pidController.h"
#include "spinLock.h"

class ProfiledThread;

// Tracks a patched GOT slot for malloc hooks, enabling safe restoration.
struct MallocPatchEntry {
  CodeCache* _lib;      // Library containing the patched slot
  void** _location;     // Address of the GOT slot
  void* _hook;          // Hook written to the slot
  void* _orig;          // Slot content before patching (original, PLT stub or other interposer); the
                        // resolved original only if the entry of a stale hook was lost (orphan table full)
  bool _orig_resolved;  // _orig is the resolved original: patchSlot() can rebuild it without the entry
};

// Manages GOT-patching for malloc interception across all loaded native libraries.
// Unlike pthread_create hooks (persistent), malloc hooks are recording-specific
// and are unpatched on stop() to minimize overhead when not profiling.
class MallocHooker {
  friend class MallocHookerTestAccessor;
  friend class MallocHookerSlotTestAccessor;

  private:
    // Guards the patching bookkeeping below off Linux. On Linux patching and
    // restoring run in LibraryPatcher walks, whose lock guards it instead.
    static Mutex _patch_lock;
    static int _patched_libs;
    static bool _initialized;

    // Imports patchLibrary() hooks (malloc, calloc, realloc, posix_memalign,
    // aligned_alloc); a static_assert there keeps it equal to its table.
    static const int NUM_HOOKED_IMPORTS = 5;
    // Each import has up to NUM_IMPORT_TYPES relocation slots per library
    static const int MAX_MALLOC_ENTRIES = NUM_HOOKED_IMPORTS * NUM_IMPORT_TYPES * MAX_NATIVE_LIBS;
    // Entries of libraries a restore pass could not visit stay at the front of
    // _entries (see keepUnrestoredEntries()). patchSlot() takes the original of a
    // slot still holding our hook from them; a later stop() restores one only if
    // its walk visits the entry's library again.
    static const int MAX_ORPHAN_ENTRIES = MAX_MALLOC_ENTRIES / 8;
    static MallocPatchEntry _entries[MAX_MALLOC_ENTRIES];
    static int _entry_count;
    // _entries[0, _kept_count) were kept by the last restore pass; later ones are
    // this recording's.
    static int _kept_count;

    static void detectNestedMalloc();
    static void patchImport(CodeCache* cc, ImportId id, void* hook_fn, void* orig_fn);
    static void patchSlot(CodeCache* cc, void** location, void* hook_fn, void* orig_fn);
    static void patchLibrary(CodeCache* cc);
    // Shared by the per-platform patchLibraries()/unpatchLibraries()
    // (mallocTracer_linux.cpp, mallocTracer_macos.cpp).
    static bool symbolsResolved();
    static void restoreSlot(const MallocPatchEntry& entry);
    static void sortEntriesByLibrary();
    // After a restore pass (restored entries have _lib == nullptr): keeps the
    // unrestored ones, up to MAX_ORPHAN_ENTRIES, so patchSlot() can recover the
    // true original of a slot that still holds our hook. Over the cap it drops
    // _orig_resolved entries first.
    static void keepUnrestoredEntries();

  public:
    // Resolves the allocation symbols and runs the native-memory admission
    // check; returns the rejection, resolution or indeterminacy error, or
    // Error::OK. Idempotent: a second call evaluates the cached state and
    // writes nothing either way.
    static Error initialize();
    static void patchLibraries();
    static void unpatchLibraries();
    static void installHooks();
};

class MallocTracer : public Engine {
  friend class MallocTracerTestAccessor;

  private:
    // Read-mostly group: written only by start()/updateConfiguration(), read by
    // every intercepted allocation. alignas on the two hottest fields starts each
    // group on its own cache line; GlobalGroupsDoNotShareCacheLines pins the layout.
    alignas(DEFAULT_CACHE_LINE_SIZE) static volatile u64 _interval;
    static u64 _configured_interval;
    // Session id of the running recording: 0 until the first start(), bumped
    // by every start(). Per-thread countdowns carry a copy and re-seed on a
    // mismatch, and sampled-path bookkeeping is dropped on a mismatch.
    static volatile u64 _epoch;
    static volatile bool _running;

    // Sampled-path write group: touched only when an allocation is sampled,
    // and by start() under _pid_lock.
    alignas(DEFAULT_CACHE_LINE_SIZE) static volatile u64 _sample_count;
    static volatile u64 _last_config_update_ts;
    static SpinLock _pid_lock;
    static PidController _pid;

    static const int CONFIG_UPDATE_CHECK_PERIOD_SECS = 1;
    static const int TARGET_SAMPLES_PER_WINDOW = 100;
    // Upper actuator clamp of updateConfiguration(): bounds the PID output and,
    // via start(), the configured floor, so the floor is always reachable.
    static constexpr u64 MAX_INTERVAL = Arguments::NATIVEMEM_MAX_INTERVAL;

    // Draws an exponentially distributed countdown (mean interval) from the
    // thread's PRNG stream: floor(raw) + 1, capped before the u64 narrowing.
    static u64 poissonCountdown(u64& rng, u64 interval);
    static bool shouldSample(ProfiledThread* prof_thread, size_t size, u64 epoch, u64& sampled_interval);
    static double computeWeight(size_t size, u64 sampled_interval);
    static void updateConfiguration(u64 events, double time_coefficient);

  public:
    const char* name() {
        return "MallocTracer";
    }

    Error start(Arguments& args);
    void stop();

    static inline bool running() {
        return __atomic_load_n(&_running, __ATOMIC_ACQUIRE);
    }

    static inline void installHooks() {
        MallocHooker::installHooks();
    }

    static void recordMalloc(void* address, size_t size, int tid, u32 session, u64 epoch, u64 sampled_interval);

    // Entry point for the malloc hooks (mallocTracer.cpp): gates on the
    // sampling decision before touching thread-local state.
    static void maybeRecord(void* ret, size_t size);
};

// UNIT_TEST-only seam for the admission gtests (declarations; definitions in
// mallocTracer.cpp). Only gtest configurations define UNIT_TEST.
#ifdef UNIT_TEST
class MallocHookerTestAccessor {
  public:
    static void* origMalloc();
    static void* origCalloc();
    static void* origRealloc();
    static void* origPosixMemalign();
    static void* origAlignedAlloc();
    static bool initialized();
    static int patchedLibs();
    static void seedOrigMalloc(void* fn);
    static void seedOrigCalloc(void* fn);
    static void seedOrigRealloc(void* fn);
    static void seedOrigPosixMemalign(void* fn);
    static void seedOrigAlignedAlloc(void* fn);
    static void setInitialized(bool value);
};

// Exposes the sampler internals to the sampling gtests (mallocTracerSampling_ut.cpp).
class MallocTracerTestAccessor {
  public:
    static u64 interval() { return __atomic_load_n(&MallocTracer::_interval, __ATOMIC_ACQUIRE); }
    static void setInterval(u64 v) { __atomic_store_n(&MallocTracer::_interval, v, __ATOMIC_RELEASE); }
    static u64 epoch() { return __atomic_load_n(&MallocTracer::_epoch, __ATOMIC_ACQUIRE); }
    static void setEpoch(u64 v) { __atomic_store_n(&MallocTracer::_epoch, v, __ATOMIC_RELEASE); }
    static void bumpEpoch() { __atomic_add_fetch(&MallocTracer::_epoch, 1, __ATOMIC_RELEASE); }
    static void setRunning(bool v) { __atomic_store_n(&MallocTracer::_running, v, __ATOMIC_RELEASE); }
    static u64 sampleCount() { return __atomic_load_n(&MallocTracer::_sample_count, __ATOMIC_ACQUIRE); }
    static void setSampleCount(u64 v) { __atomic_store_n(&MallocTracer::_sample_count, v, __ATOMIC_RELEASE); }
    static u64 lastConfigUpdateTs() { return __atomic_load_n(&MallocTracer::_last_config_update_ts, __ATOMIC_ACQUIRE); }
    static void setLastConfigUpdateTs(u64 v) { __atomic_store_n(&MallocTracer::_last_config_update_ts, v, __ATOMIC_RELEASE); }
    static u64 configuredInterval() { return MallocTracer::_configured_interval; }
    static void setConfiguredInterval(u64 v) { MallocTracer::_configured_interval = v; }
    static u64 maxInterval() { return MallocTracer::MAX_INTERVAL; }
    static double pidIntegralValue() { return MallocTracer::_pid._integral_value; }
    static double pidAvgError() { return MallocTracer::_pid._avg_error; }
    static void resetPid() { MallocTracer::_pid.reset(); }
    static uintptr_t intervalAddr() { return reinterpret_cast<uintptr_t>(&MallocTracer::_interval); }
    static uintptr_t runningAddr() { return reinterpret_cast<uintptr_t>(&MallocTracer::_running); }
    static uintptr_t sampleCountAddr() { return reinterpret_cast<uintptr_t>(&MallocTracer::_sample_count); }
    static uintptr_t lastConfigUpdateTsAddr() { return reinterpret_cast<uintptr_t>(&MallocTracer::_last_config_update_ts); }
    static bool shouldSample(ProfiledThread* prof_thread, size_t size, u64 epoch, u64& sampled_interval) {
      return MallocTracer::shouldSample(prof_thread, size, epoch, sampled_interval);
    }
    static double computeWeight(size_t size, u64 sampled_interval) {
      return MallocTracer::computeWeight(size, sampled_interval);
    }
    static void recordMalloc(void* address, size_t size, int tid, u32 session, u64 epoch, u64 sampled_interval) {
      MallocTracer::recordMalloc(address, size, tid, session, epoch, sampled_interval);
    }
    static u64 poissonCountdown(u64& rng, u64 interval) { return MallocTracer::poissonCountdown(rng, interval); }
};
#endif

#endif // _MALLOCTRACER_H
