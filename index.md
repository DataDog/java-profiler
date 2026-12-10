---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-10 09:34 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#159503064](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159503064) | ⚠️ | main | - |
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
| 2026-12-10 | Integration | [#159503064](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159503064) | main | - | ⚠️ |
| 2026-12-10 | Integration | [#159500498](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159500498) | main | - | ✅ |
| 2026-12-10 | Integration | [#159500607](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159500607) | main | - | ✅ |
| 2026-12-10 | Integration | [#159465938](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159465938) | main | - | ✅ |
| 2026-12-10 | Integration | [#159412260](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/159412260) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
