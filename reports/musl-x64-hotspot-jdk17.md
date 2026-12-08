---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 10:30:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 53 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1350 |
| Sample Rate | 22.50/sec |
| Health Score | 1406% |
| Threads | 14 |
| Allocations | 805 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1559 |
| Sample Rate | 25.98/sec |
| Health Score | 1624% |
| Threads | 18 |
| Allocations | 914 |

<details>
<summary>CPU Timeline (4 unique values: 53-87 cores)</summary>

```
1796743548 53
1796743553 53
1796743558 53
1796743563 53
1796743568 53
1796743573 53
1796743578 53
1796743583 53
1796743588 53
1796743593 53
1796743598 73
1796743603 73
1796743608 73
1796743613 73
1796743618 75
1796743623 75
1796743628 87
1796743633 87
1796743638 87
1796743643 87
```
</details>

---

