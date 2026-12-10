---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-10 16:43 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#159693095](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159693095) | ✅ | main | - |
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
| 2026-12-10 | Integration | [#159693095](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159693095) | main | - | ✅ |
| 2026-12-10 | Integration | [#159673105](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159673105) | main | - | ✅ |
| 2026-12-10 | Integration | [#159671377](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159671377) | main | - | ⚠️ |
| 2026-12-10 | Integration | [#159663925](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159663925) | main | - | ✅ |
| 2026-12-10 | Integration | [#159662770](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159662770) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
