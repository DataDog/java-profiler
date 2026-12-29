---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-29 05:14:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 91 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 10 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (5 unique values: 37-91 cores)</summary>

```
1798538909 54
1798538914 37
1798538919 37
1798538924 37
1798538929 65
1798538934 65
1798538939 82
1798538944 82
1798538949 82
1798538954 82
1798538959 91
1798538964 91
1798538969 91
1798538974 91
1798538979 91
1798538984 91
1798538989 91
1798538994 91
1798538999 91
1798539004 91
```
</details>

---

