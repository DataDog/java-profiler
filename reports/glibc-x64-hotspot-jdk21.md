---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 10:55:30 EST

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
| CPU Cores (start) | 85 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 141 |
| Sample Rate | 2.35/sec |
| Health Score | 147% |
| Threads | 12 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 11 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (4 unique values: 75-87 cores)</summary>

```
1796917755 85
1796917760 85
1796917765 87
1796917770 87
1796917775 87
1796917780 87
1796917785 87
1796917790 87
1796917795 87
1796917800 87
1796917805 87
1796917810 87
1796917815 87
1796917820 77
1796917825 77
1796917830 77
1796917835 77
1796917840 75
1796917845 75
1796917850 75
```
</details>

---

