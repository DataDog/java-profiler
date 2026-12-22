---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-22 11:01 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#163577064](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163577064) | ✅ | main | - |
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
| 2026-12-22 | Integration | [#163577064](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163577064) | main | - | ✅ |
| 2026-12-22 | Integration | [#163576115](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163576115) | main | - | ✅ |
| 2026-12-22 | Integration | [#163576113](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163576113) | main | - | ✅ |
| 2026-12-22 | Integration | [#163576091](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163576091) | main | - | ✅ |
| 2026-12-22 | Integration | [#163572956](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163572956) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
