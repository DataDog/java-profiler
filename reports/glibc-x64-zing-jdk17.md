---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-30 11:11:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 186 |
| Sample Rate | 3.10/sec |
| Health Score | 194% |
| Threads | 9 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (6 unique values: 47-66 cores)</summary>

```
1798646824 66
1798646829 66
1798646834 66
1798646839 66
1798646844 66
1798646849 66
1798646854 66
1798646859 66
1798646864 66
1798646869 66
1798646874 66
1798646879 66
1798646884 66
1798646889 64
1798646894 64
1798646899 54
1798646904 54
1798646909 54
1798646914 52
1798646919 52
```
</details>

---

