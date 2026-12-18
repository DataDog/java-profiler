---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 09:37:42 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 55 |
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
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (5 unique values: 54-60 cores)</summary>

```
1797604346 54
1797604351 54
1797604356 56
1797604361 56
1797604366 58
1797604371 58
1797604376 60
1797604381 60
1797604386 60
1797604391 60
1797604396 55
1797604401 55
1797604406 55
1797604411 55
1797604416 55
1797604421 55
1797604426 55
1797604431 55
1797604436 55
1797604441 55
```
</details>

---

