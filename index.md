---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-17 12:09 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#162175834](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162175834) | ⚠️ | main | - |
| [Benchmarks](benchmarks/) | - | - | - | - |
| [Reliability](reliability/) | - | - | - | - |

---

## Test Types

### Integration Tests
dd-trace-java compatibility tests verifying profiler works correctly with the Datadog tracer.
Tests run on every main branch build across multiple JDK versions and platforms.

### Benchmarks
Historical Renaissance-based results only. No new runs are published here.

### Reliability Tests
Long-running stability tests checking for memory leaks and crashes.
Tests multiple allocator configurations (gmalloc, tcmalloc, jemalloc).

---

## Recent Runs (All Types)

| Date | Type | Pipeline | Branch | PR | Status |
|------|------|----------|--------|-----|--------|
| 2026-12-17 | Integration | [#162175834](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162175834) | main | - | ⚠️ |
| 2026-12-17 | Integration | [#162173571](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162173571) | main | - | ✅ |
| 2026-12-17 | Integration | [#162125951](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162125951) | main | - | ✅ |
| 2026-12-17 | Integration | [#162149015](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162149015) | main | - | ⚠️ |
| 2026-12-17 | Integration | [#162121501](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162121501) | main | - | ⚠️ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
