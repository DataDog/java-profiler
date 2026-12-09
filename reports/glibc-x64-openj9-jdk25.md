---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-09 06:37:55 EST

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
| CPU Cores (start) | 14 |
| CPU Cores (end) | 13 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1465 |
| Sample Rate | 24.42/sec |
| Health Score | 1526% |
| Threads | 14 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1527 |
| Sample Rate | 25.45/sec |
| Health Score | 1591% |
| Threads | 17 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 13-16 cores)</summary>

```
1796815926 14
1796815931 14
1796815936 14
1796815941 14
1796815946 16
1796815951 16
1796815956 13
1796815961 13
1796815966 13
1796815971 13
1796815976 13
1796815981 13
1796815986 13
1796815991 13
1796815996 13
1796816001 13
1796816006 13
1796816011 13
1796816016 13
1796816021 13
```
</details>

---

