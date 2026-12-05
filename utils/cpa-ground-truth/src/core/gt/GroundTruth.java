// Copyright 2026, Datadog, Inc.
package gt;

import datadog.trace.api.CorrelationIdentifier;
import io.opentelemetry.api.GlobalOpenTelemetry;
import io.opentelemetry.api.trace.Span;
import io.opentelemetry.api.trace.Tracer;
import io.opentelemetry.context.Scope;
import java.io.BufferedWriter;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.time.Instant;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.Callable;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.CompletionStage;
import java.util.concurrent.ConcurrentLinkedQueue;
import java.util.concurrent.Executor;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.LinkedBlockingQueue;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.function.BiConsumer;
import java.util.function.Function;
import java.util.function.Supplier;

/**
 * Ground-truth workload for the CPA PoC. Each request is a local root span (OTel API bridged by the
 * dd agent). Every task records its own System.nanoTime start/end; truth.jsonl gets one "request"
 * line and one "task" line per task, plus a "clock" line mapping nanoTime to epoch ns.
 *
 * <p>Usage: GroundTruth outDir warmupSeconds measureSeconds [scenarios]
 *
 * <p>{@code scenarios} is a comma list, default {@code S1,S2,S3,S4} (platform threads, unchanged).
 * S5-S8 run on virtual threads and also write one "vtphase" line per spin/sleep/pinned interval.
 * S7 needs its own JVM with {@code -Djdk.virtualThreadScheduler.parallelism=2
 * -Djdk.virtualThreadScheduler.maxPoolSize=2}, so it cannot be combined with other scenarios.
 * S9 reproduces the prof-viz-java request shape (H2) and writes its repeated tasks as "s9batch" lines.
 * S13 and S13V (a reader parked on a queue another task feeds, platform and virtual threads) run
 * together as the s13 set.
 */
public final class GroundTruth {
  static final long MS = 1_000_000L;
  static volatile long blackhole;

  static final ThreadPoolExecutor BRANCHES = pool("gt-branches-", 3);
  static final ThreadPoolExecutor STAGE = pool("gt-stage-", 2);
  static final ThreadPoolExecutor SATURATED = pool("gt-saturated-", 1);

  static final String DEFAULT_SCENARIOS = "S1,S2,S3,S4";

  static Tracer otel;
  static BufferedWriter out;
  static String phase = "warmup";

  static ThreadPoolExecutor pool(String prefix, int n) {
    AtomicInteger idx = new AtomicInteger();
    ThreadPoolExecutor p =
        new ThreadPoolExecutor(
            n,
            n,
            0,
            TimeUnit.MILLISECONDS,
            new LinkedBlockingQueue<>(),
            r -> {
              Thread t = new Thread(r, prefix + idx.incrementAndGet());
              t.setDaemon(true);
              return t;
            });
    p.prestartAllCoreThreads();
    return p;
  }

  /** CPU busy-spin for exactly {@code nanos} of wall time on the calling thread. */
  static void spin(long nanos) {
    long end = System.nanoTime() + nanos;
    long x = 17;
    while (System.nanoTime() < end) {
      for (int i = 0; i < 2000; i++) {
        x = x * 6364136223846793005L + 1442695040888963407L;
      }
    }
    blackhole = x;
  }

  /** One ground-truth task: named subclasses give distinct CPA taskTypes and stack frames. */
  abstract static class Work implements Supplier<Long>, Callable<Long>, Function<Object, Long> {
    final String role;
    final long spinMs;
    volatile long submitNs;
    volatile long startNs;
    volatile long endNs;
    volatile String thread;

    Work(String role, long spinMs) {
      this.role = role;
      this.spinMs = spinMs;
    }

    final long run() {
      startNs = System.nanoTime();
      thread = Thread.currentThread().getName();
      body();
      endNs = System.nanoTime();
      return spinMs;
    }

    abstract void body();

    @Override
    public Long get() {
      return run();
    }

    @Override
    public Long call() {
      return run();
    }

    @Override
    public Long apply(Object ignored) {
      return run();
    }

    Work submitted() {
      submitNs = System.nanoTime();
      return this;
    }
  }

  static final class S1Branch100 extends Work {
    S1Branch100() { super("S1.branch100", 100); }
    void body() { spin(100 * MS); }
  }

  static final class S1Branch96 extends Work {
    S1Branch96() { super("S1.branch96", 96); }
    void body() { spin(96 * MS); }
  }

  static final class S1Branch95 extends Work {
    S1Branch95() { super("S1.branch95", 95); }
    void body() { spin(95 * MS); }
  }

  static final class S1Stage40 extends Work {
    S1Stage40() { super("S1.stage40", 40); }
    void body() { spin(40 * MS); }
  }

  static final class S2Job30 extends Work {
    S2Job30(int i) { super("S2.job30#" + i, 30); }
    void body() { spin(30 * MS); }
  }

  static final class S3Fast50 extends Work {
    S3Fast50() { super("S3.fast50", 50); }
    void body() { spin(50 * MS); }
  }

  static final class S3Slow120 extends Work {
    S3Slow120() { super("S3.slow120", 120); }
    void body() { spin(120 * MS); }
  }

  static final class S3Stage20 extends Work {
    S3Stage20() { super("S3.stage20", 20); }
    void body() { spin(20 * MS); }
  }

  static final class S4Branch100 extends Work {
    S4Branch100() { super("S4.branch100", 100); }
    void body() { spin(100 * MS); }
  }

  static final class S4Branch96 extends Work {
    S4Branch96() { super("S4.branch96", 96); }
    void body() { spin(96 * MS); }
  }

  static final class S4Branch95 extends Work {
    S4Branch95() { super("S4.branch95", 95); }
    void body() { spin(95 * MS); }
  }

  /** Request bookkeeping: root span bounds and its tasks. */
  static final class Req {
    final String scenario;
    final int index;
    final Span span;
    final List<Work> tasks = new ArrayList<>();
    final CompletableFuture<Void> finished = new CompletableFuture<>();
    long localRootSpanId;
    String otelSpanId;
    long rootStartNs;
    volatile long rootEndNs;
    String rootThread;
    long rootTailStartNs;
    long rootTailEndNs;
    long rootBlockStartNs;
    long rootBlockEndNs;
    String rootTailCarrier; // S8 only: carrier of the VT root's tail spin
    S9Req s9; // S9 only: the request's truth

    Req(String scenario, int index) {
      this.scenario = scenario;
      this.index = index;
      // operation.name makes the CPA anchor's taskType (the analyzer endpoint) per scenario
      this.span =
          otel.spanBuilder("gt." + scenario)
              .setNoParent()
              .setAttribute("operation.name", "gt." + scenario)
              .startSpan();
      this.rootStartNs = System.nanoTime();
      this.rootThread = Thread.currentThread().getName();
    }

    void bindIds() {
      localRootSpanId = Long.parseLong(CorrelationIdentifier.getSpanId());
      otelSpanId = span.getSpanContext().getSpanId();
    }

