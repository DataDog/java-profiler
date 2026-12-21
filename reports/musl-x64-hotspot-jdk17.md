---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-21 08:27:25 EST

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
| CPU Cores (start) | 78 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 12 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 76-87 cores)</summary>

```
1797859369 78
1797859374 78
1797859379 78
1797859384 78
1797859389 78
1797859394 78
1797859399 87
1797859404 87
1797859409 87
1797859414 78
1797859419 78
1797859424 78
1797859429 78
1797859434 78
1797859439 78
1797859444 78
1797859449 78
1797859454 85
1797859459 85
1797859464 85
```
</details>

---

