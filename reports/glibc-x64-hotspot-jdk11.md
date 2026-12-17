---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 09:43:01 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 72 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 140 |
| Sample Rate | 2.33/sec |
| Health Score | 146% |
| Threads | 11 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 9 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (5 unique values: 72-82 cores)</summary>

```
1797518317 72
1797518322 77
1797518327 77
1797518332 77
1797518337 77
1797518342 77
1797518347 77
1797518352 77
1797518357 77
1797518362 79
1797518367 79
1797518372 79
1797518377 79
1797518382 79
1797518387 79
1797518392 79
1797518397 79
1797518402 77
1797518407 77
1797518412 77
```
</details>

---

