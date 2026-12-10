---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 07:45:16 EST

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
| CPU Cores (start) | 81 |
| CPU Cores (end) | 53 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 11 |
| Allocations | 84 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 50-81 cores)</summary>

```
1796906469 81
1796906474 54
1796906479 54
1796906484 54
1796906489 54
1796906494 54
1796906499 54
1796906504 54
1796906509 54
1796906514 54
1796906519 54
1796906524 54
1796906529 54
1796906534 54
1796906539 54
1796906544 50
1796906549 50
1796906554 50
1796906559 50
1796906564 53
```
</details>

---

