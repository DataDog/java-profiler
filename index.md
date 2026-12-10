---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-10 18:05 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#159740669](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159740669) | ⚠️ | main | - |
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
| 2026-12-10 | Integration | [#159740669](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159740669) | main | - | ⚠️ |
| 2026-12-10 | Integration | [#159738843](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159738843) | main | - | ✅ |
| 2026-12-10 | Integration | [#159739756](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159739756) | main | - | ✅ |
| 2026-12-10 | Integration | [#159738962](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159738962) | main | - | ✅ |
| 2026-12-10 | Integration | [#159731245](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159731245) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
