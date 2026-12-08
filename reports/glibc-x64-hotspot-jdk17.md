---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 13:57:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 45 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1108 |
| Sample Rate | 18.47/sec |
| Health Score | 1154% |
| Threads | 13 |
| Allocations | 789 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1364 |
| Sample Rate | 22.73/sec |
| Health Score | 1421% |
| Threads | 17 |
| Allocations | 790 |

<details>
<summary>CPU Timeline (3 unique values: 45-64 cores)</summary>

```
1796755937 45
1796755942 45
1796755947 45
1796755952 45
1796755957 45
1796755962 45
1796755967 45
1796755972 45
1796755977 45
1796755982 64
1796755987 64
1796755992 62
1796755997 62
1796756002 62
1796756007 62
1796756012 62
1796756017 62
1796756022 62
1796756027 62
1796756032 62
```
</details>

---

