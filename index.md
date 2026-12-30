---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-30 16:00 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#164521329](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164521329) | ⚠️ | main | - |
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
| 2026-12-30 | Integration | [#164521329](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164521329) | main | - | ⚠️ |
| 2026-12-30 | Integration | [#164512009](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164512009) | main | - | ✅ |
| 2026-12-30 | Integration | [#164492264](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164492264) | main | - | ✅ |
| 2026-12-30 | Integration | [#164489641](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164489641) | main | - | ✅ |
| 2026-12-30 | Integration | [#164472627](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164472627) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
