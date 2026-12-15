---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-15 18:04 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#161382288](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161382288) | ⚠️ | main | - |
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
| 2026-12-15 | Integration | [#161382288](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161382288) | main | - | ⚠️ |
| 2026-12-15 | Integration | [#161351301](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161351301) | main | - | ✅ |
| 2026-12-15 | Integration | [#161294985](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161294985) | main | - | ✅ |
| 2026-12-15 | Integration | [#161325126](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161325126) | main | - | ❓ |
| 2026-12-15 | Integration | [#161310313](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161310313) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
