---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-22 19:04 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#163793737](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163793737) | ⚠️ | main | - |
| [Benchmarks](benchmarks/) | - | - | - | - |
| [Reliability](reliability/) | - | - | - | - |

---

## Test Types

### Integration Tests
dd-trace-java compatibility tests verifying profiler works correctly with the Datadog tracer.
Tests run on every main branch build across multiple JDK versions and platforms.

### Benchmarks
Historical Renaissance-based results only. No new runs are published here.

### Reliability Tests
Long-running stability tests checking for memory leaks and crashes.
Tests multiple allocator configurations (gmalloc, tcmalloc, jemalloc).

---

## Recent Runs (All Types)

| Date | Type | Pipeline | Branch | PR | Status |
|------|------|----------|--------|-----|--------|
| 2026-12-22 | Integration | [#163793737](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163793737) | main | - | ⚠️ |
| 2026-12-22 | Integration | [#163727433](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163727433) | main | - | ✅ |
| 2026-12-22 | Integration | [#163712523](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163712523) | main | - | ✅ |
| 2026-12-22 | Integration | [#163705435](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163705435) | main | - | ⚠️ |
| 2026-12-22 | Integration | [#163705190](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163705190) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
