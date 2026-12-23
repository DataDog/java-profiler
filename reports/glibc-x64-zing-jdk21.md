---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-23 05:52:34 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 6 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (5 unique values: 47-70 cores)</summary>

```
1798022897 49
1798022902 49
1798022907 49
1798022912 49
1798022917 70
1798022922 70
1798022927 70
1798022932 70
1798022937 70
1798022942 70
1798022947 70
1798022952 70
1798022957 48
1798022962 48
1798022967 57
1798022972 57
1798022977 57
1798022982 57
1798022987 57
1798022992 57
```
</details>

---

