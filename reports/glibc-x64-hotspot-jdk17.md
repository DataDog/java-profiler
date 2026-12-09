---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 12:36:51 EST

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
| CPU Cores (start) | 56 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 8 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 54-64 cores)</summary>

```
1796837554 56
1796837559 56
1796837564 56
1796837569 56
1796837574 56
1796837579 54
1796837584 54
1796837589 54
1796837594 54
1796837599 62
1796837604 62
1796837609 62
1796837614 62
1796837619 62
1796837624 62
1796837629 60
1796837634 60
1796837639 60
1796837644 60
1796837649 60
```
</details>

---

