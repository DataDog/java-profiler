---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-21 12:12 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#163183944](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163183944) | ✅ | main | - |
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
| 2026-12-21 | Integration | [#163183944](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163183944) | main | - | ✅ |
| 2026-12-21 | Integration | [#163175115](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163175115) | main | - | ✅ |
| 2026-12-21 | Integration | [#163169236](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163169236) | main | - | ✅ |
| 2026-12-21 | Integration | [#163159053](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163159053) | main | - | ✅ |
| 2026-12-21 | Integration | [#163149677](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163149677) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
