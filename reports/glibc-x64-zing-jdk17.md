---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ❌ FAIL

**Date:** 2026-12-09 12:26:53 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 53 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | N/A |
| Sample Rate | N/A/sec |
| Health Score | N/A% |
| Threads | N/A |
| Allocations | N/A |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 1 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 37-53 cores)</summary>

```
1796836940 53
1796836945 53
1796836950 53
1796836955 53
1796836960 53
1796836965 53
1796836970 53
1796836975 53
1796836980 53
1796836985 53
1796836990 53
1796836995 53
1796837000 53
1796837005 53
1796837010 37
1796837015 37
1796837020 38
1796837025 38
1796837030 38
1796837035 38
```
</details>

---

