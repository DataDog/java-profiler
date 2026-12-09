---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 07:17:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 58 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1170 |
| Sample Rate | 19.50/sec |
| Health Score | 1219% |
| Threads | 13 |
| Allocations | 805 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1358 |
| Sample Rate | 22.63/sec |
| Health Score | 1414% |
| Threads | 17 |
| Allocations | 836 |

<details>
<summary>CPU Timeline (4 unique values: 49-58 cores)</summary>

```
1796818341 58
1796818346 58
1796818351 58
1796818356 58
1796818361 58
1796818366 58
1796818371 58
1796818376 58
1796818381 58
1796818386 54
1796818391 54
1796818396 54
1796818401 54
1796818406 54
1796818411 54
1796818416 54
1796818421 54
1796818426 56
1796818431 56
1796818436 56
```
</details>

---

