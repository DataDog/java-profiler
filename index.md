---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-08 15:30 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#158635275](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158635275) | ⚠️ | main | - |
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
| 2026-12-08 | Integration | [#158635275](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158635275) | main | - | ⚠️ |
| 2026-12-08 | Integration | [#158628470](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158628470) | main | - | ⚠️ |
| 2026-12-08 | Integration | [#158632451](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158632451) | main | - | ❓ |
| 2026-12-08 | Integration | [#158607567](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158607567) | main | - | ✅ |
| 2026-12-08 | Integration | [#158604519](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158604519) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
