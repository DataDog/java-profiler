---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-14 14:42 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#160767866](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160767866) | ✅ | main | - |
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
| 2026-12-14 | Integration | [#160767866](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160767866) | main | - | ✅ |
| 2026-12-14 | Integration | [#160759511](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160759511) | main | - | ✅ |
| 2026-12-14 | Integration | [#160751212](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160751212) | main | - | ✅ |
| 2026-12-14 | Integration | [#160746732](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160746732) | main | - | ✅ |
| 2026-12-14 | Integration | [#160727765](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160727765) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
