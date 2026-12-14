---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 05:52:42 EST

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
| CPU Cores (start) | 85 |
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 145 |
| Sample Rate | 2.42/sec |
| Health Score | 151% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 10 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (2 unique values: 83-85 cores)</summary>

```
1797245311 85
1797245316 85
1797245321 85
1797245326 85
1797245331 85
1797245336 85
1797245341 85
1797245346 85
1797245351 85
1797245356 85
1797245361 85
1797245366 85
1797245371 85
1797245376 85
1797245381 85
1797245386 85
1797245391 85
1797245396 85
1797245401 83
1797245406 83
```
</details>

---

