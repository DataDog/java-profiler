---
layout: default
title: glibc-x64-openj9-jdk21
---

## glibc-x64-openj9-jdk21 - ✅ PASS

**Date:** 2026-12-08 10:30:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 87 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 323 |
| Sample Rate | 5.38/sec |
| Health Score | 336% |
| Threads | 14 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 338 |
| Sample Rate | 5.63/sec |
| Health Score | 352% |
| Threads | 16 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 75-87 cores)</summary>

```
1796743547 87
1796743552 87
1796743557 87
1796743562 79
1796743567 79
1796743572 79
1796743577 79
1796743582 79
1796743587 77
1796743593 77
1796743598 77
1796743603 77
1796743608 77
1796743613 75
1796743618 75
1796743623 75
1796743628 75
1796743633 75
1796743638 75
1796743643 77
```
</details>

---

