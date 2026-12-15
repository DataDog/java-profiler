---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-15 11:13 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#161177147](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161177147) | ✅ | main | - |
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
| 2026-12-15 | Integration | [#161177147](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161177147) | main | - | ✅ |
| 2026-12-15 | Integration | [#161170041](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161170041) | main | - | ⚠️ |
| 2026-12-15 | Integration | [#161108210](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161108210) | main | - | ⚠️ |
| 2026-12-15 | Integration | [#161096489](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161096489) | main | - | ✅ |
| 2026-12-15 | Integration | [#161086922](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161086922) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
