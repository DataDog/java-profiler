---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 16:31:29 EST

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
| CPU Cores (start) | 25 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 33 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 25-42 cores)</summary>

```
1796851544 25
1796851549 25
1796851554 25
1796851559 25
1796851564 25
1796851569 25
1796851574 25
1796851579 25
1796851584 25
1796851589 25
1796851594 25
1796851599 25
1796851604 25
1796851609 25
1796851614 25
1796851619 32
1796851624 32
1796851629 32
1796851634 32
1796851639 32
```
</details>

---

