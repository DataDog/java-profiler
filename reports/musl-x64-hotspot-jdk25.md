---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 06:37:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 84 |
| CPU Cores (end) | 93 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1374 |
| Sample Rate | 22.90/sec |
| Health Score | 1431% |
| Threads | 15 |
| Allocations | 847 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1628 |
| Sample Rate | 27.13/sec |
| Health Score | 1696% |
| Threads | 19 |
| Allocations | 911 |

<details>
<summary>CPU Timeline (4 unique values: 84-93 cores)</summary>

```
1796815906 84
1796815911 84
1796815916 84
1796815921 84
1796815926 84
1796815931 84
1796815936 84
1796815941 84
1796815946 84
1796815951 84
1796815956 84
1796815961 88
1796815966 88
1796815971 88
1796815976 86
1796815981 86
1796815986 86
1796815991 86
1796815996 86
1796816001 88
```
</details>

---

