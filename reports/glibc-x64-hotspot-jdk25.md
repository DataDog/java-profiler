---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-29 05:52:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 40 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 11 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (9 unique values: 32-45 cores)</summary>

```
1798541336 40
1798541341 40
1798541346 42
1798541351 42
1798541356 44
1798541361 44
1798541366 45
1798541371 45
1798541376 37
1798541381 37
1798541386 37
1798541391 37
1798541396 37
1798541401 37
1798541406 37
1798541411 37
1798541416 37
1798541421 39
1798541426 39
1798541431 35
```
</details>

---

