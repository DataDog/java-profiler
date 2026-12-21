---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-21 08:53:54 EST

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
| CPU Cores (start) | 41 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (5 unique values: 41-80 cores)</summary>

```
1797860964 41
1797860969 41
1797860974 50
1797860979 50
1797860984 50
1797860989 50
1797860994 78
1797860999 78
1797861004 78
1797861009 78
1797861014 80
1797861019 80
1797861024 80
1797861029 80
1797861034 80
1797861039 80
1797861044 80
1797861049 80
1797861054 80
1797861059 59
```
</details>

---

