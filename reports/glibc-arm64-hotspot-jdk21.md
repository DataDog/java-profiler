---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 10:15:22 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 12 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 12 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 54-59 cores)</summary>

```
1796915443 54
1796915448 54
1796915453 54
1796915458 54
1796915463 59
1796915468 59
1796915473 59
1796915478 59
1796915483 59
1796915488 59
1796915493 59
1796915498 59
1796915503 59
1796915508 59
1796915513 59
1796915518 59
1796915523 59
1796915528 59
1796915533 59
1796915538 59
```
</details>

---

