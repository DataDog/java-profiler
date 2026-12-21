---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-21 13:35:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 78 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 180 |
| Sample Rate | 3.00/sec |
| Health Score | 188% |
| Threads | 13 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 14 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (5 unique values: 74-83 cores)</summary>

```
1797877857 78
1797877862 78
1797877867 78
1797877872 78
1797877877 78
1797877882 78
1797877887 76
1797877892 76
1797877897 74
1797877902 74
1797877907 74
1797877912 74
1797877917 74
1797877923 74
1797877928 83
1797877933 83
1797877938 83
1797877943 83
1797877948 83
1797877953 80
```
</details>

---

