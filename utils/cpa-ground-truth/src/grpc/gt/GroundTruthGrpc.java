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
import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.InetSocketAddress;
import java.nio.ByteBuffer;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;
import java.util.Map;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;

/**
 * S10: real grpc-java (Netty transport on 127.0.0.1) in one JVM. The server (its own executor, gt-s10-server-*)
 * has a unary method that sleeps {@code gt.s10.unaryMs} (50) and a server-streaming method that sends
 * {@code gt.s10.messages} (50) messages {@code gt.s10.messageIntervalMs} (2) apart, after a per-stream start
 * delay of (k-1) * {@code gt.s10.streamStaggerMs} (15) so the longest stream is unique. The request root (platform
 * thread gt-request-1) makes, through a CompletableFuture client wrapper (prof-viz-java's
 * CompletableFutureUnaryObserver shape: the future is completed from the gRPC onCompleted callback), one unary
 * call and joins it, then 4 concurrent streaming calls consumed by a listener and joins them all, then spins
 * {@code gt.s10.tailMs} (20) and ends the span. The run set disables the agent's grpc-server integration
 * ({@code -Ddd.integration.grpc-server.enabled=false}): a real downstream service is another process, and traced
 * in-JVM server calls (5 local roots per request) would take most of the agent's 10 CPA traces per second.
 *
 * <p>Truth lines: the request line (shared format), one "s10call" line per call (client start/end, the caller's
 * wait window on it, server handling interval and thread) and one "s10msg" line per streaming call (server send
 * times, listener delivery intervals and threads). S1-S9 stay in {@link GroundTruth}, unchanged; this class only
 * reuses its helpers. Usage: GroundTruthGrpc outDir warmupSeconds measureSeconds [S10]
 */
public final class GroundTruthGrpc {
  static final long MS = GroundTruth.MS;
  static final String SERVICE = "gt.s10.TruthService";
  static final int CALLS = 5; // call 0: unary; calls 1-4: streaming

  /** S10 sizes and timings: system properties. */
  static final class S10Conf {
    static final long UNARY_MS = Long.getLong("gt.s10.unaryMs", 50);
    static final int STREAMS = CALLS - 1;
    static final int MESSAGES = Integer.getInteger("gt.s10.messages", 50);
    static final long MESSAGE_INTERVAL_MS = Long.getLong("gt.s10.messageIntervalMs", 2);
    // A stream's end time jitters by up to ~9 ms (7424 requests); 15 keeps the longest stream
    // unique by the 2 ms the verifier asks for.
    static final long STREAM_STAGGER_MS = Long.getLong("gt.s10.streamStaggerMs", 15);
    static final long TAIL_MS = Long.getLong("gt.s10.tailMs", 20);
    static final long LISTENER_US = Long.getLong("gt.s10.listenerUs", 20);

    static String meta() {
      return ",\"s10UnaryMs\":" + UNARY_MS + ",\"s10Streams\":" + STREAMS + ",\"s10Messages\":" + MESSAGES
          + ",\"s10MessageIntervalMs\":" + MESSAGE_INTERVAL_MS + ",\"s10StreamStaggerMs\":" + STREAM_STAGGER_MS
          + ",\"s10TailMs\":" + TAIL_MS + ",\"s10ListenerUs\":" + LISTENER_US + ",\"s10Service\":\"" + SERVICE
          + "\",\"grpcVersion\":\"" + io.grpc.internal.GrpcUtil.IMPLEMENTATION_VERSION + "\",\"s10Transport\":\"netty\""
          + ",\"s10ServerTracing\":\"" + System.getProperty("dd.integration.grpc-server.enabled", "default") + "\"";
    }
  }

  /** 8-byte big-endian long on the wire: requests carry the call id, stream responses the message index. */
  static final MethodDescriptor.Marshaller<Long> LONG =
      new MethodDescriptor.Marshaller<Long>() {
        @Override
        public InputStream stream(Long v) {
          return new ByteArrayInputStream(ByteBuffer.allocate(8).putLong(v).array());
        }

        @Override
        public Long parse(InputStream in) {
          try {
            byte[] b = in.readNBytes(8);
            return ByteBuffer.wrap(b).getLong();
          } catch (IOException e) {
            throw new IllegalStateException(e);
          }
        }
      };

  static final MethodDescriptor<Long, Long> UNARY =
      MethodDescriptor.<Long, Long>newBuilder()
          .setType(MethodDescriptor.MethodType.UNARY)
          .setFullMethodName(MethodDescriptor.generateFullMethodName(SERVICE, "Unary"))
          .setRequestMarshaller(LONG)
          .setResponseMarshaller(LONG)
          .build();