    <W extends Work> W add(W w) {
      tasks.add(w);
      return w;
    }

    /** Ends the root span from whatever thread completes the request (non-blocking root). */
    void endRoot() {
      rootEndNs = System.nanoTime();
      span.end();
      finished.complete(null);
    }
  }

  /** Named finisher so the whenComplete CPA task has a readable taskType. */
  static final class RootFinisher implements BiConsumer<Object, Throwable> {
    final Req req;

    RootFinisher(Req req) {
      this.req = req;
    }

    @Override
    public void accept(Object v, Throwable t) {
      req.endRoot();
    }
  }

  static Req s1(int i) {
    Req r = new Req("S1", i);
    try (Scope ignored = r.span.makeCurrent()) {
      r.bindIds();
      Work b1 = r.add(new S1Branch100()), b2 = r.add(new S1Branch96()), b3 = r.add(new S1Branch95());
      Work st = r.add(new S1Stage40());
      CompletableFuture<Long> f1 = CompletableFuture.supplyAsync(b1.submitted(), BRANCHES);
      CompletableFuture<Long> f2 = CompletableFuture.supplyAsync(b2.submitted(), BRANCHES);
      CompletableFuture<Long> f3 = CompletableFuture.supplyAsync(b3.submitted(), BRANCHES);
      st.submitted();
      CompletableFuture.allOf(f1, f2, f3)
          .thenApplyAsync(st, STAGE)
          .whenComplete(new RootFinisher(r));
    }
    r.finished.join();
    return r;
  }

  static Req s2(int i) {
    Req r = new Req("S2", i);
    try (Scope ignored = r.span.makeCurrent()) {
      r.bindIds();
      AtomicInteger remaining = new AtomicInteger(4);
      CompletableFuture<Object> done = new CompletableFuture<>();
      done.whenComplete(new RootFinisher(r));
      for (int k = 0; k < 4; k++) {
        Work job = r.add(new S2Job30(k));
        Callable<Long> wrapped = new S2Submit(job, remaining, done);
        job.submitted();
        Future<Long> ignoredFuture = SATURATED.submit(wrapped);
      }
    }
    r.finished.join();
    return r;
  }

  /** The 4th job to finish completes the request future (and so ends the root span). */
  static final class S2Submit implements Callable<Long> {
    final Work job;
    final AtomicInteger remaining;
    final CompletableFuture<Object> done;

    S2Submit(Work job, AtomicInteger remaining, CompletableFuture<Object> done) {
      this.job = job;
      this.remaining = remaining;
      this.done = done;
    }

    @Override
    public Long call() {
      long v = job.run();
      if (remaining.decrementAndGet() == 0) {
        done.complete(v);
      }
      return v;
    }
  }

  static Req s3(int i) {
    Req r = new Req("S3", i);
    CompletableFuture<Long> slow;
    try (Scope ignored = r.span.makeCurrent()) {
      r.bindIds();
      Work fast = r.add(new S3Fast50()), slw = r.add(new S3Slow120());
      Work st = r.add(new S3Stage20());
      CompletableFuture<Long> f1 = CompletableFuture.supplyAsync(fast.submitted(), BRANCHES);
      slow = CompletableFuture.supplyAsync(slw.submitted(), BRANCHES);
      st.submitted();
      CompletableFuture.anyOf(f1, slow).thenApplyAsync(st, STAGE).whenComplete(new RootFinisher(r));
    }
    r.finished.join();
    slow.join(); // outside the root scope: keep requests from overlapping on the branches pool
    return r;
  }

  static Req s4(int i) {
    Req r = new Req("S4", i);
    try (Scope ignored = r.span.makeCurrent()) {
      r.bindIds();
      Work b1 = r.add(new S4Branch100()), b2 = r.add(new S4Branch96()), b3 = r.add(new S4Branch95());
      CompletableFuture<Long> f1 = CompletableFuture.supplyAsync(b1.submitted(), BRANCHES);
      CompletableFuture<Long> f2 = CompletableFuture.supplyAsync(b2.submitted(), BRANCHES);
      CompletableFuture<Long> f3 = CompletableFuture.supplyAsync(b3.submitted(), BRANCHES);
      r.rootBlockStartNs = System.nanoTime();
      CompletableFuture.allOf(f1, f2, f3).join();
      r.rootBlockEndNs = System.nanoTime();
      r.rootTailStartNs = System.nanoTime();
      s4RootTail();
      r.rootTailEndNs = System.nanoTime();
      r.endRoot();
    }
    return r;
  }

  static void s4RootTail() {
    spin(20 * MS);
  }

  // ---------------------------------------------------------------- virtual-thread scenarios S5-S8

  /** One virtual thread per task; created lazily so S1-S4 runs start no virtual-thread machinery. */
  static volatile ExecutorService vtExec;

  static ExecutorService vtExec() {
    if (vtExec == null) {
      synchronized (GroundTruth.class) {
        if (vtExec == null) {
          vtExec = Executors.newVirtualThreadPerTaskExecutor();
        }
      }
    }
    return vtExec;
  }

  /** One truth interval of a VT task: spin (runnable), sleep (parked, unmounted unless pinned) or pinned. */
  record Phase(String kind, long startNs, long endNs, String vthread, String carrier, String carrierAfter) {}

  /** "VirtualThread[#35]/runnable@ForkJoinPool-1-worker-2" -> {"#35", "ForkJoinPool-1-worker-2"}. */
  static String[] vtIds() {
    Thread t = Thread.currentThread();
    if (!t.isVirtual()) {
      return new String[] {"platform", t.getName()};
    }
    String s = t.toString();
    int at = s.lastIndexOf('@');
    return new String[] {"#" + t.threadId(), at < 0 ? "?" : s.substring(at + 1)};
  }

  /** A task that runs on a virtual thread and records each of its phases. */
  abstract static class VtWork extends Work {
    final List<Phase> phases = new ArrayList<>();
    volatile String vthread;

    VtWork(String role, long ms) {
      super(role, ms);
    }

    void spinPhase(long ms) {
      String[] a = vtIds();
      long s = System.nanoTime();
      spin(ms * MS);
      long e = System.nanoTime();
      phases.add(new Phase("spin", s, e, a[0], a[1], vtIds()[1]));
    }

    void sleepPhase(long ms) {
      String[] a = vtIds();
      long s = System.nanoTime();
      try {
        Thread.sleep(ms);
      } catch (InterruptedException ex) {
        Thread.currentThread().interrupt();
      }
      long e = System.nanoTime();
      phases.add(new Phase("sleep", s, e, a[0], a[1], vtIds()[1]));
    }

    void pinnedPhase(long startNs, String[] a) {
      phases.add(new Phase("pinned", startNs, System.nanoTime(), a[0], a[1], vtIds()[1]));
    }
  }

