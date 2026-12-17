/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "taskBlockSegments.h"

#include <algorithm>
#include <climits>
#include <utility>

#include "counters.h"
#include "jvmThread.h"
#include "event.h"
#include "signalSafety.h"
#include "taskBlockRecorder.h"
#include "tsc.h"
#include "vmEntry.h"

OpenTaskBlockSegments::~OpenTaskBlockSegments() {
#ifdef UNIT_TEST
  if (!_test_stack_infos.empty()) return;
#endif
  if (_stacks != nullptr) {
    VM::jvmti()->Deallocate(reinterpret_cast<unsigned char*>(_stacks));
  }
}

void OpenTaskBlockSegments::collect(ThreadFilter* registry, WallClockBlockTracker* tracker,
                                    bool final_dump) {
  DEBUG_ASSERT_NOT_IN_SIGNAL();
  _collected_ticks = TSC::ticks();
  selectCandidates(registry, tracker, _collected_ticks, captureLimit(final_dump));
  captureStacks();
}

static jint expectedJvmtiState(OSThreadState state);

#ifdef UNIT_TEST
void OpenTaskBlockSegments::collectWithoutStacksForTest(ThreadFilter* registry,
                                                        WallClockBlockTracker* tracker,
                                                        u64 now_ticks, bool final_dump, size_t cap,
                                                        const std::vector<int>& stack_rejected_tids) {
  _collected_ticks = now_ticks;
  selectCandidates(registry, tracker, now_ticks, captureLimit(final_dump, cap));
  // Fake JVMTI infos through the production check: the expected state with a frame, or no frame.
  _test_stack_infos.assign(_candidates.size(), jvmtiStackInfo{});
  for (size_t i = 0; i < _candidates.size(); i++) {
    bool rejected = std::find(stack_rejected_tids.begin(), stack_rejected_tids.end(),
                              _candidates[i].tid) != stack_rejected_tids.end();
    WallClockBlockTracker::BlockState* block = tracker->slotForId(_candidates[i].slot);
    _test_stack_infos[i].state =
        expectedJvmtiState(block != nullptr ? block->activeBlockState() : OSThreadState::UNKNOWN);
    _test_stack_infos[i].frame_count = rejected ? 0 : 1;
    _candidates[i].stack = static_cast<int>(i);
  }
  _stacks = _test_stack_infos.data();
}

bool OpenTaskBlockSegments::setJvmtiStateForTest(int tid, jint jvmti_state) {
  for (const Candidate& candidate : _candidates) {
    if (candidate.tid == tid && candidate.stack >= 0) {
      _test_stack_infos[candidate.stack].state = jvmti_state;
      return true;
    }
  }
  return false;
}
#endif

// The emit() rejections that need no stack. Selection applies them too, so a segment that
// emit() would skip without advancing cannot take a cap slot ahead of an eligible one.
// Outputs the block state and, when owner is non-null, the run owner for the JVMTI check.
static bool reportableSegment(ThreadFilter* registry, WallClockBlockTracker* tracker,
                              ThreadFilter::SlotID slot, int tid,
                              const WallClockBlockTracker::OpenSegment& segment,
                              OSThreadState& state, BlockRunOwner* owner = nullptr) {
  ThreadFilter::Slot* identity = registry->activeSlotForId(slot, tid);
  WallClockBlockTracker::BlockState* block = tracker->slotForId(slot);
  state = block != nullptr ? block->activeBlockState() : OSThreadState::UNKNOWN;
  if (owner != nullptr) {
    *owner = block != nullptr ? block->activeBlockOwner() : BlockRunOwner::NONE;
  }
  return identity != nullptr && state != OSThreadState::UNKNOWN &&
         block->blockGeneration() == segment.generation() &&
         block->activeBlockRemainedOutsideContextWindow(identity);
}

