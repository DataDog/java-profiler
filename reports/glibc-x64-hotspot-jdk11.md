---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 12:56:56 EST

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
| CPU Cores (start) | 63 |
| CPU Cores (end) | 61 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 136 |
| Sample Rate | 2.27/sec |
| Health Score | 142% |
| Threads | 10 |
| Allocations | 26 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 61-68 cores)</summary>

```
1796752328 63
1796752333 63
1796752338 63
1796752343 63
1796752348 68
1796752353 68
1796752358 68
1796752363 68
1796752368 61
1796752373 61
1796752378 61
1796752383 61
1796752388 61
1796752393 61
1796752398 61
1796752403 61
1796752408 61
1796752413 61
1796752418 61
1796752423 61
```
</details>

---

