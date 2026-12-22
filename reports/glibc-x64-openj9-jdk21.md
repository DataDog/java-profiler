---
layout: default
title: glibc-x64-openj9-jdk21
---

## glibc-x64-openj9-jdk21 - ✅ PASS

**Date:** 2026-12-22 11:16:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 69 |
| CPU Cores (end) | 29 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 6 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 6 |
| Sample Rate | 0.10/sec |
| Health Score | 6% |
| Threads | 5 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (5 unique values: 29-69 cores)</summary>

```
1797955806 69
1797955811 69
1797955816 69
1797955821 69
1797955826 69
1797955831 69
1797955836 69
1797955841 69
1797955846 60
1797955851 60
1797955856 60
1797955861 60
1797955866 60
1797955871 60
1797955876 60
1797955881 60
1797955886 38
1797955891 38
1797955896 38
1797955901 47
```
</details>

---