void OpenTaskBlockSegments::selectCandidates(ThreadFilter* registry, WallClockBlockTracker* tracker,
                                             u64 now_ticks, size_t capture_limit) {
  tracker->forEachOpenSegment([&](ThreadFilter::SlotID slot,
                                  const WallClockBlockTracker::OpenSegment& segment) {
    if (checkTaskBlockDuration(segment.start, now_ticks) != TaskBlockDurationCheck::ELIGIBLE) return;
    ThreadFilter::Slot* identity = registry->slotForId(slot);
    int tid = identity != nullptr ? identity->nativeTid() : -1;
    OSThreadState state;
    if (tid < 0 || !reportableSegment(registry, tracker, slot, tid, segment, state)) return;
    u64 last_capture = tracker->segmentAttempt(slot, segment.generation());
    _candidates.push_back({slot, tid, segment, std::max(last_capture, segment.start), -1});
  });
  if (_candidates.size() > capture_limit) {
    // Least recently captured or entered first: a run that entered after another's capture
    // cannot overtake it, and a run that emit() rejects after capture (an idle abandoned
    // interval) does not keep its old start. A deferred run is not advanced.
    std::stable_sort(_candidates.begin(), _candidates.end(),
                     [](const Candidate& a, const Candidate& b) {
                       return a.rotation != b.rotation ? a.rotation < b.rotation
                                                       : a.segment.start < b.segment.start;
                     });
    Counters::increment(TASK_BLOCK_SEGMENTS_DEFERRED,
                        static_cast<long long>(_candidates.size() - capture_limit));
    _candidates.resize(capture_limit);
  }
  for (const Candidate& candidate : _candidates) tracker->stampSegmentAttempt(candidate.slot, candidate.segment.generation(), now_ticks);
}

void OpenTaskBlockSegments::captureStacks() {
  jvmtiEnv* jvmti = VM::jvmti();
  JNIEnv* jni = VM::jni();
  if (_candidates.empty() || jvmti == nullptr || jni == nullptr) return;
  jint count = 0;
  jthread* all = nullptr;
  if (jvmti->GetAllThreads(&count, &all) != JVMTI_ERROR_NONE) return;

  // Sorted (tid, candidate) pairs; candidate counts can exceed a linear-scan budget.
  std::vector<std::pair<int, int>> by_tid;
  by_tid.reserve(_candidates.size());
  for (size_t i = 0; i < _candidates.size(); i++) {
    by_tid.emplace_back(_candidates[i].tid, static_cast<int>(i));
  }
  std::sort(by_tid.begin(), by_tid.end());
  std::vector<jthread> threads;
  for (jint i = 0; i < count; i++) {
    jthread thread = all[i];
    if (thread == nullptr) continue;
    int tid = JVMThread::nativeThreadId(jni, thread);
    if (jni->ExceptionCheck()) jni->ExceptionClear();
    auto it = std::lower_bound(by_tid.begin(), by_tid.end(), std::make_pair(tid, INT_MIN));
    if (tid >= 0 && it != by_tid.end() && it->first == tid && _candidates[it->second].stack < 0) {
      _candidates[it->second].stack = static_cast<int>(threads.size());
      threads.push_back(thread);
    } else {
      jni->DeleteLocalRef(thread);
    }
  }
  jvmti->Deallocate(reinterpret_cast<unsigned char*>(all));

  if (!threads.empty()) {
    jint frames = _max_depth < INT_MAX ? _max_depth + 1 : _max_depth;
    if (jvmti->GetThreadListStackTraces(static_cast<jint>(threads.size()), threads.data(), frames,
                                        &_stacks) != JVMTI_ERROR_NONE) {
      _stacks = nullptr;
    }
  }
  // The captured frames do not reference the jthreads; stack_info.thread is unused.
  for (jthread thread : threads) jni->DeleteLocalRef(thread);
  if (_stacks == nullptr) {
    for (Candidate& candidate : _candidates) candidate.stack = -1;
  }
}

