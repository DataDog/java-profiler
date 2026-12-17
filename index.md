---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-17 04:53 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#162082804](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162082804) | ✅ | main | - |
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
| 2026-12-17 | Integration | [#162082804](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162082804) | main | - | ✅ |
| 2026-12-17 | Integration | [#162082273](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162082273) | main | - | ✅ |
| 2026-12-17 | Integration | [#162076317](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162076317) | main | - | ✅ |
| 2026-12-17 | Integration | [#162076282](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162076282) | main | - | ✅ |
| 2026-12-17 | Integration | [#162074066](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162074066) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
