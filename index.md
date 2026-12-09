---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-09 09:55 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#158997948](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158997948) | ❓ | main | - |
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
| 2026-12-09 | Integration | [#158997948](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158997948) | main | - | ❓ |
| 2026-12-09 | Integration | [#158987988](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158987988) | main | - | ✅ |
| 2026-12-09 | Integration | [#158976242](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158976242) | main | - | ⚠️ |
| 2026-12-09 | Integration | [#158938299](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158938299) | main | - | ✅ |
| 2026-12-09 | Integration | [#158909695](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158909695) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