  /*
   * The frame that parks must be task-specific: after a remount the profiler's stack walk stops at the
   * continuation's return barrier, so only the frames from the parking frame up are visible. Each body()
   * therefore calls spinPhase/sleepPhase itself instead of a shared helper.
   */

  /** S5: 4 VTs spin 20 ms, sleep 20 ms (all at once), spin 60/40/30/20 ms; the platform root joins. */
  static final class S5Work0 extends VtWork {
    S5Work0() { super("S5.work0", 100); }
    void body() { spinPhase(20); sleepPhase(20); spinPhase(60); }
  }

  static final class S5Work1 extends VtWork {
    S5Work1() { super("S5.work1", 80); }
    void body() { spinPhase(20); sleepPhase(20); spinPhase(40); }
  }

  static final class S5Work2 extends VtWork {
    S5Work2() { super("S5.work2", 70); }
    void body() { spinPhase(20); sleepPhase(20); spinPhase(30); }
  }

  static final class S5Work3 extends VtWork {
    S5Work3() { super("S5.work3", 60); }
    void body() { spinPhase(20); sleepPhase(20); spinPhase(20); }
  }

  /** S6: spin 10, sleep 20, spin 10 inside synchronized; JDK 21-23 pin the VT, JDK 24+ unmount it. */
  static final class S6Pin0 extends VtWork {
    final Object lock = new Object(); // one lock per task: no monitor contention, only pinning

    S6Pin0() { super("S6.pin0", 40); }

    void body() {
      synchronized (lock) {
        String[] a = vtIds();
        long s = System.nanoTime();
        spinPhase(10);
        sleepPhase(20);
        spinPhase(10);
        pinnedPhase(s, a);
      }
    }
  }

  static final class S6Pin1 extends VtWork {
    final Object lock = new Object();

    S6Pin1() { super("S6.pin1", 40); }

    void body() {
      synchronized (lock) {
        String[] a = vtIds();
        long s = System.nanoTime();
        spinPhase(10);
        sleepPhase(20);
        spinPhase(10);
        pinnedPhase(s, a);
      }
    }
  }

  /** S7: 8 VTs spin 20 ms on a 2-carrier scheduler: four waves, queue waits 0/0/20/20/40/40/60/60 ms. */
  static final class S7Work0 extends VtWork { S7Work0() { super("S7.work0", 20); } void body() { spinPhase(20); } }
  static final class S7Work1 extends VtWork { S7Work1() { super("S7.work1", 20); } void body() { spinPhase(20); } }
  static final class S7Work2 extends VtWork { S7Work2() { super("S7.work2", 20); } void body() { spinPhase(20); } }
  static final class S7Work3 extends VtWork { S7Work3() { super("S7.work3", 20); } void body() { spinPhase(20); } }
  static final class S7Work4 extends VtWork { S7Work4() { super("S7.work4", 20); } void body() { spinPhase(20); } }
  static final class S7Work5 extends VtWork { S7Work5() { super("S7.work5", 20); } void body() { spinPhase(20); } }
  static final class S7Work6 extends VtWork { S7Work6() { super("S7.work6", 20); } void body() { spinPhase(20); } }
  static final class S7Work7 extends VtWork { S7Work7() { super("S7.work7", 20); } void body() { spinPhase(20); } }

  /** S8: S4 with a virtual-thread root (started without a context) and virtual-thread branches. */
  static final class S8Branch100 extends VtWork {
    S8Branch100() { super("S8.branch100", 100); }
    void body() { spinPhase(100); }
  }

  static final class S8Branch96 extends VtWork {
    S8Branch96() { super("S8.branch96", 96); }
    void body() { spinPhase(96); }
  }

  static final class S8Branch95 extends VtWork {
    S8Branch95() { super("S8.branch95", 95); }
    void body() { spinPhase(95); }
  }

  /** Root forks via supplyAsync on the VT executor and parks in allOf().join() (CompletableFuture JOIN_AND). */
  static Req forkJoinVt(String scenario, int i, Work... ws) {
    Req r = new Req(scenario, i);
    try (Scope ignored = r.span.makeCurrent()) {
      r.bindIds();
      List<CompletableFuture<Long>> fs = new ArrayList<>();
      for (Work w : ws) {
        r.add(w);
        fs.add(CompletableFuture.supplyAsync(w.submitted(), vtExec()));
      }
      r.rootBlockStartNs = System.nanoTime();
      CompletableFuture.allOf(fs.toArray(new CompletableFuture<?>[0])).join();
      r.rootBlockEndNs = System.nanoTime();
      r.endRoot();
    }
    return r;
  }

  static Req s5(int i) {
    return forkJoinVt("S5", i, new S5Work0(), new S5Work1(), new S5Work2(), new S5Work3());
  }

  /** S6 uses executor.submit(Callable) and Future.get (FutureTask path, no CompletableFuture join edge). */
  static Req s6(int i) throws Exception {
    Req r = new Req("S6", i);
    try (Scope ignored = r.span.makeCurrent()) {
      r.bindIds();
      Work p0 = r.add(new S6Pin0()), p1 = r.add(new S6Pin1());
      Future<Long> f0 = vtExec().submit((Callable<Long>) p0.submitted());
      Future<Long> f1 = vtExec().submit((Callable<Long>) p1.submitted());
      r.rootBlockStartNs = System.nanoTime();
      f0.get();
      f1.get();
      r.rootBlockEndNs = System.nanoTime();
      r.endRoot();
    }
    return r;
  }

  static Req s7(int i) {
    return forkJoinVt("S7", i, new S7Work0(), new S7Work1(), new S7Work2(), new S7Work3(), new S7Work4(),
        new S7Work5(), new S7Work6(), new S7Work7());
  }

  /** The driver (no active span) starts an unnamed VT that owns the whole request. */
  static Req s8(int i) throws Exception {
    Req[] holder = new Req[1];
    Throwable[] err = new Throwable[1];
    Thread vt =
        Thread.ofVirtual().unstarted(
            () -> {
              try {
                holder[0] = s8Body(i);
              } catch (Throwable t) {
                err[0] = t;
              }
            });
    vt.start();
    vt.join();
    if (err[0] != null) {
      throw new IllegalStateException("S8 root failed", err[0]);
    }
    return holder[0];
  }

  static Req s8Body(int i) {
    Req r = new Req("S8", i);
    r.rootThread = "VT" + vtIds()[0] + "@" + vtIds()[1];
    try (Scope ignored = r.span.makeCurrent()) {
      r.bindIds();
      Work b1 = r.add(new S8Branch100()), b2 = r.add(new S8Branch96()), b3 = r.add(new S8Branch95());
      CompletableFuture<Long> f1 = CompletableFuture.supplyAsync(b1.submitted(), vtExec());
      CompletableFuture<Long> f2 = CompletableFuture.supplyAsync(b2.submitted(), vtExec());
      CompletableFuture<Long> f3 = CompletableFuture.supplyAsync(b3.submitted(), vtExec());
      r.rootBlockStartNs = System.nanoTime();
      CompletableFuture.allOf(f1, f2, f3).join();
      r.rootBlockEndNs = System.nanoTime();
      r.rootTailStartNs = System.nanoTime();
      r.rootTailCarrier = vtIds()[1];
      s8RootTail();
      r.rootTailEndNs = System.nanoTime();
      r.endRoot();
    }
    return r;
  }

