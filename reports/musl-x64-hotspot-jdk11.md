---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 09:15:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 31 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1521 |
| Sample Rate | 25.35/sec |
| Health Score | 1584% |
| Threads | 12 |
| Allocations | 690 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1670 |
| Sample Rate | 27.83/sec |
| Health Score | 1739% |
| Threads | 18 |
| Allocations | 805 |

<details>
<summary>CPU Timeline (2 unique values: 31-59 cores)</summary>

```
1796825408 59
1796825413 31
1796825418 31
1796825423 31
1796825428 31
1796825433 31
1796825438 31
1796825443 31
1796825448 31
1796825453 31
1796825458 31
1796825463 31
1796825468 31
1796825473 31
1796825478 31
1796825483 31
1796825488 31
1796825493 31
1796825498 31
1796825503 31
```
</details>

---

