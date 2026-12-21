---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-21 12:23:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 7 |
| Allocations | 36 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (5 unique values: 74-83 cores)</summary>

```
1797873190 74
1797873195 74
1797873200 74
1797873205 74
1797873210 74
1797873215 74
1797873220 74
1797873225 74
1797873230 74
1797873235 74
1797873240 74
1797873245 74
1797873250 74
1797873255 74
1797873260 83
1797873265 83
1797873270 83
1797873275 83
1797873280 75
1797873285 75
```
</details>

---

