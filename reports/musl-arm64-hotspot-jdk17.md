---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-17 08:04:27 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 10 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797512428 64
1797512433 64
1797512438 64
1797512443 64
1797512448 64
1797512453 64
1797512458 64
1797512463 64
1797512468 64
1797512473 64
1797512478 64
1797512483 64
1797512488 64
1797512493 64
1797512498 64
1797512503 64
1797512508 64
1797512513 64
1797512518 64
1797512523 64
```
</details>

---

