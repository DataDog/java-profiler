---
layout: default
title: glibc-arm64-hotspot-jdk8
---

## glibc-arm64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 09:15:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 888 |
| Sample Rate | 14.80/sec |
| Health Score | 925% |
| Threads | 12 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 909 |
| Sample Rate | 15.15/sec |
| Health Score | 947% |
| Threads | 15 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (3 unique values: 42-59 cores)</summary>

```
1796825447 47
1796825452 47
1796825457 47
1796825462 47
1796825467 47
1796825472 47
1796825477 47
1796825482 47
1796825487 47
1796825492 47
1796825497 47
1796825502 47
1796825507 47
1796825512 47
1796825517 47
1796825522 47
1796825527 42
1796825532 42
1796825537 42
1796825542 42
```
</details>

---

