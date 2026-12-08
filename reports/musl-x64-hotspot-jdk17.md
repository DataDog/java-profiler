---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 13:57:31 EST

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
| CPU Cores (start) | 45 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1153 |
| Sample Rate | 19.22/sec |
| Health Score | 1201% |
| Threads | 12 |
| Allocations | 748 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1435 |
| Sample Rate | 23.92/sec |
| Health Score | 1495% |
| Threads | 17 |
| Allocations | 916 |

<details>
<summary>CPU Timeline (3 unique values: 45-64 cores)</summary>

```
1796755935 45
1796755940 45
1796755945 45
1796755950 45
1796755955 45
1796755960 45
1796755965 45
1796755970 45
1796755975 45
1796755980 45
1796755986 64
1796755991 64
1796755996 62
1796756001 62
1796756006 62
1796756011 62
1796756016 62
1796756021 62
1796756026 62
1796756031 62
```
</details>

---

