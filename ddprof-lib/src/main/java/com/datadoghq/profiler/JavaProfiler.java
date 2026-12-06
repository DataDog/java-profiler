/*
 * Copyright 2018 Andrei Pangin
 * Copyright 2026, Datadog, Inc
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

package com.datadoghq.profiler;

import java.io.IOException;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import java.lang.invoke.MethodType;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.file.Path;
import java.util.HashMap;
import java.util.Map;
import java.util.function.IntPredicate;

/**
 * Java API for in-process profiling. Serves as a wrapper around java-profiler native library. This
 * class is a singleton. The first call to {@link #getInstance()} initiates loading of
 * libjavaProfiler.so.
 */
public final class JavaProfiler {
  static final class TSCFrequencyHolder {
    /** TSC frequency required to convert ticks into seconds */
    static final long FREQUENCY = tscFrequency0();
  }

  private static JavaProfiler instance;

  // Exact primitive invocation avoids reflection's varargs allocation on blocking hooks.
  // A missing method means the runtime predates virtual threads.
  private static final MethodHandle IS_VIRTUAL = resolveIsVirtual();

  private static MethodHandle resolveIsVirtual() {
    try {
      return MethodHandles.publicLookup()
          .findVirtual(Thread.class, "isVirtual", MethodType.methodType(boolean.class));
    } catch (NoSuchMethodException e) {
      return null;
    } catch (IllegalAccessException e) {
      throw new ExceptionInInitializerError(e);
    }
  }

  private static boolean isVirtualThread(Thread thread) {
    if (IS_VIRTUAL == null) {
      return false;
    }
    try {
      return (boolean) IS_VIRTUAL.invokeExact(thread);
    } catch (Throwable error) {
      throw new IllegalStateException(
          "Cannot determine whether the blocking thread is virtual", error);
    }
  }

  // Process-wide value->(encoding, utf8) cache for the all-native context write path
  // (setTraceContext / setContextValue). See ContextValueCache. One instance on the singleton.
  private final ContextValueCache contextValueCache = new ContextValueCache();

  // Number of custom attribute slots on the all-native path. Must equal the native
  // DD_TAGS_CAPACITY (context.h); kept as a literal (not derived via JNI) because it bounds
  // array-slot checks that can run before the native library is loaded. Drift from the native
  // value is caught at test time by MaxContextSlotsTest via maxContextSlots0().
  static final int MAX_CONTEXT_SLOTS = 10;

  private JavaProfiler() {}

  /**
   * Get a {@linkplain JavaProfiler} instance backed by the bundled native library and using the
   * default temp directory as the scratch where the bundled library will be exploded before
   * linking.
   *
   * <p>When this class loader already holds the instance, it is returned unchanged whatever its
   * monitor-event ownership is. Otherwise this initializes with {@code Object.wait} delegation
   * disabled, which fails if the native profiler was already initialized with delegation enabled
   * (for example by another class loader).
   *
   * @throws IOException if the native library cannot be loaded
   * @throws IllegalStateException if the native profiler was initialized with delegation enabled
   */
  public static JavaProfiler getInstance() throws IOException {
    return getInstance(null, null);
  }

  /**
   * Get a {@linkplain JavaProfiler} instance backed by the bundled native library and using the
   * given directory as the scratch where the bundled library will be exploded before linking.
   *
   * <p>When this class loader already holds the instance, it is returned unchanged whatever its
   * monitor-event ownership is. Otherwise this initializes with {@code Object.wait} delegation
   * disabled, which fails if the native profiler was already initialized with delegation enabled
   * (for example by another class loader).
   *
   * @param scratchDir directory where the bundled library will be exploded before linking
   * @throws IOException if the native library cannot be loaded
   * @throws IllegalStateException if the native profiler was initialized with delegation enabled
   */
  public static JavaProfiler getInstance(String scratchDir) throws IOException {
    return getInstance(null, scratchDir);
  }

  /**
   * Get a {@linkplain JavaProfiler} instance backed by the given native library and using the given
   * directory as the scratch where the bundled library will be exploded before linking.
   *
   * <p>When this class loader already holds the instance, it is returned unchanged whatever its
   * monitor-event ownership is. Otherwise this initializes with {@code Object.wait} delegation
   * disabled, which fails if the native profiler was already initialized with delegation enabled
   * (for example by another class loader).
   *
   * @param libLocation the path to the native library to be used instead of the bundled one
   * @param scratchDir directory where the bundled library will be exploded before linking; ignored
   *     when 'libLocation' is {@literal null}
   * @throws IOException if the native library cannot be loaded
   * @throws IllegalStateException if the native profiler was initialized with delegation enabled
   */
  public static synchronized JavaProfiler getInstance(String libLocation, String scratchDir)
      throws IOException {
    // No preference expressed: an already-initialized singleton is acceptable as-is.
    if (instance != null) {
      return instance;
    }
    // 'false' is the default for the *first* initialization only.
    return getInstance(libLocation, scratchDir, false);
  }

  /**
   * Get a {@linkplain JavaProfiler} instance with explicit monitor-event ownership.
   *
   * <p>The first successful native bridge initialization fixes this process-wide setting because
   * the native profiler is a singleton. This may occur during {@code -agentpath} startup before
   * this method is called. When delegation is enabled, Java instrumentation owns {@code
   * Object.wait} TaskBlock intervals and native JVMTI wait callbacks are suppressed; native JVMTI
   * callbacks continue to own synchronized monitor contention. Ownership is preserved independently
   * of whether the JVM provides native monitor-event capability.
   *
   * @param libLocation the path to the native library to use, or {@literal null} for the bundled
   *     library
   * @param scratchDir directory where the bundled library will be exploded before linking
   * @param delegateMonitorWaitEvents whether Java instrumentation owns {@code Object.wait}
   *     intervals
   * @return the process-wide profiler instance
   * @throws IOException if the native library cannot be loaded
   * @throws IllegalStateException if monitor ownership conflicts with an earlier native bridge
   *     initialization
   */
  public static synchronized JavaProfiler getInstance(
      String libLocation, String scratchDir, boolean delegateMonitorWaitEvents) throws IOException {
    if (instance != null) {
      if (monitorWaitEventsDelegated0() != delegateMonitorWaitEvents) {
        // Keep this message identical to the one javaApi.cpp's init0 throws for the
        // analogous native-bridge conflict; there is no shared constant across the
        // JNI boundary, so both call sites must be updated together.
        throw new IllegalStateException(
            "Monitor-event ownership conflicts with the profiler's "
                + "process-wide initialization");
      }
      return instance;
    }

    JavaProfiler profiler = new JavaProfiler();
    LibraryLoader.Result result =
        LibraryLoader.builder().withLibraryLocation(libLocation).withScratchDir(scratchDir).load();
    if (!result.succeeded) {
      throw new IOException("Failed to load Datadog Java profiler library", result.error);
    }
    if (isVirtualThread(Thread.currentThread())) {
      throw new IOException("Cannot initialize profiler on a virtual thread");
    }

    init0(delegateMonitorWaitEvents);

    instance = profiler;

    String maxArenaValue = System.getProperty("ddprof.debug.malloc_arena_max");
    if (maxArenaValue != null) {
      try {
        mallocArenaMax0(Integer.parseInt(maxArenaValue));
      } catch (NumberFormatException e) {
        System.out.println(
            "[WARN] Invalid value for ddprof.debug.malloc_arena_max: "
                + maxArenaValue
                + ". Expecting an integer.");
      }
    }

    return profiler;
  }

