---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-07 05:03 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#157942060](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157942060) | ⚠️ | main | - |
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
| 2026-12-07 | Integration | [#157942060](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157942060) | main | - | ⚠️ |
| 2026-12-07 | Integration | [#157934514](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157934514) | main | - | ✅ |
| 2026-12-07 | Integration | [#157934520](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157934520) | main | - | ✅ |
| 2026-12-06 | Integration | [#157907017](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157907017) | main | - | ⚠️ |
| 2026-12-06 | Integration | [#157895832](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157895832) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
