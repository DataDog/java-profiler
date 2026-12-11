---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-11 10:06 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#160048009](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160048009) | ✅ | main | - |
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
| 2026-12-11 | Integration | [#160048009](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160048009) | main | - | ✅ |
| 2026-12-11 | Integration | [#160042808](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160042808) | main | - | ✅ |
| 2026-12-11 | Integration | [#160036666](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160036666) | main | - | ⚠️ |
| 2026-12-11 | Integration | [#160031203](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160031203) | main | - | ✅ |
| 2026-12-11 | Integration | [#160031907](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160031907) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
