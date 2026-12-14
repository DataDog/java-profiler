---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 00:02:43 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 37 |
| CPU Cores (end) | 19 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (3 unique values: 19-39 cores)</summary>

```
1797224321 37
1797224326 37
1797224331 37
1797224336 37
1797224341 37
1797224346 37
1797224351 37
1797224356 39
1797224361 39
1797224366 39
1797224371 39
1797224376 39
1797224381 39
1797224386 19
1797224391 19
1797224396 19
1797224401 19
1797224406 19
1797224411 19
1797224416 19
```
</details>

---

