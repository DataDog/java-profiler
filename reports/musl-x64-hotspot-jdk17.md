---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-04 12:18:23 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 56 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 9 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 51-78 cores)</summary>

```
1796404377 56
1796404382 56
1796404387 56
1796404392 51
1796404397 51
1796404402 51
1796404407 51
1796404412 51
1796404417 51
1796404422 78
1796404427 78
1796404432 78
1796404437 78
1796404442 78
1796404447 78
1796404452 78
1796404457 78
1796404462 78
1796404467 78
1796404472 78
```
</details>

---

