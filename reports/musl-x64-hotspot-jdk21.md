---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 12:43:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 77 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 13 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 11 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (2 unique values: 75-77 cores)</summary>

```
1796924359 77
1796924364 77
1796924369 77
1796924374 77
1796924379 77
1796924384 75
1796924389 75
1796924394 75
1796924399 75
1796924404 75
1796924409 75
1796924414 75
1796924419 75
1796924424 77
1796924429 77
1796924434 77
1796924439 77
1796924444 77
1796924449 77
1796924454 77
```
</details>

---

