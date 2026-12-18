// Copyright 2026, Datadog, Inc.
    #include <gtest/gtest.h>

    #include "asyncSampleMutex.h"
    #include "buffers.h"
    #include "context.h"
    #include "counters.h"
    #include "guards.h"
    #include "mutex.h"
    #include "os.h"
    #include "threadLocalData.h"
    #include "unwindStats.h"
    #include "threadFilter.h"
    #include "threadInfo.h"
    #include "threadLocalData.h"
    #include "vmEntry.h"
    #include "../../main/cpp/gtest_crash_handler.h"
    #include <map>
    #include <thread>
    #include <vector>
    #include <algorithm>  // For std::sort
    #include <sys/wait.h>
    #include <unistd.h>

// Test name for crash handler
static constexpr char DDPROF_TEST_NAME[] = "DdprofTest";

// Global crash handler installation (since this file uses bare TEST() macros)
class DdprofGlobalSetup {
public:
    DdprofGlobalSetup() {
        installGtestCrashHandler<DDPROF_TEST_NAME>();
    }
    ~DdprofGlobalSetup() {
        restoreDefaultSignalHandlers();
    }
};

// Install global crash handler for all tests in this file
static DdprofGlobalSetup ddprof_global_setup;

    ssize_t callback(char* ptr, int len) {
        return len;
    }

    TEST(Buffer, var64_encoding) {
        RecordingBuffer buf;

        u64 val = 2097150;

        buf.putVar64(val);
    }

    TEST(Buffer, skip_flush) {
        RecordingBuffer buf;

        // no need to flush empty buffer
        EXPECT_FALSE(buf.flushIfNeeded(callback));

        buf.skip(10);
        // no need to flush when well below the limit
        EXPECT_FALSE(buf.flushIfNeeded(callback));

        buf.skip(RECORDING_BUFFER_LIMIT - buf.offset() + 1);
        // flush is needed here
        EXPECT_TRUE(buf.flushIfNeeded(callback));

        // buff was flushed this should not trigger the assert
        buf.skip(RECORDING_BUFFER_LIMIT);

        // writing over limit must trigger assert
        EXPECT_DEATH({
            buf.skip(RECORDING_BUFFER_LIMIT);
            buf.skip(RECORDING_BUFFER_LIMIT);
        }, "Assertion .*");
    }

    TEST(Buffer, writeString) {
        int clen = 4191;
        char* str = (char*)malloc(clen + 1);
        memset(str, 'a', clen);
        str[clen] = 0;

        RecordingBuffer buf;

        buf.skip(buf.limit() - clen * 2);
        buf.putUtf8(str);

        EXPECT_FALSE(buf.flushIfNeeded(callback));

        EXPECT_DEATH({
            buf.putUtf8(str);
        }, "Assertion .*");
        free(str);
    }

    TEST(Buffer, writeStringWithLength) {
        int clen = 1 << 16;
        char* str = (char*)malloc(clen + 1);
        memset(str, 'a', clen);
        str[clen] = 0;

        RecordingBuffer buf[2];

        buf[0].putUtf8(str, clen);
        // should be able to write to the adjacent buffer unaffected
        buf[1].put8(1);
        EXPECT_EQ(1, buf[1].data()[0]);
        // long string should have been truncated to 8191 characters
        int prefix = 1 + (31 - __builtin_clz(8191)) / 7 + 1;
        EXPECT_EQ(0, buf[0].data()[prefix + 8191]);
        free(str);
    }

    TEST(OS, threadId_sanity) {
        EXPECT_FALSE(OS::getMaxThreadId() < 0);
    }

    TEST(ThreadInfoTest, testThreadInfoCleanupAllDead) {
        ThreadInfo info;
        info.set(1, "main", 1);
        info.set(2, "ephemeral", 2);
        ASSERT_EQ(2, info.size());

        std::set<int> live_thread_ids;
        live_thread_ids.insert(1);

        // make sure only the non-live threads are removed
        info.clearAll(live_thread_ids);
        ASSERT_EQ(1, info.size());
        ASSERT_EQ(-1, info.getThreadId(2));

        // sanity check that all threads are removed when no live threads are provided
        std::set<int> empty_set;
        info.set(2, "ephemeral-1", 2);
        info.clearAll(empty_set);
        ASSERT_EQ(0, info.size());
    }

    TEST(ThreadInfoTest, testThreadInfoCleanupAll) {
        ThreadInfo info;
        info.set(1, "main", 1);
        info.set(2, "ephemeral", 2);
        ASSERT_EQ(2, info.size());

        info.clearAll();
        ASSERT_EQ(0, info.size());
    }

    TEST(ThreadInfoTest, testJavaToNativeMappingSurvivesCleanup) {
        // The java-to-native tid map is the only jthread → OS tid source on
        // JVMs whose VMStructs discovery fails (Zing): it must survive
        // clearAll(live) so a later dump can re-populate names+ids erased
        // by an earlier dump, and must survive a full clearAll() too — a
        // reset start restarts the recording, not the JVM, so every thread
        // that registered at its own ThreadStart is still alive.
        ThreadInfo info;
        info.set(100, "main", 11);
        info.registerJavaToNative(11, 100);
        info.set(200, "worker", 22);
        info.registerJavaToNative(22, 200);
        ASSERT_EQ(100, info.nativeThreadForJavaId(11));
        ASSERT_EQ(200, info.nativeThreadForJavaId(22));
        ASSERT_EQ(-1, info.nativeThreadForJavaId(33));

        // Erase the name/id entries the way Profiler::dump() does (only
        // live tids survive); the reverse mapping must remain intact so
        // the next dump can re-populate the erased records.
        std::set<int> live;
        live.insert(200);
        info.clearAll(live);
        ASSERT_EQ(100, info.nativeThreadForJavaId(11));
        ASSERT_EQ(200, info.nativeThreadForJavaId(22));

        // Full clear (reset start) keeps the mapping: the threads outlive
        // the recording reset. Dead threads' entries are reaped at resume
        // by reapJavaToNativeAgainstLiveThreads.
        info.clearAll();
        ASSERT_EQ(100, info.nativeThreadForJavaId(11));
        ASSERT_EQ(200, info.nativeThreadForJavaId(22));
    }

    TEST(ThreadInfoTest, testJavaToNativeMappingRebind) {
        // Re-registering the same java tid from a fresh ThreadStart must
        // rebind the mapping, never accumulate duplicates. Dump-time
        // refresh (set() without registerJavaToNative) must NOT touch the
        // mapping — a refresh racing ThreadEnd reclamation would otherwise
        // resurrect a dead thread's mapping.
        ThreadInfo info;
        info.set(100, "main", 11);
        info.registerJavaToNative(11, 100);
        info.set(101, "main-rebound", 11);
        info.registerJavaToNative(11, 101);
        ASSERT_EQ(101, info.nativeThreadForJavaId(11));

        // A dump-time refresh (set() only) over the same java tid leaves
        // the registration alone.
        info.set(102, "main-refreshed", 11);
        ASSERT_EQ(101, info.nativeThreadForJavaId(11));
    }

    TEST(ThreadInfoTest, testJavaToNativeMappingReclaimAtThreadEnd) {
        // onThreadEnd reclaims the mapping of the terminating thread — but
        // only when it still points at that thread's tid: a rebound java
        // tid belongs to the live successor and must survive.
        ThreadInfo info;
        info.set(100, "main", 11);
        info.registerJavaToNative(11, 100);
        info.set(200, "worker", 22);
        info.registerJavaToNative(22, 200);

        // Terminating tid 100 owns java tid 11: reclaimed.
        info.removeJavaToNative(11, 100);
        ASSERT_EQ(-1, info.nativeThreadForJavaId(11));

        // Java tid 22 rebound to tid 201 by a fresh ThreadStart: a removal
        // attempt naming the OLD tid (200) must not erase the new binding.
        info.set(201, "worker-rebound", 22);
        info.registerJavaToNative(22, 201);
        info.removeJavaToNative(22, 200);
        ASSERT_EQ(201, info.nativeThreadForJavaId(22));

        // Removal with the current tid erases it.
        info.removeJavaToNative(22, 201);
        ASSERT_EQ(-1, info.nativeThreadForJavaId(22));
    }

    TEST(ThreadInfoTest, testJavaToNativeReapDead) {
        // Threads that terminate while the profiler is stopped post no
        // ThreadEnd callback. Reconciliation runs on the JAVA identity —
        // the map key — so a recycled native TID cannot resurrect a
        // terminated thread's mapping.
        ThreadInfo info;
        info.set(1, "main", 11);
        info.registerJavaToNative(11, 100);
        info.set(2, "worker", 22);
        info.registerJavaToNative(22, 200);

        // Snapshot the candidates BEFORE the (simulated) enumeration — the
        // pruner only considers pre-snapshot mappings, so a thread that
        // registered during the enumeration survives a snapshot that
        // predates it.
        std::set<u64> candidates = info.javaToNativeKeys();
        std::set<u64> live;
        live.insert(11);
        // Registered during the enumeration — deliberately NOT in the live
        // snapshot: only the pre-snapshot candidate restriction keeps it.
        info.registerJavaToNative(33, 300);
        info.reapDeadJavaToNative(live, candidates);
        ASSERT_EQ(100, info.nativeThreadForJavaId(11));
        ASSERT_EQ(-1, info.nativeThreadForJavaId(22));
        ASSERT_EQ(300, info.nativeThreadForJavaId(33));

        // An empty live enumeration (no java threads at all) drops every
        // pre-snapshot mapping.
        candidates = info.javaToNativeKeys();
        info.reapDeadJavaToNative(std::set<u64>(), candidates);
        ASSERT_EQ(-1, info.nativeThreadForJavaId(11));
        ASSERT_EQ(-1, info.nativeThreadForJavaId(33));
    }

    TEST(AsyncSampleMutex, testAsyncSampleMutexInterleaving) {
        ThreadLocalData data;
        EXPECT_FALSE(data.is_unwinding_Java());
        {
            AsyncSampleMutex first(&data);
            EXPECT_TRUE(first.acquired());
            EXPECT_TRUE(data.is_unwinding_Java());
            {
                AsyncSampleMutex second(&data);
                EXPECT_FALSE(second.acquired());
                EXPECT_TRUE(first.acquired());
                EXPECT_TRUE(data.is_unwinding_Java());
            }
            EXPECT_TRUE(first.acquired());
        }
        EXPECT_FALSE(data.is_unwinding_Java());
    }

    TEST(JavaVersionAccess, testJavaVersionAccess_hs_8) {
        char runtime_prop_value_1[] = "1.8.0_292";
        char vm_prop_value_1[] = "25.292-b10";
        char runtime_prop_value_2[] = "8.0.292";
        char vm_prop_value_2[] = "25.292-b10";

        JavaFullVersion java_version1 = JavaVersionAccess::get_java_version(runtime_prop_value_1);
        int hs_version1 = JavaVersionAccess::get_hotspot_version(vm_prop_value_1);
        EXPECT_EQ(8, java_version1.major);
        EXPECT_EQ(292, java_version1.update);
        EXPECT_EQ(8, hs_version1);

        JavaFullVersion java_version2 = JavaVersionAccess::get_java_version(runtime_prop_value_2);
        int hs_version2 = JavaVersionAccess::get_hotspot_version(vm_prop_value_2);
        EXPECT_EQ(8, java_version2.major);
        EXPECT_EQ(292, java_version2.update);
        EXPECT_EQ(8, hs_version2);
    }

    TEST(JavaVersionAccess, testJavaVersionAccess_hs_11) {
        char runtime_prop_value_1[] = "11.0.25";
        char vm_prop_value_1[] = "11.0.25+10";

        JavaFullVersion java_version1 = JavaVersionAccess::get_java_version(runtime_prop_value_1);
        int hs_version1 = JavaVersionAccess::get_hotspot_version(vm_prop_value_1);
        EXPECT_EQ(11, java_version1.major);
        EXPECT_EQ(25, java_version1.update);
        EXPECT_EQ(11, hs_version1);
    }

    TEST(JavaVersionAccess, testJavaVersionAccess_hs_default) {
        char runtime_prop_value_1[] = "3.11.25x_10";
        char vm_prop_value_1[] = "3.11.25x_10";

        JavaFullVersion java_version1 = JavaVersionAccess::get_java_version(runtime_prop_value_1);
        int hs_version1 = JavaVersionAccess::get_hotspot_version(vm_prop_value_1);
        EXPECT_EQ(9, java_version1.major);
        EXPECT_EQ(25, java_version1.update);
        EXPECT_EQ(9, hs_version1);
    }

    TEST(JavaVersionAccess, testJavaVersionAccess_hs_24) {
        char runtime_prop_value_1[] = "24+36-FR";
        char vm_prop_value_1[] = "24+36-FR";

        JavaFullVersion java_version1 = JavaVersionAccess::get_java_version(runtime_prop_value_1);
        int hs_version1 = JavaVersionAccess::get_hotspot_version(vm_prop_value_1);
        EXPECT_EQ(24, java_version1.major);
        EXPECT_EQ(0, java_version1.update);
        EXPECT_EQ(24, hs_version1);
    }

