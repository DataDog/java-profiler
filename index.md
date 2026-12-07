---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-07 21:16 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#158300370](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158300370) | ⚠️ | main | - |
| [Benchmarks](benchmarks/) | - | - | - | - |
| [Reliability](reliability/) | - | - | - | - |

---

## Test Types

### Integration Tests
dd-trace-java compatibility tests verifying profiler works correctly with the Datadog tracer.
Tests run on every main branch build across multiple JDK versions and platforms.

### Benchmarks
Performance regression testing using Renaissance benchmark suite.
Compares profiler overhead against baseline (no profiling).

### Reliability Tests
Long-running stability tests checking for memory leaks and crashes.
Tests multiple allocator configurations (gmalloc, tcmalloc, jemalloc).

---

## Recent Runs (All Types)

| Date | Type | Pipeline | Branch | PR | Status |
|------|------|----------|--------|-----|--------|
| 2026-12-07 | Integration | [#158300370](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158300370) | main | - | ⚠️ |
| 2026-12-07 | Integration | [#158277200](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158277200) | main | - | ✅ |
| 2026-12-07 | Integration | [#158272956](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158272956) | main | - | ✅ |
| 2026-12-07 | Integration | [#158196880](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158196880) | main | - | ⚠️ |
| 2026-12-07 | Integration | [#158169609](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158169609) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
