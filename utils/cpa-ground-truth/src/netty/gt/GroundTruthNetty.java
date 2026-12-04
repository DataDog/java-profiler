// Copyright 2026, Datadog, Inc.
package gt;

import datadog.trace.api.CorrelationIdentifier;
import io.netty.bootstrap.Bootstrap;
import io.netty.bootstrap.ServerBootstrap;
import io.netty.buffer.Unpooled;
import io.netty.channel.Channel;
import io.netty.channel.ChannelHandlerContext;
import io.netty.channel.ChannelInitializer;
import io.netty.channel.ChannelOption;
import io.netty.channel.SimpleChannelInboundHandler;
import io.netty.channel.nio.NioEventLoopGroup;
import io.netty.channel.socket.SocketChannel;
import io.netty.channel.socket.nio.NioServerSocketChannel;
import io.netty.channel.socket.nio.NioSocketChannel;
import io.netty.handler.codec.http.DefaultFullHttpRequest;
import io.netty.handler.codec.http.DefaultFullHttpResponse;
import io.netty.handler.codec.http.FullHttpRequest;
import io.netty.handler.codec.http.FullHttpResponse;
import io.netty.handler.codec.http.HttpClientCodec;
import io.netty.handler.codec.http.HttpHeaderNames;
import io.netty.handler.codec.http.HttpMethod;
import io.netty.handler.codec.http.HttpObjectAggregator;
import io.netty.handler.codec.http.HttpResponseStatus;
import io.netty.handler.codec.http.HttpServerCodec;
import io.netty.handler.codec.http.HttpVersion;
import io.netty.handler.codec.http.QueryStringDecoder;
import io.netty.util.AttributeKey;
import io.opentelemetry.api.GlobalOpenTelemetry;
import io.opentelemetry.context.Scope;
import java.net.InetSocketAddress;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.Executor;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.ThreadFactory;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;

/**
 * S11: plain Netty 4.1 HTTP client and server on 127.0.0.1 in one JVM (no gRPC, no external network).
 *
 * <p>Server: boss {@code s11-srv-boss-*}, workers {@code s11-srv-el-*} (HttpServerCodec + aggregator + handler).
 * {@code GET /work?id=N&ms=M&exec=pool|vt} hands the request to an executor ({@code s11-srv-exec-*} platform
 * threads, or {@code s11-srv-vt-*} virtual threads), which sleeps M ms and calls {@code writeAndFlush} from the
 * executor thread. Client: a separate group {@code s11-cli-el-*}, raw Bootstrap with HttpClientCodec + aggregator +
 * a handler that completes a CompletableFuture. The agent's Netty integration stays on (server spans are separate
 * local roots with an extracted parent). Channels are connected and warmed before the first request.
 *
 * <p>Patterns, run round-robin by one driver (root = traced OTel span on the thread gt-request-1, or on a virtual
 * thread for d):
 * <ul>
 *   <li>a unary: {@code gt.s11.localMs} (5) local spin, one call of {@code gt.s11.unaryMs} (50), blocking join,
 *       {@code gt.s11.tailMs} (15) tail;
 *   <li>b fan-out: local spin, 4 concurrent calls ({@code gt.s11.fanMs} 20,30,40,60) on 4 channels, allOf join,
 *       {@code gt.s11.fanTailMs} (10) tail;
 *   <li>c keep-alive: local spin, {@code gt.s11.keepAliveCalls} (3) sequential calls of {@code gt.s11.keepAliveMs}
 *       (30) on one channel, tail;
 *   <li>d VT: pattern a, root on a virtual thread, server work on a virtual-thread executor.
 * </ul>
 * The driver paces requests so the expected number of traces (1 client root + 1 server root per call) stays about
 * 1 per {@code gt.s11.traceSpacingMs} (100) ms. Usage: GroundTruthNetty outDir warmupSeconds measureSeconds [S11]
 *
 * <p>Truth lines: the shared "request" line, one "s11req" line per request (pattern, configured times) and one
 * "s11call" line per call (client write/response/wait times, response thread, server event-loop and executor
 * timestamps, threads and CorrelationIdentifier span ids). S1-S10 stay in their own classes.
 */
public final class GroundTruthNetty {
  static final long MS = GroundTruth.MS;
  static final String SERVICE = "gt.s11.TruthService";

