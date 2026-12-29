---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-29 13:10 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#164380257](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164380257) | ⚠️ | main | - |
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
| 2026-12-29 | Integration | [#164380257](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164380257) | main | - | ⚠️ |
| 2026-12-29 | Integration | [#164367365](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164367365) | main | - | ✅ |
| 2026-12-29 | Integration | [#164363414](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164363414) | main | - | ✅ |
| 2026-12-29 | Integration | [#164350593](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164350593) | main | - | ✅ |
| 2026-12-28 | Integration | [#164332014](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164332014) | main | - | ❓ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
