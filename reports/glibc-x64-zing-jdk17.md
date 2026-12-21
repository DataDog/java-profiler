---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-21 12:23:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 96 |
| CPU Cores (end) | 90 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 11 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 8 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 90-96 cores)</summary>

```
1797873294 96
1797873299 96
1797873304 96
1797873309 96
1797873314 96
1797873319 96
1797873324 96
1797873329 96
1797873334 96
1797873339 96
1797873344 96
1797873349 92
1797873354 92
1797873359 92
1797873364 92
1797873369 92
1797873374 92
1797873379 92
1797873384 90
1797873389 90
```
</details>

---

