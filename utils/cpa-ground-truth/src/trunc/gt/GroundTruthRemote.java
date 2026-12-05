// Copyright 2026, Datadog, Inc.
package gt;

import io.grpc.CallOptions;
import io.grpc.ManagedChannel;
import io.grpc.MethodDescriptor;
import io.grpc.Server;
import io.grpc.ServerServiceDefinition;
import io.grpc.netty.shaded.io.grpc.netty.NettyChannelBuilder;
import io.grpc.netty.shaded.io.grpc.netty.NettyServerBuilder;
import io.grpc.stub.ClientCalls;
import io.grpc.stub.ServerCalls;
import io.grpc.stub.StreamObserver;
import io.opentelemetry.api.GlobalOpenTelemetry;
import io.opentelemetry.context.Scope;
import java.net.InetSocketAddress;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;
import java.util.function.Supplier;

/**
 * S12R: a remote fan-out past the child cap, then local CPU work. The traced root first forks {@value #PREFORK_DEFAULT}
 * trivial local tasks (the child cap is 256, so every call after them is past the cap), then issues
 * {@code gt.s12r.calls} (100) real grpc-java unary calls on 127.0.0.1 at once. The server handles call k after a sleep of
 * {@code MIN + (k*37 mod SPAN)} ms (20..919 ms), so the calls end spread over about 0.9 s. The root joins all the calls,
 * then spins {@code gt.s12r.cpuMs} (3000) ms on its own thread and ends the span. The run set disables the agent's
 * grpc-server integration (the server stands for another process).
 *
 * <p>Truth lines: the shared request line (rootBlock* = the root's wait on the calls, rootTail* = the 3 s CPU phase), one
 * "s12rcall" line per call (client start, issue, end), one "s12r" line per request (the pre-fork window).
 * Usage: GroundTruthRemote outDir warmupSeconds measureSeconds
 */
public final class GroundTruthRemote {
  static final int PREFORK_DEFAULT = 256;
  static final int PREFORK = Integer.getInteger("gt.s12r.prefork", PREFORK_DEFAULT);
  static final int CALLS = Integer.getInteger("gt.s12r.calls", 100);
  static final long CPU_MS = Long.getLong("gt.s12r.cpuMs", 3000);
  /** Callback work after a call completes, on the thread that delivers it (0 = none: the S12R of the brief). */
  static final long CB_US = Long.getLong("gt.s12r.cbUs", 0);
  static final long MIN_MS = 20;
  static final long SPAN_MS = 900;
  static final String SERVICE = "gt.s12r.Service";
  static final ThreadPoolExecutor PRE = GroundTruth.pool("gt-s12r-pre-", 4);

  static final MethodDescriptor<Long, Long> DELAY =
      MethodDescriptor.<Long, Long>newBuilder()
          .setType(MethodDescriptor.MethodType.UNARY)
          .setFullMethodName(MethodDescriptor.generateFullMethodName(SERVICE, "Delay"))
          .setRequestMarshaller(GroundTruthGrpc.LONG)
          .setResponseMarshaller(GroundTruthGrpc.LONG)
          .build();

  static Server server;
  static ManagedChannel channel;

  static long delayMs(long callId) {
    return MIN_MS + (callId % 1000 * 37) % SPAN_MS;
  }

  static void serve(Long callId, StreamObserver<Long> out) {
    try {
      Thread.sleep(delayMs(callId));
    } catch (InterruptedException e) {
      Thread.currentThread().interrupt();
    }
    out.onNext(callId);
    out.onCompleted();
  }

  /** A cheap local child, distinct class so its CPA taskType is readable. */
  static final class S12rPre implements Supplier<Long> {
    @Override
    public Long get() {
      GroundTruth.spin(50_000L);
      return 0L;
    }
  }

  static final class Call implements StreamObserver<Long> {
    final int k;
    final long id;
    final CompletableFuture<Long> future = new CompletableFuture<>();
    volatile long startNs, issuedNs, endNs, workEndNs;
    volatile String endThread;

    Call(int req, int k) {
      this.k = k;
      this.id = (long) req * 1000 + k;
    }

    @Override
    public void onNext(Long v) {}

    @Override
    public void onError(Throwable t) {
      future.completeExceptionally(t);
    }

    @Override
    public void onCompleted() {
      endNs = System.nanoTime();
      endThread = Thread.currentThread().getName();
      if (CB_US > 0) {
        GroundTruth.spin(CB_US * 1000);
      }
      workEndNs = System.nanoTime();
      future.complete(id);
    }

    void start() {
      startNs = System.nanoTime();
      ClientCalls.asyncUnaryCall(channel.newCall(DELAY, CallOptions.DEFAULT), id, this);
      issuedNs = System.nanoTime();
    }
  }

  static void startGrpc() throws Exception {
    ThreadPoolExecutor pool = GroundTruth.pool("gt-s12r-server-", 2 * CALLS);
    server = NettyServerBuilder.forAddress(new InetSocketAddress("127.0.0.1", 0))
        .executor(pool)
        .addService(ServerServiceDefinition.builder(SERVICE)
            .addMethod(DELAY, ServerCalls.asyncUnaryCall(GroundTruthRemote::serve))
            .build())
        .build()
        .start();
    channel = NettyChannelBuilder.forAddress("127.0.0.1", server.getPort()).usePlaintext().build();
    // connect and warm outside any request: a call with id 0 sleeps MIN_MS
    Call c = new Call(-1, 0);
    c.start();
    c.future.get(10, TimeUnit.SECONDS);
  }

