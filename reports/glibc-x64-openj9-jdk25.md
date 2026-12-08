---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-08 10:30:08 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1464 |
| Sample Rate | 24.40/sec |
| Health Score | 1525% |
| Threads | 14 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1533 |
| Sample Rate | 25.55/sec |
| Health Score | 1597% |
| Threads | 16 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 32-36 cores)</summary>

```
1796743573 32
1796743578 32
1796743583 32
1796743588 32
1796743593 32
1796743598 32
1796743603 32
1796743608 32
1796743613 32
1796743618 32
1796743623 32
1796743628 32
1796743633 32
1796743638 32
1796743643 32
1796743648 32
1796743653 32
1796743658 32
1796743663 32
1796743668 32
```
</details>

---

