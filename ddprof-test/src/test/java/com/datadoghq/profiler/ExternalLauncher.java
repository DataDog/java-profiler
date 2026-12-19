/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler;

import com.datadoghq.profiler.cpu.RetransformAgent;
import com.datadoghq.profiler.referencechains.LeakTagCorrelationScenario;
import com.datadoghq.profiler.referencechains.LeakingCacheScenario;
import com.datadoghq.profiler.referencechains.StaticFieldGrowingCollectionScenario;
import com.datadoghq.profiler.referencechains.ThreadLocalLeakScenario;
import java.io.IOException;
import java.lang.instrument.ClassDefinition;
import java.lang.instrument.Instrumentation;
import java.lang.management.ManagementFactory;
import java.lang.management.ThreadMXBean;
import java.lang.reflect.Method;
import java.math.BigInteger;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Random;
import java.util.TreeMap;
import java.util.concurrent.atomic.LongAdder;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * External launcher for the profiler under test.
 *
 * <p>This class is used to launch the profiler in a separate process for testing purposes. The main
 * method takes the following arguments:
 *
 * <ul>
 *   <li>library - loads the profiler library
 *   <li>profiler [comma delimited profiler command list] - starts the profiler
 *   <li>profiler-work:<expectedCpuTime> [comma delimited profiler command list] - starts the
 *       profiler and runs a CPU-intensive task
 *   <li>profiler-virtual-thread - calls {@link JavaProfiler#getInstance()} for the first time from
 *       a virtual thread
 *   <li>profiler-sequence [';'-delimited steps] - runs a sequence of start/stop calls in this
 *       process; each step is either the literal {@code STOP} (calls {@link JavaProfiler#stop()})
 *       or a comma delimited profiler command list (calls {@link JavaProfiler#execute(String)})
 *   <li>nativemem-exclusion &lt;steps&gt; - runs scripted native-memory admission steps in a child
 *       JVM using {@code libddproftest} as the ddprof stand-in; prints outcomes for the parent test
 *   <li>lazy-trace-id &lt;comma delimited profiler command list, required&gt; - starts the
 *       profiler, spins in {@code com.datadoghq.profiler.generated.LazyTraceIdProbe} (defined by
 *       its own class loader, so it has no jmethodIDs until the profiler resolves its frames) and
 *       stops the profiler
 *   <li>entry-frames &lt;comma delimited profiler command list, required&gt; - starts the profiler,
 *       then burns CPU concurrently on the main thread, on a plain {@code new Thread(Runnable)} and
 *       on a two-level {@link Thread} subclass, and stops the profiler again. The resulting
 *       recording holds samples rooted at each of the three thread entry points; see {@code
 *       EntryFrameTest}
 *   <li>leak-cache "&lt;start command&gt;|||&lt;scratch dump path&gt;" - starts the profiler with
 *       the given start command, then runs {@link LeakingCacheScenario} in this process and exits
 *       directly once it prints its one result line (no readiness/stdin-signal handshake, unlike
 *       the modes above). Used by {@code ExternalProcessReferenceChainTest} to prove the
 *       reference-chains mechanism against a genuinely separate JVM - a separate process is
 *       load-bearing there because the one-shot root-seeded BFS walk is a process-wide, once-ever
 *       resource.
 *   <li>leak-static-field "&lt;start command&gt;|||&lt;scratch dump path&gt;" - same packing and
 *       lifecycle as {@code leak-cache} above, but runs {@link
 *       StaticFieldGrowingCollectionScenario}: a {@code static final List<byte[]>} field appended
 *       to (never reassigned) after its owning class has already been swept once by {@code
 *       admitStaticFieldRoots()} - mirroring the real leak generator found in the {@code
 *       prof-analyzer-hotdog-jb} pod.
 *   <li>leak-correlation or leak-correlation-tight "&lt;start command&gt;|||&lt;scratch dump
 *       path&gt;" - runs {@link LeakTagCorrelationScenario}. The tight mode also accepts a stdin
 *       acknowledgment of FRONTIER rotation before exiting early after correlation.
 *   <li>threadlocal-leak / threadlocal-leak-late "&lt;start command&gt;|||&lt;scratch dump
 *       path&gt;" - same packing and lifecycle as {@code leak-cache} above, but runs {@link
 *       ThreadLocalLeakScenario}: a growing {@code byte[]} collection held only through the leaking
 *       thread's {@code ThreadLocal} map; the {@code -late} variant starts the leak thread only
 *       after the recording began (see that scenario's own comment).
 *   <li>lazy-calibration-preexisting-arrays &lt;comma delimited profiler command list, required&gt;
 *       - creates {@code Void} arrays of dimensions 1 to the {@code ddprof_test.calibration_dims}
 *       system property (default 0), each with a hundred class definitions in between, then starts
 *       the profiler, prints the {@code klass_trace_id_offset} counter and stops it; see {@code
 *       LazyTraceIdCalibrationTest}
 *   <li>lazy-lifecycle &lt;start command&gt;|||&lt;dump path&gt; - samples a custom-loader class
 *       across a live dump and stop, then repeats the recording in the same child JVM
 *   <li>lazy-redefine &lt;start command&gt;|||&lt;dump path&gt; - samples a class after a rejected
 *       redefinition and across a successful redefinition during the same recording
 *   <li>line-numbers &lt;';'-delimited profiler command lists, required&gt; - for each command list
 *       in turn, starts the profiler, runs the same JDK-heavy workload, prints the {@code
 *       method_resolve_lazy_resolved} counter and stops the profiler; see {@code
 *       LazyLineNumberConsistencyTest}
 * </ul>
 */
public class ExternalLauncher {
  /**
   * Starts a virtual thread using reflection so this class compiles with {@code --release 8}.
   * Equivalent to {@code Thread.ofVirtual().start(task)}.
   */
  private static Thread startVirtualThread(Runnable task) throws Exception {
    Method ofVirtual = Thread.class.getMethod("ofVirtual");
    Object builder = ofVirtual.invoke(null);
    Class<?> builderInterface = Class.forName("java.lang.Thread$Builder");
    Method start = builderInterface.getMethod("start", Runnable.class);
    return (Thread) start.invoke(builder, task);
  }

  /** How long each {@code entry-frames} thread burns CPU for. */
  private static final long ENTRY_FRAME_WORKLOAD_MILLIS = 1000;

  private static volatile long entryFrameSink;

  /**
   * A {@link Thread} subclass that does not override {@code run()}, so that {@link
   * EntryFrameThread} below sits two levels below {@link Thread} and its {@code run()} frame can
   * only be recognised as a thread entry point by walking the whole superclass chain.
   */
  private static class BaseEntryFrameThread extends Thread {
    BaseEntryFrameThread(String name) {
      super(name);
    }
  }

  private static final class EntryFrameThread extends BaseEntryFrameThread {
    EntryFrameThread() {
      super("entry-frame-subclass");
    }

    @Override
    public void run() {
      entryFrameWorkLevel1(ENTRY_FRAME_WORKLOAD_MILLIS);
    }
  }

  private static final class EntryFrameRunnable implements Runnable {
    @Override
    public void run() {
      entryFrameWorkLevel1(ENTRY_FRAME_WORKLOAD_MILLIS);
    }
  }

  /**
   * Burns CPU on the main thread and on the two worker threads at the same time, so that all three
   * entry points ({@code ExternalLauncher.main(String[])}, {@code Thread.run()} for the {@link
   * EntryFrameRunnable} thread and {@code EntryFrameThread.run()}) are the bottom frame of some
   * samples.
   */
  private static void runEntryFrameWorkload() throws InterruptedException {
    Thread runnableThread = new Thread(new EntryFrameRunnable(), "entry-frame-runnable");
    Thread subclassThread = new EntryFrameThread();
    runnableThread.start();
    subclassThread.start();
    entryFrameWorkLevel1(ENTRY_FRAME_WORKLOAD_MILLIS);
    runnableThread.join();
    subclassThread.join();
  }

  // entryFrameWorkLevel1/2 pad the call chain below every entry point, so that a recording
  // taken with a small jstackdepth roots its samples inside the chain rather than at the
  // entry frame itself - that is how EntryFrameTest gets its negative control.
  private static void entryFrameWorkLevel1(long millis) {
    entryFrameWorkLevel2(millis);
  }

  private static void entryFrameWorkLevel2(long millis) {
    entryFrameBurn(millis);
  }

  private static void entryFrameBurn(long millis) {
    // nanoTime() is monotonic: a wall-clock adjustment mid-burn cannot cut the workload short
    // (which would starve the recording of samples) or stretch it past the launcher's timeout.
    long deadline = System.nanoTime() + millis * 1_000_000L;
    long acc = 0;
    while (System.nanoTime() - deadline < 0) {
      for (int i = 0; i < 100000; i++) {
        acc += i * 31 + (acc >>> 3);
      }
    }
    entryFrameSink = acc;
  }

  /**
   * Splits a scenario mode's single {@code "<start command>|||<scratch dump path>"} argument
   * (packed so launch()'s (target, commands) contract needs no extra argument).
   */
  private static String[] unpackScenarioArgs(String mode, String[] args) {
    String packed = args.length == 2 ? args[1] : "";
    int sep = packed.indexOf("|||");
    if (sep < 0) {
      throw new IllegalArgumentException(
          mode + " requires \"<start command>|||<scratch dump path>\", got: " + packed);
    }
    return new String[] {packed.substring(0, sep), packed.substring(sep + "|||".length())};
  }

  /** Defines the workload after start so each session samples methods without preloaded IDs. */
  private static void runLazyLifecycle(String[] args) throws Exception {
    String[] scenario = unpackScenarioArgs("lazy-lifecycle", args);
    JavaProfiler profiler = JavaProfiler.getInstance();
    for (int run = 0; run < 2; run++) {
      System.out.println("[lazy-lifecycle] Starting " + run);
      profiler.execute(scenario[0] + run);
      System.out.println("[lazy-lifecycle] Started " + run);
      Class<?> probe = SpinClasses.define("com/datadoghq/profiler/generated/LifecycleProbe" + run);
      Method spin = probe.getMethod("spin", long.class);
      spin.invoke(null, 1_000_000_000L);
      profiler.dump(Paths.get(scenario[1] + run));
      Map<String, Long> counters = profiler.getDebugCounters();
      System.out.println(
          "[lazy-lifecycle] Counters "
              + counters.get("klass_trace_id_offset")
              + " "
              + counters.get("lazy_dump_classes")
              + " "
              + counters.get("method_resolve_lazy_resolved"));
      spin.invoke(null, 1_000_000_000L);
      profiler.stop();
    }
  }

  /** Dumps queued pre-change samples after redefinition, then records only post-change samples. */
  private static void runLazyRedefinition(String[] args) throws Exception {
    String[] scenario = unpackScenarioArgs("lazy-redefine", args);
    Instrumentation inst = RetransformAgent.instrumentation;
    if (inst == null || !inst.isRedefineClassesSupported()) {
      throw new IllegalStateException("The startup agent must support class redefinition");
    }
    JavaProfiler profiler = JavaProfiler.getInstance();
    profiler.execute(scenario[0]);
    String className = "com/datadoghq/profiler/generated/CheckedRedefinitionProbe";
    Class<?> probe = SpinClasses.define(className);
    Method spin = probe.getMethod("spin", long.class);
    try {
      inst.redefineClasses(new ClassDefinition(probe, new byte[] {0}));
      throw new IllegalStateException("The JVM accepted a malformed class file");
    } catch (ClassFormatError expected) {
      System.out.println("[lazy-redefine] Rejected malformed class file");
    }
    spin.invoke(null, 1_000_000_000L);
    profiler.dump(Paths.get(scenario[1]));
    printRedefinitionCounters(profiler);

    spin.invoke(null, 1_000_000_000L);
    inst.redefineClasses(new ClassDefinition(probe, SpinClasses.redefinedBytes(className)));
    profiler.dump(Paths.get(scenario[1] + ".stale"));
    printRedefinitionCounters(profiler);
    spin.invoke(null, 1_000_000_000L);
    profiler.stop();
    printRedefinitionCounters(profiler);
  }

  private static void printRedefinitionCounters(JavaProfiler profiler) {
    Map<String, Long> counters = profiler.getDebugCounters();
    System.out.println(
        "[lazy-redefine] Counters "
            + counters.get("klass_trace_id_offset")
            + " "
            + counters.get("klass_registry_redefinitions_marked")
            + " "
            + counters.get("method_resolve_lazy_redefined"));
  }

  /** How long the {@code line-numbers} workload runs under each command list. */
  private static final long LINE_NUMBER_WORKLOAD_MILLIS = 1500;

  private static volatile long lineNumberSink;

  private static volatile boolean spinRunning;
  private static volatile long spinSink;
  private static volatile long spinRounds;
  private static Thread spinThread;

  /**
   * Background workload for the admission lifecycle scenarios: thread churn, lambda call sites and
   * string churn keep the JVM firing the profiler's persistent JVMTI callbacks (which run in
   * profiler code and allocate through the profiler's own GOT) while the scenario executes the
   * stand-in's install/restore steps, so those steps run under concurrent allocator traffic.
   */
  private static void runSpinWorkload() {
    long acc = 0;
    int round = 0;
    while (spinRunning) {
      round++;
      spinRounds = round;
      int capture = round;
      Runnable lambda = () -> spinSink = capture;
      lambda.run();
      acc += String.valueOf(acc).concat("-" + capture).length();
      Thread worker =
          new Thread(
              () -> {
                byte[] block = new byte[128];
                spinSink += block.length;
              });
      worker.start();
      try {
        worker.join(1_000);
      } catch (InterruptedException e) {
        Thread.currentThread().interrupt();
        return;
      }
    }
    spinSink += acc;
  }

  private static void startSpinThread() throws InterruptedException {
    if (spinThread != null) {
      throw new IllegalStateException("spin thread already running");
    }
    spinRounds = 0;
    spinRunning = true;
    Thread thread = new Thread(ExternalLauncher::runSpinWorkload, "admission-spin");
    thread.start();
    // Thread.start() does not guarantee the workload entered its loop before SPINSTOP runs;
    // wait for the first completed round, or the lifecycle assertion on spinRounds would race.
    long deadline = System.nanoTime() + java.util.concurrent.TimeUnit.SECONDS.toNanos(5);
    boolean started = false;
    try {
      while (spinRounds == 0) {
        if (!thread.isAlive() || System.nanoTime() - deadline >= 0) {
          throw new IllegalStateException("spin workload did not start within 5s");
        }
        Thread.sleep(1);
      }
      started = true;
    } finally {
      if (!started) {
        // Clear the state a failed start leaves behind, whatever threw (timeout, dead
        // thread, interrupted wait); the workload exits at its next spinRunning check.
        spinRunning = false;
        thread.join(5_000);
      }
    }
    spinThread = thread;
  }

  private static void stopSpinThread() throws InterruptedException {
    Thread thread = spinThread;
    if (thread == null) {
      throw new IllegalStateException("spin thread not running");
    }
    spinRunning = false;
    thread.join(5_000);
    if (thread.isAlive()) {
      throw new IllegalStateException("spin thread did not stop within 5s");
    }
    spinThread = null;
  }

  /**
   * Spends its time in many different JDK methods (regular expressions, formatting, maps, sorting,
   * big-integer arithmetic), so that their frames, and the lines of their bytecode indices, show up
   * in the recording.
   */
  private static void runLineNumberWorkload() {
    Pattern pattern = Pattern.compile("([a-z]+)-(\\d+)");
    Random rnd = new Random(42);
    long acc = 0;
    long deadline = System.currentTimeMillis() + LINE_NUMBER_WORKLOAD_MILLIS;
    while (System.currentTimeMillis() < deadline) {
      Map<String, Integer> counts = new HashMap<>();
      TreeMap<Integer, String> sorted = new TreeMap<>();
      List<String> words = new ArrayList<>();
      for (int i = 0; i < 200; i++) {
        String word = String.format("%s-%d", Long.toString(rnd.nextInt(1 << 20), 36), i);
        Matcher m = pattern.matcher(word);
        if (m.matches()) {
          counts.merge(m.group(1), m.group(2).length(), Integer::sum);
        }
        sorted.put(word.hashCode(), word);
        words.add(word.toUpperCase());
      }
      Collections.sort(words);
      BigInteger big =
          BigInteger.valueOf(rnd.nextLong()).pow(8).mod(BigInteger.valueOf(1_000_000_007L));
      acc += counts.size() + sorted.firstKey() + words.get(0).length() + big.intValue();
    }
    lineNumberSink = acc;
  }

  /**
   * Runs the scripted native-memory admission scenario. Each step prints its result so the parent
   * test can assert the child outcome without parsing a JFR file from this process.
   */
  private static void runNativememExclusionScenario(String spec) throws Exception {
    try {
      runNativememExclusionSteps(spec);
    } finally {
      // A scenario abort after SPINSTART must not leave the non-daemon spin workload
      // running: the JVM would wait for it instead of exiting after the scenario.
      if (spinThread != null) {
        stopSpinThread();
      }
    }
  }

  private static void runNativememExclusionSteps(String spec) throws Exception {
    boolean loaded = false;
    for (String step : spec.split(";")) {
      if (step.isEmpty()) {
        continue;
      }
      int colon = step.indexOf(':');
      String name = colon < 0 ? step : step.substring(0, colon);
      String argument = colon < 0 ? "" : step.substring(colon + 1);
      switch (name) {
        case "LOAD":
          com.datadoghq.profiler.nativemem.DdprofStandin.startMarkerCalls();
          loaded = true;
          com.datadoghq.profiler.nativemem.DdprofStandin.allocate(0, 0);
          System.out.println("[load] ok");
          break;
        case "INSTALL":
          System.out.println(
              "[standin] installed=" + com.datadoghq.profiler.nativemem.DdprofStandin.install());
          break;
        case "RESTORE":
          System.out.println(
              "[standin] restored=" + com.datadoghq.profiler.nativemem.DdprofStandin.restore());
          break;
        case "SAVEDMALLOC":
          System.out.println(
              "[standin-saved] malloc="
                  + com.datadoghq.profiler.nativemem.DdprofStandin.savedMalloc());
          break;
        case "START":
          JavaProfiler instance = JavaProfiler.getInstance();
          try {
            instance.execute(argument);
            System.out.println("[start] ok");
          } catch (RuntimeException e) {
            System.out.println("[start] error=" + e.getMessage());
          }
          break;
        case "LOADPROFILER":
          JavaProfiler.getInstance();
          System.out.println("[loadprofiler] ok");
          break;
        case "STOP":
          JavaProfiler.getInstance().stop();
          System.out.println("[stop] ok");
          break;
        case "CPUWORK":
          runEntryFrameWorkload();
          break;
        case "SPINSTART":
          startSpinThread();
          System.out.println("[spin] started");
          break;
        case "SPINSTOP":
          stopSpinThread();
          System.out.println("[spin] stopped rounds=" + spinRounds);
          break;
        case "ALLOC":
          if (!loaded) {
            throw new IllegalStateException("ALLOC before LOAD");
          }
          com.datadoghq.profiler.nativemem.DdprofStandin.allocate(1024, Integer.parseInt(argument));
          break;
        case "MARKERS":
          System.out.println(
              "[markers] start="
                  + com.datadoghq.profiler.nativemem.DdprofStandin.startMarkerCalls()
                  + " stop="
                  + com.datadoghq.profiler.nativemem.DdprofStandin.stopMarkerCalls());
          break;
        default:
          throw new IllegalStateException("unknown scenario step " + name);
      }
    }
  }

  public static void main(String[] args) throws Exception {
    Thread worker = null;
    try {
      if (args.length < 1) {
        throw new RuntimeException();
      }
      if (args[0].equals("library")) {
        JVMAccess.getInstance();
      } else if (args[0].equals("profiler-virtual-thread")) {
        Thread vt =
            startVirtualThread(
                () -> {
                  try {
                    JavaProfiler.getInstance();
                    System.out.println("[virtual-thread-no-exception]");
                  } catch (IOException e) {
                    System.out.println("[virtual-thread-ioexception] " + e.getMessage());
                  } catch (Throwable t) {
                    System.out.println(
                        "[virtual-thread-unexpected] "
                            + t.getClass().getName()
                            + ": "
                            + t.getMessage());
                  }
                });
        vt.join();
      } else if (args[0].equals("profiler")) {
        JavaProfiler instance = JavaProfiler.getInstance();
        if (args.length == 2) {
          String commands = args[1];
          if (!commands.isEmpty()) {
            instance.execute(commands);
          }
        }
      } else if (args[0].equals("nativemem-exclusion")) {
        // Steps are separated by ';' and each step can be passed one ':'-delimited argument.
        // The child prints outcomes and exits so the parent can assert the admission result.
        runNativememExclusionScenario(args.length > 1 ? args[1] : "");
        System.out.flush();
        System.exit(0);
      } else if (args[0].equals("profiler-sequence")) {
        JavaProfiler instance = JavaProfiler.getInstance();
        if (args.length == 2) {
          for (String step : args[1].split(";")) {
            if (step.equals("STOP")) {
              instance.stop();
            } else if (!step.isEmpty()) {
              instance.execute(step);
            }
          }
        }
      } else if (args[0].equals("lazy-trace-id")) {
        if (args.length < 2 || args[1].isEmpty()) {
          throw new IllegalArgumentException("lazy-trace-id requires a profiler command list");
        }
        JavaProfiler instance = JavaProfiler.getInstance();
        instance.execute(args[1]);
        Class<?> probe = SpinClasses.define("com/datadoghq/profiler/generated/LazyTraceIdProbe");
        probe.getMethod("spin", long.class).invoke(null, 2_000_000_000L);
        // Stopping dumps the recording, which resolves the probe's raw frames.
        instance.stop();
      } else if (args[0].equals("lazy-calibration-preexisting-arrays")) {
        if (args.length < 2 || args[1].isEmpty()) {
          throw new IllegalArgumentException(
              "lazy-calibration-preexisting-arrays requires a profiler command list");
        }
        int dims = Integer.getInteger("ddprof_test.calibration_dims", 0);
        Class<?> arrayClass = Void.class;
        for (int dim = 1; dim <= dims; dim++) {
          for (int i = 0; i < 100; i++) {
            SpinClasses.define("com/datadoghq/profiler/generated/CalibrationGap" + dim + "_" + i);
          }
          arrayClass = java.lang.reflect.Array.newInstance(arrayClass, 0).getClass();
        }
        JavaProfiler instance = JavaProfiler.getInstance();
        instance.execute(args[1]);
        System.out.println(
            "[calibration] klass_trace_id_offset="
                + instance.getDebugCounters().get("klass_trace_id_offset")
                + " arrays="
                + arrayClass.getName());
        instance.stop();
      } else if (args[0].equals("lazy-lifecycle")) {
        runLazyLifecycle(args);
      } else if (args[0].equals("lazy-redefine")) {
        runLazyRedefinition(args);
      } else if (args[0].equals("line-numbers")) {
        if (args.length < 2 || args[1].isEmpty()) {
          throw new IllegalArgumentException("line-numbers requires profiler command lists");
        }
        JavaProfiler instance = JavaProfiler.getInstance();
        for (String commands : args[1].split(";")) {
          instance.execute(commands);
          runLineNumberWorkload();
          // Counters are reset on start, so read them while this session's are current;
          // the dump on stop() resolves the raw frames, so stop first.
          instance.stop();
          System.out.println(
              "[line-numbers] method_resolve_lazy_resolved="
                  + instance.getDebugCounters().get("method_resolve_lazy_resolved"));
        }
      } else if (args[0].equals("entry-frames")) {
        // Unlike the modes above, this one is only meaningful with a running profiler:
        // silently skipping the start would leave the parent process parsing an empty
        // recording and reporting a missing entry frame instead of a missing command.
        if (args.length < 2 || args[1].isEmpty()) {
          throw new IllegalArgumentException("entry-frames requires a profiler command list");
        }
        JavaProfiler instance = JavaProfiler.getInstance();
        instance.execute(args[1]);
        runEntryFrameWorkload();
        // Stop explicitly rather than leaving it to JVM shutdown: the parent process
        // starts reading the recording as soon as this process exits.
        instance.stop();
      } else if (args[0].startsWith("profiler-work:")) {
        long expectedCpuTime = Long.parseLong(args[0].substring("profiler-work:".length()));
        ThreadMXBean thrdBean = ManagementFactory.getThreadMXBean();
        JavaProfiler instance = JavaProfiler.getInstance();
        if (args.length == 2) {
          String commands = args[1];
          if (!commands.isEmpty()) {
            instance.execute(commands);
            worker =
                new Thread(
                    () -> {
                      Random rnd = new Random();
                      LongAdder adder = new LongAdder();
                      long counter = 0;
                      long cpuTime = thrdBean.getThreadCpuTime(Thread.currentThread().getId());
                      while (!Thread.currentThread().isInterrupted()) {
                        adder.add(rnd.nextLong());
                        // make sure we caused some CPU load and print the progress
                        if (++counter % 1000000 == 0) {
                          if (thrdBean.getThreadCpuTime(Thread.currentThread().getId()) - cpuTime
                              > expectedCpuTime * 1_000_000L) {
                            cpuTime = thrdBean.getThreadCpuTime(Thread.currentThread().getId());
                            System.out.println("[working]");
                            System.out.flush();
                          }
                        }
                      }
                      System.out.println("[async] " + adder.sum());
                    });
            worker.start();
          }
        }
      } else if (args[0].equals("leak-cache")) {
        // "<start command>|||<scratch dump path>" packed into one args[1] string rather
        // than extending launch()'s generic (target, commands) contract with a 3rd
        // argument every other mode would have to ignore.
        String[] packed = unpackScenarioArgs("leak-cache", args);
        String commands = packed[0];
        String scratchPath = packed[1];
        JavaProfiler instance = JavaProfiler.getInstance();
        // The scenario itself calls execute(commands) - it needs to seed its cache fixture
        // *before* starting the profiler.
        LeakingCacheScenario.run(instance, commands, Paths.get(scratchPath));
        System.out.flush();
        // Exits here rather than falling through to the shared "[ready]" + stdin-signal
        // handshake: this mode runs to completion in one shot and has already printed its
        // result line.
        System.exit(0);
      } else if (args[0].equals("leak-static-field")) {
        // Same packing as leak-cache (unpackScenarioArgs()).
        String[] packed = unpackScenarioArgs("leak-static-field", args);
        String commands = packed[0];
        String scratchPath = packed[1];
        JavaProfiler instance = JavaProfiler.getInstance();
        StaticFieldGrowingCollectionScenario.run(instance, commands, Paths.get(scratchPath));
        System.out.flush();
        System.exit(0);
      } else if (args[0].equals("leak-correlation") || args[0].equals("leak-correlation-tight")) {
        String[] packed = unpackScenarioArgs(args[0], args);
        JavaProfiler instance = JavaProfiler.getInstance();
        LeakTagCorrelationScenario.run(
            instance, packed[0], Paths.get(packed[1]), args[0].equals("leak-correlation-tight"));
        System.out.flush();
        System.exit(0);
      } else if (args[0].equals("threadlocal-leak")) {
        // Same packing as leak-cache (unpackScenarioArgs()).
        String[] packed = unpackScenarioArgs("threadlocal-leak", args);
        String commands = packed[0];
        String scratchPath = packed[1];
        JavaProfiler instance = JavaProfiler.getInstance();
        ThreadLocalLeakScenario.run(instance, commands, Paths.get(scratchPath));
        System.out.flush();
        System.exit(0);
      } else if (args[0].equals("threadlocal-leak-late")) {
        // Same packing as threadlocal-leak (unpackScenarioArgs()), but the leak thread is
        // started only AFTER the recording began - the regression shape for
        // Profiler::onThreadStart's registerThreadObject() wiring
        // (ThreadLocalLeakScenario.run()'s lateThread comment).
        String[] packed = unpackScenarioArgs("threadlocal-leak-late", args);
        String commands = packed[0];
        String scratchPath = packed[1];
        JavaProfiler instance = JavaProfiler.getInstance();
        ThreadLocalLeakScenario.run(instance, commands, Paths.get(scratchPath), true);
        System.out.flush();
        System.exit(0);
      }
    } finally {
      System.out.println("[ready]");
      System.out.flush();
      System.err.flush();
    }
    // wait for signal to exit
    System.in.read();
    if (worker != null) {
      worker.interrupt();
      worker.join();
    }
  }
}
