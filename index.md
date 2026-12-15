---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-15 00:28 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#161070004](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161070004) | ✅ | main | - |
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
| 2026-12-15 | Integration | [#161070004](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161070004) | main | - | ✅ |
| 2026-12-14 | Integration | [#161060831](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161060831) | main | - | ✅ |
| 2026-12-14 | Integration | [#161028998](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161028998) | main | - | ⚠️ |
| 2026-12-14 | Integration | [#161023233](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161023233) | main | - | ❌ |
| 2026-12-14 | Integration | [#161026089](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161026089) | main | - | ❓ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
