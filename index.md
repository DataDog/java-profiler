---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-18 21:10 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#162857960](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162857960) | ⚠️ | main | - |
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
| 2026-12-18 | Integration | [#162857960](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162857960) | main | - | ⚠️ |
| 2026-12-18 | Integration | [#162857355](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162857355) | main | - | ⚠️ |
| 2026-12-18 | Integration | [#162797742](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162797742) | main | - | ❓ |
| 2026-12-18 | Integration | [#162787110](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162787110) | main | - | ❓ |
| 2026-12-18 | Integration | [#162787115](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162787115) | main | - | ❓ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
