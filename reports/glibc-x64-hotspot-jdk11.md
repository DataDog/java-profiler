---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 12:26:52 EST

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
| CPU Cores (start) | 67 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 129 |
| Sample Rate | 2.15/sec |
| Health Score | 134% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 59-69 cores)</summary>

```
1796836926 67
1796836931 67
1796836936 59
1796836941 59
1796836946 59
1796836951 59
1796836956 59
1796836961 59
1796836966 61
1796836971 61
1796836976 61
1796836981 61
1796836986 61
1796836991 61
1796836996 61
1796837001 61
1796837006 61
1796837011 61
1796837016 61
1796837021 61
```
</details>

---

