---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 08:15:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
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
| CPU Samples | 136 |
| Sample Rate | 2.27/sec |
| Health Score | 142% |
| Threads | 12 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 10 |
| Allocations | 5 |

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

