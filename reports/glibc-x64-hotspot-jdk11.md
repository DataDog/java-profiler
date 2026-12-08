---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 13:57:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 58 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1403 |
| Sample Rate | 23.38/sec |
| Health Score | 1461% |
| Threads | 13 |
| Allocations | 880 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1519 |
| Sample Rate | 25.32/sec |
| Health Score | 1582% |
| Threads | 17 |
| Allocations | 721 |

<details>
<summary>CPU Timeline (2 unique values: 58-65 cores)</summary>

```
1796755937 58
1796755942 58
1796755947 58
1796755952 58
1796755957 58
1796755962 58
1796755967 58
1796755972 58
1796755977 58
1796755982 58
1796755987 58
1796755992 58
1796755997 58
1796756002 58
1796756007 58
1796756012 65
1796756017 65
1796756022 65
1796756027 65
1796756032 65
```
</details>

---

