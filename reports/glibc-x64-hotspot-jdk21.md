---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 11:38:16 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 81 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 9 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 60-83 cores)</summary>

```
1796833953 64
1796833958 64
1796833963 64
1796833968 64
1796833973 64
1796833978 64
1796833983 64
1796833988 64
1796833993 64
1796833998 64
1796834003 64
1796834008 60
1796834013 60
1796834018 60
1796834023 79
1796834028 79
1796834033 83
1796834038 83
1796834043 83
1796834048 83
```
</details>

---

