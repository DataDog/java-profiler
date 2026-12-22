---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 07:48:42 EST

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
| CPU Cores (start) | 61 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 6 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (4 unique values: 51-63 cores)</summary>

```
1797943409 61
1797943414 61
1797943419 61
1797943424 63
1797943429 63
1797943434 51
1797943439 51
1797943444 51
1797943449 51
1797943454 51
1797943459 51
1797943464 51
1797943469 51
1797943474 54
1797943479 54
1797943484 54
1797943489 54
1797943494 54
1797943499 54
1797943504 54
```
</details>

---

