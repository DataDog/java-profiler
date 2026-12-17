---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 09:43:58 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (5 unique values: 68-90 cores)</summary>

```
1797518371 68
1797518376 68
1797518381 68
1797518386 68
1797518391 68
1797518396 68
1797518401 68
1797518406 68
1797518411 68
1797518416 68
1797518421 68
1797518426 68
1797518431 90
1797518436 90
1797518441 90
1797518446 70
1797518451 70
1797518456 72
1797518461 72
1797518466 74
```
</details>

---

