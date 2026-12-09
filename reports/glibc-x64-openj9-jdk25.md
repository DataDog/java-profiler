---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-09 09:15:20 EST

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
| CPU Cores (start) | 23 |
| CPU Cores (end) | 15 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1443 |
| Sample Rate | 24.05/sec |
| Health Score | 1503% |
| Threads | 15 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1484 |
| Sample Rate | 24.73/sec |
| Health Score | 1546% |
| Threads | 15 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (2 unique values: 15-23 cores)</summary>

```
1796825435 23
1796825440 23
1796825445 23
1796825450 23
1796825455 15
1796825460 15
1796825465 15
1796825470 15
1796825475 15
1796825480 15
1796825485 15
1796825490 15
1796825495 15
1796825500 15
1796825505 15
1796825510 15
1796825515 15
1796825520 15
1796825525 15
1796825530 15
```
</details>

---