  /**
   * Reports whether Java instrumentation owns {@code Object.wait} TaskBlock intervals instead of
   * native JVMTI {@code MonitorWait} and {@code MonitorWaited} callbacks. Synchronized-monitor
   * contention remains owned by native JVMTI callbacks. This reports the process-wide ownership
   * selected during bridge initialization, independently of native monitor-event capability.
   *
   * @return {@code true} when {@code Object.wait} handling is delegated to Java instrumentation
   */
  public boolean isMonitorWaitEventsDelegated() {
    return monitorWaitEventsDelegated0();
  }

  /**
   * Stop profiling (without dumping results)
   *
   * @throws IllegalStateException If profiler is not running
   */
  public void stop() throws IllegalStateException {
    stop0();
  }

  /**
   * Get the number of samples collected during the profiling session
   *
   * @return Number of samples
   */
  public static native long getSamples();

  /**
   * Get profiler agent version, e.g. "1.0"
   *
   * @return Version string
   */
  public String getVersion() {
    try {
      return execute0("version");
    } catch (IOException e) {
      throw new IllegalStateException(e);
    }
  }

  public String getStatus() {
    return getStatus0();
  }

  /**
   * Execute an agent-compatible profiling command - the comma-separated list of arguments described
   * in arguments.cpp
   *
   * @param command Profiling command
   * @return The command result
   * @throws IllegalArgumentException If failed to parse the command
   * @throws IOException If failed to create output file
   */
  public String execute(String command)
      throws IllegalArgumentException, IllegalStateException, IOException {
    if (command == null) {
      throw new NullPointerException();
    }
    String result = execute0(command);
    // A fresh 'start' (ACTION_START) resets the native context-value Dictionary
    // (StringDictionary::clearAll), reassigning encodings. The native side sets a flag when it
    // does so; consume it here and drop the value cache so no stale encoding from the prior
    // session is reused. Driven by the already-parsed native action — no command re-parsing.
    // See ContextValueCache and Profiler::start.
    if (consumeContextDictionaryReset0()) {
      contextValueCache.clear();
    }
    return result;
  }

  /** Records the completion of the trace root */
  public boolean recordTraceRoot(
      long rootSpanId, String endpoint, String operation, int sizeLimit) {
    return recordTrace0(rootSpanId, endpoint, operation, sizeLimit);
  }

  /** Records the completion of the trace root */
  @Deprecated
  public boolean recordTraceRoot(long rootSpanId, String endpoint, int sizeLimit) {
    return recordTrace0(rootSpanId, endpoint, null, sizeLimit);
  }

  /**
   * Add the given thread to the set of profiled threads. 'filter' option must be enabled to use
   * this method.
   */
  public void addThread() {
    filterThreadAdd0();
  }

  /**
   * Remove the given thread to the set of profiled threads. 'filter' option must be enabled to use
   * this method.
   */
  public void removeThread() {
    filterThreadRemove0();
  }

  // ---- All-native context write API (OTEP #4947) --------------------------------------------
  // Each of these resolves the current carrier's OTEP record inside a single JNI call per
  // operation, so they are race-free under virtual-thread migration.

  /**
   * Combined per-scope-activation write: full trace/span context plus up to two span-derived
   * attributes (e.g. operation and resource name), in one native call. A negative {@code slotN} (or
   * {@code null}/oversized {@code vN}) skips that attribute. Custom slots are reset first, so this
   * establishes a fresh per-span attribute set.
   *
   * @param rootSpanId the local root span ID
   * @param spanId the current span ID
   * @param traceIdHigh upper 64 bits of the 128-bit trace ID
   * @param traceIdLow lower 64 bits of the 128-bit trace ID
   * @param slot0 first custom attribute slot index in {@code [0, MAX_CONTEXT_SLOTS)}, or negative
   *     to skip this attribute
   * @param v0 value for {@code slot0}; {@code null} or oversized also skips
   * @param slot1 second custom attribute slot index in {@code [0, MAX_CONTEXT_SLOTS)}, or negative
   *     to skip this attribute
   * @param v1 value for {@code v1}; {@code null} or oversized also skips
   * @throws IllegalArgumentException if {@code spanId} is 0 — this is the activation path and
   *     requires a real span; to clear the context use {@link #clearTraceContext()} — or if a
   *     non-negative {@code slotN} is {@code >= MAX_CONTEXT_SLOTS} (out of range)
   */
  public void setTraceContext(
      long rootSpanId,
      long spanId,
      long traceIdHigh,
      long traceIdLow,
      int slot0,
      CharSequence v0,
      int slot1,
      CharSequence v1) {
    if (spanId == 0) {
      throw new IllegalArgumentException(
          "spanId must be non-zero; use clearTraceContext() to clear the trace context");
    }
    requireActivationSlot(slot0);
    requireActivationSlot(slot1);
    ContextValueCache.Entry e0 = resolveContextValue(slot0, v0);
    ContextValueCache.Entry e1 = resolveContextValue(slot1, v1);
    setTraceContext0(
        rootSpanId,
        spanId,
        traceIdHigh,
        traceIdLow,
        e0 == null ? -1 : slot0,
        e0 == null ? 0 : e0.encoding,
        e0 == null ? null : e0.utf8,
        e1 == null ? -1 : slot1,
        e1 == null ? 0 : e1.encoding,
        e1 == null ? null : e1.utf8);
  }

  /** Clears the trace context on span deactivation. */
  public void clearTraceContext() {
    clearTraceContext0();
  }

  /**
   * Sets a single custom attribute (sporadic instrumentation-driven attributes such as {@code
   * http.route}). Returns false — a normal "not applied" signal, not an error — if the value is
   * null, its UTF-8 exceeds 255 bytes, or the native Dictionary is full; on such a failure the slot
   * is cleared. An out-of-range {@code slot}, by contrast, is a caller programming error and
   * throws.
   *
   * @param slot custom attribute slot index in {@code [0, MAX_CONTEXT_SLOTS)}
   * @param value the attribute value; {@code null} clears the slot
   * @return true if the value was written; false if it was null, oversized, or the Dictionary is
   *     full
   * @throws IllegalArgumentException if {@code slot} is out of range
   */
  public boolean setContextValue(int slot, String value) {
    requireValidSlot(slot);
    ContextValueCache.Entry e = value == null ? null : contextValueCache.resolve(value);
    if (e == null) {
      clearContextValue0(slot);
      return false;
    }
    return setContextValue0(slot, e.encoding, e.utf8);
  }

  /**
   * Clears a single custom attribute slot on the native path.
   *
   * @param slot custom attribute slot index in {@code [0, MAX_CONTEXT_SLOTS)}
   * @throws IllegalArgumentException if {@code slot} is out of range
   */
  public void clearContextValue(int slot) {
    requireValidSlot(slot);
    clearContextValue0(slot);
  }

  /**
   * Copies the current thread's custom-attribute sidecar tag encodings into {@code out} (index =
   * slot), reading the native record directly. Observes encodings written through the all-native
   * {@link #setContextValue} path. Introspection / test use; entries beyond {@code
   * MAX_CONTEXT_SLOTS} are left untouched.
   */
  public void copyContextTags(int[] out) {
    copyContextTags0(out);
  }

  // A negative activation slot is the documented "skip this attribute" sentinel (normal control
  // flow); a non-negative slot must be a valid index. An out-of-range (>= MAX_CONTEXT_SLOTS) slot
  // is a caller programming error, not a skip, so it fails loudly.
  private static void requireActivationSlot(int slot) {
    if (slot >= MAX_CONTEXT_SLOTS) {
      throw new IllegalArgumentException(
          "slot " + slot + " out of range [0, " + MAX_CONTEXT_SLOTS + ")");
    }
  }

