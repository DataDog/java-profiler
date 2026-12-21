---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-21 16:33 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#163293067](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163293067) | ✅ | main | - |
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
| 2026-12-21 | Integration | [#163293067](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163293067) | main | - | ✅ |
| 2026-12-21 | Integration | [#163290176](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163290176) | main | - | ✅ |
| 2026-12-21 | Integration | [#163266314](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163266314) | main | - | ✅ |
| 2026-12-21 | Integration | [#163250334](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163250334) | main | - | ✅ |
| 2026-12-21 | Integration | [#163235606](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/163235606) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