  static void s8RootTail() {
    spin(20 * MS);
  }

  // ---------------------------------------------------------------- S9: prof-viz-java request shape (H2)

  /*
   * S9 mirrors a prof-viz-java flame-graph request. The root starts on the driver ("server") thread and
   * returns at once. A gRPC-like call delivers MESSAGES frames on a transport thread (epollEventLoopGroup-*)
   * that re-activates the client span for each frame and hands one MessagesAvailable runnable per frame
   * to a per-call SerializingExecutor on grpc-default-executor. The last message completes the call;
   * a query lambda (S9QueryService$$Lambda) then forks PARTS supplyAsync parts, one thenApply merge
   * lambda per part, joins them in chunks and spins its tail. The controller future's whenComplete
   * callback (S9ResponseFlow, as Micronaut's execution flow) writes on default-eventLoopGroup-3-1
   * (S9Outbound completes the response), and the write's flush listener, run on that event loop with
   * no context, finishes the root span (as Netty's write-completion listener). With -Dgt.s9.finish=reattach
   * the listener runs inside S9Outbound instead and re-attaches the stored request context to finish the span,
   * as measured on prof-viz-java (HttpServerResponseTracingHandler.finishSpan). With -Dgt.s9.flow=inline the
   * response flow is Micronaut's CompletableFutureExecutionFlowImpl chain: onErrorResume (exceptionallyCompose,
   * S9ErrorResume) then onComplete (whenComplete, S9ResponseFlow), both registered at request start and run
   * inline by the query thread that completes the controller future.
   */

  /** S9 sizes and timings: system properties, read when S9 first runs. */
  static final class S9Conf {
    static final int MESSAGES = Integer.getInteger("gt.s9.messages", 300);
    static final int PARTS = Integer.getInteger("gt.s9.parts", 400);
    static final int JOIN_CHUNK = Integer.getInteger("gt.s9.joinChunk", 64);
    static final long FRAME_US = Long.getLong("gt.s9.frameUs", 100);
    static final long MESSAGE_US = Long.getLong("gt.s9.messageUs", 50);
    static final long PART_US = Long.getLong("gt.s9.partUs", 2000);
    static final long MERGE_US = Long.getLong("gt.s9.mergeUs", 20);
    static final long QUERY_TAIL_US = Long.getLong("gt.s9.queryTailUs", 10000);
    static final long WRITE_US = Long.getLong("gt.s9.writeUs", 2000);
    static final long FLUSH_US = Long.getLong("gt.s9.flushUs", 500);
    // "listener": a plain IO thread flushes and queues the finishing listener on the event loop with no
    // context; "reattach": the write completes inside S9Outbound, whose listener re-attaches the stored
    // request context and finishes the span there (Netty's HttpServerResponseTracingHandler)
    static final String FINISH = System.getProperty("gt.s9.finish", "listener");
    static final boolean REATTACH = "reattach".equals(FINISH);
    // "direct": whenComplete(S9ResponseFlow) on the controller future; "inline": Micronaut's flow chain
    // exceptionallyCompose(S9ErrorResume).whenComplete(S9ResponseFlow), run inline by the completer
    static final String FLOW = System.getProperty("gt.s9.flow", "direct");
    static final boolean FLOW_INLINE = "inline".equals(FLOW);
    // -Dgt.s9.flowReattach=true: S9ResponseFlow submits S9Outbound inside the re-attached stored request
    // context, as Micronaut's CompletableFutureExecutionFlowImpl lambda does before OutboundAccessImpl writes
    static final boolean FLOW_REATTACH = Boolean.getBoolean("gt.s9.flowReattach");

    static String meta() {
      return ",\"s9Messages\":" + MESSAGES + ",\"s9Parts\":" + PARTS + ",\"s9JoinChunk\":" + JOIN_CHUNK
          + ",\"s9FrameUs\":" + FRAME_US + ",\"s9MessageUs\":" + MESSAGE_US + ",\"s9PartUs\":" + PART_US
          + ",\"s9MergeUs\":" + MERGE_US + ",\"s9QueryTailUs\":" + QUERY_TAIL_US + ",\"s9WriteUs\":" + WRITE_US
          + ",\"s9FlushUs\":" + FLUSH_US + ",\"s9Finish\":\"" + FINISH + "\""
          + (FLOW_INLINE ? ",\"s9Flow\":\"" + FLOW + "\"" : "")
          + (FLOW_REATTACH ? ",\"s9FlowReattach\":\"true\"" : "");
    }
  }

  /** S9 threads, started by {@link #init} on the driver before any request context is current. */
  static final class S9Env {
    static final ThreadPoolExecutor EVENT_LOOP = pool("default-eventLoopGroup-3-", 1);
    static final ThreadPoolExecutor GRPC_EXECUTOR = pool("grpc-default-executor-", 1);
    static final ThreadPoolExecutor QUERY = pool("gt-s9-query-", 2);
    static final ThreadPoolExecutor PARTS = pool("gt-s9-parts-", 4);
    static final S9Transport[] TRANSPORT = {
      new S9Transport("epollEventLoopGroup-3-1"), new S9Transport("epollEventLoopGroup-3-2")
    };
    static final S9Io IO = new S9Io("gt-s9-io-1");

    static void init() {}
  }

  /** Transport event loop: plain thread fed by an uninstrumented queue, like frames from the network. */
  static final class S9Transport extends Thread {
    final LinkedBlockingQueue<S9Call> calls = new LinkedBlockingQueue<>();

    S9Transport(String name) {
      super(name);
      setDaemon(true);
      start();
    }

    @Override
    public void run() {
      while (true) {
        try {
          calls.take().deliver();
        } catch (InterruptedException e) {
          return;
        }
      }
    }
  }

  /** Socket flush: a plain thread that, once a write is flushed, queues its listener on the event loop. */
  static final class S9Io extends Thread {
    final LinkedBlockingQueue<S9Req> writes = new LinkedBlockingQueue<>();

    S9Io(String name) {
      super(name);
      setDaemon(true);
      start();
    }

    @Override
    public void run() {
      while (true) {
        try {
          S9Req s = writes.take();
          s.flushStartNs = System.nanoTime();
          spin(S9Conf.FLUSH_US * 1000);
          s.flushEndNs = System.nanoTime();
          // this thread never has a context: the listener runs on the event loop without one
          S9Env.EVENT_LOOP.execute(new S9FlushListener(s));
        } catch (InterruptedException e) {
          return;
        }
      }
    }
  }

