/*
 * Copyright 2026, Datadog, Inc.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// Catches the define however it arrives (Gradle -PenableFaultInjection, extra compiler args).
#if defined(__PRODUCTION_BUILD__) && defined(__FAULT_INJECTION__)
#error "__FAULT_INJECTION__ must not be compiled into a production build (__PRODUCTION_BUILD__)"
#endif

#include "faultInjection.h"

#if defined(__FAULT_INJECTION__) || defined(DEBUG) 

#include <stdint.h>
void crashNow() {
#if defined(__clang_analyzer__)
  // The null-pointer store below is the deliberate, never-returning crash,
  // but clang scan-build flags writing through a null pointer. Model the
  // stop with a trap instead - the analyzer treats __builtin_trap() as a
  // halt, so no false path past the crash is explored.
  __builtin_trap();
#else
  volatile uintptr_t* p = (volatile uintptr_t*)nullptr;
  *p = 0xBAD;
  __builtin_unreachable();  // the store above never returns.
#endif
}
#endif

#ifdef __FAULT_INJECTION__

#include "counters.h"          // Counters::increment (FAULTS_INJECTED)
#include "os.h"                // OS::page_size
#include "threadLocalData.inline.h"   // ProfiledThread::current / nextFiRandom
#include "xorshift.h"         // xorshift::next
#include <atomic>
#include <sys/mman.h>

namespace faultinj {

// Word-alignment mask for produced addresses.
static constexpr uintptr_t ALIGN_MASK = ~(uintptr_t)(sizeof(void*) - 1);

// Guard region: mmapped once at init() with PROT_NONE so any access faults.
// Written only by init() (off the signal path); read-only afterwards.
static std::atomic<uintptr_t> g_guard_base{0};
static std::atomic<uintptr_t> g_guard_span{0};
static std::atomic<bool>      g_guard_ok{false};

// Fallback PRNG for threads with no ProfiledThread context.  Relaxed atomics
// keep it lock-free and async-signal-safe; a lost update on a race is harmless.
static std::atomic<u64> g_fallback_rng{xorshift::KNUTH};

void init() {
  // Avoid repeated mmaps (tests call init() in each fixture SetUp()).
  if (g_guard_ok.load(std::memory_order_acquire)) {
    return;
  }

  // A handful of pages is plenty of distinct fault addresses; keep it small.
  size_t span = 16 * OS::page_size;
  void* p = mmap(nullptr, span, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p == MAP_FAILED) {
    return;
  }

  g_guard_base.store((uintptr_t)p, std::memory_order_relaxed);
  g_guard_span.store(span, std::memory_order_relaxed);
  g_guard_ok.store(true, std::memory_order_release);
}

u64 nextRandom() {
  ProfiledThread* t = ProfiledThread::current();  // never allocates
  if (t != nullptr) {
    return t->nextFiRandom();
  }
  // Fallback: relaxed atomic xorshift64.  Not perfectly serialised, but the
  // stream only needs to be roughly uniform for injection decisions.
  u64 x = xorshift::nonZero(g_fallback_rng.load(std::memory_order_relaxed));
  xorshift::next(x);
  g_fallback_rng.store(x, std::memory_order_relaxed);
  return x;
}

bool shouldFire(u64 threshold, const char* fn) {
  // XOR with a per-function hash is a bijection on 64 bits, so it perturbs the
  // stream per call site while keeping the fire probability exactly
  // threshold/2^64.
  u64 r = nextRandom() ^ ((u64)(uintptr_t)fn * xorshift::KNUTH);
  if (__builtin_expect(r < threshold, 0)) {
    // Every address/int/long injection routes through here, so this is the one
    // place that counts an actually-injected fault.
    Counters::increment(FAULTS_INJECTED);
#ifdef DEBUG
    // Flag injections fired at a site with no walkVM siglongjmp protection active:
    // recovery there depends entirely on safefetch, and a raw deref would crash.
    ProfiledThread* t = ProfiledThread::current();  // never allocates
    if (t == nullptr || !t->isProtected()) {
      Counters::increment(FAULTS_INJECTED_UNPROTECTED);
    }
#endif
    return true;
  }
  return false;
}

uintptr_t poisonAddress() {
  u64 r = nextRandom();
  if (g_guard_ok.load(std::memory_order_acquire)) {
    // Guaranteed-unmapped guard page — deterministic SIGSEGV.
    uintptr_t base = g_guard_base.load(std::memory_order_relaxed);
    uintptr_t span = g_guard_span.load(std::memory_order_relaxed);
    return (base + (uintptr_t)(r % span)) & ALIGN_MASK;
  }
  // Fallback: best-effort garbage address if init() failed.
  return ((uintptr_t)r | (uintptr_t)0x8000000000000000ULL) & ALIGN_MASK;
}
}  // namespace faultinj

#endif  // __FAULT_INJECTION__
