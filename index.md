---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-04 17:18 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#157774281](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157774281) | ⚠️ | main | - |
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
| 2026-12-04 | Integration | [#157774281](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157774281) | main | - | ⚠️ |
| 2026-12-04 | Integration | [#157748494](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157748494) | main | - | ✅ |
| 2026-12-04 | Integration | [#157707129](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157707129) | main | - | ✅ |
| 2026-12-04 | Integration | [#157676984](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157676984) | main | - | ✅ |
| 2026-12-03 | Integration | [#157600898](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/157600898) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