  static final MethodDescriptor<Long, Long> STREAM =
      MethodDescriptor.<Long, Long>newBuilder()
          .setType(MethodDescriptor.MethodType.SERVER_STREAMING)
          .setFullMethodName(MethodDescriptor.generateFullMethodName(SERVICE, "Stream"))
          .setRequestMarshaller(LONG)
          .setResponseMarshaller(LONG)
          .build();

  /** Server-side truth of one call, keyed by call id; the latch opens once the handler has recorded it. */
  static final class ServerTruth {
    final CountDownLatch done = new CountDownLatch(1);
    volatile long startNs;
    volatile long endNs;
    volatile String thread;
    volatile long[] sendNs = new long[0];
  }

  static final Map<Long, ServerTruth> SERVER_TRUTH = new ConcurrentHashMap<>();

  static ServerTruth serverTruth(long callId) {
    return SERVER_TRUTH.computeIfAbsent(callId, k -> new ServerTruth());
  }

  static void sleepMs(long ms) {
    try {
      Thread.sleep(ms);
    } catch (InterruptedException e) {
      Thread.currentThread().interrupt();
    }
  }

  /** The remote service: blocking handlers on the server's own executor (other local roots, other traces). */
  static final class S10Service {
    static void unary(Long callId, StreamObserver<Long> out) {
      ServerTruth t = serverTruth(callId);
      t.thread = Thread.currentThread().getName();
      t.startNs = System.nanoTime();
      sleepMs(S10Conf.UNARY_MS);
      t.endNs = System.nanoTime(); // before onCompleted: the client cannot see the end earlier
      t.done.countDown();
      out.onNext(callId);
      out.onCompleted();
    }

    static void stream(Long callId, StreamObserver<Long> out) {
      ServerTruth t = serverTruth(callId);
      t.thread = Thread.currentThread().getName();
      t.startNs = System.nanoTime();
      int k = (int) (callId % 8); // stream calls are 1..STREAMS
      sleepMs((k - 1) * S10Conf.STREAM_STAGGER_MS);
      long[] send = new long[S10Conf.MESSAGES];
      for (int m = 0; m < send.length; m++) {
        if (m > 0) {
          sleepMs(S10Conf.MESSAGE_INTERVAL_MS);
        }
        send[m] = System.nanoTime();
        out.onNext((long) m);
      }
      t.sendNs = send;
      t.endNs = System.nanoTime();
      t.done.countDown();
      out.onCompleted();
    }

    static ServerServiceDefinition definition() {
      return ServerServiceDefinition.builder(SERVICE)
          .addMethod(UNARY, ServerCalls.asyncUnaryCall(S10Service::unary))
          .addMethod(STREAM, ServerCalls.asyncServerStreamingCall(S10Service::stream))
          .build();
    }
  }

  /** Client truth of one call. Written by the caller and the gRPC callback thread before the caller's join returns. */
  static final class S10Call {
    final int index; // 0 unary, 1..4 stream
    final long id;
    final MethodDescriptor<Long, Long> method;
    final long[] deliverStartNs = new long[S10Conf.MESSAGES];
    final long[] deliverEndNs = new long[S10Conf.MESSAGES];
    final String[] deliverThread = new String[S10Conf.MESSAGES];
    volatile int delivered;
    volatile long startNs; // client: just before the call is created
    volatile long issuedNs; // client: the async call method returned
    volatile long endNs; // client: onCompleted entered (response and trailers received)
    volatile String endThread;
    volatile long waitStartNs; // the caller started waiting on this call's future
    volatile long waitEndNs; // the caller's wait returned

    S10Call(int requestIndex, int index) {
      this.index = index;
      this.id = (long) requestIndex * 8 + index;
      this.method = index == 0 ? UNARY : STREAM;
    }
  }

  /** prof-viz-java's CompletableFutureUnaryObserver shape: the future completes in the onCompleted callback. */
  static final class S10UnaryObserver implements StreamObserver<Long> {
    final S10Call c;
    final CompletableFuture<Long> future = new CompletableFuture<>();
    volatile Long value;

    S10UnaryObserver(S10Call c) {
      this.c = c;
    }

    @Override
    public void onNext(Long v) {
      value = v;
    }

    @Override
    public void onError(Throwable t) {
      future.completeExceptionally(t);
    }

    @Override
    public void onCompleted() {
      c.endNs = System.nanoTime();
      c.endThread = Thread.currentThread().getName();
      future.complete(value);
    }
  }

  /** Streaming listener: consumes each message (a short spin) and completes the call's future at the end. */
  static final class S10StreamListener implements StreamObserver<Long> {
    final S10Call c;
    final CompletableFuture<Long> future = new CompletableFuture<>();

    S10StreamListener(S10Call c) {
      this.c = c;
    }

