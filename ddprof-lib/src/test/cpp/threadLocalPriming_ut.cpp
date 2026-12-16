/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include <gtest/gtest.h>
// threadLocalData.h must precede threadLocalDataPool.h: the pool header only
// forward-declares ProfiledThread.
#include "threadLocalData.h"
#include "threadLocalDataPool.h"
#include "threadLocalData.inline.h"

#include <mutex>
#include <pthread.h>
#include <signal.h>

namespace {

struct PrimingProbe {
  bool unprimed_before_signal = false;
  ProfiledThread* acquired_in_handler = nullptr;
  ProfiledThread* current_after_signal = nullptr;
};

PrimingProbe* volatile g_probe = nullptr;

void primingHandler(int) {
  g_probe->acquired_in_handler = ProfiledThread::acquireCurrent();
}

// A plain pthread stands in for a native thread that never registered with the profiler.
void* unregisteredThread(void* arg) {
  PrimingProbe* probe = static_cast<PrimingProbe*>(arg);
  probe->unprimed_before_signal = ProfiledThread::current() == nullptr;
  g_probe = probe;
  pthread_kill(pthread_self(), SIGPROF);
  probe->current_after_signal = ProfiledThread::current();
  return nullptr;
}

// Restores the previous SIGPROF disposition on every exit, including a failed ASSERT.
class SigprofHandlerScope {
 public:
  explicit SigprofHandlerScope(void (*handler)(int)) {
    struct sigaction sa = {};
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    _installed = sigaction(SIGPROF, &sa, &_old) == 0;
  }
  ~SigprofHandlerScope() {
    if (_installed) sigaction(SIGPROF, &_old, nullptr);
  }
  bool installed() const { return _installed; }
  SigprofHandlerScope(const SigprofHandlerScope&) = delete;
  SigprofHandlerScope& operator=(const SigprofHandlerScope&) = delete;

 private:
  struct sigaction _old = {};
  bool _installed = false;
};

}  // namespace

// Without priming, every CPU sample on such a thread is dropped as samples_dropped_thread_local.
TEST(ThreadLocalPrimingTest, SignalHandlerAttachesPoolSlotReleasedAtThreadExit) {
  ASSERT_TRUE(ProfiledThread::isThreadKeyValid());
#ifdef __GLIBC__
  if (!ProfiledThread::supportPriming()) {
    GTEST_SKIP() << "ProfiledThread key is outside glibc's preallocated key range";
  }
#else
  ASSERT_TRUE(ProfiledThread::supportPriming());
#endif
  // Mirrors JVMSupport::initialize(), which creates the pool only when priming is supported.
  // initialize() is not idempotent, and --gtest_repeat reruns this test in one process.
  static std::once_flag pool_once;
  std::call_once(pool_once, [] { ThreadLocalDataPool::initialize(); });

  PrimingProbe probe;
  {
    SigprofHandlerScope handler(primingHandler);
    ASSERT_TRUE(handler.installed());
    pthread_t thread;
    ASSERT_EQ(0, pthread_create(&thread, nullptr, unregisteredThread, &probe));
    ASSERT_EQ(0, pthread_join(thread, nullptr));
  }

  ASSERT_TRUE(probe.unprimed_before_signal);
  ASSERT_NE(nullptr, probe.acquired_in_handler);
  EXPECT_EQ(probe.acquired_in_handler, probe.current_after_signal);
  // The ProfiledThread key destructor returns the slot when the thread exits.
  EXPECT_FALSE(probe.acquired_in_handler->isClaimedForTest());
}
