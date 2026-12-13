---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-13 11:51 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#160548550](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160548550) | ⚠️ | main | - |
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
| 2026-12-13 | Integration | [#160548550](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160548550) | main | - | ⚠️ |
| 2026-12-13 | Integration | [#160531808](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160531808) | main | - | ⚠️ |
| 2026-12-12 | Integration | [#160474573](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160474573) | main | - | ✅ |
| 2026-12-12 | Integration | [#160455414](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160455414) | main | - | ⚠️ |
| 2026-12-11 | Integration | [#160356080](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160356080) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
