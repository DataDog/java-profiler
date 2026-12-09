---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 07:17:44 EST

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
| CPU Cores (start) | 56 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1281 |
| Sample Rate | 21.35/sec |
| Health Score | 1334% |
| Threads | 13 |
| Allocations | 800 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1431 |
| Sample Rate | 23.85/sec |
| Health Score | 1491% |
| Threads | 17 |
| Allocations | 884 |

<details>
<summary>CPU Timeline (3 unique values: 28-56 cores)</summary>

```
1796818351 56
1796818356 56
1796818361 56
1796818366 56
1796818371 28
1796818376 28
1796818381 28
1796818386 28
1796818391 28
1796818396 28
1796818401 28
1796818406 28
1796818411 28
1796818416 28
1796818421 28
1796818426 28
1796818431 28
1796818436 28
1796818441 28
1796818446 28
```
</details>

---

