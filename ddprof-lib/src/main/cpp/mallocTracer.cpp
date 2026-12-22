/*
 * Copyright The async-profiler authors
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <algorithm>
#include <cmath>
#include <functional>
#include <dlfcn.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include "codeCache.h"
#include "counters.h"
#include "guards.h"
#include "libraries.h"
#include "mallocTracer.h"
#include "os.h"
#include "pidController.h"
#include "profiler.h"
#include "mallocAdmission.h"
#include "samplerPerf.h"
#include "symbols.h"
#include "threadLocalData.inline.h"
#include "tsc.h"
#include "vmEntry.h"
#include "xorshift.h"

static void* (*_orig_malloc)(size_t);
static void* (*_orig_calloc)(size_t, size_t);
static void* (*_orig_realloc)(void*, size_t);
static int (*_orig_posix_memalign)(void**, size_t, size_t);
static void* (*_orig_aligned_alloc)(size_t, size_t);

extern "C" void* malloc_hook(size_t size) {
    void* ret = _orig_malloc(size);
    MallocTracer::maybeRecord(ret, size);
    return ret;
}

extern "C" void* calloc_hook(size_t num, size_t size) {
    void* ret = _orig_calloc(num, size);
    // num * size may wrap on size_t, but the wrapped value is only forwarded
    // to maybeRecord, which discards it when ret == NULL (the libc returns
    // NULL on overflow per POSIX).
    if (num && size) {
        MallocTracer::maybeRecord(ret, num * size);
    }
    return ret;
}

extern "C" void* realloc_hook(void* addr, size_t size) {
    void* ret = _orig_realloc(addr, size);
    // Record every successful realloc, regardless of whether addr was NULL.
    // Without a free hook we cannot subtract the prior allocation, so a
    // realloc that grows an existing buffer is double-counted against the
    // original malloc when both were sampled. This is benign for the leak
    // detector: the prior sample (if any) ages out as the freed address is
    // never seen again, and missing the realloc entirely would leave a
    // phantom live allocation on the freed old address.
    MallocTracer::maybeRecord(ret, size);
    return ret;
}

extern "C" int posix_memalign_hook(void** memptr, size_t alignment, size_t size) {
    int ret = _orig_posix_memalign(memptr, alignment, size);
    if (ret == 0 && memptr) {
        // POSIX guarantees *memptr is set to the allocated block when ret == 0;
        // maybeRecord is the sole NULL/size gate for non-conforming libc.
        MallocTracer::maybeRecord(*memptr, size);
    }
    return ret;
}

extern "C" void* aligned_alloc_hook(size_t alignment, size_t size) {
    void* ret = _orig_aligned_alloc(alignment, size);
    MallocTracer::maybeRecord(ret, size);
    return ret;
}

alignas(DEFAULT_CACHE_LINE_SIZE) volatile u64 MallocTracer::_interval;
u64 MallocTracer::_configured_interval;
volatile u64 MallocTracer::_epoch;
volatile bool MallocTracer::_running = false;
alignas(DEFAULT_CACHE_LINE_SIZE) volatile u64 MallocTracer::_sample_count;
volatile u64 MallocTracer::_last_config_update_ts;
SpinLock MallocTracer::_pid_lock;
PidController MallocTracer::_pid(MallocTracer::TARGET_SAMPLES_PER_WINDOW,
    31, 511, 3, MallocTracer::CONFIG_UPDATE_CHECK_PERIOD_SECS, 15);

Mutex MallocHooker::_patch_lock;
int MallocHooker::_patched_libs = 0;
bool MallocHooker::_initialized = false;
MallocPatchEntry MallocHooker::_entries[MallocHooker::MAX_MALLOC_ENTRIES];
int MallocHooker::_entry_count = 0;
int MallocHooker::_kept_count = 0;

static pthread_t _current_thread;
static volatile bool _nested_malloc = false;
static volatile bool _nested_posix_memalign = false;

// Test if calloc() implementation calls malloc()
static void* nested_malloc_hook(size_t size) {
    if (pthread_self() == _current_thread) {
        _nested_malloc = true;
    }
    return _orig_malloc(size);
}

// Test if posix_memalign() implementation calls aligned_alloc()
static void* nested_aligned_alloc_hook(size_t alignment, size_t size) {
    if (pthread_self() == _current_thread) {
        _nested_posix_memalign = true;
    }
    return _orig_aligned_alloc(alignment, size);
}

// In some implementations, specifically on musl, calloc() calls malloc() internally,
// and posix_memalign() calls aligned_alloc(). Detect such cases to prevent double-accounting.
void MallocHooker::detectNestedMalloc() {
    if (_orig_malloc != NULL && _orig_calloc != NULL) {
        CodeCache* libc = Libraries::instance()->findLibraryByAddress((void*)_orig_calloc);
        if (libc != NULL) {
            UnloadProtection handle(libc);
            if (handle.isValid()) {
                libc->patchImport(im_malloc, (void*)nested_malloc_hook);

                _current_thread = pthread_self();
                free(_orig_calloc(1, 1));
                _current_thread = pthread_t(0);

                // Restore original malloc so libc doesn't carry the probe hook until patchLibraries() runs.
                libc->patchImport(im_malloc, (void*)_orig_malloc);
            }
        }
    }

    if (_orig_posix_memalign != NULL && _orig_aligned_alloc != NULL) {
        CodeCache* libc = Libraries::instance()->findLibraryByAddress((void*)_orig_posix_memalign);
        if (libc != NULL) {
            UnloadProtection handle(libc);
            if (handle.isValid()) {
                libc->patchImport(im_aligned_alloc, (void*)nested_aligned_alloc_hook);

                _current_thread = pthread_self();
                void* pm_probe = NULL;
                _orig_posix_memalign(&pm_probe, sizeof(void*), sizeof(void*));
                _current_thread = pthread_t(0);
                if (pm_probe != NULL) free(pm_probe);

                // Restore original aligned_alloc so libc doesn't carry the probe hook.
                libc->patchImport(im_aligned_alloc, (void*)_orig_aligned_alloc);
            }
        }
    }
}

// Call each intercepted function at least once to ensure its GOT entry is updated
static void resolveMallocSymbols() {
    static volatile intptr_t sink;

    void* p0 = malloc(1);
    void* p1 = realloc(p0, 2);
    if (p1 == NULL) {
        // realloc failed; p0 is still valid and must be freed explicitly.
        free(p0);
    }
    void* p2 = calloc(1, 1);
    void* p3 = aligned_alloc(sizeof(void*), sizeof(void*));
    void* p4 = NULL;
    if (posix_memalign(&p4, sizeof(void*), sizeof(void*)) == 0) free(p4);
    free(p3);
    free(p2);
    free(p1);

    sink = (intptr_t)p1 + (intptr_t)p2 + (intptr_t)p3 + (intptr_t)p4;
}
Error MallocHooker::initialize() {
    static const char* const RESOLUTION_ERROR =
        "Failed to resolve malloc symbols; native memory profiling unavailable";

    if (_initialized) {
        // Cached path: the admission state is re-evaluated on every request,
        // nothing is written either way (an outcome is never cached).
        if (_orig_malloc == NULL) return Error(RESOLUTION_ERROR);
        CodeCache* lib = Libraries::instance()->findLibraryByAddress((void*)MallocTracer::recordMalloc);
        if (lib == NULL) {
            // CodeCacheArray is append-only; a missing cached owner must fail admission closed.
            MallocAdmissionResult result;
            MallocAdmission::missingOwnLibrary(result);
            return Error(MallocAdmission::errorMessage(result.verdict.outcome));
        }
        MallocAdmissionInput in;
        MallocAdmission::readImports(lib, in.current);
        in.forwarding[0] = (const void*)_orig_malloc;
        in.forwarding[1] = (const void*)_orig_calloc;
        in.forwarding[2] = (const void*)_orig_realloc;
        in.forwarding[3] = (const void*)_orig_posix_memalign;
        in.forwarding[4] = (const void*)_orig_aligned_alloc;
        in.own_hooks[0] = (const void*)malloc_hook;
        in.own_hooks[1] = (const void*)calloc_hook;
        in.own_hooks[2] = (const void*)realloc_hook;
        in.own_hooks[3] = (const void*)posix_memalign_hook;
        in.own_hooks[4] = (const void*)aligned_alloc_hook;
        MallocAdmissionResult result;
        MallocAdmission::evaluate(in, result);
        if (result.verdict.outcome == NOT_RECOGNIZED) return Error::OK;
        return Error(MallocAdmission::errorMessage(result.verdict.outcome));
    }

    CodeCache* lib = Libraries::instance()->findLibraryByAddress((void*)MallocTracer::recordMalloc);
    if (lib == NULL) {
        _initialized = true;
        return Error(RESOLUTION_ERROR);
    }

    resolveMallocSymbols();

    // Capture the current slot values read-only: candidate[op] is exactly
    // what the removed SAVE_IMPORT stored, without making the GOT writable.
    const void* current[5][NUM_IMPORT_TYPES];
    MallocAdmission::readImports(lib, current);
    const void* candidate[5];
    for (int op = 0; op < 5; op++) candidate[op] = current[op][PRIMARY];

    if (candidate[0] == NULL) {
        // Required-resolution failure: same caching as before, but return
        // before any commit, probe or mark. With _orig_malloc NULL,
        // patchLibraries() returns at its first line and the cached path
        // returns the resolution error forever, so no later code reads the
        // other saved pointers or the marks. In particular
        // the nested probe no longer runs here: its temporary write can land
        // in the image that owns the posix_memalign target, which can be a
        // ddprof hook image.
        _initialized = true;
        return Error(RESOLUTION_ERROR);
    }

    // Admission runs before any _orig_* write: a rejected start leaves every
    // resolver field and the marks untouched.
    MallocAdmissionInput in;
    for (int op = 0; op < 5; op++) {
        for (int type = 0; type < NUM_IMPORT_TYPES; type++) in.current[op][type] = current[op][type];
        in.forwarding[op] = candidate[op];
    }
    in.own_hooks[0] = (const void*)malloc_hook;
    in.own_hooks[1] = (const void*)calloc_hook;
    in.own_hooks[2] = (const void*)realloc_hook;
    in.own_hooks[3] = (const void*)posix_memalign_hook;
    in.own_hooks[4] = (const void*)aligned_alloc_hook;
    MallocAdmissionResult result;
    MallocAdmission::evaluate(in, result);
    if (result.verdict.outcome != NOT_RECOGNIZED) {
        return Error(MallocAdmission::errorMessage(result.verdict.outcome));
    }

    _orig_malloc = reinterpret_cast<void* (*)(size_t)>(const_cast<void*>(candidate[0]));
    _orig_calloc = reinterpret_cast<void* (*)(size_t, size_t)>(const_cast<void*>(candidate[1]));
    _orig_realloc = reinterpret_cast<void* (*)(void*, size_t)>(const_cast<void*>(candidate[2]));
    _orig_posix_memalign = reinterpret_cast<int (*)(void**, size_t, size_t)>(const_cast<void*>(candidate[3]));
    _orig_aligned_alloc = reinterpret_cast<void* (*)(size_t, size_t)>(const_cast<void*>(candidate[4]));

    detectNestedMalloc();

    lib->mark(
        [](const char* s) -> bool {
            return strcmp(s, "malloc_hook") == 0
                || strcmp(s, "calloc_hook") == 0
                || strcmp(s, "realloc_hook") == 0
                || strcmp(s, "posix_memalign_hook") == 0
                || strcmp(s, "aligned_alloc_hook") == 0;
        },
        MARK_JAVA_PROFILER);

    _initialized = true;
    return Error::OK;
}

// Patches one library's malloc-family imports. The caller holds the lock that
// guards the bookkeeping and keeps the library mapped (see patchLibraries()).
void MallocHooker::patchLibrary(CodeCache* cc) {
    TEST_LOG("MallocHooker::patchLibraries: patching %s has_malloc=%d",
             cc->name(), cc->findImport(im_malloc) != nullptr);
    // On musl, calloc/posix_memalign delegate to malloc/aligned_alloc internally;
    // hooking them too would double-count. Leave the GOT entry untouched instead.
    const struct {
        ImportId id;
        void* hook;
        void* orig;
        bool enabled;
    } imports[] = {
        {im_malloc, reinterpret_cast<void*>(malloc_hook), reinterpret_cast<void*>(_orig_malloc), true},
        {im_realloc, reinterpret_cast<void*>(realloc_hook), reinterpret_cast<void*>(_orig_realloc), true},
        {im_aligned_alloc, reinterpret_cast<void*>(aligned_alloc_hook), reinterpret_cast<void*>(_orig_aligned_alloc), true},
        {im_calloc, reinterpret_cast<void*>(calloc_hook), reinterpret_cast<void*>(_orig_calloc), !_nested_malloc},
        {im_posix_memalign, reinterpret_cast<void*>(posix_memalign_hook), reinterpret_cast<void*>(_orig_posix_memalign), !_nested_posix_memalign},
    };
    static_assert(sizeof(imports) / sizeof(imports[0]) == NUM_HOOKED_IMPORTS,
                  "size the entry table (NUM_HOOKED_IMPORTS) for every hooked import");
    // patchImport() records each slot for unpatchLibraries() restoration
    for (const auto& imp : imports) {
        if (imp.orig != nullptr && imp.enabled) {
            patchImport(cc, imp.id, imp.hook, imp.orig);
        }
    }
}

#ifdef UNIT_TEST
void* MallocHookerTestAccessor::origMalloc() { return (void*)_orig_malloc; }
void* MallocHookerTestAccessor::origCalloc() { return (void*)_orig_calloc; }
void* MallocHookerTestAccessor::origRealloc() { return (void*)_orig_realloc; }
void* MallocHookerTestAccessor::origPosixMemalign() { return (void*)_orig_posix_memalign; }
void* MallocHookerTestAccessor::origAlignedAlloc() { return (void*)_orig_aligned_alloc; }
bool MallocHookerTestAccessor::initialized() { return MallocHooker::_initialized; }
int MallocHookerTestAccessor::patchedLibs() { return MallocHooker::_patched_libs; }
void MallocHookerTestAccessor::seedOrigMalloc(void* fn) { _orig_malloc = reinterpret_cast<void* (*)(size_t)>(fn); }
void MallocHookerTestAccessor::seedOrigCalloc(void* fn) { _orig_calloc = reinterpret_cast<void* (*)(size_t, size_t)>(fn); }
void MallocHookerTestAccessor::seedOrigRealloc(void* fn) { _orig_realloc = reinterpret_cast<void* (*)(void*, size_t)>(fn); }
void MallocHookerTestAccessor::seedOrigPosixMemalign(void* fn) {
    _orig_posix_memalign = reinterpret_cast<int (*)(void**, size_t, size_t)>(fn);
}
void MallocHookerTestAccessor::seedOrigAlignedAlloc(void* fn) {
    _orig_aligned_alloc = reinterpret_cast<void* (*)(size_t, size_t)>(fn);
}
void MallocHookerTestAccessor::setInitialized(bool value) { MallocHooker::_initialized = value; }
#endif

void MallocHooker::installHooks() {
    patchLibraries();
}

// Patch every relocation slot the library has for the import (PRIMARY and
// SECONDARY), like CodeCache::patchImport(), recording each for restoration.
void MallocHooker::patchImport(CodeCache* cc, ImportId id, void* hook_fn, void* orig_fn) {
    for (int ty = 0; ty < NUM_IMPORT_TYPES; ty++) {
        patchSlot(cc, cc->findImport(id, static_cast<ImportType>(ty)), hook_fn, orig_fn);
    }
}

// Record a patched GOT slot for later restoration by unpatchLibraries().
void MallocHooker::patchSlot(CodeCache* cc, void** location, void* hook_fn, void* orig_fn) {
    if (cc == nullptr || location == nullptr || orig_fn == nullptr) return;

    void* current = __atomic_load_n(location, __ATOMIC_ACQUIRE);
    // Still our hook: an earlier restore could not reach it. Its kept entry
    // (keepUnrestoredEntries()) has the true original, which may be a PLT stub
    // or another interposer's wrapper rather than the resolved malloc.
    const bool rehook = current == hook_fn;
    // At most one entry per slot: a second would restore a stale original on
    // stop(), as the sort that groups entries by library does not keep their order.
    // A slot still holding our hook may be in an entry of this recording too (a
    // second cache of the same image); otherwise only a kept entry can match.
    const int scan = rehook ? _entry_count : _kept_count;
    int existing = -1;
    for (int i = 0; i < scan; i++) {
        if (_entries[i]._location == location && _entries[i]._hook == hook_fn) {
            existing = i;
            break;
        }
    }
    if (rehook) {
        if (existing >= 0) {
            _entries[existing]._lib = cc;  // current image: restorable by this recording's stop()
            return;
        }
        // Not tracked (the orphan table overflowed): the original is unknown;
        // the resolved one is the best remaining answer.
        current = orig_fn;
    }

    // A slot that cannot be recorded is left alone rather than hooked for good:
    // every hook must be restorable on stop().
    if (existing < 0 && _entry_count >= MAX_MALLOC_ENTRIES) {
        if (rehook) {
            // No stop() would restore this stale hook; unhook it now.
            void* expected = hook_fn;
            __atomic_compare_exchange_n(location, &expected, orig_fn, false,
                                        __ATOMIC_RELEASE, __ATOMIC_RELAXED);
        }
        static bool warned = false;
        if (!warned) {
            warned = true;
            Log::warn("Malloc hook table full; some allocations will not be profiled");
        }
        return;
    }
    // Reuses the kept entry of this slot, replacing its stale original.
    MallocPatchEntry& entry = _entries[existing >= 0 ? existing : _entry_count++];
    entry._lib = cc;
    entry._location = location;
    entry._hook = hook_fn;
    entry._orig = current;
    entry._orig_resolved = current == orig_fn;

    // Write the hook function pointer directly to the GOT slot. The caller has
    // made the library's imports writable.
    __atomic_store_n(location, hook_fn, __ATOMIC_RELEASE);
}

bool MallocHooker::symbolsResolved() {
    return _orig_malloc != NULL;
}

void MallocHooker::restoreSlot(const MallocPatchEntry& entry) {
    // Only undo our own write: leave the slot alone if something else has
    // re-patched it since.
    void* expected = entry._hook;
    __atomic_compare_exchange_n(entry._location, &expected, entry._orig, false,
                                __ATOMIC_RELEASE, __ATOMIC_RELAXED);
}

void MallocHooker::keepUnrestoredEntries() {
    // In place, without allocating: this runs under the walk's lock.
    MallocPatchEntry* end = std::remove_if(_entries, _entries + _entry_count,
        [](const MallocPatchEntry& e) { return e._lib == nullptr; });
    // Front: entries whose original only the entry knows (a PLT stub or another
    // interposer's wrapper); patchSlot() rebuilds the rest without them.
    MallocPatchEntry* rebuildable = std::partition(_entries, end,
        [](const MallocPatchEntry& e) { return !e._orig_resolved; });
    int count = static_cast<int>(end - _entries);
    if (count > MAX_ORPHAN_ENTRIES) {
        int lost = static_cast<int>(rebuildable - _entries) - MAX_ORPHAN_ENTRIES;
        if (lost > 0) {
            Log::warn("Malloc hook table: %d unrestored slot(s) lost their original; "
                      "a later stop() restores the resolved allocator there", lost);
        }
        count = MAX_ORPHAN_ENTRIES;
    }
    _entry_count = count;
    _kept_count = count;
}

// Groups each library's entries into a single run, so that a library is
// visited (or pinned) once.
void MallocHooker::sortEntriesByLibrary() {
    std::sort(_entries, _entries + _entry_count,
              [](const MallocPatchEntry& a, const MallocPatchEntry& b) {
                  return std::less<CodeCache*>()(a._lib, b._lib);
              });
}

// patchLibraries() and unpatchLibraries() are per platform:
// mallocTracer_linux.cpp and mallocTracer_macos.cpp.

// Exponentially distributed countdown, mean interval, floor(raw) + 1: "size < countdown"
// is the exact complement of P(X < size) = 1 - exp(-size / interval), even for 1-byte
// allocations. Doubles above the u64 range saturate before the narrowing cast.
u64 MallocTracer::poissonCountdown(u64& rng, u64 interval) {
    double u = xorshift::toUnitDouble(xorshift::next(rng));
    double raw = (double)interval * -log(u);
    if (raw >= (double)UINT64_MAX) return UINT64_MAX;
    return (u64)raw + 1;
}

// Per-thread Poisson sampling (HotSpot ThreadHeapSampler model): each thread runs an
// independent exponential process over its allocated bytes, so the unsampled path
// writes nothing shared; the caller's CriticalSection makes the plain fields race-free.
bool MallocTracer::shouldSample(ProfiledThread* prof_thread, size_t size, u64 epoch, u64& sampled_interval) {
    u64 interval = __atomic_load_n(&_interval, __ATOMIC_ACQUIRE);
    if (interval <= 1) {
        sampled_interval = interval;
        return true;
    }
    // Redraw before consuming bytes so the decision and weight use the same interval.
    if (prof_thread->_malloc_sampler.epoch != epoch ||
        prof_thread->_malloc_sampler.generating_interval != interval) {
        if (prof_thread->_malloc_sampler.epoch != epoch) {
            prof_thread->_malloc_sampler.rng = xorshift::seed(
                (u64)(uintptr_t)prof_thread ^ ((u64)(u32)prof_thread->tid() << 32) ^ TSC::ticks(), epoch);
            prof_thread->_malloc_sampler.epoch = epoch;
        }
        prof_thread->_malloc_sampler.bytes_until_sample = poissonCountdown(prof_thread->_malloc_sampler.rng, interval);
        prof_thread->_malloc_sampler.generating_interval = interval;
    }
    u64 countdown = prof_thread->_malloc_sampler.bytes_until_sample;
    sampled_interval = interval;
    if (size < countdown) {
        prof_thread->_malloc_sampler.bytes_until_sample = countdown - size;
        return false;
    }
    prof_thread->_malloc_sampler.bytes_until_sample = poissonCountdown(prof_thread->_malloc_sampler.rng, interval);
    return true;
}

// Horvitz-Thompson weight 1 / P(sampled). double keeps the small-size tail exact
// where float underflows 1 - exp(-size / interval) to 0 and silently reports
// weight 1.0 for sparse intervals.
double MallocTracer::computeWeight(size_t size, u64 sampled_interval) {
    if (size == 0 || sampled_interval <= 1) return 1.0;
    return 1.0 / (1.0 - exp(-(double)size / (double)sampled_interval));
}

// acquireCurrent() runs before shouldSample() is checked, so every allocation
// that passes the running()/ret/size gate claims a thread-local slot from the
// fixed-size priming pool on first touch, even if shouldSample() then rejects it.
// CriticalSection prevents reentrancy: profiler-internal allocations triggered
// inside recordMalloc (e.g. sample buffer allocation) re-enter these hooks via
// the patched GOT; without the guard they would be double-counted.
// Acquiring the CS here also blocks concurrent same-thread timer samples
// (SIGPROF/SIGVTALRM) for the duration of recordMalloc; this is acceptable
// because the window is short.
void MallocTracer::maybeRecord(void* ret, size_t size) {
    // Read before running(): a hook descheduled across a stop()/start() must not record
    // into the next recording. recordSample() drops the sample under its stripe lock if the
    // recording memory was released since.
    const u32 session = Profiler::instance()->recordingSession();
    if (running() && ret && size) {
        const u64 epoch = __atomic_load_n(&_epoch, __ATOMIC_ACQUIRE);
        // Even we are not in a signal handler, we cannot malloc or
        // we may get into indefinite loop
        ProfiledThread* prof_thread = ProfiledThread::acquireCurrent();
        if (prof_thread == nullptr) {
            Counters::increment(SAMPLES_DROPPED_THREAD_LOCAL);
            return;
        }
        CriticalSection cs(prof_thread);
        u64 sampled_interval = 0;
        if (cs.entered() && shouldSample(prof_thread, size, epoch, sampled_interval)) {
            recordMalloc(ret, size, prof_thread->tid(), session, epoch, sampled_interval);
        }
    }
}

void MallocTracer::updateConfiguration(u64 events, double time_coefficient) {
    // computeBounded freezes the integrator while the interval sits on one of the
    // clamps below and the error pushes further into it, so quiet phases do not
    // accrue integral debt a later burst unwinds as minutes of oversampling.
    u64 interval = __atomic_load_n(&_interval, __ATOMIC_ACQUIRE);
    double signal = _pid.computeBounded(events, time_coefficient, (double)interval,
                                        (double)_configured_interval, (double)MAX_INTERVAL);
    int64_t new_interval = (int64_t)interval - (int64_t)signal;
    if (new_interval < (int64_t)_configured_interval)
        new_interval = (int64_t)_configured_interval;
    if (new_interval > (int64_t)MAX_INTERVAL)
        new_interval = (int64_t)MAX_INTERVAL;
    __atomic_store_n(&_interval, (u64)new_interval, __ATOMIC_RELEASE);
}

// Caller (maybeRecord) is responsible for the shouldSample() gate -- it must
// run before this is reached so that unsampled allocations never pay for the
// cost of recordMalloc itself. acquireCurrent()/CriticalSection are already
// paid by then, since maybeRecord acquires them before checking shouldSample().
void MallocTracer::recordMalloc(void* address, size_t size, int tid, u32 session, u64 epoch, u64 sampled_interval) {
    // maybeRecord() has already applied the shouldSample() gate and holds the
    // CriticalSection, so every call here is a real sampled allocation. Distinct
    // from event._start_time below: that is the event's own timestamp, this
    // measures what recording it costs.
    SAMPLER_PERF_PROBE(SP_NATIVEMEM);

    MallocEvent event;
    event._start_time = TSC::ticks();
    event._address = (uintptr_t)address;
    event._size = size;
    event._weight = (float)computeWeight(size, sampled_interval);

    Profiler::instance()->recordSample(NULL, size, tid, BCI_NATIVE_MALLOC, 0, &event, nullptr,
                                       &session);

    // A stop() or restart since the sample was taken: the callback belongs to
    // the finished session, and its rate-control bookkeeping must not leak
    // into the next one.
    if (!running() || __atomic_load_n(&_epoch, __ATOMIC_ACQUIRE) != epoch) return;

    // Pure counter: nothing depends on its ordering.
    __atomic_add_fetch(&_sample_count, 1, __ATOMIC_RELAXED);
    u64 now = OS::nanotime();
    u64 prev_ts = __atomic_load_n(&_last_config_update_ts, __ATOMIC_ACQUIRE);
    u64 check_period_ns = (u64)CONFIG_UPDATE_CHECK_PERIOD_SECS * 1000000000ULL;
    if (now > prev_ts && now - prev_ts > check_period_ns) {
        // tryLock, never lock: this runs in a malloc hook, and the holder may be
        // start() on another thread. Manual pair, not a guard: no SpinLock guard
        // expresses conditional acquisition; the single exit keeps unlock unconditional.
        if (_pid_lock.tryLock()) {
            // Re-check under the lock: a racing sampled thread may have won
            // the window, and a start() may have bumped the epoch meanwhile.
            prev_ts = __atomic_load_n(&_last_config_update_ts, __ATOMIC_ACQUIRE);
            if (__atomic_load_n(&_epoch, __ATOMIC_ACQUIRE) == epoch &&
                now > prev_ts && now - prev_ts > check_period_ns) {
                // Relaxed is safe: the count only feeds the release store of
                // _interval inside updateConfiguration().
                u64 events = __atomic_exchange_n(&_sample_count, (u64)0, __ATOMIC_RELAXED);
                __atomic_store_n(&_last_config_update_ts, now, __ATOMIC_RELEASE);
                updateConfiguration(events, (double)check_period_ns / (now - prev_ts));
            }
            _pid_lock.unlock();
        }
    }
}

Error MallocTracer::start(Arguments& args) {
    // initialize() first, so an admission rejection, an indeterminacy error or
    // a resolution failure leaves the sampler state of the previous session
    // untouched.
    Error error = MallocHooker::initialize();
    if (error) return error;

    // Safe to block: start() runs on a profiler control thread, not a malloc hook
    // or signal handler, and holds no allocation inside the lock. Serializes the
    // reset against a late sampled thread's updateConfiguration().
    {
        ExclusiveLockGuard pid_lock_guard(&_pid_lock);
        // Clamp the floor to the actuator's upper bound: an unreachable configured
        // floor would keep updateConfiguration() from ever reaching its own clamp.
        // The argument parser clamps too; this covers callers that bypass it.
        _configured_interval = std::min<u64>(args._nativemem > 0 ? args._nativemem : 0,
                                             MallocTracer::MAX_INTERVAL);
        __atomic_store_n(&_interval, _configured_interval, __ATOMIC_RELEASE);
        __atomic_store_n(&_sample_count, (u64)0, __ATOMIC_RELEASE);
        // Clear accumulated integral/derivative so a fresh session is not biased by
        // state from a prior one (relevant for tests that stop and restart the profiler).
        _pid.reset();
        __atomic_store_n(&_last_config_update_ts, OS::nanotime(), __ATOMIC_RELEASE);
        // Bumped under the lock so per-thread countdowns and bookkeeping re-validated
        // against it cannot straddle the reset. 0 stays the clean sentinel.
        __atomic_add_fetch(&_epoch, 1, __ATOMIC_RELEASE);
    }

    // Enable recording before patching so a concurrent dlopen() during patchLibraries()
    // sees running()==true and patches the new library via installHooks().
    // _orig_* pointers are already resolved in initialize(), so this is safe.
    __atomic_store_n(&_running, true, __ATOMIC_RELEASE);
    MallocHooker::patchLibraries();

    return Error::OK;
}

void MallocTracer::stop() {
    // Disable recording first so concurrent hook invocations see running()==false
    __atomic_store_n(&_running, false, __ATOMIC_RELEASE);
    // Restore original function pointers in patched GOT slots, skipping
    // libraries that have been unloaded.
    MallocHooker::unpatchLibraries();
}
