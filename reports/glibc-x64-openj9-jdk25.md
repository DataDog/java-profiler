---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-01 04:59:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 45 |
| CPU Cores (end) | 55 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 239 |
| Sample Rate | 3.98/sec |
| Health Score | 249% |
| Threads | 8 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 5 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (7 unique values: 43-71 cores)</summary>

```
1796118877 45
1796118882 45
1796118887 45
1796118892 50
1796118897 50
1796118902 50
1796118907 71
1796118912 71
1796118917 43
1796118922 43
1796118927 59
1796118932 59
1796118937 57
1796118942 57
1796118947 57
1796118952 57
1796118957 57
1796118962 57
1796118967 57
1796118972 55
```
</details>

---