  // Requires a valid custom-attribute slot index. Unlike the activation path, there is no
  // negative "skip" sentinel here, so any out-of-range slot is a programming error.
  private static void requireValidSlot(int slot) {
    if (slot < 0 || slot >= MAX_CONTEXT_SLOTS) {
      throw new IllegalArgumentException(
          "slot " + slot + " out of range [0, " + MAX_CONTEXT_SLOTS + ")");
    }
  }

  // Resolves an activation attribute for setTraceContext; null (skip) if the slot is negative
  // (skip sentinel), the value is null, or the value cannot be represented (oversized / Dictionary
  // full). A non-negative out-of-range slot is rejected earlier by requireActivationSlot, so it
  // never reaches here and never registers the value in the permanent native Dictionary.
  private ContextValueCache.Entry resolveContextValue(int slot, CharSequence value) {
    if (slot < 0 || value == null) {
      return null;
    }
    return contextValueCache.resolve(value);
  }

  /**
   * Dumps the JFR recording at the provided path
   *
   * @param recording the path to the recording
   * @throws NullPointerException if recording is null
   */
  public void dump(Path recording) {
    dump0(recording.toAbsolutePath().toString());
  }

  /**
   * Records a datadog.ProfilerSetting event with no unit
   *
   * @param name the name
   * @param value the value
   */
  public void recordSetting(String name, String value) {
    recordSetting(name, value, "");
  }

  /**
   * Records a datadog.ProfilerSetting event
   *
   * @param name the name
   * @param value the value
   * @param unit the unit
   */
  public void recordSetting(String name, String value, String unit) {
    recordSettingEvent0(name, value, unit);
  }

  /** Scales the ticks to milliseconds and applies a threshold */
  public boolean isThresholdExceeded(long thresholdMillis, long startTicks, long endTicks) {
    return endTicks - startTicks > thresholdMillis * TSCFrequencyHolder.FREQUENCY / 1000;
  }

  /**
   * Records when queueing ended
   *
   * @param task the name of the enqueue task
   * @param scheduler the name of the thread-pool or executor scheduling the task
   * @param origin the thread the task was submitted on
   */
  public void recordQueueTime(
      long startTicks,
      long endTicks,
      Class<?> task,
      Class<?> scheduler,
      Class<?> queueType,
      int queueLength,
      Thread origin) {
    recordQueueEnd0(
        startTicks,
        endTicks,
        task.getName(),
        scheduler.getName(),
        origin,
        queueType.getName(),
        queueLength);
  }

  /**
   * Internal hook called before {@code LockSupport.park}. Park-specific TaskBlock production is
   * intentionally separate from the public paired API.
   *
   * @return {@code true} when this call owns a park interval that must be closed
   */
  boolean parkEnter() {
    Thread thread = Thread.currentThread();
    return parkEnter0(thread, isVirtualThread(thread));
  }

  /**
   * Internal hook called after {@code LockSupport.park}. Clears the parked flag. {@code blocker}
   * and {@code unblockingSpanId} are reserved for park instrumentation.
   */
  void parkExit(long blocker, long unblockingSpanId) {
    Thread thread = Thread.currentThread();
    parkExit0(thread, isVirtualThread(thread), blocker, unblockingSpanId);
  }

  /**
   * Internal hook called on a virtual thread after {@code LockSupport.park} returned. The caller
   * times the park with {@link System#nanoTime()}, because the thread may have unmounted and moved
   * to another carrier. The event is attributed to the virtual thread, not to its carrier. Returns
   * {@code false} without a native call on a platform thread or a JDK without virtual threads. The
   * recorded thread name keeps at most its first 128 UTF-16 units.
   *
   * @param elapsedNanos park duration measured by the caller
   * @param blocker stable identifier describing the blocking resource, or {@code 0}
   * @param unblockingSpanId span responsible for unblocking the interval, or {@code 0}
   * @return {@code true} when a {@code TaskBlock} event was recorded
   */
  boolean virtualParkExit(long elapsedNanos, long blocker, long unblockingSpanId) {
    Thread thread = Thread.currentThread();
    if (!isVirtualThread(thread)) {
      return false;
    }
    return virtualParkExit0(
        thread, thread.getId(), thread.getName(), elapsedNanos, blocker, unblockingSpanId);
  }

  /** TaskBlock state of a {@code synchronized} contention wait ({@code MONITOR_WAIT}). */
  static final int TASK_BLOCK_MONITOR = 3;

  /** TaskBlock state of a {@code LockSupport.park*} wait ({@code CONDVAR_WAIT}). */
  static final int TASK_BLOCK_PARK = 4;

  /** TaskBlock state of an {@code Object.wait} ({@code OBJECT_WAIT}). */
  static final int TASK_BLOCK_OBJECT_WAIT = 5;

  /** TaskBlock state of a {@code Thread.sleep} ({@code SLEEPING}). */
  static final int TASK_BLOCK_SLEEP = 7;

  /** TaskBlock state of a blocking I/O wait ({@code IO_WAIT}). */
  static final int TASK_BLOCK_IO = 10;

  /**
   * Records a {@code TaskBlock} for a wait of the current thread that ran inside a trace context,
   * with the logical task ids that critical-path analysis joins on. Such waits never get an owned
   * TaskBlock, because the wall-clock sampler already samples them; this hook adds the interval and
   * the ids and leaves sampling alone. Records nothing unless the profiler runs with {@code
   * cpa=true} and the current thread has a span, so an untraced wait is never reported twice. The
   * caller times the wait with {@link System#nanoTime()}: on a virtual thread the carrier may have
   * changed, and the event is attributed to the virtual thread, not to its carrier.
   *
   * @param state one of the {@code TASK_BLOCK_*} states; any other value records nothing
   * @param elapsedNanos wait duration measured by the caller; waits under 1 ms record nothing
   * @param blocker stable identifier describing the blocking resource, or {@code 0}
   * @param unblockingSpanId span that ended the wait, or {@code 0}
   * @param blockedTaskId logical task of the waiting thread, or {@code 0}
   * @param unblockingTaskId logical task of the same trace that ended the wait; {@code 0} when none
   *     did (timeout, interrupt, or the task woke itself), {@code -1} when a thread outside the
   *     trace ended it. The value is stored as a signed 32-bit field
   * @return {@code true} when a {@code TaskBlock} event was recorded
   */
  boolean recordTracedTaskBlock(
      int state,
      long elapsedNanos,
      long blocker,
      long unblockingSpanId,
      int blockedTaskId,
      int unblockingTaskId) {
    Thread thread = Thread.currentThread();
    boolean virtual = isVirtualThread(thread);
    return recordTracedTaskBlock0(
        thread,
        virtual,
        virtual ? thread.getId() : 0L,
        virtual ? thread.getName() : null,
        state,
        elapsedNanos,
        blocker,
        unblockingSpanId,
        blockedTaskId,
        unblockingTaskId);
  }

  /**
   * Internal hook marking the current platform thread as entering an explicitly instrumented
   * blocked interval. The public paired API is {@link #beginTaskBlock()}.
   *
   * @param state native {@code OSThreadState} value for the blocked interval; currently {@code
   *     SLEEPING} and {@code OBJECT_WAIT} are armed
   * @return an opaque token to pass to {@link #blockExit(long, long, long)}, or 0 if no state was
   *     armed
   */
  long blockEnter(int state) {
    Thread thread = Thread.currentThread();
    return blockEnter0(isVirtualThread(thread), state);
  }

