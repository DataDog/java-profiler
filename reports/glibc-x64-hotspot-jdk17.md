---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 07:07:13 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 10 |
| Allocations | 81 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 8 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 54-74 cores)</summary>

```
1797595403 54
1797595408 54
1797595413 54
1797595418 54
1797595423 54
1797595428 54
1797595433 54
1797595438 54
1797595443 54
1797595448 54
1797595453 54
1797595458 54
1797595463 54
1797595468 54
1797595473 54
1797595478 67
1797595483 67
1797595488 65
1797595493 65
1797595498 65
```
</details>

---

