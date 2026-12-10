---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 05:56:52 EST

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
| CPU Cores (start) | 48 |
| CPU Cores (end) | 50 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 137 |
| Sample Rate | 2.28/sec |
| Health Score | 142% |
| Threads | 12 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 48-50 cores)</summary>

```
1796899953 48
1796899958 48
1796899963 48
1796899968 48
1796899973 48
1796899978 48
1796899983 48
1796899988 48
1796899993 48
1796899998 48
1796900003 48
1796900008 48
1796900013 48
1796900018 48
1796900023 48
1796900028 50
1796900033 50
1796900038 50
1796900043 50
1796900048 50
```
</details>

---