  /** S11 sizes and timings: system properties. */
  static final class S11Conf {
    static final long LOCAL_MS = Long.getLong("gt.s11.localMs", 5);
    static final long UNARY_MS = Long.getLong("gt.s11.unaryMs", 50);
    static final long TAIL_MS = Long.getLong("gt.s11.tailMs", 15);
    static final long[] FAN_MS = parse(System.getProperty("gt.s11.fanMs", "20,30,40,60"));
    static final long FAN_TAIL_MS = Long.getLong("gt.s11.fanTailMs", 10);
    static final int KEEP_CALLS = Integer.getInteger("gt.s11.keepAliveCalls", 3);
    static final long KEEP_MS = Long.getLong("gt.s11.keepAliveMs", 30);
    static final long SPACING_MS = Long.getLong("gt.s11.traceSpacingMs", 100);
    static final boolean SPIN_SERVER = "spin".equals(System.getProperty("gt.s11.serverWork", "sleep"));
    static final String PATTERNS = System.getProperty("gt.s11.patterns", "a,b,c,d");

    static long[] parse(String s) {
      String[] p = s.split(",");
      long[] v = new long[p.length];
      for (int i = 0; i < p.length; i++) {
        v[i] = Long.parseLong(p[i].trim());
      }
      return v;
    }

    static String meta() {
      return ",\"s11LocalMs\":" + LOCAL_MS + ",\"s11UnaryMs\":" + UNARY_MS + ",\"s11TailMs\":" + TAIL_MS
          + ",\"s11FanMs\":\"" + System.getProperty("gt.s11.fanMs", "20,30,40,60") + "\",\"s11FanTailMs\":" + FAN_TAIL_MS
          + ",\"s11ServerWork\":\"" + (SPIN_SERVER ? "spin" : "sleep") + "\",\"s11KeepAliveCalls\":" + KEEP_CALLS + ",\"s11KeepAliveMs\":" + KEEP_MS + ",\"s11Patterns\":\""
          + PATTERNS + "\",\"s11Port\":" + port + ",\"s11Service\":\"" + SERVICE + "\",\"s11Host\":\"localhost:" + port
          + "\",\"nettyVersion\":\"" + io.netty.util.Version.identify().get("netty-common").artifactVersion()
          + "\",\"s11Transport\":\"nio\",\"s11ServerTracing\":\""
          + System.getProperty("dd.integration.netty.enabled", "default") + "\"";
    }
  }

  static void sleepMs(long ms) {
    try {
      Thread.sleep(ms);
    } catch (InterruptedException e) {
      Thread.currentThread().interrupt();
    }
  }

  static String spanId() {
    return CorrelationIdentifier.getSpanId();
  }

  static ThreadFactory named(String prefix) {
    AtomicInteger idx = new AtomicInteger();
    return r -> {
      Thread t = new Thread(r, prefix + idx.incrementAndGet());
      t.setDaemon(true);
      return t;
    };
  }

  /** Server-side truth of one call, keyed by call id; the latch opens once the executor has issued the response. */
  static final class ServerTruth {
    final CountDownLatch done = new CountDownLatch(1);
    volatile long elStartNs; // event-loop handler entry (request decoded and aggregated)
    volatile long elEndNs; // event-loop handler exit (work handed to the executor)
    volatile String elThread;
    volatile String elSpanId = "0";
    volatile String execThread;
    volatile String execSpanId = "0";
    volatile long startNs; // executor: work starts
    volatile long endNs; // executor: sleep over, before the response write
    volatile long writeNs; // executor: writeAndFlush returned
  }

  static final Map<Long, ServerTruth> SERVER_TRUTH = new ConcurrentHashMap<>();

  static ServerTruth serverTruth(long callId) {
    return SERVER_TRUTH.computeIfAbsent(callId, k -> new ServerTruth());
  }

  static int port;
  static NioEventLoopGroup serverBoss;
  static NioEventLoopGroup serverWorkers;
  static NioEventLoopGroup clientGroup;
  static Executor poolExec;
  static ExecutorService vtExec;
  static Channel serverChannel;
  static Channel[] channels;

  static final AttributeKey<S11Call> CALL = AttributeKey.valueOf("gt.s11.call");

