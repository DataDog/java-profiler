---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-14 15:29 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#160805215](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160805215) | ❓ | main | - |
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
| 2026-12-14 | Integration | [#160805215](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160805215) | main | - | ❓ |
| 2026-12-14 | Integration | [#160796053](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160796053) | main | - | ✅ |
| 2026-12-14 | Integration | [#160772710](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160772710) | main | - | ✅ |
| 2026-12-14 | Integration | [#160771540](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160771540) | main | - | ✅ |
| 2026-12-14 | Integration | [#160767866](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/160767866) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
