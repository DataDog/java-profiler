---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 19:38:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 33 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 129 |
| Sample Rate | 2.15/sec |
| Health Score | 134% |
| Threads | 9 |
| Allocations | 35 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 30-35 cores)</summary>

```
1796776457 33
1796776462 35
1796776467 35
1796776472 30
1796776477 30
1796776482 30
1796776487 30
1796776493 30
1796776498 30
1796776503 30
1796776508 35
1796776513 35
1796776518 35
1796776523 35
1796776528 35
1796776533 35
1796776538 35
1796776543 35
1796776548 35
1796776553 35
```
</details>

---

