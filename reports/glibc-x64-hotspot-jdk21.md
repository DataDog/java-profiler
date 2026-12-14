---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 12:20:16 EST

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
| CPU Cores (start) | 73 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 13 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (5 unique values: 69-90 cores)</summary>

```
1797268458 73
1797268463 73
1797268468 73
1797268473 71
1797268478 71
1797268483 71
1797268488 71
1797268493 71
1797268498 71
1797268503 71
1797268508 69
1797268513 69
1797268518 69
1797268523 69
1797268528 69
1797268533 69
1797268538 69
1797268543 69
1797268548 69
1797268553 90
```
</details>

---

