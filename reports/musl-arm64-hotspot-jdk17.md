---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 05:49:05 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 31 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 52 |
| Sample Rate | 0.87/sec |
| Health Score | 54% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 7 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (5 unique values: 25-56 cores)</summary>

```
1796899544 31
1796899549 31
1796899554 31
1796899559 31
1796899564 31
1796899569 31
1796899574 31
1796899579 31
1796899584 31
1796899589 31
1796899594 31
1796899599 31
1796899604 30
1796899609 30
1796899614 27
1796899619 27
1796899625 27
1796899630 25
1796899635 25
1796899640 25
```
</details>

---