  /** The server handler: decode on the event loop, work and response write on an executor thread. */
  static final class S11ServerHandler extends SimpleChannelInboundHandler<FullHttpRequest> {
    @Override
    protected void channelRead0(ChannelHandlerContext ctx, FullHttpRequest req) {
      long enter = System.nanoTime();
      String el = Thread.currentThread().getName();
      String span = spanId();
      QueryStringDecoder q = new QueryStringDecoder(req.uri());
      long id = Long.parseLong(q.parameters().get("id").get(0));
      long ms = Long.parseLong(q.parameters().get("ms").get(0));
      boolean vt = "vt".equals(q.parameters().get("exec").get(0));
      ServerTruth t = serverTruth(id);
      t.elThread = el;
      t.elSpanId = span;
      t.elStartNs = enter;
      (vt ? vtExec : poolExec).execute(new S11ServerWork(ctx, t, ms));
      t.elEndNs = System.nanoTime();
    }

    @Override
    public void exceptionCaught(ChannelHandlerContext ctx, Throwable cause) {
      cause.printStackTrace();
      ctx.close();
    }
  }

  /** The slow handler body: sleeps, then writes the response from the executor thread. */
  static final class S11ServerWork implements Runnable {
    final ChannelHandlerContext ctx;
    final ServerTruth t;
    final long ms;

    S11ServerWork(ChannelHandlerContext ctx, ServerTruth t, long ms) {
      this.ctx = ctx;
      this.t = t;
      this.ms = ms;
    }

    @Override
    public void run() {
      t.execThread = Thread.currentThread().getName();
      t.execSpanId = spanId();
      t.startNs = System.nanoTime();
      if (S11Conf.SPIN_SERVER) {
        GroundTruth.spin(ms * MS);
      } else {
        sleepMs(ms);
      }
      t.endNs = System.nanoTime(); // before the write: the client cannot see the end earlier
      byte[] body = "ok".getBytes(StandardCharsets.US_ASCII);
      FullHttpResponse resp =
          new DefaultFullHttpResponse(HttpVersion.HTTP_1_1, HttpResponseStatus.OK, Unpooled.wrappedBuffer(body));
      resp.headers().set(HttpHeaderNames.CONTENT_TYPE, "text/plain").set(HttpHeaderNames.CONTENT_LENGTH, body.length)
          .set(HttpHeaderNames.CONNECTION, "keep-alive");
      ctx.writeAndFlush(resp);
      t.writeNs = System.nanoTime();
      t.done.countDown();
    }
  }

  /** Client truth of one call. Written by the caller and the client event loop before the caller's join returns. */
  static final class S11Call {
    final int index; // within the request
    final long id;
    final long serverMs;
    final String exec;
    final CompletableFuture<Integer> future = new CompletableFuture<>();
    int channel;
    int nthOnChannel;
    volatile long startNs; // just before writeAndFlush
    volatile long issuedNs; // writeAndFlush returned
    volatile long respNs; // response fully aggregated, user handler entered
    volatile String respThread;
    volatile String respSpanId = "0";
    volatile long completedNs; // future.complete returned
    volatile int status;
    volatile long waitStartNs; // the caller started waiting on this call's future
    volatile long waitEndNs; // the caller's wait returned

    S11Call(int requestIndex, int index, long serverMs, String exec) {
      this.index = index;
      this.id = (long) requestIndex * 8 + index;
      this.serverMs = serverMs;
      this.exec = exec;
    }
  }

  /** The client handler: completes the call's CompletableFuture on the client event loop. */
  static final class S11ClientHandler extends SimpleChannelInboundHandler<FullHttpResponse> {
    @Override
    protected void channelRead0(ChannelHandlerContext ctx, FullHttpResponse resp) {
      long now = System.nanoTime();
      S11Call c = ctx.channel().attr(CALL).getAndSet(null);
      if (c == null) {
        return;
      }
      c.respNs = now;
      c.respThread = Thread.currentThread().getName();
      c.respSpanId = spanId();
      c.status = resp.status().code();
      c.future.complete(c.status);
      c.completedNs = System.nanoTime();
    }

    @Override
    public void channelInactive(ChannelHandlerContext ctx) {
      S11Call c = ctx.channel().attr(CALL).getAndSet(null);
      if (c != null) {
        c.future.completeExceptionally(new IllegalStateException("channel closed before the response"));
      }
    }

    @Override
    public void exceptionCaught(ChannelHandlerContext ctx, Throwable cause) {
      S11Call c = ctx.channel().attr(CALL).getAndSet(null);
      if (c != null) {
        c.future.completeExceptionally(cause);
      }
      cause.printStackTrace();
      ctx.close();
    }
  }

