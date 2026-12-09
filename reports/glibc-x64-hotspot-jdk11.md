---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:30:06 EST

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
| CPU Cores (start) | 53 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 148 |
| Sample Rate | 2.47/sec |
| Health Score | 154% |
| Threads | 10 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 47-71 cores)</summary>

```
1796833321 53
1796833326 53
1796833332 53
1796833337 53
1796833342 53
1796833347 53
1796833352 71
1796833357 71
1796833362 50
1796833367 50
1796833372 50
1796833377 50
1796833382 50
1796833387 50
1796833392 47
1796833397 47
1796833402 47
1796833407 47
1796833412 47
1796833417 47
```
</details>

---

