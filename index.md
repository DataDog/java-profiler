---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-21 05:06 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#163107998](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163107998) | ⚠️ | main | - |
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
| 2026-12-21 | Integration | [#163107998](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163107998) | main | - | ⚠️ |
| 2026-12-21 | Integration | [#163095139](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163095139) | main | - | ✅ |
| 2026-12-21 | Integration | [#163095114](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163095114) | main | - | ⚠️ |
| 2026-12-20 | Integration | [#163071694](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163071694) | main | - | ⚠️ |
| 2026-12-20 | Integration | [#163068800](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163068800) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
