---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 10:23:09 EST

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
| CPU Cores (start) | 49 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 158 |
| Sample Rate | 2.63/sec |
| Health Score | 164% |
| Threads | 9 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 39 |
| Sample Rate | 0.65/sec |
| Health Score | 41% |
| Threads | 13 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (2 unique values: 49-52 cores)</summary>

```
1796829559 49
1796829564 49
1796829569 49
1796829574 49
1796829579 49
1796829584 49
1796829589 49
1796829594 49
1796829599 49
1796829604 49
1796829609 49
1796829614 49
1796829619 49
1796829624 49
1796829629 49
1796829634 49
1796829639 49
1796829644 49
1796829649 52
1796829654 52
```
</details>

---

