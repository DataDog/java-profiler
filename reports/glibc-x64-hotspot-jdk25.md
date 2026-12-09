---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 05:51:31 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 73 |
| Sample Rate | 1.22/sec |
| Health Score | 76% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 7 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 64-68 cores)</summary>

```
1796813311 64
1796813316 64
1796813321 64
1796813326 64
1796813331 64
1796813336 64
1796813341 64
1796813346 64
1796813351 66
1796813356 66
1796813361 64
1796813366 64
1796813371 64
1796813376 64
1796813381 64
1796813386 64
1796813391 64
1796813396 64
1796813401 64
1796813406 66
```
</details>

---