  /** Issues one call from the calling thread; the request is written (writeAndFlush) from this thread. */
  static CompletableFuture<Integer> issue(S11Call c, int channelIndex) {
    Channel ch = channels[channelIndex];
    c.channel = channelIndex;
    String uri = "/work?id=" + c.id + "&ms=" + c.serverMs + "&exec=" + c.exec;
    FullHttpRequest req = new DefaultFullHttpRequest(HttpVersion.HTTP_1_1, HttpMethod.GET, uri);
    req.headers().set(HttpHeaderNames.HOST, "localhost:" + port).set(HttpHeaderNames.CONNECTION, "keep-alive")
        .set(HttpHeaderNames.CONTENT_LENGTH, 0);
    c.startNs = System.nanoTime();
    ch.attr(CALL).set(c);
    ch.writeAndFlush(req);
    c.issuedNs = System.nanoTime();
    return c.future;
  }

  /** Starts the server and connects the channels on the main thread, before any request context exists. */
  static void startNetty() throws Exception {
    serverBoss = new NioEventLoopGroup(1, named("s11-srv-boss-"));
    serverWorkers = new NioEventLoopGroup(2, named("s11-srv-el-"));
    clientGroup = new NioEventLoopGroup(2, named("s11-cli-el-"));
    poolExec = GroundTruth.pool("s11-srv-exec-", 16);
    vtExec = Executors.newThreadPerTaskExecutor(Thread.ofVirtual().name("s11-srv-vt-", 1).factory());
    serverChannel =
        new ServerBootstrap()
            .group(serverBoss, serverWorkers)
            .channel(NioServerSocketChannel.class)
            .childOption(ChannelOption.TCP_NODELAY, true)
            .childHandler(
                new ChannelInitializer<SocketChannel>() {
                  @Override
                  protected void initChannel(SocketChannel ch) {
                    ch.pipeline().addLast(new HttpServerCodec(), new HttpObjectAggregator(1 << 20),
                        new S11ServerHandler());
                  }
                })
            .bind(new InetSocketAddress("127.0.0.1", 0))
            .sync()
            .channel();
    port = ((InetSocketAddress) serverChannel.localAddress()).getPort();
    Bootstrap b =
        new Bootstrap()
            .group(clientGroup)
            .channel(NioSocketChannel.class)
            .option(ChannelOption.TCP_NODELAY, true)
            .handler(
                new ChannelInitializer<SocketChannel>() {
                  @Override
                  protected void initChannel(SocketChannel ch) {
                    ch.pipeline().addLast(new HttpClientCodec(), new HttpObjectAggregator(1 << 20),
                        new S11ClientHandler());
                  }
                });
    channels = new Channel[Math.max(4, S11Conf.FAN_MS.length)];
    for (int k = 0; k < channels.length; k++) {
      channels[k] = b.connect("127.0.0.1", port).sync().channel();
    }
    // warm every channel (and the server paths) outside any request
    for (int k = 0; k < channels.length; k++) {
      for (String exec : new String[] {"pool", "vt"}) {
        S11Call w = new S11Call(-1 - k, 0, 0, exec);
        issue(w, k).get(10, TimeUnit.SECONDS);
        SERVER_TRUTH.remove(w.id);
      }
    }
  }

  /** Per-request truth. */
  static final class S11Req {
    final String pattern;
    final int index;
    final List<S11Call> calls = new ArrayList<>();
    GroundTruth.Req r;
    long localMs;
    long tailMs;
    boolean rootVirtual;

    S11Req(String pattern, int index) {
      this.pattern = pattern;
      this.index = index;
    }

    S11Call add(long serverMs, String exec) {
      S11Call c = new S11Call(index, calls.size(), serverMs, exec);
      calls.add(c);
      return c;
    }
  }

