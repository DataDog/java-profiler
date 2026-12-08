---
layout: default
title: glibc-arm64-openj9-jdk11
---

## glibc-arm64-openj9-jdk11 - ✅ PASS

**Date:** 2026-12-08 13:57:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 341 |
| Sample Rate | 5.68/sec |
| Health Score | 355% |
| Threads | 14 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 371 |
| Sample Rate | 6.18/sec |
| Health Score | 386% |
| Threads | 17 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 47-59 cores)</summary>

```
1796755967 59
1796755972 59
1796755977 59
1796755982 59
1796755987 59
1796755992 59
1796755997 59
1796756002 59
1796756007 59
1796756012 59
1796756017 59
1796756022 59
1796756027 59
1796756032 59
1796756037 59
1796756042 59
1796756047 59
1796756052 47
1796756057 47
1796756062 47
```
</details>

---

