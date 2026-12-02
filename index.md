---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-02 10:55 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#157312854](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157312854) | ⚠️ | main | - |
| [Benchmarks](benchmarks/) | - | - | - | - |
| [Reliability](reliability/) | - | - | - | - |

---

## Test Types

### Integration Tests
dd-trace-java compatibility tests verifying profiler works correctly with the Datadog tracer.
Tests run on every main branch build across multiple JDK versions and platforms.

### Benchmarks
Performance regression testing using Renaissance benchmark suite.
Compares profiler overhead against baseline (no profiling).

### Reliability Tests
Long-running stability tests checking for memory leaks and crashes.
Tests multiple allocator configurations (gmalloc, tcmalloc, jemalloc).

---

## Recent Runs (All Types)

| Date | Type | Pipeline | Branch | PR | Status |
|------|------|----------|--------|-----|--------|
| 2026-12-02 | Integration | [#157312854](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157312854) | main | - | ⚠️ |
| 2026-12-02 | Integration | [#157312570](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157312570) | main | - | ✅ |
| 2026-12-02 | Integration | [#157296410](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157296410) | main | - | ✅ |
| 2026-12-02 | Integration | [#157285843](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157285843) | main | - | ✅ |
| 2026-12-01 | Integration | [#157221267](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157221267) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
