---
layout: default
title: glibc-x64-openj9-jdk8
---

## glibc-x64-openj9-jdk8 - ✅ PASS

**Date:** 2026-12-08 13:57:31 EST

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
| CPU Cores (start) | 35 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 189 |
| Sample Rate | 3.15/sec |
| Health Score | 197% |
| Threads | 13 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 224 |
| Sample Rate | 3.73/sec |
| Health Score | 233% |
| Threads | 15 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 35-59 cores)</summary>

```
1796755956 35
1796755961 35
1796755966 35
1796755971 35
1796755976 35
1796755981 35
1796755986 35
1796755991 35
1796755996 35
1796756001 35
1796756006 35
1796756011 35
1796756016 35
1796756021 35
1796756026 35
1796756031 35
1796756036 43
1796756041 43
1796756046 43
1796756051 43
```
</details>

---

