---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 08:15:44 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 7 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 10 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 59-73 cores)</summary>

```
1796735442 59
1796735447 59
1796735452 59
1796735457 59
1796735462 66
1796735467 66
1796735472 66
1796735477 66
1796735482 66
1796735487 66
1796735492 66
1796735497 66
1796735502 66
1796735507 66
1796735512 66
1796735517 66
1796735522 66
1796735527 66
1796735532 66
1796735537 66
```
</details>

---

