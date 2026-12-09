---
layout: default
title: glibc-x64-openj9-jdk21
---

## glibc-x64-openj9-jdk21 - ✅ PASS

**Date:** 2026-12-09 06:37:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 306 |
| Sample Rate | 5.10/sec |
| Health Score | 319% |
| Threads | 14 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 337 |
| Sample Rate | 5.62/sec |
| Health Score | 351% |
| Threads | 16 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 49-70 cores)</summary>

```
1796815926 49
1796815931 49
1796815936 49
1796815941 49
1796815946 70
1796815951 70
1796815956 61
1796815961 61
1796815966 61
1796815971 61
1796815976 61
1796815981 61
1796815986 61
1796815991 61
1796815996 61
1796816002 61
1796816007 61
1796816012 61
1796816017 61
1796816022 69
```
</details>

---

