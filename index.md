---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-16 14:55 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#161762808](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161762808) | ❌ | main | - |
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
| 2026-12-16 | Integration | [#161762808](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161762808) | main | - | ❌ |
| 2026-12-16 | Integration | [#161751022](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161751022) | main | - | ✅ |
| 2026-12-16 | Integration | [#161745301](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161745301) | main | - | ✅ |
| 2026-12-16 | Integration | [#161742286](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161742286) | main | - | ✅ |
| 2026-12-16 | Integration | [#161740489](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161740489) | main | - | ❌ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
