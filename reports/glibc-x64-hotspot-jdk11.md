---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 05:41:59 EST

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
| CPU Cores (start) | 77 |
| CPU Cores (end) | 72 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 11 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 72-77 cores)</summary>

```
1797935847 77
1797935852 77
1797935857 77
1797935862 77
1797935867 77
1797935872 77
1797935877 77
1797935882 77
1797935887 75
1797935892 75
1797935897 75
1797935902 75
1797935907 75
1797935912 74
1797935917 74
1797935922 74
1797935927 74
1797935932 74
1797935937 74
1797935942 72
```
</details>

---

