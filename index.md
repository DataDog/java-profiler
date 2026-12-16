---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-16 19:41 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#161920601](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161920601) | ✅ | main | - |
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
| 2026-12-16 | Integration | [#161920601](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161920601) | main | - | ✅ |
| 2026-12-16 | Integration | [#161901007](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161901007) | main | - | ⚠️ |
| 2026-12-16 | Integration | [#161892653](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161892653) | main | - | ✅ |
| 2026-12-16 | Integration | [#161869485](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161869485) | main | - | ✅ |
| 2026-12-16 | Integration | [#161860716](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/161860716) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
