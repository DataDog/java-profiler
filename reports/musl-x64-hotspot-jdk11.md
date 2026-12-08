---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 09:42:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 81 |
| CPU Cores (end) | 89 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 10 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 5 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 81-89 cores)</summary>

```
1796740607 81
1796740612 87
1796740617 87
1796740622 89
1796740627 89
1796740632 89
1796740637 89
1796740642 89
1796740647 89
1796740652 89
1796740657 89
1796740662 89
1796740667 89
1796740672 89
1796740677 89
1796740682 89
1796740687 89
1796740692 87
1796740697 87
1796740702 89
```
</details>

---

