---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-18 14:32 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#162669613](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162669613) | ⚠️ | main | - |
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
| 2026-12-18 | Integration | [#162669613](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162669613) | main | - | ⚠️ |
| 2026-12-18 | Integration | [#162667233](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162667233) | main | - | ✅ |
| 2026-12-18 | Integration | [#162656862](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162656862) | main | - | ❓ |
| 2026-12-18 | Integration | [#162642898](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162642898) | main | - | ❓ |
| 2026-12-18 | Integration | [#162637364](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162637364) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
