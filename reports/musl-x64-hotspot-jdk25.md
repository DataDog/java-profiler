---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-28 06:42:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 89 |
| CPU Cores (end) | 89 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 68 |
| Sample Rate | 1.13/sec |
| Health Score | 71% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 89-91 cores)</summary>

```
1798457794 89
1798457799 89
1798457804 89
1798457809 89
1798457814 91
1798457819 91
1798457824 91
1798457829 91
1798457834 91
1798457839 89
1798457844 89
1798457849 89
1798457854 89
1798457859 89
1798457864 89
1798457869 89
1798457874 89
1798457879 89
1798457884 89
1798457889 89
```
</details>

---

