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
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.LinkedBlockingQueue;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;

/**
 * S12: one heavy request whose truth is known. The root forks a driver task, which fans out
 * {@value #FANOUT} tasks (more than the 256-children cap) onto a 4-thread pool; the last one is a 30 ms
 * straggler, so the request's critical path runs through a task past the cap. Then the root starts a
 * chain of {@value #CHAIN} tasks, each forked from the previous one, which is more than 5000 CPA events
 * (a FORK edge and a segment per task). The last link ends the request.
 *
 * <p>Usage: GroundTruthTrunc outDir warmupSeconds measureSeconds
 */
public final class GroundTruthTrunc {
  static final long MS = 1_000_000L;
  static final int FANOUT = 400;
  static final int CHAIN = 3000;
  static final long CHILD_SPIN_NS = 200_000L;
  static final long STRAGGLER_SPIN_NS = 30 * MS;
  static final long CHAIN_SPIN_NS = 20_000L;
  static volatile long blackhole;

  static final ThreadPoolExecutor FAN = pool("gt-fan-", 4);
  static final ThreadPoolExecutor CHAIN_POOL = pool("gt-chain-", 1);
  static final ThreadPoolExecutor DRIVER = pool("gt-driver-", 1);

  static Tracer otel;
  static BufferedWriter out;
  static String phase = "warmup";

  static ThreadPoolExecutor pool(String prefix, int n) {
    AtomicInteger idx = new AtomicInteger();
    ThreadPoolExecutor p =
        new ThreadPoolExecutor(n, n, 0, TimeUnit.MILLISECONDS, new LinkedBlockingQueue<>(), r -> {
          Thread t = new Thread(r, prefix + idx.incrementAndGet());
          t.setDaemon(true);
          return t;
        });
    p.prestartAllCoreThreads();
    return p;
  }

  static void spin(long nanos) {
    long end = System.nanoTime() + nanos;
    long x = 17;
    while (System.nanoTime() < end) {
      for (int i = 0; i < 200; i++) {
        x = x * 6364136223846793005L + 1442695040888963407L;
      }
    }
    blackhole = x;
  }

  /** A fan-out child: distinct class so its CPA taskType is readable. */
  static final class S12Child implements java.util.function.Supplier<Long> {
    final Req req;
    final boolean straggler;

    S12Child(Req req, boolean straggler) {
      this.req = req;
      this.straggler = straggler;
    }

    @Override
    public Long get() {
      long start = System.nanoTime();
      spin(straggler ? STRAGGLER_SPIN_NS : CHILD_SPIN_NS);
      if (straggler) {
        req.stragglerStartNs = start;
        req.stragglerEndNs = System.nanoTime();
      }
      return 0L;
    }
  }

  /** One chain link: spins, then forks the next link from its own run. */
  static final class S12Link implements Runnable {
    final Req req;
    final int n;

    S12Link(Req req, int n) {
      this.req = req;
      this.n = n;
    }

    @Override
    public void run() {
      if (n == 0) {
        req.chainFirstStartNs = System.nanoTime();
      }
      spin(CHAIN_SPIN_NS);
      if (n + 1 < CHAIN) {
        CHAIN_POOL.execute(new S12Link(req, n + 1));
      } else {
        req.chainEndNs = System.nanoTime();
        req.chainDone.complete(null);
      }
    }
  }

  /**
   * The request's driver task: the fan-out is forked from it, not from the root, so the chain the
   * root starts afterwards is not past the root's child cap.
   */
  static final class S12Fan implements Runnable {
    final Req req;

    S12Fan(Req req) {
      this.req = req;
    }

    @Override
    public void run() {
      req.fanoutStartNs = System.nanoTime();
      CompletableFuture<?>[] fs = new CompletableFuture<?>[FANOUT];
      for (int k = 0; k < FANOUT; k++) {
        fs[k] = CompletableFuture.supplyAsync(new S12Child(req, k == FANOUT - 1), FAN);
      }
      CompletableFuture.allOf(fs).join();
      req.fanoutEndNs = System.nanoTime();
      req.fanDone.complete(null);
    }
  }

