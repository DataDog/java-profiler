---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 08:40:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 28 |
| CPU Cores (end) | 8 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 56 |
| Sample Rate | 0.93/sec |
| Health Score | 58% |
| Threads | 13 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 8-30 cores)</summary>

```
1796909659 28
1796909664 28
1796909669 28
1796909674 30
1796909679 30
1796909684 30
1796909689 30
1796909694 30
1796909699 30
1796909705 25
1796909710 25
1796909715 13
1796909720 13
1796909725 8
1796909730 8
1796909735 8
1796909740 8
1796909745 8
1796909750 8
1796909755 8
```
</details>

---

