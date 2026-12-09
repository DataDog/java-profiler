---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 10:02:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 78 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 7 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (6 unique values: 58-80 cores)</summary>

```
1796827884 78
1796827889 75
1796827894 75
1796827899 75
1796827904 75
1796827909 75
1796827914 75
1796827919 75
1796827924 73
1796827929 73
1796827934 73
1796827939 73
1796827944 73
1796827949 73
1796827954 80
1796827959 80
1796827964 80
1796827969 71
1796827974 71
1796827979 80
```
</details>

---

