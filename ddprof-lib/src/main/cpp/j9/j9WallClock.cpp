/*
 * Copyright 2021 Andrei Pangin
 * Copyright 2026 Datadog, Inc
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

#include "j9WallClock.h"
#include "j9/j9Support.h"
#include "profiler.h"
#include "samplerPerf.h"
#include "threadState.h"
#include <errno.h>
#include <stdlib.h>

volatile bool J9WallClock::_enabled = false;

long J9WallClock::_interval;
#ifdef UNIT_TEST
bool J9WallClock::_force_create_failure_for_test = false;
#endif

Error J9WallClock::start(Arguments &args) {
  if (_running) {
    // only one instance should be running
    return Error::OK;
  }

  if (args._wall >= 0) {
    _sample_idle_threads = true;
  }

  _interval = args._wall > 0 ? args._wall : DEFAULT_WALL_INTERVAL;
  if (_interval < 0) {
    return Error("interval must be non-negative");
  }
  _max_stack_depth = args._jstackdepth;

  _running = true;

  int rc;
#ifdef UNIT_TEST
  rc = _force_create_failure_for_test ? EAGAIN : pthread_create(&_thread, NULL, threadEntry, this);
#else
  rc = pthread_create(&_thread, NULL, threadEntry, this);
#endif
  if (rc != 0) {
    // Profiler::start() skips stop() for an engine that did not activate, so a
    // stale flag would make the next start() return OK without a sampler thread.
    _running = false;
    return Error("Unable to create timer thread");
  }

  return Error::OK;
}

void J9WallClock::stop() {
  _running = false;
  pthread_kill(_thread, WAKEUP_SIGNAL);
  pthread_join(_thread, NULL);
}

void J9WallClock::timerLoop() {
  // IBM J9 may cancel this thread via forced unwinding during JVM shutdown.
  // glibc raises abi::__forced_unwind for pthread_cancel; libc++ does not declare
  // that type, so we cannot name it in a catch.  An RAII cleanup struct works
  // under any C++ stdlib because destructors run during forced unwind regardless
  // of whether the unwind exception type is C++-named.  This also avoids the
  // libc++ build break on macOS where abi::__forced_unwind is not available.
  //
  // PushLocalFrame / PopLocalFrame balance: if the forced unwind fires between
  // PushLocalFrame and PopLocalFrame, the outstanding JNI local frame is released
  // by DetachCurrentThread (called via VM::detachThread()), which is specified to
  // destroy the current stack frame's local references.  The common cancellation
  // point is OS::sleep() which runs after PopLocalFrame, so no imbalance occurs
  // in the typical case.
  struct Cleanup {
    ASGCT_CallFrame *frames = nullptr;
    ~Cleanup() {
      free(frames);            // free(nullptr) is a no-op
      VM::detachThread();      // DetachCurrentThread releases any outstanding JNI local frames
    }
  } cleanup;

  JNIEnv *jni = VM::attachThread("java-profiler Sampler");
  jvmtiEnv *jvmti = VM::jvmti();

  int max_frames = _max_stack_depth + MAX_NATIVE_FRAMES + RESERVED_FRAMES;
  cleanup.frames = (ASGCT_CallFrame *)malloc(max_frames * sizeof(ASGCT_CallFrame));
  ASGCT_CallFrame *frames = cleanup.frames;

  while (_running) {
    if (!_enabled) {
      OS::sleep(_interval);
      continue;
    }

    jni->PushLocalFrame(64);

    jvmtiStackInfoExtended *stack_infos;
    jint thread_count;
    if (J9Support::GetAllStackTracesExtended(
            _max_stack_depth, (void **)&stack_infos, &thread_count) == 0) {
      for (int i = 0; i < thread_count; i++) {
        jvmtiStackInfoExtended *si = &stack_infos[i];
        if (si->frame_count <= 0) {
          // no frames recorded
          continue;
        }
        OSThreadState ts = (si->state & JVMTI_THREAD_STATE_RUNNABLE)
                             ? OSThreadState::RUNNABLE
                             : OSThreadState::SLEEPING;
        if (!_sample_idle_threads && ts != OSThreadState::RUNNABLE) {
          // in execution profiler mode the non-running threads are skipped
          continue;
        }
        // Declared past the two filters above so threads with no frames, and
        // idle threads in execution-profiler mode, are not counted as samples.
        // In wall-clock mode a single RUNNABLE thread below emits BOTH a
        // BCI_CPU and a BCI_WALL recording, so each gets its own probe scoped
        // to just its recordExternalSample call -- one shared probe here would
        // either miscategorize one of the two recordings' cost as the other's,
        // or (as SP_WALL previously did) fold both costs into one SP_WALL
        // sample, inflating the reported wallclock average. The shared
        // frame-copy/tid-lookup preamble below is not attributed to either.

        for (int j = 0; j < si->frame_count; j++) {
          jvmtiFrameInfoExtended *fi = &si->frame_buffer[j];
          frames[j].method_id = fi->method;
          frames[j].bci = FrameType::encode(sanitizeJ9FrameType(fi->type), fi->location);
        }

        int tid = J9Support::GetOSThreadID(si->thread);
        if (tid == -1) {
          // clearly an invalid TID; skip the thread
          continue;
        }
        ExecutionEvent event;
        event._thread_state = ts;
        if (ts == OSThreadState::RUNNABLE) {
          SAMPLER_PERF_PROBE(SP_CPU);
          Profiler::instance()->recordExternalSample(
              _interval, tid, si->frame_count, frames, /*truncated=*/false,
              BCI_CPU, &event);
        }
        if (_sample_idle_threads) {
          SAMPLER_PERF_PROBE(SP_WALL);
          Profiler::instance()->recordExternalSample(
              _interval, tid, si->frame_count, frames, /*truncated=*/false,
              BCI_WALL, &event);
        }
      }
      jvmti->Deallocate((unsigned char *)stack_infos);
    }

    jni->PopLocalFrame(NULL);

    OS::sleep(_interval);
  }
  // Cleanup destructor runs here on normal exit; on a forced unwind it runs
  // automatically as the stack unwinds out of timerLoop, regardless of the
  // active C++ stdlib.
}
