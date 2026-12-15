---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 10:45:32 EST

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
| CPU Cores (start) | 76 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 71 |
| Sample Rate | 1.18/sec |
| Health Score | 74% |
| Threads | 11 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 9 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (8 unique values: 46-81 cores)</summary>

```
1797349289 76
1797349294 76
1797349299 76
1797349304 76
1797349309 81
1797349314 81
1797349319 61
1797349324 61
1797349329 67
1797349334 67
1797349339 67
1797349344 67
1797349349 67
1797349354 67
1797349359 69
1797349364 69
1797349369 69
1797349374 69
1797349379 69
1797349384 74
```
</details>

---