  /**
   * Clears a blocked interval previously armed by {@link #blockEnter(int)} and records its {@code
   * TaskBlock} event when it satisfies the profiler's eligibility rules.
   *
   * @param blocker stable identifier describing the blocking resource, or {@code 0}
   * @param unblockingSpanId span responsible for unblocking the interval, or {@code 0}
   */
  void blockExit(long token, long blocker, long unblockingSpanId) {
    Thread thread = Thread.currentThread();
    blockExit0(isVirtualThread(thread), token, blocker, unblockingSpanId);
  }

  // ---- Critical-path analysis (CPA) PoC hooks -------------------------------------------------
  // Package-private: reached by tracers through a bridge class in this package. None of them
  // writes JFR data or counts a thread unless the profiler was started with "cpa=true".

  /** datadog.LogicalEdge kind: the source task forked the target task. */
  static final byte EDGE_FORK = 1;

  /** datadog.LogicalEdge kind: the target task's single input completed. */
  static final byte EDGE_COMPLETE = 2;

  /** datadog.LogicalEdge kind: one of the target task's inputs, all of which it waits for. */
  static final byte EDGE_JOIN_AND = 3;

  /** datadog.LogicalEdge kind: one of the target task's inputs, the first of which releases it. */
  static final byte EDGE_JOIN_OR = 4;

  /** datadog.LogicalTask flag: the event spans the root task's lifetime, not an active segment. */
  static final byte FLAG_ANCHOR = 1;

  /** datadog.LogicalTask flag: {@code readyTime} is valid; consumers ignore it when unset. */
  static final byte FLAG_READY_KNOWN = 2;

  /**
   * datadog.LogicalTask flag, on an anchor: the tracer's event budget refused events of the trace,
   * so its task graph is incomplete.
   */
  static final byte FLAG_BUDGET_EXHAUSTED = 4;

  /**
   * datadog.LogicalTask flag, on a segment of the root task: the tracer ran it in a context that
   * names no task of the trace and credited it to the root by fallback.
   */
  static final byte FLAG_ROOT_FALLBACK = 8;

  /**
   * datadog.LogicalTask flag, on a segment of a summary task of remote calls: the event spans a
   * window in which a remote call was outstanding, not time the task was busy.
   */
  static final byte FLAG_OUTSTANDING_WINDOW = 16;

  /**
   * Sets the logical task id written as {@code taskId} on this thread's CPU and wall-clock samples
   * while its trace context is set. The caller resets it to 0 when the task ends.
   *
   * @param taskId logical task id, 0 for none
   */
  void setCurrentTaskId(int taskId) {
    setCurrentTaskId0(taskId);
  }

  // Read by admitCpaWait on the waiting thread; null admits no wait.
  private static volatile IntPredicate cpaWaitAdmission;

  /**
   * Records the monitor and {@code Object.wait} waits (1 ms or more) of a {@link #setCurrentTaskId}
   * task as traced TaskBlocks once {@code admission} (null: none) accepts its id on the waiting
   * thread; it must not block or throw. Returns {@code false} if the native callback failed.
   */
  boolean setCpaWaitAdmission(IntPredicate admission) {
    cpaWaitAdmission = admission;
    return setCpaWaitAdmission0(admission != null);
  }

  // Called by the native monitor callbacks on the waiting thread.
  private static boolean admitCpaWait(int taskId) {
    IntPredicate admission = cpaWaitAdmission;
    try {
      return admission != null && admission.test(taskId);
    } catch (Throwable t) {
      return false;
    }
  }

  /**
   * Adds to the {@code cpa_unpark_states_refused} counter: unpark targets the tracer's bounded
   * unpark-state map refused. Counters restart with each recording; non-positive deltas are
   * ignored.
   *
   * @param delta refusals since the last call
   */
  void addCpaUnparkStatesRefused(long delta) {
    addCpaUnparkStatesRefused0(delta);
  }

  /**
   * Stops counting the calling thread in the {@code activeCount} of its local root span until the
   * matching {@link #resumeActiveRoot()}, for a thread about to block on other threads of its
   * request. Calls nest: a nested call finds the thread uncounted, unless a context set inside the
   * outer wait counted it again. While uncounted, the thread's own samples carry the count of the
   * root's other threads. A no-op for a thread with no counted root.
   */
  void suspendActiveRoot() {
    suspendActiveRoot0();
  }

  /**
   * Ends the wait of the matching {@link #suspendActiveRoot()}: the outermost one counts the
   * calling thread again on its current local root span, if it still has one. A call without a
   * pending suspend is a no-op.
   */
  void resumeActiveRoot() {
    resumeActiveRoot0();
  }

  /**
   * Records one active segment of a logical task, or with {@link #FLAG_ANCHOR} the root task's
   * lifetime, as a {@code datadog.LogicalTask} event on the calling thread. All times are {@link
   * #getCurrentTicks()} values.
   *
   * @param localRootSpanId local root span the task belongs to
   * @param spanId span active while the task ran
   * @param taskId per-trace logical task id
   * @param taskType stable task kind name; {@code null} is recorded as an empty string
   * @param poolId executor or pool name; {@code null} is recorded as an empty string
   * @param readyTicks when the task became runnable; read only with {@link #FLAG_READY_KNOWN}
   * @param startTicks segment start
   * @param endTicks segment end; an end before {@code startTicks} (ticks read on different CPUs can
   *     disagree) is recorded as {@code startTicks} and counted, never rejected
   * @param flags {@link #FLAG_ANCHOR}, {@link #FLAG_READY_KNOWN}, {@link #FLAG_BUDGET_EXHAUSTED},
   *     {@link #FLAG_ROOT_FALLBACK} and {@link #FLAG_OUTSTANDING_WINDOW}, or 0
   * @throws IllegalArgumentException if {@code flags} has any other bit set
   */
  void recordLogicalTask(
      long localRootSpanId,
      long spanId,
      int taskId,
      String taskType,
      String poolId,
      long readyTicks,
      long startTicks,
      long endTicks,
      byte flags) {
    if ((flags
            & ~(FLAG_ANCHOR
                | FLAG_READY_KNOWN
                | FLAG_BUDGET_EXHAUSTED
                | FLAG_ROOT_FALLBACK
                | FLAG_OUTSTANDING_WINDOW))
        != 0) {
      throw new IllegalArgumentException("invalid logical task flags");
    }
    recordLogicalTask0(
        localRootSpanId,
        spanId,
        taskId,
        taskType == null ? "" : taskType,
        poolId == null ? "" : poolId,
        readyTicks,
        startTicks,
        endTicks,
        flags);
  }

  /**
   * Records a {@code datadog.LogicalEdge} event stamped with the current ticks.
   *
   * @param localRootSpanId local root span both tasks belong to
   * @param fromTaskId source task id, 0 for an external, unsampled or already-completed input
   * @param toTaskId target task id
   * @param kind one of {@link #EDGE_FORK}, {@link #EDGE_COMPLETE}, {@link #EDGE_JOIN_AND}, {@link
   *     #EDGE_JOIN_OR}
   * @throws IllegalArgumentException if {@code kind} is not one of those values
   */
  void recordLogicalEdge(long localRootSpanId, int fromTaskId, int toTaskId, byte kind) {
    if (kind < EDGE_FORK || kind > EDGE_JOIN_OR) {
      throw new IllegalArgumentException("invalid logical edge kind");
    }
    recordLogicalEdge0(localRootSpanId, fromTaskId, toTaskId, kind);
  }