  /** Per-call serial executor (gRPC SerializingExecutor): drains its queue on the delegate executor. */
  static final class S9SerializingExecutor implements Executor, Runnable {
    final ConcurrentLinkedQueue<Runnable> queue = new ConcurrentLinkedQueue<>();
    final AtomicBoolean scheduled = new AtomicBoolean();

    @Override
    public void execute(Runnable r) {
      queue.add(r);
      schedule();
    }

    void schedule() {
      if (scheduled.compareAndSet(false, true)) {
        S9Env.GRPC_EXECUTOR.execute(this);
      }
    }

    @Override
    public void run() {
      Runnable r;
      while ((r = queue.poll()) != null) {
        r.run();
      }
      scheduled.set(false);
      if (!queue.isEmpty()) {
        schedule();
      }
    }
  }

  /** The client call: transport callbacks, per-message listener runs and the call's response future. */
  static final class S9Call {
    final S9Req s;
    final Span clientSpan;
    final int n;
    final S9SerializingExecutor serial = new S9SerializingExecutor();
    final CompletableFuture<Long> response = new CompletableFuture<>();
    final CompletableFuture<Void> transportDone = new CompletableFuture<>();
    final long[] tStart, tCtx, tEnd, mStart, mEnd;
    final String[] mThread;
    String tThread;
    long sum; // only touched by the serial executor's runs, which never overlap
    long closeNs;
    String closeThread;

    S9Call(S9Req s, Span clientSpan, int n) {
      this.s = s;
      this.clientSpan = clientSpan;
      this.n = n;
      tStart = new long[n];
      tCtx = new long[n];
      tEnd = new long[n];
      mStart = new long[n];
      mEnd = new long[n];
      mThread = new String[n];
    }

    /** Transport thread: decode each frame outside the context, then dispatch it with the span current. */
    void deliver() {
      tThread = Thread.currentThread().getName();
      for (int k = 0; k < n; k++) {
        tStart[k] = System.nanoTime();
        spin(S9Conf.FRAME_US * 1000);
        tCtx[k] = System.nanoTime();
        try (Scope ignored = clientSpan.makeCurrent()) {
          serial.execute(new S9MessagesAvailable(this, k));
        }
        tEnd[k] = System.nanoTime();
      }
      transportDone.complete(null);
    }
  }

  /** One gRPC message delivered to the listener; the last one closes the call. */
  static final class S9MessagesAvailable implements Runnable {
    final S9Call c;
    final int k;

    S9MessagesAvailable(S9Call c, int k) {
      this.c = c;
      this.k = k;
    }

    @Override
    public void run() {
      c.mStart[k] = System.nanoTime();
      c.mThread[k] = Thread.currentThread().getName();
      spin(S9Conf.MESSAGE_US * 1000);
      c.sum += k;
      if (k == c.n - 1) {
        c.clientSpan.end();
        c.closeNs = System.nanoTime();
        c.closeThread = c.mThread[k];
        c.response.complete(c.sum);
      }
      c.mEnd[k] = System.nanoTime();
    }
  }

  /** The query stage is a lambda declared here, so its CPA taskType is S9QueryService$$Lambda. */
  static final class S9QueryService {
    static CompletableFuture<Long> query(S9Req s, CompletableFuture<Long> grpc) {
      return grpc.thenApplyAsync(v -> fanOut(s, v), S9Env.QUERY);
    }

    static long fanOut(S9Req s, long grpcResult) {
      s.qStart = System.nanoTime();
      s.qThread = Thread.currentThread().getName();
      int p = s.pStart.length;
      List<CompletableFuture<Long>> parts = new ArrayList<>(p);
      for (int k = 0; k < p; k++) {
        s.pSubmit[k] = System.nanoTime();
        parts.add(CompletableFuture.supplyAsync(new S9Part(s, k), S9Env.PARTS));
      }
      List<CompletableFuture<Long>> merged = new ArrayList<>(p);
      for (int k = 0; k < p; k++) {
        merged.add(parts.get(k).thenApply(S9Merger.stage(s, k)));
      }
      for (int i = 0; i < p; i += S9Conf.JOIN_CHUNK) {
        CompletableFuture.allOf(merged.subList(i, Math.min(p, i + S9Conf.JOIN_CHUNK)).toArray(new CompletableFuture<?>[0]))
            .join();
      }
      long sum = grpcResult;
      for (CompletableFuture<Long> f : merged) {
        sum += f.join();
      }
      s.qTailStart = System.nanoTime();
      spin(S9Conf.QUERY_TAIL_US * 1000);
      s.qEnd = System.nanoTime();
      return sum;
    }
  }

  /** One fan-out part (profile decode). */
  static final class S9Part implements Supplier<Long> {
    final S9Req s;
    final int k;

    S9Part(S9Req s, int k) {
      this.s = s;
      this.k = k;
    }

    @Override
    public Long get() {
      s.pStart[k] = System.nanoTime();
      s.pThread[k] = Thread.currentThread().getName();
      spin(S9Conf.PART_US * 1000);
      s.pEnd[k] = System.nanoTime();
      return (long) k;
    }
  }

  /** Per-part merge stage, a lambda declared here (taskType S9Merger$$Lambda). */
  static final class S9Merger {
    static Function<Long, Long> stage(S9Req s, int k) {
      return v -> {
        s.gStart[k] = System.nanoTime();
        s.gThread[k] = Thread.currentThread().getName();
        spin(S9Conf.MERGE_US * 1000);
        s.gEnd[k] = System.nanoTime();
        return v;
      };
    }
  }

  /**
   * Micronaut's onErrorResume (CompletableFutureExecutionFlowImpl.exceptionallyCompose): on success the JDK
   * completes its stage with the controller's value without calling it.
   */
  static final class S9ErrorResume implements Function<Throwable, CompletionStage<Long>> {
    @Override
    public CompletionStage<Long> apply(Throwable t) {
      return CompletableFuture.completedFuture(-1L);
    }
  }

  /** whenComplete callback on the controller future (Micronaut execution flow): writes on the event loop. */
  static final class S9ResponseFlow implements BiConsumer<Long, Throwable> {
    final S9Req s;

    S9ResponseFlow(S9Req s) {
      this.s = s;
    }

    @Override
    public void accept(Long v, Throwable t) {
      s.fStart = System.nanoTime();
      s.fThread = Thread.currentThread().getName();
      s.oSubmit = System.nanoTime();
      if (S9Conf.FLOW_REATTACH) {
        try (Scope ignored = s.requestContext.makeCurrent()) {
          S9Env.EVENT_LOOP.execute(new S9Outbound(s, v == null ? -1 : v));
        }
      } else {
        S9Env.EVENT_LOOP.execute(new S9Outbound(s, v == null ? -1 : v));
      }
      s.fEnd = System.nanoTime();
    }
  }

  /** Event-loop write (Micronaut OutboundAccessImpl): encodes, completes the response, hands off the flush. */
  static final class S9Outbound implements Runnable {
    final S9Req s;
    final long v;

