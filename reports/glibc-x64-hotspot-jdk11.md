---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 17:49:50 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 6 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 47-68 cores)</summary>

```
1796856337 47
1796856342 47
1796856347 47
1796856352 47
1796856357 47
1796856362 47
1796856367 47
1796856372 47
1796856377 47
1796856382 47
1796856387 68
1796856392 68
1796856397 68
1796856402 68
1796856407 68
1796856412 68
1796856417 68
1796856422 68
1796856427 68
1796856432 68
```
</details>

---