  /**
   * Records a {@code datadog.LogicalEdge} event stamped with the current ticks, for an input that
   * the calling thread has just completed: the event names the calling thread as its {@code
   * completerThread}. A virtual thread is named by its carrier platform thread.
   *
   * @throws IllegalArgumentException if {@code kind} is not one of the {@code EDGE_*} values
   * @see #recordLogicalEdge(long, int, int, byte)
   */
  void recordLogicalEdgeByCompleter(long localRootSpanId, int fromTaskId, int toTaskId, byte kind) {
    if (kind < EDGE_FORK || kind > EDGE_JOIN_OR) {
      throw new IllegalArgumentException("invalid logical edge kind");
    }
    recordLogicalEdgeByCompleter0(localRootSpanId, fromTaskId, toTaskId, kind);
  }

  /**
   * Records a {@code datadog.LogicalEdge} event stamped with {@code ticks}, for an edge whose
   * moment is earlier than the call that reports it.
   *
   * @param ticks the edge's time, a {@link #getCurrentTicks()} value; it is not checked against the
   *     current ticks
   * @throws IllegalArgumentException if {@code kind} is not one of the {@code EDGE_*} values or
   *     {@code ticks} is not positive
   * @see #recordLogicalEdge(long, int, int, byte)
   */
  void recordLogicalEdge(
      long localRootSpanId, int fromTaskId, int toTaskId, byte kind, long ticks) {
    if (kind < EDGE_FORK || kind > EDGE_JOIN_OR) {
      throw new IllegalArgumentException("invalid logical edge kind");
    }
    if (ticks <= 0) {
      throw new IllegalArgumentException("invalid logical edge ticks");
    }
    recordLogicalEdgeAt0(localRootSpanId, fromTaskId, toTaskId, kind, ticks);
  }

  /**
   * Begins an explicitly instrumented {@link Thread#sleep(long) sleeping} interval on the current
   * platform thread. The resulting {@code TaskBlock} event is classified as {@code SLEEPING}. The
   * returned token is bound to the current thread and must be passed to {@link #endTaskBlock(long,
   * long, long)}. Call {@code endTaskBlock} in a {@code finally} block so that the interval is
   * closed on every exit path, including exceptions.
   *
   * <p>A thread has at most one active interval. If an interval is still open when this method is
   * called again on the same thread (a nested call, or a previous interval whose {@code
   * endTaskBlock} was never reached), the open interval is discarded without an event and this call
   * proceeds as if no interval were open. A later {@code endTaskBlock} with the discarded token
   * returns {@code false}. The open interval is kept only when this call returns {@code 0} because
   * TaskBlock recording is inactive, the current thread is not classified as a platform thread, the
   * profiler cannot track or verify the current thread, or a trace context is active on the current
   * thread.
   *
   * <p>On non-HotSpot JVMs running JDK 19 or later, no thread is classified as a platform thread,
   * so this method always returns {@code 0} there. On HotSpot, if JNI {@code IsVirtualThread} is
   * unavailable, this method returns {@code 0} and the native profiler counts the failure and emits
   * a one-time warning.
   *
   * @return an opaque token, or {@code 0} when the interval could not be armed or the current
   *     thread is not classified as a platform thread; any non-zero value, including a negative
   *     value, is valid
   */
  public long beginTaskBlock() {
    return beginTaskBlock0(Thread.currentThread());
  }

  /**
   * Ends a blocking interval created by {@link #beginTaskBlock()} and records its {@code TaskBlock}
   * event when it satisfies the profiler's eligibility rules. Lifecycle state is cleared even when
   * no event is recorded.
   *
   * @param token opaque token returned by {@link #beginTaskBlock()}; {@code 0} is the only invalid
   *     sentinel
   * @param blocker stable identifier describing the blocking resource
   * @param unblockingSpanId span responsible for unblocking the interval, or {@code 0}
   * @return {@code true} when an event was recorded; virtual threads always return {@code false}
   */
  public boolean endTaskBlock(long token, long blocker, long unblockingSpanId) {
    return endTaskBlock0(Thread.currentThread(), token, blocker, unblockingSpanId);
  }

  /** Test-only probe of default wall-engine and current platform-thread support. */
  boolean taskBlockSupportedForTest() {
    return taskBlockSupportedForTest0(Thread.currentThread());
  }

  /** Test-only probe of default wall-engine owner tracking, without thread classification. */
  boolean wallRegistryTrackingSupportedForTest() {
    return wallRegistryTrackingSupportedForTest0();
  }

  /** Test-only probe of the native platform-thread classification of the calling thread. */
  boolean platformThreadForTest() {
    return platformThreadForTest0(Thread.currentThread());
  }

  /**
   * Test-only hook exercising {@link #beginTaskBlock0} with an explicit {@code thread}, to cover
   * the rejection path when it does not identify the calling thread.
   */
  long beginTaskBlockForThread(Thread thread) {
    return beginTaskBlock0(thread);
  }

  /**
   * Test-only hook exercising {@link #endTaskBlock0} with an explicit {@code thread}, to cover the
   * rejection path when it does not identify the calling thread.
   */
  boolean endTaskBlockForThread(Thread thread, long token, long blocker, long unblockingSpanId) {
    return endTaskBlock0(thread, token, blocker, unblockingSpanId);
  }

  /** Test-only native timestamps; the lifecycle seam is disabled outside DEBUG builds. */
  static native boolean endTaskBlockAtTicksForTest0(
      Thread thread,
      long token,
      long startTicks,
      long endTicks,
      long blocker,
      long unblockingSpanId);

  /**
   * Get the ticks for the current thread.
   *
   * @return ticks
   */
  public long getCurrentTicks() {
    return currentTicks0();
  }

  /**
   * If the profiler is built in debug mode, returns counters recorded during profile execution.
   * These are for whitebox testing and not intended for production use.
   *
   * @return a map of counters
   */
  public Map<String, Long> getDebugCounters() {
    Map<String, Long> counters = new HashMap<>();
    ByteBuffer buffer = getDebugCounters0().order(ByteOrder.LITTLE_ENDIAN);
    if (buffer.hasRemaining()) {
      String[] names = describeDebugCounters0();
      for (int i = 0; i < names.length && i * 128 < buffer.capacity(); i++) {
        counters.put(names[i], buffer.getLong(i * 128));
      }
    }
    return counters;
  }

  private static native boolean init0(boolean delegateMonitorWaitEvents);

  private native void stop0() throws IllegalStateException;

  private native String execute0(String command)
      throws IllegalArgumentException, IllegalStateException, IOException;

  private static native void filterThreadAdd0();

  private static native void filterThreadRemove0();

  private static native int getTid0();

  private static native boolean monitorWaitEventsDelegated0();

  /**
   * Test seam: returns the calling thread's profiler tid (ProfiledThread::currentTid()), the tid
   * space {@code seedTidTrendSample0} matches against. Unlike the tracker-mutating seams it only
   * reads thread state, so it is compiled unconditionally and works in release builds too. Must be
   * called ON the leaking thread, or the seeded tid will match no tracked instance and no leak tag
   * will be assigned.
   */
  static int getTid() {
    return getTid0();
  }

  private static native boolean recordTrace0(
      long rootSpanId, String endpoint, String operation, int sizeLimit);

  private static native void dump0(String recordingFilePath);

  private static native ByteBuffer getDebugCounters0();

  private static native String[] describeDebugCounters0();

  /**
   * Test seam: the names of the native-memory categories the profiler accounts its own allocations
   * under (NativeMem), in the order {@link #getNativeMemLive0()} reports them.
   */
  static native String[] describeNativeMemCategories0();

