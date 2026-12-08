---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-08 21:13 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#158812469](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158812469) | ⚠️ | main | - |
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
| 2026-12-08 | Integration | [#158812469](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158812469) | main | - | ⚠️ |
| 2026-12-08 | Integration | [#158808545](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158808545) | main | - | ⚠️ |
| 2026-12-08 | Integration | [#158780079](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158780079) | main | - | ⚠️ |
| 2026-12-08 | Integration | [#158772428](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158772428) | main | - | ✅ |
| 2026-12-08 | Integration | [#158750230](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158750230) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
