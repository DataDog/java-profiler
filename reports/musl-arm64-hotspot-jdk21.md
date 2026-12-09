---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 09:15:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1433 |
| Sample Rate | 23.88/sec |
| Health Score | 1492% |
| Threads | 15 |
| Allocations | 806 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1789 |
| Sample Rate | 29.82/sec |
| Health Score | 1864% |
| Threads | 19 |
| Allocations | 984 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796825477 64
1796825482 64
1796825487 64
1796825492 59
1796825497 59
1796825502 59
1796825507 59
1796825512 59
1796825517 59
1796825522 59
1796825527 59
1796825532 64
1796825537 64
1796825542 64
1796825547 59
1796825552 59
1796825557 59
1796825562 59
1796825567 59
1796825572 59
```
</details>

---

