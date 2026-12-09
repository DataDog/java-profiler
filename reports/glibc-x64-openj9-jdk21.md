---
layout: default
title: glibc-x64-openj9-jdk21
---

## glibc-x64-openj9-jdk21 - ✅ PASS

**Date:** 2026-12-09 09:15:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 295 |
| Sample Rate | 4.92/sec |
| Health Score | 308% |
| Threads | 14 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 322 |
| Sample Rate | 5.37/sec |
| Health Score | 336% |
| Threads | 16 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (4 unique values: 70-76 cores)</summary>

```
1796825434 74
1796825439 74
1796825444 74
1796825449 74
1796825454 74
1796825459 74
1796825464 74
1796825469 70
1796825474 70
1796825479 70
1796825484 70
1796825489 70
1796825494 70
1796825499 70
1796825504 70
1796825509 70
1796825514 72
1796825519 72
1796825524 72
1796825529 72
```
</details>

---

