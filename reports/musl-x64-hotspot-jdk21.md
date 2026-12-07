---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-07 11:25:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 87 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 11 |
| Allocations | 59 |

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
<summary>CPU Timeline (4 unique values: 62-89 cores)</summary>

```
1796660442 87
1796660447 87
1796660452 87
1796660457 87
1796660462 87
1796660467 87
1796660473 87
1796660478 87
1796660483 87
1796660488 87
1796660493 87
1796660498 87
1796660503 89
1796660508 89
1796660513 69
1796660518 69
1796660523 69
1796660528 69
1796660533 69
1796660538 69
```
</details>

---

