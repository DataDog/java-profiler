---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-29 05:52:59 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 33 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 11 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 6 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (6 unique values: 31-57 cores)</summary>

```
1798541292 57
1798541297 57
1798541302 57
1798541307 57
1798541312 55
1798541317 55
1798541322 55
1798541327 53
1798541332 53
1798541337 53
1798541342 53
1798541347 53
1798541352 53
1798541357 53
1798541362 53
1798541367 53
1798541372 53
1798541377 43
1798541382 43
1798541387 41
```
</details>

---

