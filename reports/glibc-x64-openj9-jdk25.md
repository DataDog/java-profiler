---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-18 05:53:38 EST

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
| CPU Cores (start) | 60 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 462 |
| Sample Rate | 7.70/sec |
| Health Score | 481% |
| Threads | 8 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 38 |
| Sample Rate | 0.63/sec |
| Health Score | 39% |
| Threads | 3 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 60-77 cores)</summary>

```
1797590969 60
1797590974 60
1797590979 60
1797590984 60
1797590989 60
1797590994 60
1797590999 60
1797591004 60
1797591009 60
1797591014 60
1797591019 60
1797591024 60
1797591029 77
1797591034 77
1797591039 77
1797591044 77
1797591049 77
1797591054 77
1797591059 77
1797591064 77
```
</details>

---

