---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 05:39:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 70 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1064 |
| Sample Rate | 17.73/sec |
| Health Score | 1108% |
| Threads | 14 |
| Allocations | 895 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1244 |
| Sample Rate | 20.73/sec |
| Health Score | 1296% |
| Threads | 18 |
| Allocations | 737 |

<details>
<summary>CPU Timeline (2 unique values: 70-79 cores)</summary>

```
1796812423 70
1796812428 70
1796812433 70
1796812438 70
1796812443 70
1796812448 70
1796812453 79
1796812458 79
1796812463 79
1796812468 79
1796812473 79
1796812478 79
1796812483 79
1796812488 79
1796812493 79
1796812498 79
1796812503 79
1796812508 79
1796812513 79
1796812518 79
```
</details>

---

