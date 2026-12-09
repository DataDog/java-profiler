---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 11:25:05 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 87 |
| CPU Cores (end) | 61 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 10 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (4 unique values: 68-89 cores)</summary>

```
1796833026 87
1796833031 87
1796833036 87
1796833041 87
1796833046 89
1796833051 89
1796833056 89
1796833061 89
1796833066 89
1796833071 89
1796833076 89
1796833081 89
1796833086 89
1796833091 89
1796833096 89
1796833101 89
1796833106 89
1796833111 89
1796833116 89
1796833121 80
```
</details>

---

