/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

// Shared operator-new counting machinery for the reference-chain allocation
// tests and the perf harness. The operator new/delete interpositions live in
// exactly ONE translation unit of each gtest binary (they replace the default
// operators binary-wide); this header holds the shared state so any TU of the
// binary can open a counting scope, read counts and byte totals.
#ifndef REFERENCE_CHAINS_ALLOC_COUNTING_H
#define REFERENCE_CHAINS_ALLOC_COUNTING_H

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <pthread.h>
#include <unwind.h>

#if defined(__linux__)
#include <malloc.h>
#define RC_USABLE_SIZE(p) malloc_usable_size(p)
#elif defined(__APPLE__)
#include <malloc/malloc.h>
#define RC_USABLE_SIZE(p) malloc_size(p)
#else
#define RC_USABLE_SIZE(p) 0
#endif

namespace rc_alloc_counting {

// Counts operator new calls made by the constructing thread while a
// CountingScope is open; the hook pauses mock bookkeeping so mock
// internals never pollute the count. Allocations of other threads never count.
inline std::atomic<bool> g_counting{false};
// Identity is published once (first CountingScope) and never rewritten: an
// interceptor on any thread reads it only after acquiring g_counting == true,
// which is stored after the single write - no repeated-write race exists.
inline pthread_t g_counting_thread;
inline std::atomic<bool> g_thread_published{false};
// Relaxed: only the counting thread increments and reads the counters (the
// identity check excludes every other thread), and all of that is same-thread.
inline std::atomic<long> g_allocs{0};
inline std::atomic<size_t> g_alloc_bytes_requested{0};
inline std::atomic<size_t> g_alloc_bytes_usable{0};
// Requested-size histogram (HIST_BUCKETS + 1 entries), bucketed by upper bound
// 16 << i: bucket 0 covers <= 16 bytes (8-byte and zero-byte requests
// included); bucket i in 1..HIST_BUCKETS-1 covers (2^(i+3), 2^(i+4)] bytes,
// i.e. (16,32], (32,64], ..., (4096,8192] for i = 9; bucket HIST_BUCKETS
// covers everything above 8192.
constexpr int HIST_BUCKETS = 10;
inline std::atomic<long> g_size_hist[HIST_BUCKETS + 1];
// Each thread pauses only its own mock bookkeeping; other threads' mocks
// must not suppress allocations counted on the counting thread.
inline thread_local int g_pause_depth = 0;

inline void accountingHook(bool pause) {
    g_pause_depth += pause ? 1 : -1;
}

inline bool shouldCount() {
    if (!g_counting.load(std::memory_order_acquire)) return false;
    if (!pthread_equal(pthread_self(), g_counting_thread)) return false;
    return g_pause_depth == 0;
}

inline void recordAlloc(std::size_t size) {
    g_allocs.fetch_add(1, std::memory_order_relaxed);
    g_alloc_bytes_requested.fetch_add(size, std::memory_order_relaxed);
    int bucket = 0;
    // Stops at the first upper bound 16 << bucket that holds the size: index 0
    // covers <= 16 bytes, index HIST_BUCKETS - 1 covers (4096, 8192], and
    // HIST_BUCKETS covers > 8192.
    while (bucket < HIST_BUCKETS && size > (std::size_t(16) << bucket)) bucket++;
    g_size_hist[bucket].fetch_add(1, std::memory_order_relaxed);
}

// Allocation-site attribution for the perf harness: records the call path of
// operator new into a fixed table. Slots are filled first-come; once every
// slot holds a distinct site, hits of further new sites go to
// g_site_overflow_hits, never to an existing slot, so each slot's hits only
// ever belong to its own captured frames. The table and the overflow counter
// are cleared by CountingScope like the counters.
//
// Site capture is diagnostic tracing, not part of what a scenario measures:
// it runs only when the RC_ALLOC_SITES env var is set. The option is cached by
// CountingScope when the interval opens - before any measured work - so the
// per-allocation path never calls getenv and an unset option costs one load.
constexpr int SITE_SLOTS = 16;
// Frames captured per site: frame 0 is the allocator wrapper's caller (usually
// the STL machinery); deeper frames name the real allocating code path.
constexpr int SITE_FRAMES = 8;
struct SiteEntry {
    void *addrs[SITE_FRAMES];
    long hits;
};
inline SiteEntry g_sites[SITE_SLOTS];
// Hits of sites that arrived after the table saturated; they carry no frames.
// Same single-thread discipline as g_sites.
inline long g_site_overflow_hits = 0;
// Written only by CountingScope on the counting thread before g_counting is
// release-stored; every reader first acquires g_counting in shouldCount().
inline bool g_capture_sites = false;

inline bool sitesEnabled() { return g_capture_sites; }

// Linear scan over <=16 slots per counted allocation - small-set rule.
// A slot matches only on the whole captured frame sequence: allocations
// through the same non-inlined STL allocator helper share the immediate
// return address (frame 0) while coming from different deeper call paths, and
// matching frame 0 alone would merge those paths into the first-captured
// stack. Callers pass SITE_FRAMES zero-padded frames (noteAllocSite does;
// CountingScope zeroes the stored slots), so the comparison covers every
// captured frame including the padding.
inline void noteSite(void *const *ret_addrs, int n) {
    for (int i = 0; i < SITE_SLOTS; i++) {
        if (g_sites[i].hits > 0) {
            bool match = true;
            for (int f = 0; f < SITE_FRAMES; f++) {
                if (g_sites[i].addrs[f] != ret_addrs[f]) {
                    match = false;
                    break;
                }
            }
            if (match) {
                g_sites[i].hits++;
                return;
            }
        } else {
            // Empty slot: claim it for this site's frames.
            for (int f = 0; f < n; f++) g_sites[i].addrs[f] = ret_addrs[f];
            g_sites[i].hits = 1;
            return;
        }
    }
    // Table saturated with other sites: account the hit separately instead of
    // charging it to a slot whose frames belong to a different site.
    g_site_overflow_hits++;
}

// Frames walked while looking for operator new's caller: the anchor sits two
// or three frames above the unwinder's entry, so this only bounds the walk
// when the anchor cannot be matched (e.g. a frame without unwind info).
constexpr int SITE_MAX_UNANCHORED_FRAMES = 16;

struct SiteUnwindState {
    void *anchor;
    void **out;
    int captured;
    int skipped;
};

inline _Unwind_Reason_Code siteUnwindStep(struct _Unwind_Context *ctx, void *arg) {
    SiteUnwindState *st = static_cast<SiteUnwindState *>(arg);
    void *ip = reinterpret_cast<void *>(_Unwind_GetIP(ctx));
    if (st->captured == 0 && ip != st->anchor) {
        // Still inside the capture machinery / operator new itself.
        return ++st->skipped < SITE_MAX_UNANCHORED_FRAMES ? _URC_NO_REASON
                                                          : _URC_END_OF_STACK;
    }
    st->out[st->captured++] = ip;
    return st->captured < SITE_FRAMES ? _URC_NO_REASON : _URC_END_OF_STACK;
}

// Records the allocation site of one counted operator new call. `caller` is
// the operator's own __builtin_return_address(0) - the only frame address
// that is valid without walking frame links. Deeper frames come from the
// table-driven unwinder (_Unwind_Backtrace), which never dereferences frame
// pointers, so frame-pointer-less callers (e.g. a system Google Test build)
// end the walk instead of faulting it. The walk is bounded by SITE_FRAMES
// captured frames and SITE_MAX_UNANCHORED_FRAMES skipped ones; if the anchor
// is never reached the site degrades to the immediate caller alone.
inline void noteAllocSite(void *caller) {
    if (!g_capture_sites) return;
    void *frames[SITE_FRAMES] = {};
    SiteUnwindState st{caller, frames, 0, 0};
    _Unwind_Backtrace(&siteUnwindStep, &st);
    if (st.captured == 0) {
        frames[0] = caller;
    }
    noteSite(frames, SITE_FRAMES);
}

inline void *plainAlloc(std::size_t size, bool nothrow) {
    if (shouldCount()) recordAlloc(size);
    void *ptr = malloc(size ? size : 1);
    if (ptr == nullptr && !nothrow) throw std::bad_alloc();
    if (shouldCount()) g_alloc_bytes_usable.fetch_add(RC_USABLE_SIZE(ptr), std::memory_order_relaxed);
    return ptr;
}

inline void *alignedAlloc(std::size_t size, std::size_t alignment, bool nothrow) {
    if (shouldCount()) recordAlloc(size);
    void *ptr = nullptr;
    if (posix_memalign(&ptr, alignment, size ? size : 1) != 0) ptr = nullptr;
    if (ptr == nullptr && !nothrow) throw std::bad_alloc();
    if (shouldCount()) g_alloc_bytes_usable.fetch_add(RC_USABLE_SIZE(ptr), std::memory_order_relaxed);
    return ptr;
}


// Immutable view of one counting interval: call open()/close() around the
// measured region (they must run on the same thread as the allocations).
struct Snapshot {
    long allocs;
    size_t bytes_requested;
    size_t bytes_usable;
    long hist[HIST_BUCKETS + 1];

