/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "countingAllocator.h"
#include "mutex.h"
#include "nativeMem.h"
#include "os.h"
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>

class ThreadInfo {
private:
  // NM_THREAD_INFO covers these global, process-wide bookkeeping maps (they
  // grow with the total number of threads observed over the process
  // lifetime), distinct from NM_THREAD_LOCAL which covers genuinely per-thread
  // state (e.g. sizeof(ProfiledThread)).
  using ThreadNamesMap =
      std::map<int, std::string, std::less<int>,
               CountingAllocator<std::pair<const int, std::string>, NM_THREAD_INFO>>;
  using ThreadIdsMap =
      std::map<int, u64, std::less<int>,
               CountingAllocator<std::pair<const int, u64>, NM_THREAD_INFO>>;
  // java.lang.Thread.tid (unique per JVM thread) → the native tid observed
  // on that thread at its ThreadStart callback. Zing's VMStructs discovery
  // cannot map a jthread to its OS thread id (no matching JavaThread
  // _osthread field), so the dump-time name refresh resolves the native
  // tid through this map instead. Survives clearAll(live) and clearAll():
  // a reset start does not restart the JVM, and entries erased by
  // clearAll(live) are re-populated through this map.
  using JavaToNativeMap =
      std::map<u64, int, std::less<u64>,
               CountingAllocator<std::pair<const u64, int>, NM_THREAD_INFO>>;

  // std::string's own heap allocation (for names exceeding the implementation's
  // small-string-optimization inline buffer) isn't tracked by ThreadNamesMap's
  // CountingAllocator, which only accounts for map-node allocations. Track it
  // separately so NM_THREAD_INFO doesn't undercount long thread names.
  // Conservative small-string-optimization threshold: libstdc++'s inline
  // buffer holds 15 bytes, libc++'s holds 22. Using the smaller value means a
  // few libc++ strings between 16-22 bytes may be counted as heap-allocated
  // when they're actually inline (a harmless overcount) -- but it never
  // undercounts, which is the failure mode being fixed here.
  static constexpr size_t kInlineNameCapacity = 15;
  static long long nameHeapBytes(const std::string &name) {
    return name.capacity() > kInlineNameCapacity ? (long long)name.capacity() : 0;
  }

  Mutex _ti_lock;
  ThreadNamesMap _thread_names;
  ThreadIdsMap _thread_ids;
  JavaToNativeMap _java_to_native;

public:
  // disallow copy and assign to avoid issues with the mutex
  ThreadInfo(const ThreadInfo &) = delete;
  ThreadInfo &operator=(const ThreadInfo &) = delete;

  ThreadInfo() {}

  void set(int tid, const char *name, u64 java_thread_id);
  std::pair<std::shared_ptr<std::string>, u64> get(int tid);

  // Registers the java tid → native tid pair from the thread's own
  // ThreadStart callback — the only writer: the tid there comes from the
  // thread itself, and dump-time name refresh must NOT re-register, or a
  // refresh racing ThreadEnd reclamation would resurrect a dead thread's
  // mapping (native-memory growth under thread churn).
  void registerJavaToNative(u64 java_thread_id, int native_tid);

  // Returns the native tid recorded at ThreadStart for the given
  // java.lang.Thread.tid, or -1 when the mapping is unknown (thread never
  // passed through its own ThreadStart callback with profiling enabled).
  int nativeThreadForJavaId(u64 java_thread_id);

  // Reclaims the mapping recorded for java_thread_id, but only when it
  // still points at native_tid — a rebound java tid (a fresh ThreadStart
  // overwrote it) belongs to the new thread and must survive.
  void removeJavaToNative(u64 java_thread_id, int native_tid);

  // Snapshot of the map's java identities, taken BEFORE the live-thread
  // enumeration: a thread that registers during the enumeration must not
  // be pruned by a snapshot that predates it.
  std::set<u64> javaToNativeKeys();

  // Drops mappings captured in prune_candidates whose java thread is not
  // in live_java_ids: ThreadEnd callbacks are disabled while the profiler
  // is stopped, so threads that terminate between stop() and resume()
  // would otherwise accumulate map nodes across resume cycles.
  // Reconciling on the JAVA identity (the map key) rather than native-tid
  // liveness also survives native TID reuse: a terminated thread's
  // recycled TID cannot resurrect a mapping whose java thread is no
  // longer enumerated. Registrations made after the snapshot are never
  // candidates.
  void reapDeadJavaToNative(const std::set<u64> &live_java_ids,
                            const std::set<u64> &prune_candidates);

  void updateThreadName(int tid, std::function<std::string(int)> resolver);

  int size();

  void clearAll(std::set<int> &live_thread_ids);
  void clearAll();

  void reportCounters();

  // For testing
  int getThreadId(int threadId);
};
