---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 05:26:11 EST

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
| CPU Cores (start) | 37 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 11 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 10 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 37-41 cores)</summary>

```
1796984510 37
1796984515 37
1796984520 37
1796984525 37
1796984530 39
1796984535 39
1796984540 39
1796984545 39
1796984550 39
1796984555 39
1796984560 39
1796984565 39
1796984570 41
1796984575 41
1796984580 41
1796984585 41
1796984590 41
1796984595 41
1796984600 41
1796984605 41
```
</details>

---

