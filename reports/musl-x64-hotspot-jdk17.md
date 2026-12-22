---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-22 07:48:44 EST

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
| CPU Cores (start) | 70 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 11 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 70-76 cores)</summary>

```
1797943379 70
1797943384 70
1797943389 70
1797943394 70
1797943399 70
1797943404 70
1797943409 74
1797943414 74
1797943419 74
1797943424 74
1797943429 76
1797943434 76
1797943439 72
1797943444 72
1797943449 72
1797943454 72
1797943459 72
1797943464 72
1797943469 72
1797943474 72
```
</details>

---

