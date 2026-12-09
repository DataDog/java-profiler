---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 05:39:57 EST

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
| CPU Cores (start) | 13 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1023 |
| Sample Rate | 17.05/sec |
| Health Score | 1066% |
| Threads | 11 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1043 |
| Sample Rate | 17.38/sec |
| Health Score | 1086% |
| Threads | 14 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 13-32 cores)</summary>

```
1796812408 13
1796812413 13
1796812418 13
1796812423 13
1796812428 13
1796812433 13
1796812438 13
1796812443 13
1796812448 13
1796812453 32
1796812458 32
1796812463 32
1796812468 32
1796812473 32
1796812478 32
1796812483 32
1796812488 32
1796812493 32
1796812498 32
1796812503 32
```
</details>

---

