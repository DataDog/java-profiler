---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 04:38:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 57 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 9 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (5 unique values: 57-72 cores)</summary>

```
1797499970 57
1797499975 57
1797499980 57
1797499985 59
1797499990 59
1797499995 59
1797500000 59
1797500005 59
1797500010 59
1797500015 72
1797500020 72
1797500025 60
1797500030 60
1797500035 60
1797500040 60
1797500045 60
1797500050 58
1797500055 58
1797500060 58
1797500065 58
```
</details>

---