  /** Runs one request on the calling thread: it creates the root span, so a VT caller makes a VT root. */
  static S11Req run(String pattern, int i) {
    S11Req s = new S11Req(pattern, i);
    GroundTruth.Req r = new GroundTruth.Req("S11", i);
    s.r = r;
    s.rootVirtual = Thread.currentThread().isVirtual();
    if (s.rootVirtual) {
      r.rootThread = "VT-" + Thread.currentThread().threadId();
    }
    s.localMs = S11Conf.LOCAL_MS;
    try (Scope ignored = r.span.makeCurrent()) {
      r.bindIds();
      GroundTruth.spin(S11Conf.LOCAL_MS * MS);
      switch (pattern) {
        case "a":
        case "d":
          {
            s.tailMs = S11Conf.TAIL_MS;
            S11Call c = s.add(S11Conf.UNARY_MS, pattern.equals("d") ? "vt" : "pool");
            CompletableFuture<Integer> f = issue(c, 0);
            c.waitStartNs = System.nanoTime();
            r.rootBlockStartNs = c.waitStartNs;
            f.join();
            c.waitEndNs = System.nanoTime();
            r.rootBlockEndNs = c.waitEndNs;
            break;
          }
        case "b":
          {
            s.tailMs = S11Conf.FAN_TAIL_MS;
            CompletableFuture<?>[] fs = new CompletableFuture<?>[S11Conf.FAN_MS.length];
            for (int k = 0; k < fs.length; k++) {
              fs[k] = issue(s.add(S11Conf.FAN_MS[k], "pool"), k);
            }
            long ws = System.nanoTime();
            r.rootBlockStartNs = ws;
            CompletableFuture.allOf(fs).join();
            long we = System.nanoTime();
            r.rootBlockEndNs = we;
            for (S11Call c : s.calls) {
              c.waitStartNs = ws;
              c.waitEndNs = we;
            }
            break;
          }
        case "c":
          {
            s.tailMs = S11Conf.TAIL_MS;
            for (int k = 0; k < S11Conf.KEEP_CALLS; k++) {
              S11Call c = s.add(S11Conf.KEEP_MS, "pool");
              c.nthOnChannel = k;
              CompletableFuture<Integer> f = issue(c, 0);
              c.waitStartNs = System.nanoTime();
              if (k == 0) {
                r.rootBlockStartNs = c.waitStartNs;
              }
              f.join();
              c.waitEndNs = System.nanoTime();
              r.rootBlockEndNs = c.waitEndNs;
            }
            break;
          }
        default:
          throw new IllegalArgumentException("pattern " + pattern);
      }
      r.rootTailStartNs = System.nanoTime();
      GroundTruth.spin(s.tailMs * MS);
      r.rootTailEndNs = System.nanoTime();
      r.endRoot();
    }
    return s;
  }

  static S11Req runRoot(String pattern, int i) throws Exception {
    if (!pattern.equals("d")) {
      return run(pattern, i);
    }
    S11Req[] holder = new S11Req[1];
    Throwable[] err = new Throwable[1];
    Thread vt =
        Thread.ofVirtual().unstarted(
            () -> {
              try {
                holder[0] = run(pattern, i);
              } catch (Throwable t) {
                err[0] = t;
              }
            });
    vt.start();
    vt.join();
    if (err[0] != null) {
      throw new IllegalStateException("S11 d root failed", err[0]);
    }
    return holder[0];
  }

  static void recordS11(S11Req s) throws Exception {
    GroundTruth.Req r = s.r;
    GroundTruth.record(r);
    GroundTruth.write("{\"type\":\"s11req\",\"phase\":\"" + GroundTruth.phase + "\",\"scenario\":\"S11\",\"index\":"
        + s.index + ",\"localRootSpanId\":" + r.localRootSpanId + ",\"pattern\":\"" + s.pattern + "\",\"calls\":"
        + s.calls.size() + ",\"localMs\":" + s.localMs + ",\"tailMs\":" + s.tailMs + ",\"rootVirtual\":"
        + s.rootVirtual + "}");
    for (S11Call c : s.calls) {
      ServerTruth t = SERVER_TRUTH.remove(c.id);
      boolean ok = t != null && t.done.await(5, TimeUnit.SECONDS);
      GroundTruth.write("{\"type\":\"s11call\",\"phase\":\"" + GroundTruth.phase + "\",\"scenario\":\"S11\",\"index\":"
          + s.index + ",\"localRootSpanId\":" + r.localRootSpanId + ",\"pattern\":\"" + s.pattern + "\",\"call\":"
          + c.index + ",\"method\":\"GET\",\"host\":\"localhost:" + port + "\",\"channel\":" + c.channel
          + ",\"nthOnChannel\":" + c.nthOnChannel + ",\"serverMs\":" + c.serverMs + ",\"exec\":\"" + c.exec
          + "\",\"startNs\":" + c.startNs + ",\"issuedNs\":" + c.issuedNs + ",\"respNs\":" + c.respNs
          + ",\"respThread\":\"" + c.respThread + "\",\"respSpanId\":\"" + c.respSpanId + "\",\"completedNs\":"
          + c.completedNs + ",\"status\":" + c.status + ",\"waitStartNs\":" + c.waitStartNs + ",\"waitEndNs\":"
          + c.waitEndNs + ",\"serverOk\":" + (ok ? 1 : 0) + ",\"serverElStartNs\":" + (ok ? t.elStartNs : 0)
          + ",\"serverElEndNs\":" + (ok ? t.elEndNs : 0) + ",\"serverElThread\":\"" + (ok ? t.elThread : "")
          + "\",\"serverElSpanId\":\"" + (ok ? t.elSpanId : "0") + "\",\"serverExecThread\":\""
          + (ok ? t.execThread : "") + "\",\"serverExecSpanId\":\"" + (ok ? t.execSpanId : "0")
          + "\",\"serverStartNs\":" + (ok ? t.startNs : 0) + ",\"serverEndNs\":" + (ok ? t.endNs : 0)
          + ",\"serverWriteNs\":" + (ok ? t.writeNs : 0) + "}");
    }
  }

