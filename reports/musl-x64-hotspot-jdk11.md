---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 07:48:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 15 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 7 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 15-30 cores)</summary>

```
1797943378 30
1797943383 21
1797943388 21
1797943393 21
1797943398 21
1797943403 21
1797943408 21
1797943413 21
1797943418 21
1797943423 21
1797943428 21
1797943433 15
1797943438 15
1797943443 15
1797943448 15
1797943453 15
1797943458 15
1797943463 15
1797943468 15
1797943473 15
```
</details>

---

