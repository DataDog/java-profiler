---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 09:29:36 EST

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
| CPU Cores (start) | 48 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 10 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 46-51 cores)</summary>

```
1797603945 48
1797603950 48
1797603955 48
1797603960 46
1797603965 46
1797603970 49
1797603975 49
1797603980 49
1797603985 49
1797603990 49
1797603995 49
1797604000 49
1797604005 51
1797604010 51
1797604015 51
1797604020 51
1797604025 51
1797604030 51
1797604035 49
1797604040 49
```
</details>

---

