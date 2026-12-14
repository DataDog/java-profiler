---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 08:26:18 EST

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
| CPU Cores (start) | 37 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 47 |
| Sample Rate | 0.78/sec |
| Health Score | 49% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 7 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (7 unique values: 37-62 cores)</summary>

```
1797254493 37
1797254498 62
1797254503 62
1797254508 62
1797254513 62
1797254518 45
1797254523 45
1797254528 43
1797254533 43
1797254538 43
1797254543 43
1797254548 43
1797254553 43
1797254558 43
1797254563 43
1797254568 43
1797254573 43
1797254578 43
1797254583 43
1797254588 58
```
</details>

---