    @Override
    public void onNext(Long m) {
      int k = c.delivered;
      long s = System.nanoTime();
      GroundTruth.spin(S10Conf.LISTENER_US * 1000);
      if (k < c.deliverStartNs.length) {
        c.deliverStartNs[k] = s;
        c.deliverEndNs[k] = System.nanoTime();
        c.deliverThread[k] = Thread.currentThread().getName();
      }
      c.delivered = k + 1; // onNext calls of one call never overlap (serialized by the call's executor)
    }

    @Override
    public void onError(Throwable t) {
      future.completeExceptionally(t);
    }

    @Override
    public void onCompleted() {
      c.endNs = System.nanoTime();
      c.endThread = Thread.currentThread().getName();
      future.complete((long) c.delivered);
    }
  }

  /** The CompletableFuture client wrapper over the async stub calls. */
  static final class S10TruthClient {
    final ManagedChannel channel;

    S10TruthClient(ManagedChannel channel) {
      this.channel = channel;
    }

    CompletableFuture<Long> unary(S10Call c) {
      S10UnaryObserver o = new S10UnaryObserver(c);
      c.startNs = System.nanoTime();
      ClientCalls.asyncUnaryCall(channel.newCall(UNARY, CallOptions.DEFAULT), c.id, o);
      c.issuedNs = System.nanoTime();
      return o.future;
    }

    CompletableFuture<Long> stream(S10Call c) {
      S10StreamListener o = new S10StreamListener(c);
      c.startNs = System.nanoTime();
      ClientCalls.asyncServerStreamingCall(channel.newCall(STREAM, CallOptions.DEFAULT), c.id, o);
      c.issuedNs = System.nanoTime();
      return o.future;
    }
  }

  static Server server;
  static ManagedChannel channel;
  static S10TruthClient client;

  /** Starts the server and the channel on the main thread, before any request context exists. */
  static void startGrpc() throws Exception {
    ThreadPoolExecutor serverPool = GroundTruth.pool("gt-s10-server-", 2 * CALLS);
    server = NettyServerBuilder.forAddress(new InetSocketAddress("127.0.0.1", 0))
        .executor(serverPool)
        .addService(S10Service.definition())
        .build()
        .start();
    channel = NettyChannelBuilder.forAddress("127.0.0.1", server.getPort()).usePlaintext().build();
    client = new S10TruthClient(channel);
    // connect outside any request: the first measured call does not pay connection setup
    client.unary(new S10Call(-1, 0)).get(10, TimeUnit.SECONDS);
  }

  /** Per-request truth: the five calls. */
  static final class S10Req {
    final S10Call[] calls = new S10Call[CALLS];

    S10Req(int i) {
      for (int k = 0; k < CALLS; k++) {
        calls[k] = new S10Call(i, k);
      }
    }
  }

  static S10Req s10(GroundTruth.Req r, int i) {
    S10Req s = new S10Req(i);
    try (Scope ignored = r.span.makeCurrent()) {
      r.bindIds();
      S10Call u = s.calls[0];
      CompletableFuture<Long> uf = client.unary(u);
      u.waitStartNs = System.nanoTime();
      r.rootBlockStartNs = u.waitStartNs;
      uf.join();
      u.waitEndNs = System.nanoTime();
      CompletableFuture<?>[] fs = new CompletableFuture<?>[S10Conf.STREAMS];
      for (int k = 1; k < CALLS; k++) {
        fs[k - 1] = client.stream(s.calls[k]);
      }
      long ws = System.nanoTime();
      CompletableFuture.allOf(fs).join();
      long we = System.nanoTime();
      r.rootBlockEndNs = we;
      for (int k = 1; k < CALLS; k++) {
        s.calls[k].waitStartNs = ws;
        s.calls[k].waitEndNs = we;
      }
      r.rootTailStartNs = System.nanoTime();
      s10RootTail();
      r.rootTailEndNs = System.nanoTime();
      r.endRoot();
    }
    return s;
  }

  static void s10RootTail() {
    GroundTruth.spin(S10Conf.TAIL_MS * MS);
  }

