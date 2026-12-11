---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 05:47:04 EST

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
| CPU Cores (start) | 86 |
| CPU Cores (end) | 84 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 11 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 10 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (5 unique values: 77-87 cores)</summary>

```
1796985813 86
1796985818 86
1796985823 77
1796985828 77
1796985833 77
1796985838 77
1796985843 79
1796985848 79
1796985853 79
1796985858 79
1796985864 79
1796985869 87
1796985874 87
1796985879 87
1796985884 87
1796985889 87
1796985894 87
1796985899 87
1796985904 87
1796985909 87
```
</details>

---

