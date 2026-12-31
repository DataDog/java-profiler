// Copyright 2026, Datadog, Inc.

package com.datadoghq.profiler.chaos;

import java.nio.file.Paths;
import java.util.Collections;
import java.util.concurrent.CountDownLatch;

/** Local lifecycle smoke test for the diagnostic driver and the JNI fallback. */
public final class PulseSmoke {
  private PulseSmoke() {}

  /** Run one short pulse and ensure a lingering worker blocks idle classification. */
  public static void main(String[] args) throws Exception {
    System.load(Paths.get(args[0]).toAbsolutePath().toString());
    PulseMain.pulse(1, Collections.singletonList("thread-churn"), 20);
    ThreadGroup group = new ThreadGroup("lingering-worker-fixture");
    CountDownLatch release = new CountDownLatch(1);
    Thread stuck = new Thread(group, () -> {
      try {
        release.await();
      } catch (InterruptedException error) {
        Thread.currentThread().interrupt();
      }
    });
    stuck.setDaemon(true);
    stuck.start();
    try {
      PulseMain.verifyQuiet(group, 0);
      throw new AssertionError("Active worker was accepted as idle");
    } catch (IllegalStateException expected) {
      if (!expected.getMessage().contains("idle sample is not comparable")) {
        throw expected;
      }
    } finally {
      release.countDown();
    }
    PulseMain.verifyQuiet(group, 2000);
  }
}
