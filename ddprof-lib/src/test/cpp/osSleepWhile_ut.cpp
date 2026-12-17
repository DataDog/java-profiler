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
std::atomic<u64> g_signal_ns{0};

void countingHandler(int) {
  g_signal_ns.store(OS::nanotime());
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
  // `*in_sleep` is true when the handler ran after the call to sleepWhile() began. It excludes
  // a signal taken before the call, not one taken between the call and the sleep itself.
  bool run(std::atomic<bool>& keep_sleeping, bool clear_flag, u64* elapsed, int* signals,
           bool* sent, bool* in_sleep) {
    g_signals.store(0);
    g_sleep_started.store(false);
    Interrupter in = {pthread_self(), clear_flag ? &keep_sleeping : nullptr};
    pthread_t helper;
    if (pthread_create(&helper, nullptr, interruptOnce, &in) != 0) {
      return false;
    }
    u64 start = OS::nanotime();
    g_sleep_started.store(true);
    u64 call_ns = OS::nanotime();
    OS::sleepWhile(SLEEP_NS, keep_sleeping);
    *elapsed = OS::nanotime() - start;
    pthread_join(helper, nullptr);
    *signals = g_signals.load();
    *sent = in.signal_sent;
    *in_sleep = g_signal_ns.load() >= call_ns;
    return true;
  }

  // ThreadFailed: the helper thread did not start. MissedSleep: five attempts all took the signal
  // before the sleep began.
  enum class Outcome { InSleep, ThreadFailed, MissedSleep };

  // Repeats run() until the signal lands inside the sleep: a descheduled sleeper can take it
  // before the sleep starts, which would pass the assertions without an interrupted sleep.
  Outcome runInSleep(bool clear_flag, u64* elapsed, int* signals, bool* sent) {
    for (int attempt = 0; attempt < 5; attempt++) {
      std::atomic<bool> keep_sleeping{true};
      bool in_sleep = false;
      if (!run(keep_sleeping, clear_flag, elapsed, signals, sent, &in_sleep)) {
        return Outcome::ThreadFailed;
      }
      if (in_sleep) {
        return Outcome::InSleep;
      }
    }
    return Outcome::MissedSleep;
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
  u64 elapsed = 0;
  int signals = 0;
  bool sent = false;
  auto outcome = sleeper.runInSleep(false, &elapsed, &signals, &sent);
  ASSERT_NE(SleepWhileInterrupted::Outcome::ThreadFailed, outcome) << "the helper thread could not start";
  ASSERT_EQ(SleepWhileInterrupted::Outcome::InSleep, outcome) << "the signal never landed inside the sleep";
  ASSERT_TRUE(sent);
  ASSERT_EQ(1, signals) << "the signal never reached the sleeping thread";
  EXPECT_GE(elapsed, SLEEP_NS);
}

// A cleared flag plus a wake-up signal ends the sleep at once, as BaseWallClock::stop() needs.
TEST(OsSleepWhileTest, ClearedFlagEndsTheSleepAtTheSignal) {
  SleepWhileInterrupted sleeper;
  ASSERT_TRUE(sleeper.installed());
  u64 elapsed = 0;
  int signals = 0;
  bool sent = false;
  auto outcome = sleeper.runInSleep(true, &elapsed, &signals, &sent);
  ASSERT_NE(SleepWhileInterrupted::Outcome::ThreadFailed, outcome) << "the helper thread could not start";
  ASSERT_EQ(SleepWhileInterrupted::Outcome::InSleep, outcome) << "the signal never landed inside the sleep";
  ASSERT_EQ(1, signals) << "the signal never reached the sleeping thread";
  EXPECT_LT(elapsed, SLEEP_NS / 2);
}