  static final class Out {
    final Call[] calls = new Call[CALLS];
    long preStartNs, preEndNs;
  }

  static Out s12r(GroundTruth.Req r, int i) {
    Out o = new Out();
    try (Scope ignored = r.span.makeCurrent()) {
      r.bindIds();
      o.preStartNs = System.nanoTime();
      CompletableFuture<?>[] pre = new CompletableFuture<?>[PREFORK];
      for (int k = 0; k < PREFORK; k++) {
        pre[k] = CompletableFuture.supplyAsync(new S12rPre(), PRE);
      }
      CompletableFuture.allOf(pre).join();
      o.preEndNs = System.nanoTime();
      for (int k = 0; k < CALLS; k++) {
        o.calls[k] = new Call(i, k);
        o.calls[k].start();
      }
      CompletableFuture<?>[] fs = new CompletableFuture<?>[CALLS];
      for (int k = 0; k < CALLS; k++) {
        fs[k] = o.calls[k].future;
      }
      r.rootBlockStartNs = System.nanoTime();
      CompletableFuture.allOf(fs).join();
      r.rootBlockEndNs = System.nanoTime();
      r.rootTailStartNs = System.nanoTime();
      GroundTruth.spin(CPU_MS * GroundTruth.MS);
      r.rootTailEndNs = System.nanoTime();
      r.endRoot();
    }
    return o;
  }

  static void recordS12r(GroundTruth.Req r, Out o) throws Exception {
    GroundTruth.record(r);
    GroundTruth.write("{\"type\":\"s12r\",\"phase\":\"" + GroundTruth.phase + "\",\"scenario\":\"S12R\",\"index\":" + r.index
        + ",\"localRootSpanId\":" + r.localRootSpanId + ",\"preStartNs\":" + o.preStartNs + ",\"preEndNs\":" + o.preEndNs
        + ",\"prefork\":" + PREFORK + ",\"calls\":" + CALLS + ",\"cpuMs\":" + CPU_MS + ",\"cbUs\":" + CB_US + "}");
    StringBuilder sb = new StringBuilder();
    for (Call c : o.calls) {
      sb.setLength(0);
      sb.append("{\"type\":\"s12rcall\",\"phase\":\"").append(GroundTruth.phase).append("\",\"scenario\":\"S12R\",\"index\":")
          .append(r.index).append(",\"localRootSpanId\":").append(r.localRootSpanId).append(",\"call\":").append(c.k)
          .append(",\"delayMs\":").append(delayMs(c.id)).append(",\"startNs\":").append(c.startNs)
          .append(",\"issuedNs\":").append(c.issuedNs).append(",\"endNs\":").append(c.endNs)
          .append(",\"workEndNs\":").append(c.workEndNs).append(",\"endThread\":\"").append(c.endThread).append("\"}");
      GroundTruth.write(sb.toString());
    }
  }

  public static void main(String[] args) throws Exception {
    Path outDir = Path.of(args[0]);
    long warmupNs = Long.parseLong(args[1]) * 1_000_000_000L;
    long measureNs = Long.parseLong(args[2]) * 1_000_000_000L;
    Files.createDirectories(outDir);
    GroundTruth.out = Files.newBufferedWriter(outDir.resolve("truth.jsonl"));
    GroundTruth.otel = GlobalOpenTelemetry.getTracer("ground-truth");
    startGrpc();
    GroundTruth.write("{\"type\":\"meta\",\"java\":\"" + System.getProperty("java.version") + "\",\"os\":\""
        + System.getProperty("os.name") + "/" + System.getProperty("os.arch") + "\",\"cpus\":"
        + Runtime.getRuntime().availableProcessors() + ",\"tracer\":\"" + GroundTruth.otel.getClass().getName()
        + "\",\"scenarios\":\"S12R\",\"prefork\":" + PREFORK + ",\"calls\":" + CALLS + ",\"cpuMs\":" + CPU_MS + "}");
    GroundTruth.writeClock("start");
    int[] count = new int[1];
    Throwable[] err = new Throwable[1];
    Thread driver = new Thread(() -> {
      try {
        long t0 = System.nanoTime();
        int i = 0;
        while (System.nanoTime() - t0 < warmupNs + measureNs) {
          GroundTruth.phase = System.nanoTime() - t0 < warmupNs ? "warmup" : "measure";
          GroundTruth.Req r = new GroundTruth.Req("S12R", i);
          Out o = s12r(r, i);
          recordS12r(r, o);
          if (GroundTruth.phase.equals("measure")) {
            count[0]++;
          }
          i++;
          Thread.sleep(200);
        }
      } catch (Throwable e) {
        err[0] = e;
        e.printStackTrace();
      }
    }, "gt-request-1");
    driver.start();
    driver.join();
    GroundTruth.writeClock("end");
    GroundTruth.out.flush();
    System.out.println("ground-truth done: measured S12R=" + count[0] + (err[0] == null ? "" : " ERROR " + err[0]));
    channel.shutdownNow();
    server.shutdownNow();
    Thread.sleep(Long.parseLong(System.getProperty("gt.tailSleepMs", "20000")));
    GroundTruth.out.close();
  }
}
