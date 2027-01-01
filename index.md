---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2027-01-01 05:04 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#164661279](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164661279) | ✅ | main | - |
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
| 2027-01-01 | Integration | [#164661279](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164661279) | main | - | ✅ |
| 2026-12-31 | Integration | [#164608818](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164608818) | main | - | ⚠️ |
| 2026-12-31 | Integration | [#164599718](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164599718) | main | - | ✅ |
| 2026-12-31 | Integration | [#164595919](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164595919) | main | - | ✅ |
| 2026-12-31 | Integration | [#164593851](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/164593851) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
