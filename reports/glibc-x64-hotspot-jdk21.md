---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-11-30 09:41:47 EST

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
| CPU Cores (start) | 71 |
| CPU Cores (end) | 50 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 9 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (4 unique values: 50-78 cores)</summary>

```
1796049364 71
1796049369 71
1796049374 71
1796049379 71
1796049384 71
1796049389 71
1796049394 73
1796049399 73
1796049404 73
1796049409 73
1796049414 73
1796049419 73
1796049424 73
1796049429 73
1796049434 73
1796049439 73
1796049444 73
1796049449 78
1796049454 78
1796049459 78
```
</details>

---

