---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 00:03:01 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 94 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 9 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 76-96 cores)</summary>

```
1796878686 94
1796878691 94
1796878696 94
1796878701 94
1796878706 94
1796878711 96
1796878716 96
1796878721 96
1796878726 96
1796878731 76
1796878736 76
1796878741 76
1796878746 76
1796878751 76
1796878756 76
1796878761 76
1796878766 76
1796878771 76
1796878776 76
1796878781 76
```
</details>

---