  public static void main(String[] args) throws Exception {
    Path outDir = Path.of(args[0]);
    long warmupNs = Long.parseLong(args[1]) * 1_000_000_000L;
    long measureNs = Long.parseLong(args[2]) * 1_000_000_000L;
    List<String> scenarios = List.of((args.length > 3 ? args[3] : "S11").split(","));
    if (!scenarios.equals(List.of("S11"))) {
      throw new IllegalArgumentException("GroundTruthNetty runs S11 only (S1-S9 run in gt.GroundTruth): " + scenarios);
    }
    String[] patterns = S11Conf.PATTERNS.split(",");
    Files.createDirectories(outDir);
    GroundTruth.out = Files.newBufferedWriter(outDir.resolve("truth.jsonl"));
    GroundTruth.otel = GlobalOpenTelemetry.getTracer("ground-truth");
    startNetty();
    GroundTruth.write("{\"type\":\"meta\",\"java\":\"" + System.getProperty("java.version") + "\",\"os\":\""
        + System.getProperty("os.name") + "/" + System.getProperty("os.arch") + "\",\"cpus\":"
        + Runtime.getRuntime().availableProcessors() + ",\"tracer\":\"" + GroundTruth.otel.getClass().getName()
        + "\",\"scenarios\":\"S11\"" + S11Conf.meta() + "}");
    GroundTruth.writeClock("start");
    int[] count = new int[patterns.length];
    Throwable[] err = new Throwable[1];
    Thread driver =
        new Thread(
            () -> {
              try {
                long t0 = System.nanoTime();
                int i = 0;
                while (System.nanoTime() - t0 < warmupNs + measureNs) {
                  GroundTruth.phase = System.nanoTime() - t0 < warmupNs ? "warmup" : "measure";
                  String p = patterns[i % patterns.length];
                  long begin = System.nanoTime();
                  S11Req s = runRoot(p, i);
                  recordS11(s);
                  if (GroundTruth.phase.equals("measure")) {
                    count[i % patterns.length]++;
                  }
                  i++;
                  long traces = 1 + s.calls.size();
                  sleepMs(Math.max(20, traces * S11Conf.SPACING_MS - (System.nanoTime() - begin) / MS));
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
    StringBuilder sb = new StringBuilder();
    for (int k = 0; k < patterns.length; k++) {
      sb.append(patterns[k]).append('=').append(count[k]).append(' ');
    }
    System.out.println("ground-truth done: measured S11 " + sb + "(tracer=" + GroundTruth.otel.getClass().getName()
        + ", netty " + io.netty.util.Version.identify().get("netty-common").artifactVersion() + ")"
        + (err[0] == null ? "" : " ERROR " + err[0]));
    serverChannel.close();
    for (Channel c : channels) {
      c.close();
    }
    clientGroup.shutdownGracefully(0, 1, TimeUnit.SECONDS);
    serverWorkers.shutdownGracefully(0, 1, TimeUnit.SECONDS);
    serverBoss.shutdownGracefully(0, 1, TimeUnit.SECONDS);
    // let the profiler cut and dump a final recording after the workload stops
    Thread.sleep(Long.parseLong(System.getProperty("gt.tailSleepMs", "20000")));
    GroundTruth.out.close();
  }
}
