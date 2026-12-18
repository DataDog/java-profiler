---
layout: default
title: Java Profiler Build - Test Dashboard
---

# Java Profiler Build - Test Dashboard

> **Last Updated:** 2026-12-18 02:50 UTC

## Quick Status

| Test Type | Latest | Status | Branch | PR |
|-----------|--------|--------|--------|-----|
| [Integration](integration/) | [#162525557](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162525557) | ⚠️ | main | - |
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
| 2026-12-18 | Integration | [#162525557](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162525557) | main | - | ⚠️ |
| 2026-12-18 | Integration | [#162525567](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162525567) | main | - | ⚠️ |
| 2026-12-18 | Integration | [#162525581](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162525581) | main | - | ⚠️ |
| 2026-12-18 | Integration | [#162525583](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162525583) | main | - | ⚠️ |
| 2026-12-18 | Integration | [#162525033](https://gitlab.ddbuild.io/DataDog/java-profiler/-/pipelines/162525033) | main | - | ✅ |

---

[Repository](https://github.com/DataDog/java-profiler) | [java-profiler](https://github.com/DataDog/java-profiler) | [View history](https://github.com/DataDog/java-profiler/commits/gh-pages)
