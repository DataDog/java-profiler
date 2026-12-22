---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 07:47:32 EST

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
| CPU Cores (start) | 84 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 8 |
| Allocations | 83 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 69-84 cores)</summary>

```
1797943393 84
1797943398 84
1797943403 84
1797943408 84
1797943413 84
1797943418 84
1797943423 84
1797943428 84
1797943433 84
1797943438 75
1797943443 75
1797943448 78
1797943453 78
1797943458 78
1797943463 78
1797943468 78
1797943473 78
1797943478 69
1797943483 69
1797943488 69
```
</details>

---

