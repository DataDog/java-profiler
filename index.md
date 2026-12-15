---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-15 20:13 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#161445319](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161445319) | ✅ | main | - |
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
| 2026-12-15 | Integration | [#161445319](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161445319) | main | - | ✅ |
| 2026-12-15 | Integration | [#161445312](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161445312) | main | - | ✅ |
| 2026-12-15 | Integration | [#161437877](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161437877) | main | - | ✅ |
| 2026-12-15 | Integration | [#161437513](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161437513) | main | - | ⚠️ |
| 2026-12-15 | Integration | [#161436581](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161436581) | main | - | ❌ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
