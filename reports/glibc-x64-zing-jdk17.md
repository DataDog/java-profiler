---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-21 08:53:55 EST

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
| CPU Cores (start) | 48 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 7 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 45-50 cores)</summary>

```
1797860961 48
1797860966 48
1797860971 48
1797860976 48
1797860981 48
1797860986 48
1797860991 48
1797860996 48
1797861001 48
1797861006 48
1797861011 48
1797861016 48
1797861021 50
1797861026 50
1797861031 50
1797861036 45
1797861041 45
1797861046 45
1797861051 45
1797861056 45
```
</details>

---

