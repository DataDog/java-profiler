---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 07:06:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 27 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 7 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (5 unique values: 25-49 cores)</summary>

```
1796990389 49
1796990394 49
1796990399 47
1796990404 47
1796990409 47
1796990414 47
1796990419 29
1796990424 29
1796990429 29
1796990434 29
1796990439 27
1796990444 27
1796990449 27
1796990454 27
1796990459 27
1796990464 27
1796990469 27
1796990474 27
1796990479 25
1796990484 25
```
</details>

---

