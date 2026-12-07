---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-07 16:25 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#158169609](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158169609) | ⚠️ | main | - |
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
| 2026-12-07 | Integration | [#158169609](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158169609) | main | - | ⚠️ |
| 2026-12-07 | Integration | [#158084212](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158084212) | main | - | ⚠️ |
| 2026-12-07 | Integration | [#158052557](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158052557) | main | - | ✅ |
| 2026-12-07 | Integration | [#158036374](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158036374) | main | - | ✅ |
| 2026-12-07 | Integration | [#158025801](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/158025801) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
