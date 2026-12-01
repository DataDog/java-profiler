---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-01 11:45:58 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 8 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 10 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (3 unique values: 30-64 cores)</summary>

```
1796143341 30
1796143346 30
1796143351 30
1796143356 30
1796143361 30
1796143366 35
1796143371 35
1796143376 64
1796143381 64
1796143386 64
1796143391 64
1796143396 64
1796143401 64
1796143406 64
1796143411 64
1796143416 64
1796143421 64
1796143426 64
1796143431 64
1796143436 64
```
</details>

---

