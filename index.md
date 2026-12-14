---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-14 16:33 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#160825294](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160825294) | ⚠️ | main | - |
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
| 2026-12-14 | Integration | [#160825294](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160825294) | main | - | ⚠️ |
| 2026-12-14 | Integration | [#160824550](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160824550) | main | - | ✅ |
| 2026-12-14 | Integration | [#160821680](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160821680) | main | - | ⚠️ |
| 2026-12-14 | Integration | [#160817919](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160817919) | main | - | ✅ |
| 2026-12-14 | Integration | [#160808951](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160808951) | main | - | ❌ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
