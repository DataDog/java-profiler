---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-11 14:11 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#160154442](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160154442) | ✅ | main | - |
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
| 2026-12-11 | Integration | [#160154442](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160154442) | main | - | ✅ |
| 2026-12-11 | Integration | [#160152247](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160152247) | main | - | ✅ |
| 2026-12-11 | Integration | [#160151780](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160151780) | main | - | ✅ |
| 2026-12-11 | Integration | [#160147864](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160147864) | main | - | ✅ |
| 2026-12-11 | Integration | [#160146321](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160146321) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
