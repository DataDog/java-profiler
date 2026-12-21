---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-21 20:58 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#163418907](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163418907) | ✅ | main | - |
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
| 2026-12-21 | Integration | [#163418907](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163418907) | main | - | ✅ |
| 2026-12-21 | Integration | [#163389428](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163389428) | main | - | ✅ |
| 2026-12-21 | Integration | [#163359992](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163359992) | main | - | ⚠️ |
| 2026-12-21 | Integration | [#163357616](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163357616) | main | - | ✅ |
| 2026-12-21 | Integration | [#163355797](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163355797) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
