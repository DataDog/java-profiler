---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-18 12:07 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#162618532](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162618532) | ⚠️ | main | - |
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
| 2026-12-18 | Integration | [#162618532](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162618532) | main | - | ⚠️ |
| 2026-12-18 | Integration | [#162611220](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162611220) | main | - | ✅ |
| 2026-12-18 | Integration | [#162610495](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162610495) | main | - | ✅ |
| 2026-12-18 | Integration | [#162594092](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162594092) | main | - | ✅ |
| 2026-12-18 | Integration | [#162586278](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162586278) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
