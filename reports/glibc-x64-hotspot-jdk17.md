---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 07:59:45 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 37 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 37-57 cores)</summary>

```
1796993622 37
1796993627 37
1796993632 37
1796993637 37
1796993642 37
1796993647 37
1796993652 37
1796993657 37
1796993662 37
1796993667 37
1796993672 46
1796993677 46
1796993682 46
1796993687 46
1796993692 57
1796993697 57
1796993702 57
1796993707 57
1796993712 57
1796993717 57
```
</details>

---

