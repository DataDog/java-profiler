---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 13:57:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1672 |
| Sample Rate | 27.87/sec |
| Health Score | 1742% |
| Threads | 15 |
| Allocations | 822 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1819 |
| Sample Rate | 30.32/sec |
| Health Score | 1895% |
| Threads | 17 |
| Allocations | 859 |

<details>
<summary>CPU Timeline (2 unique values: 35-47 cores)</summary>

```
1796755941 47
1796755946 47
1796755951 47
1796755956 47
1796755961 47
1796755966 47
1796755971 47
1796755977 47
1796755982 47
1796755987 47
1796755992 47
1796755997 47
1796756002 47
1796756007 47
1796756012 47
1796756017 47
1796756022 35
1796756027 35
1796756032 35
1796756037 35
```
</details>

---

