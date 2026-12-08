---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 10:30:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 9 |
| CPU Cores (end) | 15 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1509 |
| Sample Rate | 25.15/sec |
| Health Score | 1572% |
| Threads | 14 |
| Allocations | 800 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1584 |
| Sample Rate | 26.40/sec |
| Health Score | 1650% |
| Threads | 17 |
| Allocations | 870 |

<details>
<summary>CPU Timeline (2 unique values: 9-15 cores)</summary>

```
1796743563 9
1796743568 9
1796743573 9
1796743578 9
1796743583 9
1796743588 9
1796743593 9
1796743598 9
1796743603 9
1796743608 9
1796743613 9
1796743618 9
1796743623 9
1796743628 9
1796743633 9
1796743638 9
1796743643 9
1796743648 9
1796743653 9
1796743658 9
```
</details>

---

