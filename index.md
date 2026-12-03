---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-03 14:38 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#157549395](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157549395) | ⚠️ | main | - |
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
| 2026-12-03 | Integration | [#157549395](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157549395) | main | - | ⚠️ |
| 2026-12-03 | Integration | [#157544277](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157544277) | main | - | ❓ |
| 2026-12-03 | Integration | [#157514350](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157514350) | main | - | ⚠️ |
| 2026-12-03 | Integration | [#157486339](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157486339) | main | - | ✅ |
| 2026-12-02 | Integration | [#157440344](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157440344) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
