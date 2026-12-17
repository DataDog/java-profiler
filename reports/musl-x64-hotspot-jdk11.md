---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 07:14:42 EST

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
| CPU Cores (start) | 16 |
| CPU Cores (end) | 16 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 129 |
| Sample Rate | 2.15/sec |
| Health Score | 134% |
| Threads | 8 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 10 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (2 unique values: 16-18 cores)</summary>

```
1797509433 16
1797509438 16
1797509443 16
1797509448 16
1797509453 16
1797509458 16
1797509463 16
1797509468 16
1797509473 16
1797509478 16
1797509483 16
1797509488 16
1797509493 16
1797509498 16
1797509503 16
1797509508 16
1797509513 16
1797509518 16
1797509523 16
1797509528 16
```
</details>

---

