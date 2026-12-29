---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-29 05:52:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 9 |
| Allocations | 80 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 5 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 33-41 cores)</summary>

```
1798541322 41
1798541327 41
1798541332 41
1798541337 41
1798541342 41
1798541347 41
1798541352 41
1798541357 41
1798541362 41
1798541367 41
1798541372 41
1798541377 35
1798541382 35
1798541387 35
1798541392 35
1798541397 33
1798541402 33
1798541407 33
1798541412 33
1798541417 33
```
</details>

---

