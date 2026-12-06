---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-06 05:04 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#157895832](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157895832) | ⚠️ | main | - |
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
| 2026-12-06 | Integration | [#157895832](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157895832) | main | - | ⚠️ |
| 2026-12-05 | Integration | [#157861923](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157861923) | main | - | ✅ |
| 2026-12-05 | Integration | [#157852260](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157852260) | main | - | ✅ |
| 2026-12-04 | Integration | [#157781487](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157781487) | main | - | ✅ |
| 2026-12-04 | Integration | [#157777103](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157777103) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
