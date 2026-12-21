---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-21 15:58:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 57 |
| CPU Cores (end) | 65 |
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
| Allocations | 84 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 5 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (6 unique values: 57-83 cores)</summary>

```
1797886341 57
1797886346 57
1797886351 57
1797886356 57
1797886361 57
1797886366 57
1797886371 66
1797886376 66
1797886381 66
1797886386 64
1797886391 64
1797886396 62
1797886401 62
1797886406 62
1797886411 62
1797886416 62
1797886421 62
1797886426 83
1797886431 83
1797886436 83
```
</details>

---