// The JVMTI state that each owned block state implies, so a thread that left
// the blocking call without ending its interval (an abandoned paired interval
// now idling elsewhere) is not reported; its exit or recovery decides the rest.
static jint expectedJvmtiState(OSThreadState state) {
  switch (state) {
    case OSThreadState::SLEEPING: return JVMTI_THREAD_STATE_SLEEPING;
    case OSThreadState::CONDVAR_WAIT: return JVMTI_THREAD_STATE_PARKED;
    case OSThreadState::OBJECT_WAIT: return JVMTI_THREAD_STATE_IN_OBJECT_WAIT;
    case OSThreadState::MONITOR_WAIT: return JVMTI_THREAD_STATE_BLOCKED_ON_MONITOR_ENTER;
    case OSThreadState::IO_WAIT: return JVMTI_THREAD_STATE_IN_NATIVE;
    default: return 0;
  }
}

bool jvmtiStateShowsBlock(jint jvmti_state, OSThreadState state, BlockRunOwner owner) {
  jint expected = expectedJvmtiState(state);
  if (expected != 0 && (jvmti_state & expected) != 0) return true;
  // A notified Object.wait stays on the stack while it reacquires the monitor, as BLOCKED.
  return state == OSThreadState::OBJECT_WAIT && owner == BlockRunOwner::JAVA &&
         (jvmti_state & JVMTI_THREAD_STATE_BLOCKED_ON_MONITOR_ENTER) != 0;
}

bool OpenTaskBlockSegments::blockedInJvmti(const Candidate& candidate, OSThreadState state,
                                           BlockRunOwner owner) const {
  if (candidate.stack < 0) return false;
  const jvmtiStackInfo& info = _stacks[candidate.stack];
  return info.frame_count > 0 && jvmtiStateShowsBlock(info.state, state, owner);
}

int OpenTaskBlockSegments::emit(TaskBlockSegmentSink* sink, ThreadFilter* registry,
                                WallClockBlockTracker* tracker, u64 dump_ticks, bool final_dump) {
  int emitted = 0;
  // Stop disables the monitor exit callbacks before it emits, so a thread that unblocked in
  // between leaves its segment open. The state was observed no later than collect(): end there.
  if (final_dump && _collected_ticks != 0 && _collected_ticks < dump_ticks) {
    dump_ticks = _collected_ticks;
  }
  for (const Candidate& candidate : _candidates) {
    WallClockBlockTracker::OpenSegment segment;
    if (!tracker->readOpenSegment(candidate.slot, segment) ||
        segment.control != candidate.segment.control) {
      continue;
    }
    OSThreadState state;
    BlockRunOwner owner;
    // Same rejections as the exit: a context crossing or a too-short segment.
    if (!reportableSegment(registry, tracker, candidate.slot, candidate.tid, segment, state,
                           &owner) ||
        !blockedInJvmti(candidate, state, owner) ||
        checkTaskBlockDuration(segment.start, dump_ticks) != TaskBlockDurationCheck::ELIGIBLE) {
      continue;
    }
    TaskBlockEvent event{};
    const jvmtiFrameInfo* frames = candidate.stack >= 0 ? _stacks[candidate.stack].frame_buffer : nullptr;
    int num_frames = candidate.stack >= 0 ? _stacks[candidate.stack].frame_count : 0;
    // A trace stored for a segment that then loses its CAS is unreferenced, not wrong.
    if (!sink->storeTrace(candidate.tid, frames, num_frames, event._callTraceId)) {
      Counters::increment(TASK_BLOCK_STACK_CAPTURE_FAILED);
      continue;
    }
    if (!tracker->advanceOpenSegment(candidate.slot, segment, dump_ticks, final_dump)) continue;
    event._start = segment.start;
    event._end = dump_ticks;
    event._observedBlockingState = state;
    event._continued = true;
    if (sink->record(candidate.tid, &event)) {
      Counters::increment(TASK_BLOCK_EMITTED);
      emitted++;
    } else {
      Counters::increment(TASK_BLOCK_RECORD_FAILED);
    }
  }
  if (final_dump) {
    // Stop ends every open segment so no later exit reports pre-stop time.
    tracker->forEachOpenSegment([&](ThreadFilter::SlotID slot,
                                    const WallClockBlockTracker::OpenSegment& segment) {
      tracker->advanceOpenSegment(slot, segment, dump_ticks, true);
    });
  }
  return emitted;
}
