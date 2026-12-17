/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _TASK_BLOCK_SEGMENTS_H
#define _TASK_BLOCK_SEGMENTS_H

#include <cstdint>
#include <jvmti.h>
#include <utility>
#include <vector>

#include "threadFilter.h"
#include "wallClockBlockTracker.h"

struct TaskBlockEvent;

// Whether a thread's JVMTI state shows it still inside the blocking call that owner started for
// state: the state expectedJvmtiState implies, or, for a Java-owned Object.wait, the monitor
// reacquisition after notify, which JVMTI reports as BLOCKED_ON_MONITOR_ENTER.
bool jvmtiStateShowsBlock(jint jvmti_state, OSThreadState state, BlockRunOwner owner);

// Writes segments for OpenTaskBlockSegments::emit(); called with every stripe held.
class TaskBlockSegmentSink {
 public:
  virtual ~TaskBlockSegmentSink() = default;
  // Stores the captured frames; trace id 0 with true means no stack is recorded.
  virtual bool storeTrace(int tid, const jvmtiFrameInfo* frames, int num_frames,
                          u64& call_trace_id) = 0;
  virtual bool record(int tid, TaskBlockEvent* event) = 0;
};

// Reports the elapsed part of still-open owned TaskBlock intervals at a dump
// or stop. Owned by one Profiler::dump()/stop() call under _state_lock, which
// makes that call the tracker's single segment advancer.
class OpenTaskBlockSegments {
 public:
  // Records frames as the profiler's _max_stack_depth plus a truncation probe.
  explicit OpenTaskBlockSegments(int max_depth) : _max_depth(max_depth) {}
  ~OpenTaskBlockSegments();
  OpenTaskBlockSegments(const OpenTaskBlockSegments&) = delete;
  OpenTaskBlockSegments& operator=(const OpenTaskBlockSegments&) = delete;

  // A thread list runs in one safepoint operation on HotSpot 17/21/25 (J9, Zing unverified),
  // so its pause grows with the list; every JVM is capped. 64 is an unmeasured default.
  static constexpr size_t kCaptureCap = 64;

  // Step 1, before any recording stripe: selects open segments of at least 1 ms whose slot,
  // state, generation and context window qualify, at most kCaptureCap unless final_dump
  // (least recently captured or entered first), and captures their stacks. Needs a JNI-attached caller.
  void collect(ThreadFilter* registry, WallClockBlockTracker* tracker, bool final_dump);

  // Candidates a dump captures; stop closes every segment, so it captures all.
  static size_t captureLimit(bool final_dump, size_t cap = kCaptureCap) {
    return final_dump ? SIZE_MAX : cap;
  }

  // Step 2, with every recording stripe held: reports [start, dump_ticks) for
  // each candidate whose segment is unchanged and still eligible, then
  // advances it. final_dump (stop) reports up to collect()'s tick when that is earlier than
  // dump_ticks, and also closes every other open segment.
  int emit(TaskBlockSegmentSink* sink, ThreadFilter* registry, WallClockBlockTracker* tracker,
           u64 dump_ticks, bool final_dump);

#ifdef UNIT_TEST
  // Gtests have no JVM: candidates get fake stack infos in the JVMTI state their block state
  // implies (no frames when listed in stack_rejected_tids: emit() rejects them as idle). The
  // frame has no buffer, so a Profiler sink records it only with omitted stack traces.
  void collectWithoutStacksForTest(ThreadFilter* registry, WallClockBlockTracker* tracker,
                                   u64 now_ticks, bool final_dump = false,
                                   size_t cap = kCaptureCap,
                                   const std::vector<int>& stack_rejected_tids = {});
  // Replaces the fake JVMTI state of tid's candidate; returns false without one.
  bool setJvmtiStateForTest(int tid, jint jvmti_state);
#endif

 private:
  struct Candidate {
    ThreadFilter::SlotID slot;
    int tid;
    WallClockBlockTracker::OpenSegment segment;
    // The later of the run's last capturing dump ticks and its segment start; orders the cap.
    u64 rotation;
    // Index into _stacks, or -1 without a captured stack.
    int stack;
  };
  int _max_depth;
  std::vector<Candidate> _candidates;
  jvmtiStackInfo* _stacks = nullptr;
#ifdef UNIT_TEST
  std::vector<jvmtiStackInfo> _test_stack_infos;
#endif
  u64 _collected_ticks = 0;

  void selectCandidates(ThreadFilter* registry, WallClockBlockTracker* tracker, u64 now_ticks,
                        size_t capture_limit);
  void captureStacks();
  bool blockedInJvmti(const Candidate& candidate, OSThreadState state, BlockRunOwner owner) const;
};

#endif // _TASK_BLOCK_SEGMENTS_H
