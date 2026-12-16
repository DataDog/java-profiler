---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 09:38:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 12 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 47-56 cores)</summary>

```
1797431544 54
1797431549 54
1797431554 56
1797431559 56
1797431564 56
1797431569 56
1797431574 56
1797431579 56
1797431584 56
1797431589 56
1797431594 56
1797431599 56
1797431604 56
1797431609 56
1797431614 56
1797431619 56
1797431624 56
1797431629 56
1797431634 56
1797431639 47
```
</details>

---

