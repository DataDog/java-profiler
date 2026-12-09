---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 09:15:19 EST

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
| CPU Cores (start) | 39 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1288 |
| Sample Rate | 21.47/sec |
| Health Score | 1342% |
| Threads | 13 |
| Allocations | 797 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1375 |
| Sample Rate | 22.92/sec |
| Health Score | 1432% |
| Threads | 18 |
| Allocations | 866 |

<details>
<summary>CPU Timeline (3 unique values: 39-42 cores)</summary>

```
1796825445 39
1796825450 39
1796825455 39
1796825460 39
1796825465 39
1796825470 42
1796825475 42
1796825480 42
1796825485 42
1796825490 40
1796825495 40
1796825500 40
1796825505 40
1796825510 40
1796825515 40
1796825520 40
1796825525 40
1796825530 40
1796825535 40
1796825540 40
```
</details>

---

