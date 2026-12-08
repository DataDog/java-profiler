---
layout: default
title: glibc-x64-openj9-jdk17
---

## glibc-x64-openj9-jdk17 - ✅ PASS

**Date:** 2026-12-08 13:57:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 65 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 295 |
| Sample Rate | 4.92/sec |
| Health Score | 308% |
| Threads | 14 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 330 |
| Sample Rate | 5.50/sec |
| Health Score | 344% |
| Threads | 16 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 63-72 cores)</summary>

```
1796755935 65
1796755940 65
1796755945 65
1796755950 65
1796755955 65
1796755960 65
1796755965 65
1796755970 65
1796755975 65
1796755980 65
1796755985 65
1796755990 65
1796755995 65
1796756000 65
1796756005 63
1796756010 63
1796756015 72
1796756020 72
1796756025 72
1796756030 72
```
</details>

---

