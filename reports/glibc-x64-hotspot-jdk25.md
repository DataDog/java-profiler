---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-04 12:18:22 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 88 |
| Sample Rate | 1.47/sec |
| Health Score | 92% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 10 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 56-61 cores)</summary>

```
1796404397 61
1796404402 56
1796404407 56
1796404412 58
1796404417 58
1796404422 56
1796404427 56
1796404432 56
1796404437 56
1796404442 56
1796404447 56
1796404452 58
1796404457 58
1796404462 58
1796404467 58
1796404472 58
1796404477 58
1796404482 58
1796404487 58
1796404492 58
```
</details>

---