    static Snapshot zero() {
        Snapshot s{0, 0, 0, {}};
        for (int i = 0; i <= HIST_BUCKETS; i++) s.hist[i] = 0;
        return s;
    }

    Snapshot delta(const Snapshot &before) const {
        Snapshot d;
        d.allocs = allocs - before.allocs;
        d.bytes_requested = bytes_requested - before.bytes_requested;
        d.bytes_usable = bytes_usable - before.bytes_usable;
        for (int i = 0; i <= HIST_BUCKETS; i++) d.hist[i] = hist[i] - before.hist[i];
        return d;
    }
};

inline Snapshot takeSnapshot() {
    Snapshot s;
    s.allocs = g_allocs.load(std::memory_order_relaxed);
    s.bytes_requested = g_alloc_bytes_requested.load(std::memory_order_relaxed);
    s.bytes_usable = g_alloc_bytes_usable.load(std::memory_order_relaxed);
    for (int i = 0; i <= HIST_BUCKETS; i++) {
        s.hist[i] = g_size_hist[i].load(std::memory_order_relaxed);
    }
    return s;
}

// RAII owner of one counting interval: construction zeroes the counters and
// publishes counting, destruction closes it. All callers are serial scopes on
// the measuring thread - it is not a general concurrent/multi-owner utility.
struct CountingScope {
    CountingScope() {
        if (!g_thread_published.exchange(true, std::memory_order_acq_rel)) {
            g_counting_thread = pthread_self();
        }
        g_allocs.store(0, std::memory_order_relaxed);
        g_alloc_bytes_requested.store(0, std::memory_order_relaxed);
        g_alloc_bytes_usable.store(0, std::memory_order_relaxed);
        for (int i = 0; i <= HIST_BUCKETS; i++) {
            g_size_hist[i].store(0, std::memory_order_relaxed);
        }
        for (int i = 0; i < SITE_SLOTS; i++) {
            for (int f = 0; f < SITE_FRAMES; f++) g_sites[i].addrs[f] = nullptr;
            g_sites[i].hits = 0;
        }
        g_site_overflow_hits = 0;
        // Cache the diagnostic option here, outside the measured interval.
        g_capture_sites = std::getenv("RC_ALLOC_SITES") != nullptr;
        g_counting.store(true, std::memory_order_release);
    }
    ~CountingScope() { g_counting.store(false, std::memory_order_release); }
    CountingScope(const CountingScope &) = delete;
    CountingScope &operator=(const CountingScope &) = delete;
    CountingScope(const CountingScope &&) = delete;
    CountingScope &operator=(const CountingScope &&) = delete;
    Snapshot snapshot() const { return takeSnapshot(); }
    long count() const { return g_allocs.load(std::memory_order_relaxed); }
};

} // namespace rc_alloc_counting

