---
layout: default
title: glibc-x64-openj9-jdk8
---

## glibc-x64-openj9-jdk8 - ✅ PASS

**Date:** 2026-12-11 06:57:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 7 |
| CPU Cores (end) | 12 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 8 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 4 |
| Sample Rate | 0.07/sec |
| Health Score | 4% |
| Threads | 3 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 7-40 cores)</summary>

```
1796989993 7
1796989998 7
1796990003 7
1796990008 7
1796990013 7
1796990018 7
1796990023 7
1796990028 7
1796990033 7
1796990038 7
1796990043 40
1796990048 40
1796990053 40
1796990058 40
1796990063 12
1796990068 12
1796990073 12
1796990078 12
1796990083 12
1796990088 12
```
</details>

---

