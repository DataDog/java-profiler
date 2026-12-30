---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-30 00:08:35 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 50 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 42 |
| Sample Rate | 0.70/sec |
| Health Score | 44% |
| Threads | 12 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 50-58 cores)</summary>

```
1798606894 50
1798606899 50
1798606904 50
1798606909 50
1798606914 50
1798606919 50
1798606924 50
1798606929 50
1798606934 50
1798606939 50
1798606944 50
1798606949 50
1798606954 50
1798606959 50
1798606964 50
1798606969 50
1798606974 50
1798606979 50
1798606984 50
1798606989 50
```
</details>

---

