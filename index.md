---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-17 15:07 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#162249667](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162249667) | ⚠️ | main | - |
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
| 2026-12-17 | Integration | [#162249667](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162249667) | main | - | ⚠️ |
| 2026-12-17 | Integration | [#162238503](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162238503) | main | - | ✅ |
| 2026-12-17 | Integration | [#162238229](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162238229) | main | - | ✅ |
| 2026-12-17 | Integration | [#162231634](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162231634) | main | - | ⚠️ |
| 2026-12-17 | Integration | [#162197052](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162197052) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
