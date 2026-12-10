---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-10 12:43:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 290 |
| Sample Rate | 4.83/sec |
| Health Score | 302% |
| Threads | 7 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 17 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 59-62 cores)</summary>

```
1796924364 62
1796924369 62
1796924374 62
1796924379 62
1796924384 62
1796924389 62
1796924394 62
1796924399 62
1796924404 60
1796924409 60
1796924414 60
1796924419 60
1796924424 60
1796924429 60
1796924434 59
1796924439 59
1796924444 59
1796924449 59
1796924454 59
1796924459 59
```
</details>

---