    S9Outbound(S9Req s, long v) {
      this.s = s;
      this.v = v;
    }

    @Override
    public void run() {
      s.oStart = System.nanoTime();
      s.oThread = Thread.currentThread().getName();
      spin(S9Conf.WRITE_US * 1000);
      s.responseCompleteNs = System.nanoTime();
      s.responseThread = s.oThread;
      s.response.complete(v);
      s.writeNs = System.nanoTime();
      if (S9Conf.REATTACH) {
        s.flushStartNs = System.nanoTime();
        spin(S9Conf.FLUSH_US * 1000);
        s.flushEndNs = System.nanoTime();
        s.oEnd = System.nanoTime();
        try (Scope ignored = s.requestContext.makeCurrent()) {
          s.spanFinishThread = Thread.currentThread().getName();
          s.r.endRoot();
        }
        return;
      }
      S9Env.IO.writes.add(s);
      s.oEnd = System.nanoTime();
    }
  }

  /** Write-completion listener: runs on the event loop with no context and finishes the root span. */
  static final class S9FlushListener implements Runnable {
    final S9Req s;

    S9FlushListener(S9Req s) {
      this.s = s;
    }

    @Override
    public void run() {
      s.spanFinishThread = Thread.currentThread().getName();
      s.r.endRoot();
    }
  }

  /** S9 truth; every field is written before the root span ends, which the driver waits for. */
  static final class S9Req {
    final Req r;
    final CompletableFuture<Long> response = new CompletableFuture<>();
    final long[] pSubmit, pStart, pEnd, gStart, gEnd;
    final String[] pThread, gThread;
    S9Call call;
    io.opentelemetry.context.Context requestContext; // the root's context, stored as a server handler does
    long dispatchNs, qStart, qTailStart, qEnd, fStart, fEnd, oSubmit, oStart, oEnd, responseCompleteNs, writeNs;
    long flushStartNs, flushEndNs;
    String qThread, fThread, oThread, responseThread, spanFinishThread;

    S9Req(Req r, int parts) {
      this.r = r;
      pSubmit = new long[parts];
      pStart = new long[parts];
      pEnd = new long[parts];
      gStart = new long[parts];
      gEnd = new long[parts];
      pThread = new String[parts];
      gThread = new String[parts];
    }
  }

  static Req s9(int i) {
    S9Env.init(); // first S9 request: start its threads while no request context is current
    Req r = new Req("S9", i);
    S9Req s = new S9Req(r, S9Conf.PARTS);
    r.s9 = s;
    try (Scope ignored = r.span.makeCurrent()) {
      r.bindIds();
      s.requestContext = io.opentelemetry.context.Context.current();
      Span client = otel.spanBuilder("gt.s9.grpc").setAttribute("operation.name", "gt.s9.grpc").startSpan();
      s.call = new S9Call(s, client, S9Conf.MESSAGES);
      CompletableFuture<Long> controller = S9QueryService.query(s, s.call.response);
      if (S9Conf.FLOW_INLINE) {
        controller.exceptionallyCompose(new S9ErrorResume()).whenComplete(new S9ResponseFlow(s));
      } else {
        controller.whenComplete(new S9ResponseFlow(s));
      }
      s.dispatchNs = System.nanoTime();
      S9Env.TRANSPORT[i & 1].calls.add(s.call);
    }
    r.finished.join();
    s.call.transportDone.join();
    return r;
  }

  static void s9Fields(StringBuilder sb, Req r) {
    S9Req s = r.s9;
    S9Call c = s.call;
    sb.append(",\"s9Messages\":").append(c.n).append(",\"s9Parts\":").append(s.pStart.length)
        .append(",\"dispatchNs\":").append(s.dispatchNs)
        .append(",\"transportThread\":\"").append(c.tThread)
        .append("\",\"grpcCompleteNs\":").append(c.closeNs)
        .append(",\"grpcCompleteThread\":\"").append(c.closeThread)
        .append("\",\"queryTailStartNs\":").append(s.qTailStart)
        .append(",\"responseCompleteNs\":").append(s.responseCompleteNs)
        .append(",\"responseThread\":\"").append(s.responseThread)
        .append("\",\"responseCompleter\":\"S9.outbound\",\"writeNs\":").append(s.writeNs)
        .append(",\"flushStartNs\":").append(s.flushStartNs)
        .append(",\"flushEndNs\":").append(s.flushEndNs)
        .append(",\"spanFinishNs\":").append(r.rootEndNs)
        .append(",\"spanFinishThread\":\"").append(s.spanFinishThread).append('"');
  }

  /** S9: task lines for the single tasks, then one s9batch line per repeated task kind. */
  static void recordS9(Req r) throws IOException {
    S9Req s = r.s9;
    S9Call c = s.call;
    s9Task(r, "S9.query", "gt.GroundTruth$S9QueryService$$Lambda", S9Conf.QUERY_TAIL_US / 1000, s.qThread, c.closeNs,
        s.qStart, s.qEnd);
    s9Task(r, "S9.responseFlow", "gt.GroundTruth$S9ResponseFlow", 0, s.fThread, s.qEnd, s.fStart, s.fEnd);
    s9Task(r, "S9.outbound", "gt.GroundTruth$S9Outbound", S9Conf.WRITE_US / 1000, s.oThread, s.oSubmit, s.oStart, s.oEnd);
    String[] tThreads = new String[c.n];
    java.util.Arrays.fill(tThreads, c.tThread);
    s9Batch(r, "S9.transport", "transport-callback", c.tStart, c.tEnd, tThreads, "ctxStartNs", c.tCtx);
    s9Batch(r, "S9.message", "gt.GroundTruth$S9MessagesAvailable", c.mStart, c.mEnd, c.mThread, null, null);
    s9Batch(r, "S9.part", "gt.GroundTruth$S9Part", s.pStart, s.pEnd, s.pThread, "submitNs", s.pSubmit);
    s9Batch(r, "S9.merge", "gt.GroundTruth$S9Merger$$Lambda", s.gStart, s.gEnd, s.gThread, null, null);
  }

  static void s9Task(Req r, String role, String cls, long spinMs, String thread, long submitNs, long startNs, long endNs)
      throws IOException {
    write("{\"type\":\"task\",\"phase\":\"" + phase + "\",\"scenario\":\"S9\",\"index\":" + r.index
        + ",\"localRootSpanId\":" + r.localRootSpanId + ",\"role\":\"" + role + "\",\"taskClass\":\"" + cls
        + "\",\"spinMs\":" + spinMs + ",\"thread\":\"" + thread + "\",\"submitNs\":" + submitNs + ",\"startNs\":"
        + startNs + ",\"endNs\":" + endNs + "}");
  }

