---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 12:43:18 EST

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
| CPU Cores (start) | 33 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 11 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 8 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 33-64 cores)</summary>

```
1796924370 33
1796924375 33
1796924380 33
1796924385 33
1796924390 33
1796924395 33
1796924400 33
1796924405 33
1796924410 33
1796924415 33
1796924420 33
1796924425 33
1796924430 33
1796924435 33
1796924440 33
1796924445 33
1796924450 33
1796924455 64
1796924460 64
1796924465 64
```
</details>

---

