---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 06:05:01 EST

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
| CPU Cores (start) | 80 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 144 |
| Sample Rate | 2.40/sec |
| Health Score | 150% |
| Threads | 11 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (1 unique values: 80-80 cores)</summary>

```
1796900459 80
1796900464 80
1796900469 80
1796900474 80
1796900479 80
1796900484 80
1796900489 80
1796900494 80
1796900499 80
1796900504 80
1796900509 80
1796900514 80
1796900519 80
1796900524 80
1796900529 80
1796900534 80
1796900539 80
1796900544 80
1796900549 80
1796900554 80
```
</details>

---