  static void s9Batch(Req r, String role, String cls, long[] start, long[] end, String[] thread, String extraKey,
      long[] extra) throws IOException {
    StringBuilder sb = new StringBuilder();
    sb.append("{\"type\":\"s9batch\",\"phase\":\"").append(phase).append("\",\"scenario\":\"S9\",\"index\":")
        .append(r.index).append(",\"localRootSpanId\":").append(r.localRootSpanId).append(",\"role\":\"").append(role)
        .append("\",\"taskClass\":\"").append(cls).append("\",\"n\":").append(start.length);
    longs(sb, "startNs", start);
    longs(sb, "endNs", end);
    if (extraKey != null) {
      longs(sb, extraKey, extra);
    }
    sb.append(",\"thread\":[");
    for (int k = 0; k < thread.length; k++) {
      sb.append(k == 0 ? "\"" : ",\"").append(thread[k]).append('"');
    }
    write(sb.append("]}").toString());
  }

  static void longs(StringBuilder sb, String key, long[] v) {
    sb.append(",\"").append(key).append("\":[");
    for (int k = 0; k < v.length; k++) {
      if (k > 0) {
        sb.append(',');
      }
      sb.append(v[k]);
    }
    sb.append(']');
  }

  // ---------------------------------------------------------------- S13: a reader parked on a queue another task feeds

  /*
   * S13 (platform threads) and S13V (virtual threads): the reader spins 10 ms, parks on a BlockingQueue
   * until the feeder puts an item (the feeder spins 40 ms first), spins 10 ms, then polls the empty queue
   * for 30 ms (a timeout that no task ends) and spins 10 ms. The root joins both. The reader's park is
   * ended by the feeder's unpark, so its wait is linked to the feeder; the timed poll is ended by the clock,
   * so no edge may name a task for it.
   */
  static final long S13_FEED_SPIN_MS = 40;

  static final class S13Reader extends Work {
    final LinkedBlockingQueue<Long> queue;

    S13Reader(LinkedBlockingQueue<Long> queue) {
      super("S13.reader", 70);
      this.queue = queue;
    }

    void body() {
      try {
        spin(10 * MS);
        queue.take();
        spin(10 * MS);
        if (queue.poll(30, TimeUnit.MILLISECONDS) != null) {
          throw new IllegalStateException("S13: the timed poll found an item");
        }
        spin(10 * MS);
      } catch (InterruptedException e) {
        Thread.currentThread().interrupt();
      }
    }
  }

  static final class S13Feeder extends Work {
    final LinkedBlockingQueue<Long> queue;

    S13Feeder(LinkedBlockingQueue<Long> queue) {
      super("S13.feeder", S13_FEED_SPIN_MS + 10);
      this.queue = queue;
    }

    void body() {
      spin(S13_FEED_SPIN_MS * MS);
      queue.add(1L);
      spin(10 * MS);
    }
  }

  static final class S13VReader extends VtWork {
    final LinkedBlockingQueue<Long> queue;

    S13VReader(LinkedBlockingQueue<Long> queue) {
      super("S13V.reader", 70);
      this.queue = queue;
    }

    void body() {
      try {
        spinPhase(10);
        String[] a = vtIds();
        long s = System.nanoTime();
        queue.take();
        phases.add(new Phase("park", s, System.nanoTime(), a[0], a[1], vtIds()[1]));
        spinPhase(10);
        a = vtIds();
        s = System.nanoTime();
        Long late = queue.poll(30, TimeUnit.MILLISECONDS);
        phases.add(new Phase("timedpark", s, System.nanoTime(), a[0], a[1], vtIds()[1]));
        if (late != null) {
          throw new IllegalStateException("S13V: the timed poll found an item");
        }
        spinPhase(10);
      } catch (InterruptedException e) {
        Thread.currentThread().interrupt();
      }
    }
  }

  static final class S13VFeeder extends VtWork {
    final LinkedBlockingQueue<Long> queue;

    S13VFeeder(LinkedBlockingQueue<Long> queue) {
      super("S13V.feeder", S13_FEED_SPIN_MS + 10);
      this.queue = queue;
    }

    void body() {
      spinPhase(S13_FEED_SPIN_MS);
      queue.add(1L);
      spinPhase(10);
    }
  }

  static Req s13(int i) {
    Req r = new Req("S13", i);
    LinkedBlockingQueue<Long> queue = new LinkedBlockingQueue<>();
    try (Scope ignored = r.span.makeCurrent()) {
      r.bindIds();
      Work reader = r.add(new S13Reader(queue)), feeder = r.add(new S13Feeder(queue));
      CompletableFuture<Long> f1 = CompletableFuture.supplyAsync(reader.submitted(), BRANCHES);
      CompletableFuture<Long> f2 = CompletableFuture.supplyAsync(feeder.submitted(), STAGE);
      r.rootBlockStartNs = System.nanoTime();
      CompletableFuture.allOf(f1, f2).join();
      r.rootBlockEndNs = System.nanoTime();
      r.endRoot();
    }
    return r;
  }

  static Req s13v(int i) {
    LinkedBlockingQueue<Long> queue = new LinkedBlockingQueue<>();
    return forkJoinVt("S13V", i, new S13VReader(queue), new S13VFeeder(queue));
  }

  static synchronized void write(String line) throws IOException {
    out.write(line);
    out.write('\n');
  }

  static void record(Req r) throws IOException {
    StringBuilder sb = new StringBuilder();
    sb.append("{\"type\":\"request\",\"phase\":\"").append(phase)
        .append("\",\"scenario\":\"").append(r.scenario)
        .append("\",\"index\":").append(r.index)
        .append(",\"localRootSpanId\":").append(r.localRootSpanId)
        .append(",\"otelSpanId\":\"").append(r.otelSpanId)
        .append("\",\"rootThread\":\"").append(r.rootThread)
        .append("\",\"rootStartNs\":").append(r.rootStartNs)
        .append(",\"rootEndNs\":").append(r.rootEndNs)
        .append(",\"rootBlockStartNs\":").append(r.rootBlockStartNs)
        .append(",\"rootBlockEndNs\":").append(r.rootBlockEndNs)
        .append(",\"rootTailStartNs\":").append(r.rootTailStartNs)
        .append(",\"rootTailEndNs\":").append(r.rootTailEndNs)
        .append(",\"tasks\":").append(r.tasks.size());
    if (r.rootTailCarrier != null) {
      sb.append(",\"rootTailCarrier\":\"").append(r.rootTailCarrier).append('"');
    }
    if (r.s9 != null) {
      s9Fields(sb, r);
    }
    sb.append('}');
    write(sb.toString());
    if (r.s9 != null) {
      recordS9(r);
    }
    for (Work w : r.tasks) {
      sb.setLength(0);
      sb.append("{\"type\":\"task\",\"phase\":\"").append(phase)
          .append("\",\"scenario\":\"").append(r.scenario)
          .append("\",\"index\":").append(r.index)
          .append(",\"localRootSpanId\":").append(r.localRootSpanId)
          .append(",\"role\":\"").append(w.role)
          .append("\",\"taskClass\":\"").append(w.getClass().getName())
          .append("\",\"spinMs\":").append(w.spinMs)
          .append(",\"thread\":\"").append(threadOf(w))
          .append("\",\"submitNs\":").append(w.submitNs)
          .append(",\"startNs\":").append(w.startNs)
          .append(",\"endNs\":").append(w.endNs);
      if (w instanceof VtWork v) {
        sb.append(",\"virtual\":1,\"vthread\":\"").append(v.phases.isEmpty() ? "?" : v.phases.get(0).vthread())
            .append("\",\"phases\":").append(v.phases.size());
      }
      sb.append('}');
      write(sb.toString());
      if (w instanceof VtWork v) {
        for (Phase ph : v.phases) {
          sb.setLength(0);
          sb.append("{\"type\":\"vtphase\",\"phase\":\"").append(phase)
              .append("\",\"scenario\":\"").append(r.scenario)
              .append("\",\"index\":").append(r.index)
              .append(",\"localRootSpanId\":").append(r.localRootSpanId)
              .append(",\"role\":\"").append(w.role)
              .append("\",\"kind\":\"").append(ph.kind())
              .append("\",\"startNs\":").append(ph.startNs())
              .append(",\"endNs\":").append(ph.endNs())
              .append(",\"vthread\":\"").append(ph.vthread())
              .append("\",\"carrier\":\"").append(ph.carrier())
              .append("\",\"carrierAfter\":\"").append(ph.carrierAfter()).append("\"}");
          write(sb.toString());
        }
      }
    }
  }

