---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 12:43:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 99 |
| Sample Rate | 1.65/sec |
| Health Score | 103% |
| Threads | 9 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 7 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796924375 59
1796924380 59
1796924385 64
1796924390 64
1796924395 64
1796924400 64
1796924405 64
1796924410 64
1796924415 64
1796924420 64
1796924425 64
1796924430 64
1796924435 64
1796924440 64
1796924445 64
1796924450 64
1796924455 64
1796924460 64
1796924465 64
1796924470 64
```
</details>

---

