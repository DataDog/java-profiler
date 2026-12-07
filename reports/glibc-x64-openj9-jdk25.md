---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:27:05 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 75 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 397 |
| Sample Rate | 6.62/sec |
| Health Score | 414% |
| Threads | 9 |
| Allocations | 394 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 549 |
| Sample Rate | 9.15/sec |
| Health Score | 572% |
| Threads | 10 |
| Allocations | 550 |

<details>
<summary>CPU Timeline (2 unique values: 75-77 cores)</summary>

```
1796642548 75
1796642553 75
1796642558 75
1796642563 75
1796642568 75
1796642573 75
1796642578 75
1796642583 75
1796642588 75
1796642593 75
1796642598 75
1796642603 75
1796642608 75
1796642613 75
1796642618 77
1796642623 77
1796642628 77
1796642633 77
1796642638 77
1796642643 77
```
</details>

---

