---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-22 13:23 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#163627275](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163627275) | ✅ | main | - |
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
| 2026-12-22 | Integration | [#163627275](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163627275) | main | - | ✅ |
| 2026-12-22 | Integration | [#163618182](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163618182) | main | - | ❓ |
| 2026-12-22 | Integration | [#163614582](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163614582) | main | - | ⚠️ |
| 2026-12-22 | Integration | [#163613396](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163613396) | main | - | ✅ |
| 2026-12-22 | Integration | [#163609378](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163609378) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
