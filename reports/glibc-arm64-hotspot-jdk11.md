---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 10:43:33 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 9 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 6 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 47-59 cores)</summary>

```
1797867395 52
1797867400 52
1797867405 52
1797867410 52
1797867415 52
1797867420 52
1797867425 52
1797867430 52
1797867435 52
1797867440 52
1797867445 52
1797867450 52
1797867455 52
1797867460 52
1797867465 52
1797867470 47
1797867475 47
1797867480 47
1797867485 47
1797867490 47
```
</details>

---

