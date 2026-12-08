---
layout: default
title: glibc-x64-openj9-jdk11
---

## glibc-x64-openj9-jdk11 - ✅ PASS

**Date:** 2026-12-08 10:30:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 80 |
| CPU Cores (end) | 92 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 297 |
| Sample Rate | 4.95/sec |
| Health Score | 309% |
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
<summary>CPU Timeline (4 unique values: 78-92 cores)</summary>

```
1796743548 80
1796743553 80
1796743558 80
1796743563 80
1796743568 80
1796743573 80
1796743578 80
1796743583 80
1796743588 80
1796743593 80
1796743598 80
1796743603 80
1796743608 80
1796743613 80
1796743618 80
1796743623 80
1796743628 78
1796743633 78
1796743638 89
1796743643 89
```
</details>

---

