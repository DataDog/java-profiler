---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-25 10:51 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#164139295](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164139295) | ⚠️ | main | - |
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
| 2026-12-25 | Integration | [#164139295](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164139295) | main | - | ⚠️ |
| 2026-12-25 | Integration | [#164129421](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164129421) | main | - | ⚠️ |
| 2026-12-24 | Integration | [#164063298](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164063298) | main | - | ⚠️ |
| 2026-12-24 | Integration | [#164048009](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164048009) | main | - | ✅ |
| 2026-12-23 | Integration | [#163948012](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163948012) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
