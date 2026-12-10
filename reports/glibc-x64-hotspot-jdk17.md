---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 10:56:31 EST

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
| CPU Cores (start) | 77 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 11 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 75-83 cores)</summary>

```
1796917720 77
1796917725 77
1796917730 75
1796917735 75
1796917740 75
1796917745 83
1796917750 83
1796917755 83
1796917760 83
1796917765 83
1796917770 83
1796917775 83
1796917780 83
1796917785 83
1796917790 83
1796917795 83
1796917800 83
1796917805 83
1796917810 83
1796917815 83
```
</details>

---

