---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2027-01-01 05:52:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 11 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 8 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1798800472 30
1798800477 30
1798800482 30
1798800487 30
1798800492 30
1798800497 30
1798800502 30
1798800507 30
1798800512 30
1798800517 30
1798800522 30
1798800527 30
1798800532 30
1798800537 30
1798800542 30
1798800547 30
1798800552 30
1798800557 30
1798800562 30
1798800567 30
```
</details>

---

