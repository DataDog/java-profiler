---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 05:39:54 EST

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
| CPU Cores (start) | 92 |
| CPU Cores (end) | 94 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1273 |
| Sample Rate | 21.22/sec |
| Health Score | 1326% |
| Threads | 13 |
| Allocations | 803 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1508 |
| Sample Rate | 25.13/sec |
| Health Score | 1571% |
| Threads | 18 |
| Allocations | 737 |

<details>
<summary>CPU Timeline (2 unique values: 92-94 cores)</summary>

```
1796812427 92
1796812432 92
1796812437 92
1796812442 92
1796812447 92
1796812452 92
1796812457 92
1796812462 92
1796812467 92
1796812472 92
1796812477 92
1796812482 92
1796812487 92
1796812492 92
1796812497 92
1796812502 94
1796812507 94
1796812512 94
1796812517 94
1796812522 94
```
</details>

---

