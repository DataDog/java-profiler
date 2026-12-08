---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 00:03:15 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 73 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 11 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (4 unique values: 67-76 cores)</summary>

```
1796705929 73
1796705934 73
1796705939 73
1796705944 75
1796705949 75
1796705954 75
1796705959 75
1796705964 75
1796705969 75
1796705974 75
1796705979 75
1796705984 75
1796705989 75
1796705994 75
1796705999 75
1796706004 75
1796706009 75
1796706014 75
1796706019 75
1796706024 67
```
</details>

---

