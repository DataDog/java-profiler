---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 11:18:36 EST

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
| CPU Cores (start) | 78 |
| CPU Cores (end) | 72 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 5 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 72-83 cores)</summary>

```
1797610460 78
1797610465 78
1797610470 78
1797610475 78
1797610480 83
1797610485 83
1797610490 83
1797610495 83
1797610500 83
1797610505 83
1797610510 83
1797610515 83
1797610520 83
1797610525 83
1797610530 83
1797610535 83
1797610540 83
1797610545 83
1797610550 72
1797610555 72
```
</details>

---

