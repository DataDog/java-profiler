---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 15:58:10 EST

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
| CPU Cores (start) | 55 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 71 |
| Sample Rate | 1.18/sec |
| Health Score | 74% |
| Threads | 8 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (5 unique values: 54-59 cores)</summary>

```
1797886356 55
1797886361 55
1797886366 55
1797886371 59
1797886376 59
1797886381 59
1797886386 59
1797886391 59
1797886396 59
1797886401 59
1797886406 59
1797886411 59
1797886416 59
1797886421 59
1797886426 59
1797886431 57
1797886436 57
1797886441 57
1797886446 56
1797886451 56
```
</details>

---

