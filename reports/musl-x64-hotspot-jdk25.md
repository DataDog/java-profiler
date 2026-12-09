---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 09:15:21 EST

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
| CPU Cores (start) | 31 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1078 |
| Sample Rate | 17.97/sec |
| Health Score | 1123% |
| Threads | 15 |
| Allocations | 710 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1324 |
| Sample Rate | 22.07/sec |
| Health Score | 1379% |
| Threads | 17 |
| Allocations | 817 |

<details>
<summary>CPU Timeline (3 unique values: 31-36 cores)</summary>

```
1796825407 31
1796825412 31
1796825417 31
1796825422 31
1796825427 31
1796825432 31
1796825437 31
1796825442 31
1796825447 34
1796825452 34
1796825457 34
1796825462 34
1796825467 34
1796825472 34
1796825477 34
1796825482 36
1796825487 36
1796825492 36
1796825497 36
1796825502 36
```
</details>

---

