---
layout: default
title: glibc-arm64-openj9-jdk25
---

## glibc-arm64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-08 13:57:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1535 |
| Sample Rate | 25.58/sec |
| Health Score | 1599% |
| Threads | 17 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 2947 |
| Sample Rate | 49.12/sec |
| Health Score | 3070% |
| Threads | 19 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 42-59 cores)</summary>

```
1796755969 59
1796755974 59
1796755979 59
1796755984 59
1796755989 59
1796755994 59
1796755999 59
1796756004 59
1796756009 59
1796756014 59
1796756019 59
1796756024 59
1796756029 59
1796756034 59
1796756039 59
1796756044 59
1796756049 59
1796756054 47
1796756059 47
1796756064 47
```
</details>

---

