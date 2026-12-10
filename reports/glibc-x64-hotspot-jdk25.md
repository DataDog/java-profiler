---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 10:52:55 EST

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
| CPU Cores (start) | 43 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 13 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 7 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (4 unique values: 40-59 cores)</summary>

```
1796917770 43
1796917775 41
1796917780 41
1796917785 41
1796917790 41
1796917795 41
1796917800 41
1796917805 41
1796917810 41
1796917815 41
1796917820 41
1796917825 41
1796917830 41
1796917836 41
1796917841 41
1796917846 41
1796917851 40
1796917856 40
1796917861 40
1796917866 40
```
</details>

---

