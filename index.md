---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-28 10:54 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#164256021](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164256021) | ⚠️ | main | - |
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
| 2026-12-28 | Integration | [#164256021](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164256021) | main | - | ⚠️ |
| 2026-12-28 | Integration | [#164240726](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164240726) | main | - | ✅ |
| 2026-12-28 | Integration | [#164234279](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164234279) | main | - | ✅ |
| 2026-12-28 | Integration | [#164234291](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164234291) | main | - | ✅ |
| 2026-12-27 | Integration | [#164211479](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164211479) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
