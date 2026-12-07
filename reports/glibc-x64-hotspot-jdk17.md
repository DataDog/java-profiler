---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-07 14:51:10 EST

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
| CPU Cores (start) | 50 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 10 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 5 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (5 unique values: 47-58 cores)</summary>

```
1796672814 50
1796672819 50
1796672824 50
1796672829 50
1796672834 50
1796672839 58
1796672844 58
1796672849 58
1796672854 58
1796672859 58
1796672864 58
1796672869 58
1796672874 49
1796672879 49
1796672884 47
1796672889 47
1796672894 47
1796672899 47
1796672904 47
1796672909 47
```
</details>

---