  static void recordS10(GroundTruth.Req r, S10Req s) throws Exception {
    GroundTruth.record(r);
    for (S10Call c : s.calls) {
      ServerTruth t = SERVER_TRUTH.remove(c.id);
      boolean serverOk = t != null && t.done.await(5, TimeUnit.SECONDS);
      StringBuilder sb = new StringBuilder();
      sb.append("{\"type\":\"s10call\",\"phase\":\"").append(GroundTruth.phase)
          .append("\",\"scenario\":\"S10\",\"index\":").append(r.index)
          .append(",\"localRootSpanId\":").append(r.localRootSpanId)
          .append(",\"call\":").append(c.index)
          .append(",\"kind\":\"").append(c.index == 0 ? "unary" : "stream")
          .append("\",\"service\":\"").append(SERVICE)
          .append("\",\"method\":\"").append(c.method.getFullMethodName())
          .append("\",\"startNs\":").append(c.startNs)
          .append(",\"issuedNs\":").append(c.issuedNs)
          .append(",\"endNs\":").append(c.endNs)
          .append(",\"endThread\":\"").append(c.endThread)
          .append("\",\"waitStartNs\":").append(c.waitStartNs)
          .append(",\"waitEndNs\":").append(c.waitEndNs)
          .append(",\"serverOk\":").append(serverOk ? 1 : 0)
          .append(",\"serverStartNs\":").append(serverOk ? t.startNs : 0)
          .append(",\"serverEndNs\":").append(serverOk ? t.endNs : 0)
          .append(",\"serverThread\":\"").append(serverOk ? t.thread : "")
          .append("\",\"delivered\":").append(c.index == 0 ? 1 : c.delivered)
          .append('}');
      GroundTruth.write(sb.toString());
      if (c.index > 0) {
        int n = Math.min(c.delivered, S10Conf.MESSAGES);
        sb.setLength(0);
        sb.append("{\"type\":\"s10msg\",\"phase\":\"").append(GroundTruth.phase)
            .append("\",\"scenario\":\"S10\",\"index\":").append(r.index)
            .append(",\"localRootSpanId\":").append(r.localRootSpanId)
            .append(",\"call\":").append(c.index).append(",\"n\":").append(n);
        GroundTruth.longs(sb, "sendNs", serverOk ? t.sendNs : new long[0]);
        GroundTruth.longs(sb, "deliverStartNs", java.util.Arrays.copyOf(c.deliverStartNs, n));
        GroundTruth.longs(sb, "deliverEndNs", java.util.Arrays.copyOf(c.deliverEndNs, n));
        sb.append(",\"deliverThread\":[");
        for (int k = 0; k < n; k++) {
          sb.append(k == 0 ? "\"" : ",\"").append(c.deliverThread[k]).append('"');
        }
        GroundTruth.write(sb.append("]}").toString());
      }
    }
  }

  public static void main(String[] args) throws Exception {
    Path outDir = Path.of(args[0]);
    long warmupNs = Long.parseLong(args[1]) * 1_000_000_000L;
    long measureNs = Long.parseLong(args[2]) * 1_000_000_000L;
    List<String> scenarios = List.of((args.length > 3 ? args[3] : "S10").split(","));
    if (!scenarios.equals(List.of("S10"))) {
      throw new IllegalArgumentException("GroundTruthGrpc runs S10 only (S1-S9 run in gt.GroundTruth): " + scenarios);
    }
    Files.createDirectories(outDir);
    GroundTruth.out = Files.newBufferedWriter(outDir.resolve("truth.jsonl"));
    GroundTruth.otel = GlobalOpenTelemetry.getTracer("ground-truth");
    startGrpc();
    GroundTruth.write("{\"type\":\"meta\",\"java\":\"" + System.getProperty("java.version") + "\",\"os\":\""
        + System.getProperty("os.name") + "/" + System.getProperty("os.arch") + "\",\"cpus\":"
        + Runtime.getRuntime().availableProcessors() + ",\"tracer\":\"" + GroundTruth.otel.getClass().getName()
        + "\",\"scenarios\":\"S10\"" + S10Conf.meta() + "}");
    GroundTruth.writeClock("start");
    int[] count = new int[1];
    Throwable[] err = new Throwable[1];
    Thread driver =
        new Thread(
            () -> {
              try {
                long t0 = System.nanoTime();
                int i = 0;
                while (System.nanoTime() - t0 < warmupNs + measureNs) {
                  GroundTruth.phase = System.nanoTime() - t0 < warmupNs ? "warmup" : "measure";
                  GroundTruth.Req r = new GroundTruth.Req("S10", i);
                  S10Req s = s10(r, i);
                  recordS10(r, s);
                  if (GroundTruth.phase.equals("measure")) {
                    count[0]++;
                  }
                  i++;
                  Thread.sleep(20);
                }
              } catch (Throwable e) {
                err[0] = e;
                e.printStackTrace();
              }
            },
            "gt-request-1");
    driver.start();
    driver.join();
    GroundTruth.writeClock("end");
    GroundTruth.out.flush();
    System.out.println("ground-truth done: measured S10=" + count[0] + " (tracer=" + GroundTruth.otel.getClass().getName()
        + ", grpc " + io.grpc.internal.GrpcUtil.IMPLEMENTATION_VERSION + ")" + (err[0] == null ? "" : " ERROR " + err[0]));
    channel.shutdownNow();
    server.shutdownNow();
    // let the profiler cut and dump a final recording after the workload stops
    Thread.sleep(Long.parseLong(System.getProperty("gt.tailSleepMs", "20000")));
    GroundTruth.out.close();
  }
}
