---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 21:21:20 EST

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
| CPU Cores (start) | 61 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 65 |
| Sample Rate | 1.08/sec |
| Health Score | 68% |
| Threads | 11 |
| Allocations | 43 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 7 |
| Sample Rate | 0.12/sec |
| Health Score | 8% |
| Threads | 5 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 61-63 cores)</summary>

```
1797473829 61
1797473834 61
1797473839 61
1797473844 61
1797473849 61
1797473854 61
1797473859 61
1797473864 61
1797473869 61
1797473874 61
1797473879 61
1797473884 61
1797473889 61
1797473894 61
1797473899 61
1797473904 61
1797473909 61
1797473914 61
1797473919 61
1797473924 61
```
</details>

---

