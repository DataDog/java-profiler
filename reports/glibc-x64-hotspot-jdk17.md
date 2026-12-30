---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-30 06:21:22 EST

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
| CPU Cores (start) | 36 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 11 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (7 unique values: 36-73 cores)</summary>

```
1798629390 36
1798629395 59
1798629400 59
1798629405 61
1798629410 61
1798629415 38
1798629420 38
1798629425 38
1798629430 43
1798629435 43
1798629440 43
1798629445 43
1798629450 45
1798629455 45
1798629460 45
1798629465 45
1798629470 45
1798629475 45
1798629480 45
1798629485 45
```
</details>

---

