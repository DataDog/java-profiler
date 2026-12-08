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

// Long enough that a helper thread scheduled late on a loaded host still interrupts the sleep.
constexpr u64 SLEEP_NS = 2000ull * 1000 * 1000;
constexpr u64 INTERRUPT_AFTER_NS = 20ull * 1000 * 1000;

std::atomic<int> g_signals{0};
std::atomic<bool> g_sleep_started{false};

void countingHandler(int) {
  g_signals.fetch_add(1);
}

struct Interrupter {
  pthread_t target;
  std::atomic<bool>* keep_sleeping;  // cleared before the signal when non-null
  bool signal_sent = false;
};

void* interruptOnce(void* arg) {
  Interrupter* in = static_cast<Interrupter*>(arg);
  while (!g_sleep_started.load()) {
  }
  timespec ts = {0, static_cast<long>(INTERRUPT_AFTER_NS)};
  nanosleep(&ts, nullptr);
  if (in->keep_sleeping != nullptr) {
    in->keep_sleeping->store(false);
  }
  pthread_kill(in->target, SIGUSR2);
  in->signal_sent = true;
  return nullptr;
}

// Sleeps on the calling thread while a helper thread sends it one handled SIGUSR2.
class SleepWhileInterrupted {
 public:
  SleepWhileInterrupted() {
    struct sigaction sa = {};
    sa.sa_handler = countingHandler;  // no SA_RESTART: the signal interrupts nanosleep
    sigemptyset(&sa.sa_mask);
    _installed = sigaction(SIGUSR2, &sa, &_old) == 0;
  }
  ~SleepWhileInterrupted() {
    if (_installed) sigaction(SIGUSR2, &_old, nullptr);
  }
  bool installed() const { return _installed; }

  // Returns false if the helper thread could not start.
  bool run(std::atomic<bool>& keep_sleeping, bool clear_flag, u64* elapsed, int* signals,
           bool* sent) {
    g_signals.store(0);
    g_sleep_started.store(false);
    Interrupter in = {pthread_self(), clear_flag ? &keep_sleeping : nullptr};
    pthread_t helper;
    if (pthread_create(&helper, nullptr, interruptOnce, &in) != 0) {
      return false;
    }
    u64 start = OS::nanotime();
    g_sleep_started.store(true);
    OS::sleepWhile(SLEEP_NS, keep_sleeping);
    *elapsed = OS::nanotime() - start;
    pthread_join(helper, nullptr);
    *signals = g_signals.load();
    *sent = in.signal_sent;
    return true;
  }

  SleepWhileInterrupted(const SleepWhileInterrupted&) = delete;
  SleepWhileInterrupted& operator=(const SleepWhileInterrupted&) = delete;

 private:
  struct sigaction _old = {};
  bool _installed = false;
};

}  // namespace

// A handled signal must not end the sleep early: the wall-clock timer loop relies on it.
TEST(OsSleepWhileTest, InterruptedSleepLastsTheFullDuration) {
  SleepWhileInterrupted sleeper;
  ASSERT_TRUE(sleeper.installed());
  std::atomic<bool> keep_sleeping{true};
  u64 elapsed = 0;
  int signals = 0;
  bool sent = false;
  ASSERT_TRUE(sleeper.run(keep_sleeping, false, &elapsed, &signals, &sent));
  ASSERT_TRUE(sent);
  ASSERT_EQ(1, signals) << "the signal never reached the sleeping thread";
  EXPECT_GE(elapsed, SLEEP_NS);
}

// A cleared flag plus a wake-up signal ends the sleep at once, as BaseWallClock::stop() needs.
TEST(OsSleepWhileTest, ClearedFlagEndsTheSleepAtTheSignal) {
  SleepWhileInterrupted sleeper;
  ASSERT_TRUE(sleeper.installed());
  std::atomic<bool> keep_sleeping{true};
  u64 elapsed = 0;
  int signals = 0;
  bool sent = false;
  ASSERT_TRUE(sleeper.run(keep_sleeping, true, &elapsed, &signals, &sent));
  ASSERT_EQ(1, signals) << "the signal never reached the sleeping thread";
  EXPECT_LT(elapsed, SLEEP_NS / 2);
}
