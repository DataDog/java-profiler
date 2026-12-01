---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-01 16:37 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#157187217](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157187217) | ✅ | main | - |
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
| 2026-12-01 | Integration | [#157187217](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157187217) | main | - | ✅ |
| 2026-12-01 | Integration | [#157171852](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157171852) | main | - | ✅ |
| 2026-12-01 | Integration | [#157158577](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157158577) | main | - | ✅ |
| 2026-12-01 | Integration | [#157157449](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157157449) | main | - | ✅ |
| 2026-12-01 | Integration | [#157132326](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157132326) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