#ifdef DEBUG
// UnwindFailures is a debug-only feature
    TEST(UnwindFailures, BasicFunctionality) {
      UnwindFailures failures;

      // Test recording failures
      EXPECT_EQ(0, failures.count("test_stub1"));
      failures.record(UNWIND_FAILURE_STUB, "test_stub1");
      EXPECT_EQ(1, failures.count("test_stub1"));

      failures.record(UNWIND_FAILURE_COMPILED, "test_stub1");
      EXPECT_EQ(1, failures.count("test_stub1", UNWIND_FAILURE_STUB));
      EXPECT_EQ(1, failures.count("test_stub1", UNWIND_FAILURE_COMPILED));
      EXPECT_EQ(2, failures.count("test_stub1"));

      // Test different stubs
      EXPECT_EQ(0, failures.count("test_stub2"));
      failures.record(UNWIND_FAILURE_STUB, "test_stub2");
      EXPECT_EQ(2, failures.count("test_stub1"));
      EXPECT_EQ(1, failures.count("test_stub2"));

      // Test reset
      failures.clear();
      EXPECT_TRUE(failures.empty());
      EXPECT_EQ(0, failures.count("test_stub1"));
      EXPECT_EQ(0, failures.count("test_stub2"));
    }

    TEST(UnwindFailures, HashCollisions) {
      UnwindFailures failures;

      // Test multiple entries that might collide
      for (int i = 0; i < 100; i++) {
        char name[32];
        snprintf(name, sizeof(name), "stub_%d", i);
        EXPECT_EQ(0, failures.count(name));
        failures.record(UNWIND_FAILURE_STUB, name);
        EXPECT_EQ(1, failures.count(name));
      }

      // Verify counts are correct
      for (int i = 0; i < 100; i++) {
        char name[32];
        snprintf(name, sizeof(name), "stub_%d", i);
        EXPECT_EQ(1, failures.count(name));
      }
    }

    TEST(UnwindFailures, SwapEmptyInstances) {
      UnwindFailures failures1;
      UnwindFailures failures2;

      // Verify both instances are empty
      EXPECT_TRUE(failures1.empty());
      EXPECT_TRUE(failures2.empty());

      // Swap the empty instances
      failures1.swap(failures2);

      // Verify both instances are still empty after swap
      EXPECT_TRUE(failures1.empty());
      EXPECT_TRUE(failures2.empty());

      // Add some data to failures1
      failures1.record(UNWIND_FAILURE_STUB, "test_stub1");
      EXPECT_FALSE(failures1.empty());
      EXPECT_TRUE(failures2.empty());

      // Swap again
      failures1.swap(failures2);

      // Verify data moved correctly
      EXPECT_TRUE(failures1.empty());
      EXPECT_FALSE(failures2.empty());
      EXPECT_EQ(1, failures2.count("test_stub1"));
    }

    TEST(UnwindStats, CollectAndReset) {
      // Record some failures
      UnwindFailures failures;
      failures.record(UNWIND_FAILURE_STUB, "test_stub1");
      failures.record(UNWIND_FAILURE_STUB, "test_stub2");
      UnwindStats::recordFailures(failures);

      // Collect and reset
      UnwindFailures result;
      UnwindStats::collectAndReset(result);

      // Verify the result contains the recorded failures
      EXPECT_EQ(1, result.count("test_stub1"));
      EXPECT_EQ(1, result.count("test_stub2"));

      // Verify the stats are reset
      UnwindFailures empty_result;
      UnwindStats::collectAndReset(empty_result);
      EXPECT_TRUE(empty_result.empty());
    }

    TEST(UnwindStatsTest, ThreadSafety) {
      UnwindStats::reset();

      const int numThreads = 4;
      const int iterations = 10000;
      std::thread threads[numThreads];

      fprintf(stderr, "Starting %d threads with %d iterations each\n", numThreads, iterations);
      // Each thread records failures for different stubs
      for (int i = 0; i < numThreads; i++) {
        threads[i] = std::thread([i, iterations]() {
          UnwindFailures failures; // per-thread instance
          char name[32];
          snprintf(name, sizeof(name), "thread_%d_stub", i);
          for (int j = 0; j < iterations; j++) {
            failures.record(UNWIND_FAILURE_STUB, name);
          }
          // record the thread-stats
          UnwindStats::recordFailures(failures);
        });
      }

      fprintf(stderr, "Waiting for threads to finish\n");
      // Wait for all threads
      for (int i = 0; i < numThreads; i++) {
        threads[i].join();
      }

      fprintf(stderr, "All threads finished\n");
      fprintf(stderr, "Verifying counts\n");

      UnwindFailures result;
      UnwindStats::collectAndReset(result);
      // Verify counts
      u64 globalCount = 0;
      for (int i = 0; i < numThreads; i++) {
        char name[32];
        snprintf(name, sizeof(name), "thread_%d_stub", i);
        // due to expected concurrency issues some failures may not be counted
        // failure recording prefers dropping the failure over blocking on the lock
        u64 count = result.count(name);
        EXPECT_TRUE(count <= iterations);
        globalCount += count;
      }
      EXPECT_TRUE(globalCount > 0);
    }
