---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-29 17:52:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 132 |
| Sample Rate | 2.20/sec |
| Health Score | 138% |
| Threads | 10 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 47 |
| Sample Rate | 0.78/sec |
| Health Score | 49% |
| Threads | 13 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 46-56 cores)</summary>

```
1798584480 46
1798584485 56
1798584490 56
1798584495 56
1798584500 56
1798584505 56
1798584510 56
1798584515 56
1798584520 56
1798584525 56
1798584530 56
1798584535 56
1798584540 56
1798584545 56
1798584550 56
1798584555 56
1798584560 56
1798584565 56
1798584570 56
1798584575 56
```
</details>

---

