---
layout: default
title: glibc-x64-openj9-jdk21
---

## glibc-x64-openj9-jdk21 - ❌ FAIL

**Date:** 2026-12-07 00:03:42 EST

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
| CPU Cores (start) | 71 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 6 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 2 |
| Sample Rate | 0.03/sec |
| Health Score | 2% |
| Threads | 2 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 66-76 cores)</summary>

```
1796619565 71
1796619570 71
1796619575 71
1796619580 71
1796619585 71
1796619590 71
1796619595 71
1796619600 71
1796619605 71
1796619610 71
1796619615 71
1796619620 66
1796619625 66
1796619630 66
1796619635 66
1796619640 66
1796619645 66
1796619650 66
1796619655 66
1796619660 66
```
</details>

---

