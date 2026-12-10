---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 04:34:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 57 |
| CPU Cores (end) | 55 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 55-77 cores)</summary>

```
1796894979 57
1796894984 57
1796894989 57
1796894994 77
1796894999 77
1796895004 57
1796895009 57
1796895014 57
1796895019 57
1796895024 57
1796895029 57
1796895034 57
1796895039 57
1796895044 57
1796895049 57
1796895054 57
1796895059 57
1796895064 57
1796895069 57
1796895074 57
```
</details>

---

