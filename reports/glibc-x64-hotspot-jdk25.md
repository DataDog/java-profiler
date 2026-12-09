---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 10:23:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 11 |
| Allocations | 39 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 35-49 cores)</summary>

```
1796829524 42
1796829529 42
1796829534 35
1796829539 35
1796829544 35
1796829549 35
1796829554 35
1796829559 35
1796829564 35
1796829569 35
1796829574 35
1796829579 35
1796829584 35
1796829589 35
1796829594 35
1796829599 35
1796829604 35
1796829609 35
1796829614 35
1796829619 35
```
</details>

---

