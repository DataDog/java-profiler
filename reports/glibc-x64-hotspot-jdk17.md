---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 05:06:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 33 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 11 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (5 unique values: 33-62 cores)</summary>

```
1796983293 33
1796983298 33
1796983303 33
1796983308 33
1796983313 33
1796983318 33
1796983323 33
1796983328 33
1796983333 33
1796983338 33
1796983343 36
1796983348 36
1796983353 36
1796983358 53
1796983363 53
1796983368 62
1796983373 62
1796983378 40
1796983383 40
1796983388 40
```
</details>

---

