---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 12:01:01 EST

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
| CPU Cores (start) | 52 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 137 |
| Sample Rate | 2.28/sec |
| Health Score | 142% |
| Threads | 9 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 51-68 cores)</summary>

```
1796835402 52
1796835407 52
1796835412 52
1796835417 52
1796835422 54
1796835427 54
1796835432 54
1796835437 68
1796835442 68
1796835447 68
1796835452 68
1796835457 68
1796835462 68
1796835467 68
1796835472 68
1796835477 68
1796835482 68
1796835487 51
1796835492 51
1796835497 51
```
</details>

---

