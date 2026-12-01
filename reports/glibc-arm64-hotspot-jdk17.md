---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-01 13:26:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 9 |
| Allocations | 82 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (2 unique values: 44-64 cores)</summary>

```
1796149343 44
1796149348 44
1796149353 44
1796149358 44
1796149363 44
1796149368 44
1796149373 44
1796149378 44
1796149383 44
1796149388 44
1796149393 44
1796149398 44
1796149403 44
1796149408 44
1796149413 44
1796149418 44
1796149423 44
1796149428 44
1796149433 44
1796149438 44
```
</details>

---

