---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 10:55:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 71 |
| CPU Cores (end) | 55 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 53-71 cores)</summary>

```
1796917755 71
1796917760 71
1796917765 71
1796917770 71
1796917775 71
1796917780 71
1796917785 62
1796917790 62
1796917795 62
1796917800 62
1796917805 62
1796917810 62
1796917815 53
1796917820 53
1796917825 53
1796917830 53
1796917835 55
1796917840 55
1796917845 55
1796917850 55
```
</details>

---

