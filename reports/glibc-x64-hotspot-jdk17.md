---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-21 13:19:36 EST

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
| CPU Cores (start) | 71 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 71-81 cores)</summary>

```
1797876809 71
1797876814 71
1797876819 71
1797876824 71
1797876829 71
1797876834 71
1797876839 71
1797876844 74
1797876849 74
1797876854 74
1797876859 74
1797876864 74
1797876869 81
1797876874 81
1797876879 81
1797876884 81
1797876889 81
1797876894 81
1797876899 81
1797876904 76
```
</details>

---

