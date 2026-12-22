---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-22 05:41:59 EST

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
| CPU Cores (start) | 40 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 7 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (5 unique values: 40-64 cores)</summary>

```
1797935849 40
1797935854 40
1797935859 40
1797935864 40
1797935869 40
1797935874 40
1797935879 40
1797935884 51
1797935889 51
1797935894 53
1797935899 53
1797935904 53
1797935909 53
1797935914 53
1797935919 53
1797935924 53
1797935929 62
1797935934 62
1797935939 62
1797935944 62
```
</details>

---

