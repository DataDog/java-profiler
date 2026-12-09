---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 19:53:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 59-87 cores)</summary>

```
1796777276 59
1796777281 59
1796777286 59
1796777291 59
1796777296 59
1796777301 59
1796777306 59
1796777311 59
1796777316 59
1796777321 59
1796777326 59
1796777331 59
1796777336 59
1796777341 59
1796777346 59
1796777351 85
1796777356 85
1796777361 85
1796777366 85
1796777371 85
```
</details>

---

