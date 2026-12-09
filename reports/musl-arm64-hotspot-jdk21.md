---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 07:17:45 EST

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
| CPU Cores (start) | 42 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1429 |
| Sample Rate | 23.82/sec |
| Health Score | 1489% |
| Threads | 15 |
| Allocations | 811 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1649 |
| Sample Rate | 27.48/sec |
| Health Score | 1718% |
| Threads | 18 |
| Allocations | 906 |

<details>
<summary>CPU Timeline (2 unique values: 42-59 cores)</summary>

```
1796818438 42
1796818443 42
1796818448 42
1796818453 42
1796818458 42
1796818463 59
1796818468 59
1796818473 59
1796818478 59
1796818483 59
1796818488 59
1796818493 59
1796818498 59
1796818503 59
1796818508 59
1796818513 59
1796818518 59
1796818523 59
1796818528 59
1796818533 59
```
</details>

---

