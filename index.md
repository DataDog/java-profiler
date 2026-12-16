---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-16 17:15 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#161788245](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161788245) | ✅ | main | - |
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
| 2026-12-16 | Integration | [#161788245](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161788245) | main | - | ✅ |
| 2026-12-16 | Integration | [#161828005](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161828005) | main | - | ✅ |
| 2026-12-16 | Integration | [#161825691](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161825691) | main | - | ✅ |
| 2026-12-16 | Integration | [#161799118](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161799118) | main | - | ✅ |
| 2026-12-16 | Integration | [#161762808](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161762808) | main | - | ❌ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
