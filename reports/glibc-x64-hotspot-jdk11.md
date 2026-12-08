---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 12:30:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 58 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1582 |
| Sample Rate | 26.37/sec |
| Health Score | 1648% |
| Threads | 15 |
| Allocations | 772 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1801 |
| Sample Rate | 30.02/sec |
| Health Score | 1876% |
| Threads | 17 |
| Allocations | 815 |

<details>
<summary>CPU Timeline (5 unique values: 53-59 cores)</summary>

```
1796750726 58
1796750731 58
1796750736 59
1796750741 59
1796750746 59
1796750751 59
1796750756 53
1796750761 53
1796750766 53
1796750771 53
1796750776 53
1796750781 53
1796750786 53
1796750791 55
1796750796 55
1796750801 55
1796750806 55
1796750811 55
1796750816 55
1796750821 55
```
</details>

---

