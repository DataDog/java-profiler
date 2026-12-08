---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 06:00:54 EST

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
| CPU Cores (start) | 63 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 10 |
| Allocations | 46 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 32 |
| Sample Rate | 0.53/sec |
| Health Score | 33% |
| Threads | 12 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (2 unique values: 62-63 cores)</summary>

```
1796727473 63
1796727478 63
1796727483 63
1796727488 63
1796727493 63
1796727498 63
1796727503 63
1796727508 63
1796727513 63
1796727518 63
1796727523 63
1796727528 63
1796727533 63
1796727538 63
1796727544 63
1796727549 63
1796727554 63
1796727559 62
1796727564 62
1796727569 62
```
</details>

---

