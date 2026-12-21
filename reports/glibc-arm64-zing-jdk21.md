---
layout: default
title: glibc-arm64-zing-jdk21
---

## glibc-arm64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-21 15:58:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 20 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 137 |
| Sample Rate | 2.28/sec |
| Health Score | 142% |
| Threads | 8 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 8 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 15-36 cores)</summary>

```
1797886361 20
1797886366 20
1797886371 20
1797886376 20
1797886381 20
1797886386 20
1797886391 20
1797886396 20
1797886401 20
1797886406 15
1797886411 15
1797886416 15
1797886421 15
1797886426 15
1797886431 15
1797886436 15
1797886441 15
1797886446 15
1797886451 15
1797886456 15
```
</details>

---

