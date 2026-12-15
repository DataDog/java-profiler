---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-15 16:00 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#161301270](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161301270) | ✅ | main | - |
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
| 2026-12-15 | Integration | [#161301270](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161301270) | main | - | ✅ |
| 2026-12-15 | Integration | [#161296682](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161296682) | main | - | ✅ |
| 2026-12-15 | Integration | [#161291038](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161291038) | main | - | ✅ |
| 2026-12-15 | Integration | [#161294090](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161294090) | main | - | ❓ |
| 2026-12-15 | Integration | [#161251563](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161251563) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
