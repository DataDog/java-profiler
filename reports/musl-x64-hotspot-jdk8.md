---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-16 20:25:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 83 |
| CPU Cores (end) | 84 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 148 |
| Sample Rate | 2.47/sec |
| Health Score | 154% |
| Threads | 10 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 4 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (7 unique values: 54-84 cores)</summary>

```
1797470483 83
1797470488 64
1797470493 64
1797470498 64
1797470503 64
1797470508 64
1797470513 61
1797470518 61
1797470523 61
1797470528 61
1797470533 61
1797470538 61
1797470543 54
1797470548 54
1797470553 63
1797470558 63
1797470563 63
1797470568 63
1797470573 63
1797470578 63
```
</details>

---

