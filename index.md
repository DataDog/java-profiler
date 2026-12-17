---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-17 04:02 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#162074086](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162074086) | ⚠️ | main | - |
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
| 2026-12-17 | Integration | [#162074086](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162074086) | main | - | ⚠️ |
| 2026-12-17 | Integration | [#162074045](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162074045) | main | - | ❓ |
| 2026-12-17 | Integration | [#162068612](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162068612) | main | - | ✅ |
| 2026-12-17 | Integration | [#162068240](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162068240) | main | - | ⚠️ |
| 2026-12-17 | Integration | [#162058584](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162058584) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
