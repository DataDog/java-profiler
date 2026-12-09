---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 09:15:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 70 |
| CPU Cores (end) | 50 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 998 |
| Sample Rate | 16.63/sec |
| Health Score | 1039% |
| Threads | 11 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1157 |
| Sample Rate | 19.28/sec |
| Health Score | 1205% |
| Threads | 15 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (4 unique values: 50-70 cores)</summary>

```
1796825444 70
1796825449 70
1796825454 70
1796825459 68
1796825464 68
1796825469 68
1796825474 68
1796825479 70
1796825484 70
1796825489 70
1796825494 70
1796825499 70
1796825504 53
1796825509 53
1796825514 53
1796825519 53
1796825524 50
1796825529 50
1796825534 50
1796825539 50
```
</details>

---

