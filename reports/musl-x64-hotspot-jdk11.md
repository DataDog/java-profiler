---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 07:07:14 EST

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
| CPU Cores (start) | 73 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 8 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 11 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 73-82 cores)</summary>

```
1797595362 73
1797595367 73
1797595372 73
1797595377 73
1797595382 73
1797595387 73
1797595392 73
1797595397 73
1797595402 73
1797595407 77
1797595412 77
1797595417 79
1797595422 79
1797595427 79
1797595432 79
1797595437 79
1797595442 79
1797595447 79
1797595452 79
1797595457 79
```
</details>

---

