---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-22 15:43 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#163686159](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163686159) | ✅ | main | - |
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
| 2026-12-22 | Integration | [#163686159](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163686159) | main | - | ✅ |
| 2026-12-22 | Integration | [#163671206](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163671206) | main | - | ✅ |
| 2026-12-22 | Integration | [#163653476](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163653476) | main | - | ✅ |
| 2026-12-22 | Integration | [#163649517](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163649517) | main | - | ✅ |
| 2026-12-22 | Integration | [#163636582](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163636582) | main | - | ❓ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
