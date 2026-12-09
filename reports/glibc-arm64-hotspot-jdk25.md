---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 09:15:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1181 |
| Sample Rate | 19.68/sec |
| Health Score | 1230% |
| Threads | 15 |
| Allocations | 797 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1283 |
| Sample Rate | 21.38/sec |
| Health Score | 1336% |
| Threads | 17 |
| Allocations | 810 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796825439 64
1796825444 64
1796825449 64
1796825454 64
1796825459 64
1796825464 64
1796825469 64
1796825474 64
1796825479 64
1796825484 64
1796825489 64
1796825494 64
1796825499 64
1796825504 64
1796825509 64
1796825514 64
1796825519 64
1796825524 64
1796825529 64
1796825534 64
```
</details>

---

