---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-09 16:38 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#159178901](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159178901) | ⚠️ | main | - |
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
| 2026-12-09 | Integration | [#159178901](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159178901) | main | - | ⚠️ |
| 2026-12-09 | Integration | [#159179008](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159179008) | main | - | ✅ |
| 2026-12-09 | Integration | [#159178363](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159178363) | main | - | ✅ |
| 2026-12-09 | Integration | [#159173215](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159173215) | main | - | ✅ |
| 2026-12-09 | Integration | [#159173152](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159173152) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
