---
layout: default
title: glibc-x64-openj9-jdk17
---

## glibc-x64-openj9-jdk17 - ✅ PASS

**Date:** 2026-12-09 05:39:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 83 |
| CPU Cores (end) | 86 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 276 |
| Sample Rate | 4.60/sec |
| Health Score | 287% |
| Threads | 14 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 334 |
| Sample Rate | 5.57/sec |
| Health Score | 348% |
| Threads | 16 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (6 unique values: 77-88 cores)</summary>

```
1796812423 83
1796812428 83
1796812433 83
1796812438 83
1796812443 81
1796812448 81
1796812453 81
1796812458 81
1796812463 81
1796812468 77
1796812473 77
1796812478 85
1796812483 85
1796812488 85
1796812493 85
1796812498 85
1796812503 88
1796812508 88
1796812513 88
1796812518 88
```
</details>

---

