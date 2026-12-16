---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 14:03:31 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 10 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 46 |
| Sample Rate | 0.77/sec |
| Health Score | 48% |
| Threads | 11 |
| Allocations | 29 |

<details>
<summary>CPU Timeline (3 unique values: 39-59 cores)</summary>

```
1797447448 59
1797447453 59
1797447458 59
1797447463 59
1797447468 59
1797447473 59
1797447478 59
1797447483 39
1797447488 39
1797447493 39
1797447498 44
1797447503 44
1797447508 44
1797447513 44
1797447518 44
1797447523 44
1797447528 44
1797447533 44
1797447538 44
1797447543 44
```
</details>

---

