---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-22 12:34 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#163609378](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163609378) | ✅ | main | - |
| [Benchmarks](benchmarks/) | - | - | - | - |
| [Reliability](reliability/) | - | - | - | - |

---

## Test Types

### Integration Tests
dd-trace-java compatibility tests verifying profiler works correctly with the Datadog tracer.
Tests run on every main branch build across multiple JDK versions and platforms.

### Benchmarks
Historical Renaissance-based results only. No new runs are published here.

### Reliability Tests
Long-running stability tests checking for memory leaks and crashes.
Tests multiple allocator configurations (gmalloc, tcmalloc, jemalloc).

---

## Recent Runs (All Types)

| Date | Type | Pipeline | Branch | PR | Status |
|------|------|----------|--------|-----|--------|
| 2026-12-22 | Integration | [#163609378](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163609378) | main | - | ✅ |
| 2026-12-22 | Integration | [#163608768](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163608768) | main | - | ✅ |
| 2026-12-22 | Integration | [#163603608](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163603608) | main | - | ✅ |
| 2026-12-22 | Integration | [#163600665](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163600665) | main | - | ✅ |
| 2026-12-22 | Integration | [#163591443](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163591443) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
