---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 10:30:09 EST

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
| CPU Cores (start) | 84 |
| CPU Cores (end) | 86 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1076 |
| Sample Rate | 17.93/sec |
| Health Score | 1121% |
| Threads | 14 |
| Allocations | 698 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1416 |
| Sample Rate | 23.60/sec |
| Health Score | 1475% |
| Threads | 19 |
| Allocations | 859 |

<details>
<summary>CPU Timeline (5 unique values: 82-91 cores)</summary>

```
1796743543 84
1796743548 84
1796743553 84
1796743558 84
1796743563 84
1796743568 84
1796743573 84
1796743578 84
1796743583 82
1796743588 82
1796743593 82
1796743598 82
1796743603 82
1796743608 82
1796743613 82
1796743618 82
1796743623 91
1796743628 91
1796743633 91
1796743638 91
```
</details>

---

