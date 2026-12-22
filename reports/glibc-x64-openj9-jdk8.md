---
layout: default
title: glibc-x64-openj9-jdk8
---

## glibc-x64-openj9-jdk8 - ✅ PASS

**Date:** 2026-12-22 11:16:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 48 |
| CPU Cores (end) | 27 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 6 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 4 |
| Sample Rate | 0.07/sec |
| Health Score | 4% |
| Threads | 3 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (5 unique values: 27-48 cores)</summary>

```
1797955801 48
1797955806 48
1797955811 48
1797955816 48
1797955821 48
1797955826 44
1797955831 44
1797955836 44
1797955841 44
1797955846 44
1797955851 44
1797955856 44
1797955861 39
1797955866 39
1797955871 39
1797955876 39
1797955881 39
1797955886 39
1797955891 30
1797955896 30
```
</details>

---