// The operator new/delete interpositions themselves. Non-inline (replacement
// operators cannot be inline): exactly ONE TU per gtest binary may include
// this header - two TUs of one binary both defining them fail the link.

// TSan's runtime (libclang_rt.tsan_cxx, linked --whole-archive) defines strong
// operator new/delete symbols; interposing here fails the TSan link. Without
// the interposition the counting is inert, so fixtures skip under TSan.
#ifndef TSAN_ENABLED
// Every variant notes its site (when RC_ALLOC_SITES enabled capture) only after
// the owner-thread gate: foreign-thread allocations are never attributed.
void *operator new(std::size_t size) {
    if (rc_alloc_counting::shouldCount())
        rc_alloc_counting::noteAllocSite(__builtin_return_address(0));
    return rc_alloc_counting::plainAlloc(size, false);
}
void *operator new[](std::size_t size) {
    if (rc_alloc_counting::shouldCount())
        rc_alloc_counting::noteAllocSite(__builtin_return_address(0));
    return rc_alloc_counting::plainAlloc(size, false);
}
void *operator new(std::size_t size, const std::nothrow_t &) noexcept {
    if (rc_alloc_counting::shouldCount())
        rc_alloc_counting::noteAllocSite(__builtin_return_address(0));
    return rc_alloc_counting::plainAlloc(size, true);
}
void *operator new[](std::size_t size, const std::nothrow_t &) noexcept {
    if (rc_alloc_counting::shouldCount())
        rc_alloc_counting::noteAllocSite(__builtin_return_address(0));
    return rc_alloc_counting::plainAlloc(size, true);
}
void *operator new(std::size_t size, std::align_val_t alignment) {
    if (rc_alloc_counting::shouldCount())
        rc_alloc_counting::noteAllocSite(__builtin_return_address(0));
    return rc_alloc_counting::alignedAlloc(size, static_cast<std::size_t>(alignment), false);
}
void *operator new[](std::size_t size, std::align_val_t alignment) {
    if (rc_alloc_counting::shouldCount())
        rc_alloc_counting::noteAllocSite(__builtin_return_address(0));
    return rc_alloc_counting::alignedAlloc(size, static_cast<std::size_t>(alignment), false);
}
void *operator new(std::size_t size, std::align_val_t alignment,
                          const std::nothrow_t &) noexcept {
    if (rc_alloc_counting::shouldCount())
        rc_alloc_counting::noteAllocSite(__builtin_return_address(0));
    return rc_alloc_counting::alignedAlloc(size, static_cast<std::size_t>(alignment), true);
}
void *operator new[](std::size_t size, std::align_val_t alignment,
                            const std::nothrow_t &) noexcept {
    if (rc_alloc_counting::shouldCount())
        rc_alloc_counting::noteAllocSite(__builtin_return_address(0));
    return rc_alloc_counting::alignedAlloc(size, static_cast<std::size_t>(alignment), true);
}

