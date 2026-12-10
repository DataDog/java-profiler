---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-10 11:50:04 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 73 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 293 |
| Sample Rate | 4.88/sec |
| Health Score | 305% |
| Threads | 8 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 167 |
| Sample Rate | 2.78/sec |
| Health Score | 174% |
| Threads | 12 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (6 unique values: 73-85 cores)</summary>

```
1796921165 73
1796921170 73
1796921175 73
1796921180 73
1796921185 73
1796921190 74
1796921195 74
1796921200 76
1796921205 76
1796921210 76
1796921215 76
1796921220 76
1796921225 76
1796921230 76
1796921235 76
1796921240 76
1796921245 85
1796921250 85
1796921255 83
1796921260 83
```
</details>

---

