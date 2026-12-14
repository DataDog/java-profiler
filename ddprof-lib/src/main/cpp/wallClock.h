/*
 * Copyright The async-profiler authors
 * Copyright 2025, 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _WALLCLOCK_H
#define _WALLCLOCK_H

#include <cassert>
#include "engine.h"
#include "nativeMem.h"
#include "os.h"
#include "profiler.h"
#include "reservoirSampler.h"
#include "threadLocalData.inline.h"
#include "threadFilter.h"
#include "threadState.h"
#include "tsc.h"
#include "wallClockCounters.h"
#include "xorshift.h"

// Next tick of the wall-clock timer loop, on an absolute schedule: a relative sleep after each
// tick adds the tick's work and nanosleep's overshoot (on macOS, ~0.25ms per 1ms sleep) to every
// period. A tick less than a period late fires at once and keeps the schedule; one a full period
// late waits a period from `now`, so overlong work still pauses the thread once per period of lag.
inline u64 nextWallClockTick(u64 deadline, u64 period, u64 now) {
  u64 next = deadline + period;
  return next + period > now ? next : now + period;
}

class BaseWallClock : public Engine {
  private:
    static std::atomic<bool> _enabled;
    std::atomic<bool> _running;
  protected:
    long _interval;
    // Maximum number of threads sampled in one iteration. This limit serves as a
    // throttle when generating profiling signals. Otherwise applications with too
    // many threads may suffer from a big profiling overhead. Also, keeping this
    // limit low enough helps to avoid contention on a spin lock inside
    // Profiler::recordSample().
    int _reservoir_size;

    pthread_t _thread;
    virtual void timerLoop() = 0;
    virtual void initialize(Arguments& args) {};

    static void *threadEntry(void *wall_clock) {
      ((BaseWallClock *)wall_clock)->timerLoop();
      return NULL;
    }

    bool isEnabled() const;
    static bool inSyscall(void* ucontext);

    template <typename ThreadType, typename CollectThreadsFunc, typename SampleThreadsFunc, typename CleanThreadFunc>
    void timerLoopCommon(CollectThreadsFunc collectThreads, SampleThreadsFunc sampleThreads, CleanThreadFunc cleanThreads, int reservoirSize, u64 interval) {
      if (!_enabled.load(std::memory_order_acquire)) {
        return;
      }

      // Dither the sampling interval to introduce some randomness and prevent step-locking
      const double stddev = ((double)_interval) / 10.0;  // 10% standard deviation
      // One generator for the life of the loop; the start tick varies the
      // stream between recordings without needing an entropy source.
      u64 rng = xorshift::seed((u64)(uintptr_t)this, TSC::ticks());

      std::vector<ThreadType> threads;
      threads.reserve(reservoirSize);
      int self = OS::threadId();
      ThreadFilter* thread_filter = Profiler::instance()->threadFilter();
      
      // We don't want to profile ourselves in wall time.
      // current may be null if this thread is still initializing its ProfiledThread
      // (wall-clock thread startup races with JVMTI ThreadStart). Safe to skip removal.
      ProfiledThread* current = ProfiledThread::current();
      if (current != nullptr) {
        int slot_id = current->filterSlotId();
        if (slot_id != -1) {
          thread_filter->remove(slot_id);
        }
      }

      u64 startTime = TSC::ticks();
      WallClockEpochEvent epoch(startTime);

      ReservoirSampler<ThreadType> reservoir(reservoirSize, TSC::ticks());
      u64 tick_deadline = OS::nanotime();

      while (_running.load(std::memory_order_relaxed)) {
        collectThreads(threads);
        NativeMem::setLive(NM_WALLCLOCK, (long long)threads.capacity() * sizeof(ThreadType));

        int num_failures = 0;
        int threads_already_exited = 0;
        int permission_denied = 0;
        u32 num_successful_samples = 0;
        std::vector<ThreadType> sample = reservoir.sample(threads);
        for (ThreadType thread : sample) {
          if (sampleThreads(thread, num_failures, threads_already_exited, permission_denied)) {
            num_successful_samples++;
          }
        }

        epoch.updateNumSamplableThreads(threads.size());
        epoch.updateNumFailedSamples(num_failures);
        epoch.updateNumSuccessfulSamples(num_successful_samples);
        epoch.addNumSuppressedSampledRun(WallClockCounters::drainSuppressedSampledRun());
        epoch.updateNumExitedThreads(threads_already_exited);
        epoch.updateNumPermissionDenied(permission_denied);
        u64 endTime = TSC::ticks();
        u64 duration = TSC::ticks_to_millis(endTime - startTime);
        if (epoch.hasChanged() || duration >= 1000) {
          epoch.endEpoch(duration);
          Profiler::instance()->recordWallClockEpoch(self, &epoch);
          epoch.newEpoch(endTime);
          startTime = endTime;
        } else {
          epoch.clean();
        }

        threads.clear();
        cleanThreads();

        // Get a random period
        // clamp the random interval to <1,2N-1>
        // the probability of clamping is extremely small, close to zero
        long period = std::min(std::max((long int)1,
                                        static_cast<long int>(xorshift::nextNormal(rng, (double)interval, stddev))),
                               ((_interval * 2) - 1));
        u64 now = OS::nanotime();
        tick_deadline = nextWallClockTick(tick_deadline, static_cast<u64>(period), now);
        if (tick_deadline > now) {
          // Resumes after a signal interrupts it: an early return would fire the tick early and
          // still advance the deadline, pushing the schedule into the future.
          OS::sleepWhile(tick_deadline - now, _running);
        }
      }

      // `threads` goes out of scope (and frees its buffer) when this function
      // returns; reset the gauge here so a final JFR flush after stop()
      // doesn't keep reporting the last observed capacity as live.
      NativeMem::setLive(NM_WALLCLOCK, 0);
    }

public:
  BaseWallClock() :
        _running(false),
        _interval(LONG_MAX),
        _reservoir_size(0),
        _thread(0) {}
    virtual ~BaseWallClock() = default;

    const char* units() {
        return "ns";
    }

  virtual const char* name() = 0;

  long interval() const { return _interval; }
  static bool eventsEnabled() { return _enabled.load(std::memory_order_acquire); }

  inline void enableEvents(bool enabled) {
        _enabled.store(enabled, std::memory_order_release);
    }

    Error start(Arguments& args);
    void stop();
};

class WallClockASGCT : public BaseWallClock {
  private:
    bool _collapsing;
    bool _precheck;

    static void sharedSignalHandler(int signo, siginfo_t* siginfo, void* ucontext);
    void signalHandler(int signo, siginfo_t* siginfo, void* ucontext, u64 last_sample, ProfiledThread* current);

    void initialize(Arguments& args) override;
    void timerLoop() override;

  public:
    WallClockASGCT() : BaseWallClock(), _collapsing(false), _precheck(false) {}
    const char* name() override {
        return "WallClock (ASGCT)";
    }
};

// Wall-clock engine that uses BaseWallClock's pthread reservoir sampling loop
// to signal target threads, but in its signal handler delegates the stack walk
// to HotSpot's JFR RequestStackTrace JVMTI extension. Requires
// VM::canRequestStackTrace().
class WallClockJvmti : public BaseWallClock {
  private:
    bool _precheck;

    static void sharedSignalHandler(int signo, siginfo_t* siginfo, void* ucontext);
    void signalHandler(int signo, siginfo_t* siginfo, void* ucontext, u64 last_sample, ProfiledThread* current);

    void initialize(Arguments& args) override;
    void timerLoop() override;

  public:
    WallClockJvmti() : BaseWallClock(), _precheck(false) {}
    const char* name() override {
        return "WallClock (JVMTI)";
    }
};

#endif // _WALLCLOCK_H
