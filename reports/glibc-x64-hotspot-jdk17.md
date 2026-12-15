---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 10:45:32 EST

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
| CPU Cores (start) | 67 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 12 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 7 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 62-75 cores)</summary>

```
1797349272 67
1797349277 67
1797349282 67
1797349287 67
1797349292 67
1797349297 67
1797349302 67
1797349307 69
1797349312 69
1797349317 69
1797349322 69
1797349327 75
1797349332 75
1797349337 75
1797349342 75
1797349347 75
1797349352 62
1797349357 62
1797349362 62
1797349368 62
```
</details>

---

