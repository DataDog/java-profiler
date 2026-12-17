---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 09:43:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 103 |
| Sample Rate | 1.72/sec |
| Health Score | 108% |
| Threads | 12 |
| Allocations | 51 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 39 |
| Sample Rate | 0.65/sec |
| Health Score | 41% |
| Threads | 13 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1797518370 30
1797518375 30
1797518380 30
1797518385 30
1797518390 30
1797518395 30
1797518400 30
1797518405 30
1797518410 30
1797518415 30
1797518420 30
1797518425 30
1797518430 30
1797518435 30
1797518440 30
1797518445 30
1797518450 25
1797518455 25
1797518460 25
1797518465 25
```
</details>

---

