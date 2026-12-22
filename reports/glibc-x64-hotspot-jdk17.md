---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-22 07:47:32 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 11 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 39-78 cores)</summary>

```
1797943380 59
1797943385 59
1797943390 59
1797943395 59
1797943400 59
1797943405 59
1797943410 61
1797943415 61
1797943420 78
1797943425 78
1797943430 78
1797943435 78
1797943440 78
1797943445 78
1797943450 78
1797943455 78
1797943460 78
1797943465 78
1797943470 78
1797943475 78
```
</details>

---

