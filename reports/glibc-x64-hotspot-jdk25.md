---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-18 09:29:36 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 56 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 11 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 5 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (6 unique values: 56-67 cores)</summary>

```
1797603965 56
1797603970 56
1797603975 56
1797603980 58
1797603985 58
1797603990 58
1797603995 58
1797604000 58
1797604005 58
1797604010 60
1797604015 60
1797604020 62
1797604025 62
1797604030 56
1797604035 56
1797604040 56
1797604045 56
1797604050 56
1797604055 65
1797604060 65
```
</details>

---

