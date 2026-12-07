---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 11:25:56 EST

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
| CPU Cores (start) | 50 |
| CPU Cores (end) | 72 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 7 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 50-72 cores)</summary>

```
1796660442 50
1796660447 50
1796660452 50
1796660457 58
1796660462 58
1796660467 72
1796660472 72
1796660477 72
1796660482 68
1796660487 68
1796660492 70
1796660497 70
1796660502 70
1796660508 70
1796660513 70
1796660518 70
1796660523 70
1796660528 70
1796660533 70
1796660538 70
```
</details>

---

