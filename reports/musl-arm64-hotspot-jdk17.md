---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-17 09:43:59 EST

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
| CPU Cores (start) | 25 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 9 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 20-30 cores)</summary>

```
1797518349 25
1797518354 25
1797518359 25
1797518364 25
1797518370 25
1797518375 25
1797518380 25
1797518385 25
1797518390 25
1797518395 20
1797518400 20
1797518405 20
1797518410 20
1797518415 20
1797518420 20
1797518425 20
1797518430 20
1797518435 20
1797518440 20
1797518445 20
```
</details>

---

