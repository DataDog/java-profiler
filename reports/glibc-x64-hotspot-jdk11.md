---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 09:45:31 EST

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
| CPU Cores (start) | 53 |
| CPU Cores (end) | 61 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 8 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 53-67 cores)</summary>

```
1796740791 53
1796740796 53
1796740801 53
1796740806 53
1796740811 53
1796740816 62
1796740821 62
1796740826 62
1796740831 67
1796740836 67
1796740841 61
1796740846 61
1796740851 61
1796740856 61
1796740861 61
1796740866 61
1796740871 61
1796740876 61
1796740881 61
1796740886 61
```
</details>

---

