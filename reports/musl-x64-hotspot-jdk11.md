---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:30:07 EST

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
| CPU Cores (start) | 26 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 136 |
| Sample Rate | 2.27/sec |
| Health Score | 142% |
| Threads | 8 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 26-30 cores)</summary>

```
1796833303 26
1796833308 26
1796833313 26
1796833318 26
1796833323 26
1796833328 26
1796833333 28
1796833338 28
1796833343 28
1796833348 28
1796833353 28
1796833358 28
1796833363 28
1796833368 28
1796833373 28
1796833378 28
1796833383 28
1796833388 28
1796833393 28
1796833398 28
```
</details>

---