  static final class Req {
    final int index;
    final Span span;
    final long rootStartNs;
    final CompletableFuture<Void> fanDone = new CompletableFuture<>();
    final CompletableFuture<Void> chainDone = new CompletableFuture<>();
    long localRootSpanId;
    volatile long stragglerStartNs, stragglerEndNs, fanoutStartNs, fanoutEndNs, chainStartNs;
    volatile long chainFirstStartNs, chainEndNs, rootEndNs;

    Req(int index) {
      this.index = index;
      this.span =
          otel.spanBuilder("gt.S12").setNoParent().setAttribute("operation.name", "gt.S12").startSpan();
      this.rootStartNs = System.nanoTime();
    }
  }

  static Req s12(int i) throws Exception {
    Req r = new Req(i);
    try (Scope ignored = r.span.makeCurrent()) {
      r.localRootSpanId = Long.parseLong(CorrelationIdentifier.getSpanId());
      DRIVER.execute(new S12Fan(r));
      r.fanDone.join();
      r.chainStartNs = System.nanoTime();
      CHAIN_POOL.execute(new S12Link(r, 0));
      r.chainDone.join();
      r.rootEndNs = System.nanoTime();
      r.span.end();
    }
    return r;
  }

  static synchronized void write(String line) throws IOException {
    out.write(line);
    out.write('\n');
  }

  static void record(Req r) throws IOException {
    write("{\"type\":\"request\",\"phase\":\"" + phase + "\",\"scenario\":\"S12\",\"index\":" + r.index
        + ",\"localRootSpanId\":\"" + r.localRootSpanId + "\",\"rootStartNs\":" + r.rootStartNs
        + ",\"rootEndNs\":" + r.rootEndNs + ",\"fanoutStartNs\":" + r.fanoutStartNs
        + ",\"fanoutEndNs\":" + r.fanoutEndNs + ",\"stragglerStartNs\":" + r.stragglerStartNs
        + ",\"stragglerEndNs\":" + r.stragglerEndNs + ",\"chainStartNs\":" + r.chainStartNs
        + ",\"chainFirstStartNs\":" + r.chainFirstStartNs + ",\"chainEndNs\":" + r.chainEndNs
        + ",\"fanout\":" + FANOUT + ",\"chain\":" + CHAIN + "}");
  }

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
    Files.createDirectories(outDir);
    out = Files.newBufferedWriter(outDir.resolve("truth.jsonl"));
    otel = GlobalOpenTelemetry.getTracer("ground-truth");
    write("{\"type\":\"meta\",\"java\":\"" + System.getProperty("java.version") + "\",\"os\":\""
        + System.getProperty("os.name") + "/" + System.getProperty("os.arch") + "\",\"cpus\":"
        + Runtime.getRuntime().availableProcessors() + ",\"tracer\":\"" + otel.getClass().getName()
        + "\",\"scenarios\":\"S12\"}");
    writeClock("start");
    int[] counts = new int[1];
    Thread driver = new Thread(() -> {
      try {
        long t0 = System.nanoTime();
        int i = 0;
        while (System.nanoTime() - t0 < warmupNs + measureNs) {
          phase = System.nanoTime() - t0 < warmupNs ? "warmup" : "measure";
          Req r = s12(i);
          record(r);
          if (phase.equals("measure")) {
            counts[0]++;
          }
          i++;
          Thread.sleep(1000);
        }
      } catch (Exception e) {
        e.printStackTrace();
      }
    }, "gt-request-1");
    driver.start();
    driver.join();
    writeClock("end");
    out.flush();
    System.out.println("ground-truth done: measured S12=" + counts[0] + " (tracer=" + otel.getClass().getName() + ")");
    Thread.sleep(Long.parseLong(System.getProperty("gt.tailSleepMs", "20000")));
    out.close();
  }
}
