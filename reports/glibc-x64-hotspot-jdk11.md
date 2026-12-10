---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 10:55:30 EST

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
| CPU Cores (start) | 69 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 164 |
| Sample Rate | 2.73/sec |
| Health Score | 171% |
| Threads | 13 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 12 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 68-70 cores)</summary>

```
1796917790 69
1796917795 69
1796917800 69
1796917805 68
1796917810 68
1796917815 68
1796917820 68
1796917825 68
1796917830 68
1796917835 68
1796917840 68
1796917845 68
1796917850 70
1796917855 70
1796917860 70
1796917865 70
1796917870 70
1796917876 70
1796917881 70
1796917886 70
```
</details>

---

