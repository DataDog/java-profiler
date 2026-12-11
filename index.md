---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-11 11:57 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#160099671](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160099671) | ⚠️ | main | - |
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
| 2026-12-11 | Integration | [#160099671](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160099671) | main | - | ⚠️ |
| 2026-12-11 | Integration | [#160095580](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160095580) | main | - | ✅ |
| 2026-12-11 | Integration | [#160067433](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160067433) | main | - | ⚠️ |
| 2026-12-11 | Integration | [#160070940](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160070940) | main | - | ✅ |
| 2026-12-11 | Integration | [#160071478](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160071478) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
