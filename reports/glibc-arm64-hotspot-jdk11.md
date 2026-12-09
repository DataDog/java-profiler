---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 09:15:18 EST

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
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1449 |
| Sample Rate | 24.15/sec |
| Health Score | 1509% |
| Threads | 13 |
| Allocations | 794 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1692 |
| Sample Rate | 28.20/sec |
| Health Score | 1762% |
| Threads | 17 |
| Allocations | 845 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1796825414 30
1796825419 30
1796825424 30
1796825429 30
1796825434 30
1796825439 30
1796825444 30
1796825449 30
1796825454 30
1796825459 30
1796825464 30
1796825469 30
1796825474 30
1796825479 30
1796825484 30
1796825489 30
1796825494 30
1796825499 30
1796825504 30
1796825509 30
```
</details>

---

