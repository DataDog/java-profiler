---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 06:24:23 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 70 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 9 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 70-77 cores)</summary>

```
1796901583 70
1796901588 70
1796901593 70
1796901598 70
1796901603 70
1796901608 70
1796901613 70
1796901618 72
1796901623 72
1796901628 72
1796901633 72
1796901638 77
1796901643 77
1796901648 77
1796901653 77
1796901658 77
1796901663 77
1796901668 77
1796901673 77
1796901678 77
```
</details>

---