// Every new variant above allocates through malloc/posix_memalign, so every
// delete variant frees with free(); freeing itself never counts.
void operator delete(void *ptr) noexcept { free(ptr); }
void operator delete[](void *ptr) noexcept { free(ptr); }
void operator delete(void *ptr, std::size_t) noexcept { free(ptr); }
void operator delete[](void *ptr, std::size_t) noexcept { free(ptr); }
void operator delete(void *ptr, std::align_val_t) noexcept { free(ptr); }
void operator delete[](void *ptr, std::align_val_t) noexcept { free(ptr); }
void operator delete(void *ptr, std::size_t, std::align_val_t) noexcept { free(ptr); }
void operator delete[](void *ptr, std::size_t, std::align_val_t) noexcept { free(ptr); }
void operator delete(void *ptr, const std::nothrow_t &) noexcept { free(ptr); }
void operator delete[](void *ptr, const std::nothrow_t &) noexcept { free(ptr); }
void operator delete(void *ptr, std::align_val_t, const std::nothrow_t &) noexcept { free(ptr); }
void operator delete[](void *ptr, std::align_val_t, const std::nothrow_t &) noexcept { free(ptr); }
#endif  // !TSAN_ENABLED


#endif // REFERENCE_CHAINS_ALLOC_COUNTING_H
