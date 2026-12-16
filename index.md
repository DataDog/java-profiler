---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-16 21:50 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#161985573](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161985573) | ⚠️ | main | - |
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
| 2026-12-16 | Integration | [#161985573](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161985573) | main | - | ⚠️ |
| 2026-12-16 | Integration | [#161983559](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161983559) | main | - | ✅ |
| 2026-12-16 | Integration | [#161969872](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161969872) | main | - | ⚠️ |
| 2026-12-16 | Integration | [#161966100](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161966100) | main | - | ⚠️ |
| 2026-12-16 | Integration | [#161945004](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161945004) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
