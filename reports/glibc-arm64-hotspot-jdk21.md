---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2027-01-01 05:52:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 11 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 10 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 28-30 cores)</summary>

```
1798800539 30
1798800544 30
1798800549 30
1798800554 30
1798800559 30
1798800564 30
1798800569 30
1798800574 30
1798800579 30
1798800584 30
1798800589 30
1798800594 30
1798800599 30
1798800604 30
1798800609 30
1798800614 30
1798800619 30
1798800624 30
1798800629 30
1798800634 30
```
</details>

---

