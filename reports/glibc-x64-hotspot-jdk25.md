---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 09:23:06 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 12 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 66-87 cores)</summary>

```
1797862740 68
1797862745 68
1797862750 68
1797862755 87
1797862760 87
1797862765 87
1797862770 66
1797862775 66
1797862780 66
1797862785 66
1797862790 66
1797862795 66
1797862800 66
1797862805 66
1797862810 66
1797862815 66
1797862820 66
1797862825 66
1797862830 66
1797862835 66
```
</details>

---

