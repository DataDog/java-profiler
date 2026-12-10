---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 13:43:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 44-49 cores)</summary>

```
1796927955 47
1796927960 47
1796927965 47
1796927970 47
1796927975 47
1796927980 47
1796927985 49
1796927990 49
1796927995 49
1796928000 46
1796928005 46
1796928010 46
1796928015 46
1796928020 46
1796928025 46
1796928030 46
1796928035 46
1796928040 46
1796928045 46
1796928050 46
```
</details>

---

