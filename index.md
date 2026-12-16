---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-16 13:27 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#161723910](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161723910) | ✅ | main | - |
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
| 2026-12-16 | Integration | [#161723910](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161723910) | main | - | ✅ |
| 2026-12-16 | Integration | [#161721781](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161721781) | main | - | ❌ |
| 2026-12-16 | Integration | [#161705603](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161705603) | main | - | ❌ |
| 2026-12-16 | Integration | [#161705813](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161705813) | main | - | ✅ |
| 2026-12-16 | Integration | [#161703885](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161703885) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
