---
layout: default
title: glibc-x64-openj9-jdk25
---

## glibc-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-10 05:49:05 EST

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
| CPU Cores (start) | 65 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 249 |
| Sample Rate | 4.15/sec |
| Health Score | 259% |
| Threads | 6 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 47 |
| Sample Rate | 0.78/sec |
| Health Score | 49% |
| Threads | 4 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (5 unique values: 37-65 cores)</summary>

```
1796899494 65
1796899499 65
1796899505 65
1796899510 45
1796899515 45
1796899520 45
1796899525 45
1796899530 47
1796899535 47
1796899540 47
1796899545 47
1796899550 47
1796899555 47
1796899560 47
1796899565 47
1796899570 47
1796899575 47
1796899580 47
1796899585 47
1796899590 47
```
</details>

---

