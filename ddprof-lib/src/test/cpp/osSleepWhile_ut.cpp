/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>

#include "os.h"

#include <atomic>
#include <pthread.h>
#include <signal.h>
#include <time.h>

namespace {

constexpr u64 SLEEP_NS = 200ull * 1000 * 1000;
constexpr u64 INTERRUPT_AFTER_NS = 20ull * 1000 * 1000;

void noopHandler(int) {}

struct Interrupter {
  pthread_t target;
  std::atomic<bool>* keep_sleeping;  // cleared before the signal when non-null
};

void* interruptOnce(void* arg) {
  Interrupter* in = static_cast<Interrupter*>(arg);
  timespec ts = {0, static_cast<long>(INTERRUPT_AFTER_NS)};
  nanosleep(&ts, nullptr);
  if (in->keep_sleeping != nullptr) {
    in->keep_sleeping->store(false);
  }
  pthread_kill(in->target, SIGUSR2);
  return nullptr;
}

// Sleeps on the calling thread while a helper thread sends one handled SIGUSR2 to it.
u64 sleepWhileInterrupted(std::atomic<bool>& keep_sleeping, bool clear_flag) {
  struct sigaction sa = {}, old_sa;
  sa.sa_handler = noopHandler;  // no SA_RESTART: the signal interrupts nanosleep
  sigemptyset(&sa.sa_mask);
  EXPECT_EQ(0, sigaction(SIGUSR2, &sa, &old_sa));
  Interrupter in = {pthread_self(), clear_flag ? &keep_sleeping : nullptr};
  pthread_t helper;
  EXPECT_EQ(0, pthread_create(&helper, nullptr, interruptOnce, &in));
  u64 start = OS::nanotime();
  OS::sleepWhile(SLEEP_NS, keep_sleeping);
  u64 elapsed = OS::nanotime() - start;
  pthread_join(helper, nullptr);
  sigaction(SIGUSR2, &old_sa, nullptr);
  return elapsed;
}

}  // namespace

// A handled signal must not end the sleep early: the wall-clock timer loop relies on it.
TEST(OsSleepWhileTest, InterruptedSleepLastsTheFullDuration) {
  std::atomic<bool> keep_sleeping{true};
  EXPECT_GE(sleepWhileInterrupted(keep_sleeping, false), SLEEP_NS);
}

// A cleared flag plus a wake-up signal ends the sleep at once, as BaseWallClock::stop() needs.
TEST(OsSleepWhileTest, ClearedFlagEndsTheSleepAtTheSignal) {
  std::atomic<bool> keep_sleeping{true};
  EXPECT_LT(sleepWhileInterrupted(keep_sleeping, true), SLEEP_NS / 2);
}
