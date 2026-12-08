---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-08 06:03 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#158432196](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158432196) | ✅ | main | - |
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
| 2026-12-08 | Integration | [#158432196](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158432196) | main | - | ✅ |
| 2026-12-07 | Integration | [#158349742](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158349742) | main | - | ❓ |
| 2026-12-07 | Integration | [#158298950](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158298950) | main | - | ❓ |
| 2026-12-07 | Integration | [#158300370](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158300370) | main | - | ⚠️ |
| 2026-12-07 | Integration | [#158277200](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158277200) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
