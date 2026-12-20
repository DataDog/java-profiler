---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-20 10:52 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#163037777](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163037777) | ✅ | main | - |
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
| 2026-12-20 | Integration | [#163037777](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163037777) | main | - | ✅ |
| 2026-12-20 | Integration | [#163012509](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163012509) | main | - | ✅ |
| 2026-12-19 | Integration | [#162960401](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162960401) | main | - | ✅ |
| 2026-12-19 | Integration | [#162955099](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162955099) | main | - | ✅ |
| 2026-12-19 | Integration | [#162939071](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162939071) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
