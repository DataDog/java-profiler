---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-17 09:20 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#162109893](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162109893) | ✅ | main | - |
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
| 2026-12-17 | Integration | [#162109893](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162109893) | main | - | ✅ |
| 2026-12-17 | Integration | [#162092440](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162092440) | main | - | ✅ |
| 2026-12-17 | Integration | [#162089748](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162089748) | main | - | ✅ |
| 2026-12-17 | Integration | [#162089425](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162089425) | main | - | ✅ |
| 2026-12-17 | Integration | [#162089083](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162089083) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
