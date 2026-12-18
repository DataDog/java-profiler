---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-18 15:41 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#162702638](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162702638) | ⚠️ | main | - |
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
| 2026-12-18 | Integration | [#162702638](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162702638) | main | - | ⚠️ |
| 2026-12-18 | Integration | [#162691415](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162691415) | main | - | ✅ |
| 2026-12-18 | Integration | [#162671791](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162671791) | main | - | ⚠️ |
| 2026-12-18 | Integration | [#162670495](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162670495) | main | - | ✅ |
| 2026-12-18 | Integration | [#162669613](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162669613) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
