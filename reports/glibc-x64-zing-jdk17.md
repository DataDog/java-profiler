---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-18 11:18:37 EST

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
| CPU Cores (start) | 44 |
| CPU Cores (end) | 53 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 137 |
| Sample Rate | 2.28/sec |
| Health Score | 142% |
| Threads | 9 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (6 unique values: 34-58 cores)</summary>

```
1797610465 44
1797610470 44
1797610475 44
1797610480 36
1797610485 36
1797610490 34
1797610495 34
1797610500 34
1797610505 34
1797610510 34
1797610515 53
1797610520 53
1797610525 53
1797610530 53
1797610535 53
1797610540 53
1797610545 58
1797610550 58
1797610555 58
1797610560 58
```
</details>

---

