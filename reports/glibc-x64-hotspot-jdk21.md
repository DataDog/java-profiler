---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-07 14:51:10 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 10 |
| Allocations | 46 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 52-75 cores)</summary>

```
1796672844 68
1796672849 75
1796672854 75
1796672859 75
1796672864 73
1796672869 73
1796672874 73
1796672879 73
1796672884 73
1796672889 59
1796672894 59
1796672899 59
1796672904 59
1796672909 59
1796672914 59
1796672919 59
1796672924 59
1796672929 59
1796672934 59
1796672939 59
```
</details>

---

