---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 09:04:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 65-68 cores)</summary>

```
1796651967 66
1796651972 66
1796651977 66
1796651982 68
1796651987 68
1796651992 68
1796651997 68
1796652002 68
1796652008 68
1796652013 68
1796652018 68
1796652023 68
1796652028 68
1796652033 68
1796652038 68
1796652043 65
1796652048 65
1796652053 65
1796652058 68
1796652063 68
```
</details>

---

