---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 06:05:02 EST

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
| CPU Cores (start) | 38 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 10 |
| Allocations | 38 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 5 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 38-67 cores)</summary>

```
1796900428 38
1796900433 38
1796900438 38
1796900443 38
1796900448 38
1796900453 38
1796900458 38
1796900463 39
1796900468 39
1796900473 39
1796900478 39
1796900483 39
1796900488 39
1796900493 39
1796900498 39
1796900503 67
1796900508 67
1796900513 67
1796900518 67
1796900523 39
```
</details>

---

