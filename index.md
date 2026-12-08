---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-08 17:30 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#158699511](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158699511) | ✅ | main | - |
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
| 2026-12-08 | Integration | [#158699511](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158699511) | main | - | ✅ |
| 2026-12-08 | Integration | [#158693653](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158693653) | main | - | ✅ |
| 2026-12-08 | Integration | [#158672040](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158672040) | main | - | ✅ |
| 2026-12-08 | Integration | [#158653121](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158653121) | main | - | ✅ |
| 2026-12-08 | Integration | [#158635275](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158635275) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
