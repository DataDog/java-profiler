---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 13:57:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1776 |
| Sample Rate | 29.60/sec |
| Health Score | 1850% |
| Threads | 14 |
| Allocations | 796 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1632 |
| Sample Rate | 27.20/sec |
| Health Score | 1700% |
| Threads | 15 |
| Allocations | 790 |

<details>
<summary>CPU Timeline (5 unique values: 52-83 cores)</summary>

```
1796755918 54
1796755923 54
1796755928 54
1796755933 54
1796755938 52
1796755943 52
1796755949 53
1796755954 53
1796755959 53
1796755964 53
1796755969 53
1796755974 53
1796755979 53
1796755984 53
1796755989 53
1796755994 53
1796755999 53
1796756004 81
1796756009 81
1796756014 81
```
</details>

---

