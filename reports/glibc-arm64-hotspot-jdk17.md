---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 11:02:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 12 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 48-59 cores)</summary>

```
1797436686 59
1797436691 59
1797436696 59
1797436701 59
1797436706 59
1797436711 59
1797436716 59
1797436721 59
1797436726 59
1797436731 59
1797436736 59
1797436741 59
1797436746 59
1797436751 59
1797436756 59
1797436761 59
1797436766 59
1797436771 59
1797436776 59
1797436781 54
```
</details>

---

