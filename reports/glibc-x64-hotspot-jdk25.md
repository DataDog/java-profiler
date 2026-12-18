---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-18 12:29:43 EST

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
| CPU Cores (start) | 27 |
| CPU Cores (end) | 23 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 11 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (3 unique values: 18-27 cores)</summary>

```
1797614783 27
1797614788 27
1797614793 27
1797614798 27
1797614803 27
1797614808 27
1797614813 27
1797614818 27
1797614824 27
1797614829 27
1797614834 27
1797614839 27
1797614844 27
1797614849 27
1797614854 27
1797614859 27
1797614864 27
1797614869 27
1797614874 18
1797614879 18
```
</details>

---

