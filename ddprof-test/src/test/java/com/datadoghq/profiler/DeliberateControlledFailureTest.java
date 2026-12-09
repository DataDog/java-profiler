/*
 * Copyright 2026, Datadog, Inc.
 */
package com.datadoghq.profiler;

import org.junit.jupiter.api.Test;

class DeliberateControlledFailureTest {
  @Test
  void deliberateControlledFailure() {
    org.junit.jupiter.api.Assertions.fail(
        "PROF-16995 live drive: controlled failure, reverted by the next commit");
  }
}
