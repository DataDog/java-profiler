---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-01 11:55 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#157132326](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157132326) | ⚠️ | main | - |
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
| 2026-12-01 | Integration | [#157132326](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157132326) | main | - | ⚠️ |
| 2026-12-01 | Integration | [#157128434](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157128434) | main | - | ✅ |
| 2026-12-01 | Integration | [#157120831](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157120831) | main | - | ✅ |
| 2026-12-01 | Integration | [#157104254](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157104254) | main | - | ✅ |
| 2026-11-30 | Integration | [#157067988](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157067988) | main | - | ❓ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