#endif // DEBUG

    // Deterministic regression for the CriticalSection::_thread_ptr capture fix.
    //
    // Bug: the old destructor re-fetched current() at destruction time.
    // If TLS was cleared between the ctor and dtor (e.g. release() called inside
    // the CS scope as it was in the old onThreadEnd), the re-fetch returned nullptr
    // and exitCriticalSection() was silently skipped, leaving _in_critical_section
    // stuck true so no subsequent CS could enter on that ProfiledThread.
    //
    // Fix: the ctor captures _thread_ptr once; the dtor uses that pointer regardless
    // of TLS state at destruction time.
    //
    // This test exercises the exact race window by calling clearCurrentThreadTLS()
    // inside a live CriticalSection scope, then verifying the flag is cleared.
    // Without the fix tryEnterCriticalSection() returns false (exit 5).
    // fork() is unsupported under TSan: the child inherits shadow memory in an
    // inconsistent state and crashes before any TSan report can be written.
    #if !defined(TSAN_ENABLED)
    TEST(ProfiledThreadTeardown, CriticalSectionExitsEvenAfterTLSCleared) {
        pid_t pid = fork();
        ASSERT_NE(-1, pid);

        if (pid == 0) {
            // ---- child process (fork isolates TLS from other tests) ----
            ProfiledThread* pt = ProfiledThread::initCurrentThread();
            if (pt == nullptr) _exit(2);

            // Baseline: entering critical section works.
            if (!pt->tryEnterCriticalSection()) _exit(3);
            pt->exitCriticalSection();

            // Simulate the race: CriticalSection is constructed while TLS is valid
            // (so _thread_ptr is captured), then TLS is cleared before the dtor runs.
            {
                CriticalSection cs;
                if (!cs.entered()) _exit(4);
                // Mimics the moment inside release() after pthread_setspecific(NULL).
                ProfiledThread::clearCurrentThreadTLS();
            } // dtor: old code → re-fetch nullptr → skip exit → _in_critical_section stuck
              //        new code → _thread_ptr captured at ctor → exitCriticalSection called

            // _in_critical_section must be false; if the bug is present this fails.
            if (!pt->tryEnterCriticalSection()) _exit(5);
            pt->exitCriticalSection();

            _exit(0); // destructor is private; OS reclaims memory on exit.
        }

        // ---- parent: reap child and check exit code ----
        int status = 0;
        ASSERT_NE(-1, waitpid(pid, &status, 0));
        ASSERT_TRUE(WIFEXITED(status)) << "child crashed (signal " << WTERMSIG(status) << ")";
        ASSERT_EQ(0, WEXITSTATUS(status)) << "child exited with code " << WEXITSTATUS(status);
    }
    #endif // !TSAN_ENABLED

    int main(int argc, char **argv) {
      ::testing::InitGoogleTest(&argc, argv);
      return RUN_ALL_TESTS();
    }