  /**
   * Test seam: the profiler's live native memory in bytes per category, read from the always-on
   * gauges at the moment of the call. Works in every build and whether or not a recording is
   * running. Tests reach it via {@code NativeMemTestHooks}.
   */
  static native long[] getNativeMemLive0();

  private static native void recordSettingEvent0(String name, String value, String unit);

  private static native void recordQueueEnd0(
      long startTicks,
      long endTicks,
      String task,
      String scheduler,
      Thread origin,
      String queueType,
      int queueLength);

  private static native boolean parkEnter0(Thread thread, boolean isVirtual);

  private static native void parkExit0(
      Thread thread, boolean isVirtual, long blocker, long unblockingSpanId);

  private static native boolean virtualParkExit0(
      Thread thread,
      long javaThreadId,
      String name,
      long elapsedNanos,
      long blocker,
      long unblockingSpanId);

  private static native boolean recordTracedTaskBlock0(
      Thread thread,
      boolean isVirtual,
      long javaThreadId,
      String name,
      int state,
      long elapsedNanos,
      long blocker,
      long unblockingSpanId,
      int blockedTaskId,
      int unblockingTaskId);

  private static native long blockEnter0(boolean isVirtual, int state);

  private static native void blockExit0(
      boolean isVirtual, long token, long blocker, long unblockingSpanId);

  private static native boolean taskBlockSupportedForTest0(Thread thread);

  private static native boolean wallRegistryTrackingSupportedForTest0();

  private static native boolean platformThreadForTest0(Thread thread);

  private static native long beginTaskBlock0(Thread thread);

  private static native boolean endTaskBlock0(
      Thread thread, long token, long blocker, long unblockingSpanId);

  private static native long currentTicks0();

  private static native void setCurrentTaskId0(int taskId);

  private static native void addCpaUnparkStatesRefused0(long delta);

  private static native boolean setCpaWaitAdmission0(boolean enabled);

  private static native void suspendActiveRoot0();

  private static native void resumeActiveRoot0();

  private static native void recordLogicalTask0(
      long localRootSpanId,
      long spanId,
      int taskId,
      String taskType,
      String poolId,
      long readyTicks,
      long startTicks,
      long endTicks,
      byte flags);

  private static native void recordLogicalEdge0(
      long localRootSpanId, int fromTaskId, int toTaskId, byte kind);

  private static native void recordLogicalEdgeByCompleter0(
      long localRootSpanId, int fromTaskId, int toTaskId, byte kind);

  private static native void recordLogicalEdgeAt0(
      long localRootSpanId, int fromTaskId, int toTaskId, byte kind, long ticks);

  private static native long tscFrequency0();

  private static native void mallocArenaMax0(int max);

  private static native String getStatus0();

  // All-native context write primitives (OTEP #4947). Each resolves the current carrier's record
  // inside the JNI call (which pins a mounted virtual thread to its carrier), so there is no
  // cached per-thread buffer to dangle. See the native implementations in javaApi.cpp and the
  // public API built on top of these. A negative slot skips that activation attribute.
  private static native void setTraceContext0(
      long localRootSpanId,
      long spanId,
      long traceIdHigh,
      long traceIdLow,
      int slot0,
      int enc0,
      byte[] utf0,
      int slot1,
      int enc1,
      byte[] utf1);

  private static native void clearTraceContext0();

  private static native boolean setContextValue0(int slot, int encoding, byte[] utf8);

  private static native void clearContextValue0(int slot);

  private static native void copyContextTags0(int[] out);

  /** Native DD_TAGS_CAPACITY (context.h). Test-only drift guard for {@link #MAX_CONTEXT_SLOTS}. */
  static native int maxContextSlots0();

  /**
   * Atomically reads and clears the native "context-value dictionary was reset" flag, set when a
   * fresh {@code start} resets the encoding Dictionary. Used by {@link #execute} to invalidate the
   * {@link ContextValueCache} without re-parsing the command in Java.
   */
  private static native boolean consumeContextDictionaryReset0();

  // --- test and debug utility methods

  /**
   * Write the profiler TEST_LOG - the message will be in sequence with other profiler logs
   *
   * @param msg the log message
   */
  public static native void testlog(String msg);

  public static native void dumpContext();

  /**
   * Test-only: whether this process's TLS priming pool actually exists, i.e. whether {@code
   * JVMSupport::initialize()} found a valid {@code ProfiledThread} key that also passed {@code
   * ProfiledThread::supportPriming()} (see jvmSupport.cpp). On glibc this can be false even outside
   * macOS/Zing, since it depends on where in the process's pthread key space this profiler's key
   * happened to land.
   */
  public static native boolean testTlsPrimingAvailable();

  /**
   * Test seam (debug native builds only - a no-op returning {@code false}/{@code 0}/an empty array
   * in release builds). This and every reference-chain/liveness seam below (plus {@link #getTid()})
   * are deliberately package-private: they mutate state of the process-wide profiler singleton, so
   * they must not be callable by application code sharing the JVM with a debug native build. Tests
   * outside this package reach them only through the test-source bridge {@code
   * com.datadoghq.profiler.ReferenceChainTestHooks} (ddprof-test), same pattern as {@code
   * ProfilerOwnedBlockHooks}. Collectively the seams decouple LivenessTracker's leak-candidate
   * detection from ReferenceChainTracker's chain reconstruction, so each is verifiable end-to-end
   * without depending on both the probabilistic JVMTI heap sampler and the BFS search organically
   * producing the right conditions in the same test run.
   *
   * <p>Enables/disables LivenessTracker's per-klass population tracking directly, bypassing {@code
   * initialize()}'s live-JVM requirement. Returns {@code true} on debug builds.
   */
  static native boolean setGcGenerationsEnabled0(boolean enabled);

  /**
   * Test seam (debug native builds only): seeds one epoch's worth of population history for {@code
   * klassId} directly into LivenessTracker's ring buffer, bypassing real allocation sampling.
   * Repeated calls (with distinct {@code epoch} values) build up a trend {@link
   * #selectLeakCandidateKlassIds0()} can then rank, letting a test assert a slope signal would be
   * generated for a chosen klass id without waiting on real GC epochs.
   */
  static native void seedKlassPopulationSample0(int klassId, int count, long epoch);

  /**
   * Test seam (debug native builds only): seeds one epoch's worth of per-tid trend history for
   * {@code klassId} - the (klass, tid) qualification selectLeakCandidates() requires on top of the
   * klass-level ramp. {@code tid} must be the leaking thread's real profiler tid from {@link
   * #getTid()} whenever the scenario also relies on leak tagging of real tracked instances.
   */
  static native void seedTidTrendSample0(int klassId, int tid, int count, long epoch);

  /**
   * Test seam (debug native builds only): wires {@code representative} in as {@code klassId}'s
   * leak-candidate representative directly (a fresh weak global ref owned by LivenessTracker),
   * bypassing the real allocation-sampling path. Lets a test join a synthetic slope signal to a
   * real, directly-tagged object so {@link #pollReferenceChainTargets0()}'s bridging step can be
   * exercised end-to-end.
   */
  static native void setKlassPopulationRepresentativeForTest0(int klassId, Object representative);

  /**
   * Test seam (debug native builds only): clears LivenessTracker's per-klass population table, so a
   * later test in the same JVM does not observe leak candidates seeded by an earlier one.
   */
  static native void resetKlassPopulationForTest0();

  /**
   * Test seam (debug native builds only): returns the klass ids LivenessTracker's real
   * leak-candidate ranking (positive population slope, top 5) currently selects - the same call the
   * restart gate and target-polling bridge use in production, exposed so a test can assert a slope
   * signal was generated without a reference-chain search also running.
   */
  static native int[] selectLeakCandidateKlassIds0();

