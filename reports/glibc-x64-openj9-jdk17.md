---
layout: default
title: glibc-x64-openj9-jdk17
---

## glibc-x64-openj9-jdk17 - ✅ PASS

**Date:** 2026-12-09 09:15:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 281 |
| Sample Rate | 4.68/sec |
| Health Score | 292% |
| Threads | 14 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 363 |
| Sample Rate | 6.05/sec |
| Health Score | 378% |
| Threads | 16 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (2 unique values: 57-59 cores)</summary>

```
1796825406 59
1796825411 59
1796825416 59
1796825421 59
1796825426 59
1796825431 59
1796825436 59
1796825441 59
1796825446 59
1796825451 59
1796825456 59
1796825461 59
1796825466 59
1796825471 59
1796825476 57
1796825481 57
1796825486 57
1796825491 57
1796825496 57
1796825501 57
```
</details>

---

