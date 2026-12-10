---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-10 19:59 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#159795031](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159795031) | ⚠️ | main | - |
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
| 2026-12-10 | Integration | [#159795031](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159795031) | main | - | ⚠️ |
| 2026-12-10 | Integration | [#159777085](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159777085) | main | - | ⚠️ |
| 2026-12-10 | Integration | [#159773155](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159773155) | main | - | ✅ |
| 2026-12-10 | Integration | [#159769083](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159769083) | main | - | ✅ |
| 2026-12-10 | Integration | [#159762030](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159762030) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
