---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-31 06:21:34 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 165 |
| Sample Rate | 2.75/sec |
| Health Score | 172% |
| Threads | 11 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 46 |
| Sample Rate | 0.77/sec |
| Health Score | 48% |
| Threads | 11 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 40-57 cores)</summary>

```
1798715811 57
1798715816 57
1798715821 57
1798715826 57
1798715831 57
1798715836 40
1798715841 40
1798715846 40
1798715851 40
1798715856 40
1798715861 40
1798715866 40
1798715871 40
1798715876 40
1798715881 40
1798715886 40
1798715891 40
1798715896 40
1798715901 40
1798715906 40
```
</details>

---

