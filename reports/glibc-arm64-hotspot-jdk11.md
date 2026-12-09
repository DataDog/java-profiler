---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 07:17:42 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1422 |
| Sample Rate | 23.70/sec |
| Health Score | 1481% |
| Threads | 15 |
| Allocations | 819 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1592 |
| Sample Rate | 26.53/sec |
| Health Score | 1658% |
| Threads | 19 |
| Allocations | 949 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1796818371 30
1796818376 30
1796818381 30
1796818386 30
1796818391 30
1796818396 25
1796818401 25
1796818406 25
1796818411 25
1796818416 25
1796818421 25
1796818426 25
1796818431 25
1796818436 25
1796818441 25
1796818446 30
1796818451 30
1796818456 30
1796818461 30
1796818466 30
```
</details>

---

