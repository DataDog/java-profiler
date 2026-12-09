---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 11:02:06 EST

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
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 147 |
| Sample Rate | 2.45/sec |
| Health Score | 153% |
| Threads | 9 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 149 |
| Sample Rate | 2.48/sec |
| Health Score | 155% |
| Threads | 15 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 75-83 cores)</summary>

```
1796831782 78
1796831787 78
1796831792 78
1796831797 78
1796831802 78
1796831807 78
1796831812 78
1796831817 78
1796831822 78
1796831827 78
1796831832 78
1796831837 75
1796831842 75
1796831847 75
1796831852 75
1796831857 75
1796831862 75
1796831867 80
1796831872 80
1796831877 80
```
</details>

---

