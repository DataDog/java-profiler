---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-21 15:58:10 EST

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
| CPU Cores (start) | 21 |
| CPU Cores (end) | 14 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 12 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 14-23 cores)</summary>

```
1797886328 21
1797886333 21
1797886338 21
1797886343 21
1797886348 21
1797886353 21
1797886358 21
1797886363 21
1797886368 21
1797886373 21
1797886378 21
1797886383 21
1797886388 21
1797886393 19
1797886398 19
1797886403 19
1797886408 19
1797886413 19
1797886418 19
1797886423 19
```
</details>

---

