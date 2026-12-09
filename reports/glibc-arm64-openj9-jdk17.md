---
layout: default
title: glibc-arm64-openj9-jdk17
---

## glibc-arm64-openj9-jdk17 - ✅ PASS

**Date:** 2026-12-09 09:15:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 29 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 384 |
| Sample Rate | 6.40/sec |
| Health Score | 400% |
| Threads | 14 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 380 |
| Sample Rate | 6.33/sec |
| Health Score | 396% |
| Threads | 17 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (3 unique values: 29-64 cores)</summary>

```
1796825449 29
1796825454 29
1796825459 29
1796825464 29
1796825469 29
1796825474 29
1796825479 29
1796825484 29
1796825489 29
1796825494 29
1796825499 29
1796825504 29
1796825509 29
1796825514 29
1796825519 34
1796825524 34
1796825529 34
1796825534 34
1796825539 34
1796825544 34
```
</details>

---

