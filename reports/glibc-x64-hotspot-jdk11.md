---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 16:47:37 EST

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
| CPU Cores (start) | 78 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 136 |
| Sample Rate | 2.27/sec |
| Health Score | 142% |
| Threads | 9 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 8 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 75-82 cores)</summary>

```
1796852575 78
1796852580 78
1796852585 78
1796852590 78
1796852595 78
1796852600 78
1796852605 78
1796852610 80
1796852615 80
1796852620 80
1796852625 80
1796852630 80
1796852635 80
1796852640 80
1796852645 80
1796852650 80
1796852655 80
1796852660 80
1796852665 80
1796852670 82
```
</details>

---

