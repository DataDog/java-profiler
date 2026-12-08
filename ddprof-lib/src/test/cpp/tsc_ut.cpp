/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#if defined(__x86_64__) && defined(__linux__)

#include <atomic>
#include <sched.h>
#include <thread>
#include <pthread.h>
#include "tsc.h"

namespace {

void pinToCpu(int cpu) {
  cpu_set_t set;
  CPU_ZERO(&set);
  CPU_SET(cpu, &set);
  pthread_setaffinity_np(pthread_self(), sizeof(set), &set);
}

} // namespace

// A tick read right after observing another thread's published tick must not be lower. Without
// the fences around rdtsc, the read can run ahead of the load that observed the handoff.
TEST(TscTest, TickNeverRunsBehindAPublishedTick) {
  cpu_set_t allowed;
  CPU_ZERO(&allowed);
  ASSERT_EQ(0, sched_getaffinity(0, sizeof(allowed), &allowed));
  int cpus[2];
  int found = 0;
  for (int c = 0; c < CPU_SETSIZE && found < 2; c++) {
    if (CPU_ISSET(c, &allowed)) {
      cpus[found++] = c;
    }
  }
  if (found < 2) {
    GTEST_SKIP() << "needs two CPUs";
  }
  TSC::enable(CLK_TSC);
  if (!TSC::enabled()) {
    GTEST_SKIP() << "no invariant TSC";
  }

  std::atomic<u64> published{0};
  std::atomic<bool> stop{false};
  std::thread writer([&] {
    pinToCpu(cpus[0]);
    while (!stop.load(std::memory_order_relaxed)) {
      published.store(TSC::ticks(), std::memory_order_release);
    }
  });
  pinToCpu(cpus[1]);
  u64 reads = 0;
  u64 behind = 0;
  constexpr u64 READS = 3000000;
  while (reads < READS) {
    u64 p = published.load(std::memory_order_acquire);
    u64 m = TSC::ticks();
    if (p != 0 && m < p) {
      behind++;
    }
    reads++;
  }
  stop.store(true);
  writer.join();

  EXPECT_EQ(0u, behind) << behind << " of " << reads << " reads were behind a published tick";
}

#else

#include "tsc.h"

// Without any test here the aarch64 gtest binary failed to link (undefined gtest symbols
// from libgtest_main); this one keeps it linkable on targets where the x86 test is compiled out.
TEST(TscTest, TicksNeverDecreaseOnOneThread) {
  u64 prev = TSC::ticks();
  for (int i = 0; i < 100000; i++) {
    u64 cur = TSC::ticks();
    ASSERT_GE(cur, prev);
    prev = cur;
  }
}

#endif