  /**
   * Test seam (debug native builds only): tags {@code target} and inserts it directly as a
   * reference-chain frontier root, bypassing ReferenceChainTracker's normal discovery path (a
   * root-seeded FollowReferences walk) and LivenessTracker's leak-candidate selection entirely.
   * Lets a test drive {@link #runReferenceChainPass0()}/{@link #pollReferenceChainTargets0()}
   * against a known, caller-chosen live object. Returns the assigned frontier tag (matching the
   * {@code target_tag} a resulting {@code datadog.ReferenceChain} event reports), or {@code 0} on
   * failure (reference chains disabled, or the frontier table is at capacity).
   */
  static native long tagAsReferenceChainRoot0(Object target);

  /**
   * Test seam (debug native builds only): runs exactly one bounded BFS pass of the reference-chain
   * search synchronously, rather than waiting on the tracker's own background thread/cadence.
   * Returns {@code false} if reference chains are disabled or the tracker was never started.
   */
  static native boolean runReferenceChainPass0();

  /**
   * Forces root-enumeration attempts to report a JVMTI error in debug native builds. The flag is
   * process-wide; disable it in test cleanup. Release builds ignore this call.
   */
  static native void setRootEnumErrorInjection0(boolean enabled);

  /**
   * Test seam (debug native builds only): runs one poll of ReferenceChainTracker's
   * LivenessTracker-to-chain-reconstruction bridging step synchronously - for each current leak
   * candidate already discovered by a prior {@link #runReferenceChainPass0()} walk, reconstructs
   * and queues its chain event, rather than waiting on the background thread's own scheduling
   * cycle.
   */
  static native void pollReferenceChainTargets0();

  /**
   * Test seam (debug native builds only): drains and returns the number of reference-chain events
   * queued by {@link #pollReferenceChainTargets0()} so far (the same queue {@code Profiler.dump()}
   * drains in production to write {@code datadog.ReferenceChain} JFR events) - lets a test assert a
   * chain was actually reconstructed without needing a real JFR dump.
   */
  static native int drainReferenceChainEventCount0();

  /**
   * Test seam (debug native builds only): resets ReferenceChainTracker's search/frontier state back
   * to a brand-new tracker's, releasing any tags a previous search still held. Since the tracker is
   * a process-wide singleton, an in-process test that needs its own genuine first root-seeded walk
   * (runPass() only re-walks from the roots once per search's whole lifetime) calls this at the
   * start of its test body to force one, rather than depending on being the first reference-chain
   * test to run in a shared test JVM.
   */
  static native void resetReferenceChainSearchForTest0();

  /**
   * Test seam (debug native builds only): diagnostic-only, does not tag {@code target}. Reads
   * target's existing JVMTI tag (0 if the real search has never admitted it) and reports its FIFO
   * distance from the front of ReferenceChainTracker's pending-expansion queue: {@code >=0} (0 =
   * expands next) if still queued, {@code -1} if tagged but no longer queued (already expanded), or
   * {@code -2} if never admitted at all.
   */
  static native long getReferenceChainPendingPositionForTest0(Object target);

  /**
   * Test seam (debug native builds only): the current size of ReferenceChainTracker's
   * pending-expansion queue, for computing {@link #getReferenceChainPendingPositionForTest0}'s
   * position as a fraction of the current backlog.
   */
  static native long getReferenceChainPendingSizeForTest0();

  /**
   * Test seam (-DDEBUG native builds only - debug/asan/tsan; returns -1 in release): does not tag
   * {@code target}. The raw {@code FrontierEntryState} (canonical values: referenceChainFrontier.h)
   * of the current search's frontier entry for target - 0 = FRONTIER (admitted, not yet expanded),
   * 1 = EXPANDED, 2 = EDGE (retired: never produced by the production walk, so this seam does not
   * return it in practice), 3 = ABANDONED - or {@code -1} if target has no frontier entry (never
   * admitted, or still carrying only a leak tag).
   */
  static native int getReferenceChainFrontierStateForTest0(Object target);

  /**
   * Test seam (-DDEBUG native builds only - debug/asan/tsan; returns 0 in release): does not tag
   * {@code target}. The targetTag the {@code datadog.ReferenceChain} event for target carries, if a
   * cached chain exists for target; 0 otherwise. When target carries a frontier tag, only the
   * current search's cached chain counts. When target carries a leak tag, a chain cached by any
   * search generation counts, but only if it was built during target's current ownership of that
   * leak tag: leak tags are recycled after their object dies, so identity is the (leak tag,
   * ownership-period stamp) pair, not the tag alone.
   */
  static native long getReferenceChainResolvedTargetTagForTest0(Object target);

  /**
   * Test seam (debug native builds only): seeds one heap-floor-ring sample - the input to {@code
   * LivenessTracker::secondsToOOM()}'s time-to-OOM projection - directly, bypassing the real {@code
   * GarbageCollectionFinish} callback. {@code timestampNs} values are only ever compared against
   * each other, never against a real wall clock, so a test may use any self-consistent, strictly
   * increasing sequence to build an arbitrary rising or flat heap-usage-over-time history without
   * waiting on real GCs.
   */
  static native void heapFloorRecordForTest0(long usedBytes, long timestampNs);

  /**
   * Test seam (debug native builds only): overrides the max-heap-size {@code secondsToOOM()}
   * projects against, bypassing the real {@code Runtime.maxMemory()} resolution - so a test can
   * exercise the projection deterministically, independent of whatever {@code -Xmx} this JVM's own
   * shared, no-{@code forkEvery} fork happens to run with.
   */
  static native void setMaxHeapBytesForTest0(long maxHeapBytes);

  /**
   * Test seam (debug native builds only): temporarily disables {@code onGC()}'s own {@code
   * recordHeapFloorSample()} call so a test can seed the heap-floor ring exclusively via {@link
   * #heapFloorRecordForTest0(long, long)} without a real GC interleaving a sample with a real
   * {@code OS::nanotime()} timestamp and real heap usage, corrupting {@code secondsToOOM()}'s
   * projection. Pass {@code false} to disable, {@code true} to restore.
   */
  static native void setHeapFloorRecordingForTest0(boolean enabled);

  /**
   * Test seam (debug native builds only): clears the heap-floor ring seeded via {@link
   * #heapFloorRecordForTest0(long, long)} so the next test in the same JVM does not inherit this
   * test's samples into its {@code secondsToOOM()} projection. Must be called while heap-floor
   * recording is disabled (i.e. before the {@link #setHeapFloorRecordingForTest0(boolean)} restore
   * in a finally block) - the seam asserts when called while recording is enabled, because a
   * concurrent sample cannot be excluded from the two non-atomic index stores otherwise.
   */
  static native void heapFloorResetForTest0();

  /**
   * Test seam (debug native builds only): reports whether the seeded heap-floor ring currently
   * shows a sustained rise ({@code heapFloorRising()}) - the aggregate growth read {@code
   * selectLeakCandidates()} uses to pick the required per-klass hysteresis (corroborated vs base);
   * neither {@code secondsToOOM()} nor {@code hasLeakSignal()} reads it directly. Returns {@code
   * false} both before any seeding and after {@link #heapFloorResetForTest0()} emptied the ring,
   * which is how tests assert the reset actually cleared the indices.
   */
  static native boolean heapFloorRisingForTest0();

