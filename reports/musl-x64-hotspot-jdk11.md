---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 10:30:08 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 20 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1400 |
| Sample Rate | 23.33/sec |
| Health Score | 1458% |
| Threads | 12 |
| Allocations | 822 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1852 |
| Sample Rate | 30.87/sec |
| Health Score | 1929% |
| Threads | 18 |
| Allocations | 942 |

<details>
<summary>CPU Timeline (3 unique values: 20-48 cores)</summary>

```
1796743522 46
1796743527 48
1796743532 48
1796743537 48
1796743542 48
1796743547 48
1796743552 48
1796743557 20
1796743562 20
1796743567 20
1796743572 20
1796743577 20
1796743582 20
1796743587 20
1796743593 20
1796743598 20
1796743603 20
1796743608 20
1796743613 20
1796743618 20
```
</details>

---