  /** Platform tasks: the thread name (unchanged); VT tasks: VT id and the carrier of the first phase. */
  static String threadOf(Work w) {
    if (w instanceof VtWork v && !v.phases.isEmpty()) {
      return "VT" + v.phases.get(0).vthread() + "@" + v.phases.get(0).carrier();
    }
    return w.thread;
  }

  /** Maps System.nanoTime to epoch ns using the tightest of many bracketed Instant.now() reads. */
  static void writeClock(String label) throws IOException {
    long bestWidth = Long.MAX_VALUE, bestNano = 0, bestEpoch = 0;
    for (int i = 0; i < 20000; i++) {
      long a = System.nanoTime();
      Instant now = Instant.now();
      long b = System.nanoTime();
      if (b - a < bestWidth) {
        bestWidth = b - a;
        bestNano = a + (b - a) / 2;
        bestEpoch = now.getEpochSecond() * 1_000_000_000L + now.getNano();
      }
    }
    write("{\"type\":\"clock\",\"label\":\"" + label + "\",\"nanoTime\":" + bestNano
        + ",\"epochNs\":" + bestEpoch + ",\"bracketNs\":" + bestWidth + "}");
  }

  public static void main(String[] args) throws Exception {
    Path outDir = Path.of(args[0]);
    long warmupNs = Long.parseLong(args[1]) * 1_000_000_000L;
    long measureNs = Long.parseLong(args[2]) * 1_000_000_000L;
    List<String> scenarios = List.of((args.length > 3 ? args[3] : DEFAULT_SCENARIOS).split(","));
    boolean platformOnly = String.join(",", scenarios).equals(DEFAULT_SCENARIOS);
    for (String sc : scenarios) {
      if (!List.of("S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8", "S9", "S13", "S13V").contains(sc)) {
        throw new IllegalArgumentException("unknown scenario " + sc);
      }
    }
    if (scenarios.contains("S7")) {
      // the scheduler flags are JVM-wide: other scenarios would run on 2 carriers too
      if (scenarios.size() != 1) {
        throw new IllegalArgumentException("S7 must run alone in its own JVM");
      }
      if (!"2".equals(System.getProperty("jdk.virtualThreadScheduler.parallelism"))
          || !"2".equals(System.getProperty("jdk.virtualThreadScheduler.maxPoolSize"))) {
        throw new IllegalArgumentException(
            "S7 needs -Djdk.virtualThreadScheduler.parallelism=2 -Djdk.virtualThreadScheduler.maxPoolSize=2");
      }
    }
    Files.createDirectories(outDir);
    out = Files.newBufferedWriter(outDir.resolve("truth.jsonl"));
    otel = GlobalOpenTelemetry.getTracer("ground-truth");
    write("{\"type\":\"meta\",\"java\":\"" + System.getProperty("java.version") + "\",\"os\":\""
        + System.getProperty("os.name") + "/" + System.getProperty("os.arch") + "\",\"cpus\":"
        + Runtime.getRuntime().availableProcessors() + ",\"tracer\":\"" + otel.getClass().getName()
        + "\"" + (platformOnly ? "" : ",\"scenarios\":\"" + String.join(",", scenarios)
            + "\",\"vtParallelism\":\"" + System.getProperty("jdk.virtualThreadScheduler.parallelism", "default")
            + "\",\"vtMaxPoolSize\":\"" + System.getProperty("jdk.virtualThreadScheduler.maxPoolSize", "default")
            + "\"") + (scenarios.contains("S9") ? S9Conf.meta() : "") + "}");
    writeClock("start");
    int[] counts = new int[scenarios.size()];
    Thread driver =
        new Thread(
            () -> {
              try {
                long t0 = System.nanoTime();
                int i = 0;
                while (System.nanoTime() - t0 < warmupNs + measureNs) {
                  phase = System.nanoTime() - t0 < warmupNs ? "warmup" : "measure";
                  int s = i % scenarios.size();
                  Req r =
                      switch (scenarios.get(s)) {
                        case "S1" -> s1(i);
                        case "S2" -> s2(i);
                        case "S3" -> s3(i);
                        case "S4" -> s4(i);
                        case "S5" -> s5(i);
                        case "S6" -> s6(i);
                        case "S7" -> s7(i);
                        case "S9" -> s9(i);
                        case "S13" -> s13(i);
                        case "S13V" -> s13v(i);
                        default -> s8(i);
                      };
                  record(r);
                  if (phase.equals("measure")) {
                    counts[s]++;
                  }
                  i++;
                  Thread.sleep(20);
                }
              } catch (Exception e) {
                e.printStackTrace();
              }
            },
            "gt-request-1");
    driver.start();
    driver.join();
    writeClock("end");
    out.flush();
    if (platformOnly) {
      System.out.printf(
          "ground-truth done: measured S1=%d S2=%d S3=%d S4=%d (tracer=%s)%n",
          counts[0], counts[1], counts[2], counts[3], otel.getClass().getName());
    } else {
      StringBuilder m = new StringBuilder("ground-truth done: measured");
      for (int k = 0; k < scenarios.size(); k++) {
        m.append(' ').append(scenarios.get(k)).append('=').append(counts[k]);
      }
      System.out.println(m.append(" (tracer=").append(otel.getClass().getName()).append(')'));
    }
    // let the profiler cut and dump a final recording after the workload stops
    Thread.sleep(Long.parseLong(System.getProperty("gt.tailSleepMs", "20000")));
    out.close();
  }
}