  /**
   * Test seam (debug native builds only): reports whether ReferenceChainTracker's search-restart
   * gate ({@code canAffordNewSearch()} -&gt; {@code hasLeakSignal()}) would currently allow a
   * fresh/terminal search to start now. Opening it requires a per-klass leak candidate (confirmable
   * in the same test via {@link #selectLeakCandidateKlassIds0()}), whether or not OOM urgency is
   * latched. Unlike {@link #runReferenceChainPass0()}, which calls {@code runPass()}
   * unconditionally, this evaluates the real gate without executing a BFS pass - but it is NOT a
   * read-only query: under the native engine lock it may account a completed search's pain and
   * restart/reset terminal search state. Do not treat it as a pure predicate (e.g. inside an
   * assertion) when a scenario's search state matters.
   */
  static native boolean shouldRunPassForTest0();

  /**
   * Test seam (debug native builds only): the number of BFS passes run for the current/most recent
   * reference-chain search. Lets a test note this count before creating an object, then wait for it
   * to advance before trusting a match against that object - the only way to be certain the match
   * came from a pass whose own {@code expandFrontier()} (and therefore {@code
   * collectStaleExpandedEntriesForRotation()}) ran strictly after the object existed, rather than
   * from the same pass racing the object's creation.
   */
  static native int referenceChainPassesRunForTest0();

  /**
   * Test seam (debug native builds only): backdates LivenessTracker's leak-signal burn-in stamp one
   * second past {@code OOM_PROJECTION_BURN_IN_NS}, so {@code secondsToOOM()} projects from seeded
   * heap-floor samples however long this JVM has been profiling. Returns the previous stamp, which
   * the caller must hand back to {@link #setLeakSignalActivatedNsForTest0(long)} in a finally
   * block. The release stub returns 0 and changes nothing.
   */
  static native long backdateLeakSignalActivationForTest0();

  /**
   * Test seam (debug native builds only): restores a leak-signal burn-in stamp saved by {@link
   * #backdateLeakSignalActivationForTest0()} (0 means "never activated").
   */
  static native void setLeakSignalActivatedNsForTest0(long activatedNs);

  /**
   * Test seam (debug native builds only): the current {@code secondsToOOM()} projection. A negative
   * value means "no projection" (burn-in, insufficient ring fill, not rising, or no resolved
   * limit). The release stub returns -1.
   */
  static native double secondsToOOMForTest0();

  /**
   * Test seam (debug native builds only): ReferenceChainTracker's OOM-urgency latch ({@code
   * _urgent_latched}), read under the native engine lock. The release stub returns {@code false}.
   */
  static native boolean urgentLatchedForTest0();

  /**
   * Test seam (debug native builds only): drives ReferenceChainTracker's urgency latch machine once
   * on the live projection - what {@code publishUrgencyState()} does per iteration. The gate
   * ({@code hasLeakSignal()}) only reads the latch, so tests that need a latched episode drive it
   * here. The release stub returns {@code false}.
   */
  static native boolean isUrgentForTest0();

  /**
   * Test seam (debug native builds only): backdates the previous pass and sets the effective
   * cadence so {@link #shouldRunPassForTest0()} evaluates its minimum-pass-spacing gate without
   * sleeping. Values persist until the next call or the next real BFS pass overwrites them.
   */
  static native void setReferenceChainPassSpacingForTest0(long msSinceLastPass, long cadenceMs);

  /**
   * Test seam (debug native builds only): sets ReferenceChainTracker's root-enumeration scheduling
   * state - the last attempt {@code msSinceLastEnum} milliseconds in the past (negative means
   * "never ran") and its measured in-safepoint cost {@code lastEnumCostMs}, which the adaptive
   * interval floor extends. Feeds {@link #shouldRunRootEnumForTest0(boolean)}.
   */
  static native void setReferenceChainRootEnumStateForTest0(
      long msSinceLastEnum, long lastEnumCostMs);

  /**
   * Test seam (debug native builds only): evaluates whether ReferenceChainTracker's next pass would
   * run root/stack-ref enumeration ({@code shouldRunRootEnum()}) with the current scheduling state;
   * {@code manualFirstPass} forces the search's always-enumerate first pass. Pure predicate - no
   * JVMTI call is made.
   */
  static native boolean shouldRunRootEnumForTest0(boolean manualFirstPass);

  /**
   * Test seam (debug native builds only): the current adaptive root-enumeration interval floor in
   * nanoseconds ({@code ROOT_ENUM_MIN_INTERVAL_NS} extended by the last attempt's measured
   * in-safepoint cost, capped) - the value {@link #shouldRunRootEnumForTest0(boolean)} compares
   * against. Zero in release builds.
   */
  static native long rootEnumIntervalFloorNsForTest0();

  /**
   * Test seam (debug native builds only): the live GC-finish epoch ({@code gcFinishEpoch()},
   * advanced by every JVMTI GarbageCollectionFinish), so a test can verify a real GC was observed.
   * Zero in release builds.
   */
  static native long referenceChainGcFinishEpochForTest0();

  /**
   * Test seam (debug native builds only): forces the tracker into a started, RUNNING search with
   * fresh pain budgets, so {@link #shouldRunPassForTest0()} evaluates the running-search scheduling
   * gates deterministically even when the live BFS thread is concurrently running (and possibly
   * terminating) its own real search.
   */
  static native void forceRunningReferenceChainSearchForTest0();

  /**
   * Test seam (debug native builds only): sets the canary chase's candidate count and found-bits
   * mask so {@link #shouldRunPassForTest0()} evaluates the canary lane - with at least one
   * candidate and not all found, the gate takes the candidate-chase backoff path.
   */
  static native void setReferenceChainCanaryStateForTest0(int candidateCount, long foundBits);

  // ---- Wall-clock test seams ----------------------------------------------------------------
  // Test seams (DEBUG native builds only; release: no-op/false). Reached only via a test-source
  // bridge class in ddprof-test; non-public so they stay off the shipped API surface.

  /** Test seam: forces the next wall-clock engine start() call to fail. No-op in release. */
  static native void setForceWallStartFailureForTest0(boolean force);

  /** Test seam: whether the forced wall-engine start-failure toggle is armed. False in release. */
  static native boolean isForceWallStartFailureArmedForTest0();

  /** Test seam: whether the thread registry currently admits registrations. False in release. */
  static native boolean isThreadRegistryActiveForTest0();

  static native boolean recordUnownedWallTailAcrossDumpForTest0(
      Thread thread, String snapshot, boolean dumpAfterPrimary, boolean resetBeforeTail);

  // ---- Test-only reads of the current thread's OTEP record ----------------------------------
  // Each resolves the current carrier's record directly (like the write primitives above) with
  // no cached buffer and no per-thread Java object; introspection/test use only.

  /** Test-only: the current thread's span ID from the OTEP record. */
  long testGetSpanId() {
    return testGetSpanId0();
  }

  /** Test-only: the current thread's local root span ID from the OTEP record. */
  long testGetRootSpanId() {
    return testGetRootSpanId0();
  }

  /** Test-only: the current thread's trace ID as a 32-char lowercase hex string. */
  String testReadTraceId() {
    return testReadTraceId0();
  }

  /** Test-only: the current thread's custom attribute value at {@code slot}, or null if unset. */
  String testReadContextAttribute(int slot) {
    return testReadContextAttribute0(slot);
  }

  /** Test-only: whether the current thread's OTEP record is currently valid (published). */
  boolean testIsContextValid() {
    return testIsContextValid0();
  }

  private static native long testGetSpanId0();

  private static native long testGetRootSpanId0();

  private static native String testReadTraceId0();

  private static native String testReadContextAttribute0(int slot);

  private static native boolean testIsContextValid0();
}
