---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 01:22:13 EST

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
| CPU Cores (start) | 77 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 9 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 51-77 cores)</summary>

```
1797488298 77
1797488303 77
1797488308 77
1797488313 77
1797488318 77
1797488323 77
1797488328 77
1797488333 77
1797488338 77
1797488343 77
1797488348 77
1797488353 77
1797488358 77
1797488363 77
1797488368 77
1797488373 77
1797488378 77
1797488383 77
1797488388 77
1797488393 51
```
</details>

---

