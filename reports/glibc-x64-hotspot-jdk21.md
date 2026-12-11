---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 08:03:43 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 88 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 8 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (5 unique values: 49-90 cores)</summary>

```
1796993908 88
1796993913 90
1796993918 90
1796993923 90
1796993928 79
1796993933 79
1796993938 79
1796993943 79
1796993948 79
1796993953 79
1796993958 79
1796993963 79
1796993968 79
1796993973 79
1796993978 53
1796993983 53
1796993988 53
1796993993 53
1796993998 53
1796994003 53
```
</details>

---

