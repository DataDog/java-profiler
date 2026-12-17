---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 23:02:18 EST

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
| CPU Cores (start) | 53 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 53-57 cores)</summary>

```
1797479880 53
1797479885 53
1797479890 53
1797479895 53
1797479900 53
1797479905 53
1797479910 53
1797479915 53
1797479920 53
1797479925 53
1797479930 53
1797479935 53
1797479940 53
1797479945 55
1797479950 55
1797479955 57
1797479960 57
1797479965 57
1797479970 57
1797479975 57
```
</details>

---

