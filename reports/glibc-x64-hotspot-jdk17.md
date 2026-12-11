---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 04:51:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 53 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 7 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 50-53 cores)</summary>

```
1796982423 53
1796982428 53
1796982433 53
1796982438 53
1796982443 53
1796982448 53
1796982453 53
1796982458 53
1796982463 53
1796982468 53
1796982473 51
1796982478 51
1796982483 51
1796982488 51
1796982493 51
1796982498 50
1796982503 50
1796982508 50
1796982513 50
1796982518 50
```
</details>

---

