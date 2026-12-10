---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 14:59:41 EST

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
| CPU Cores (start) | 75 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 150 |
| Sample Rate | 2.50/sec |
| Health Score | 156% |
| Threads | 13 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 7 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 74-77 cores)</summary>

```
1796932417 75
1796932422 75
1796932427 75
1796932432 75
1796932437 75
1796932442 75
1796932447 75
1796932452 75
1796932457 75
1796932462 75
1796932467 75
1796932472 75
1796932477 75
1796932482 75
1796932487 75
1796932492 77
1796932497 77
1796932502 74
1796932507 74
1796932512 74
```
</details>

---

