---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 08:53:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 10 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 9 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (2 unique values: 48-64 cores)</summary>

```
1797860954 64
1797860959 64
1797860964 64
1797860969 64
1797860974 64
1797860979 64
1797860984 64
1797860989 64
1797860994 64
1797860999 64
1797861004 48
1797861009 48
1797861014 48
1797861019 48
1797861024 48
1797861029 48
1797861034 48
1797861039 48
1797861044 48
1797861049 48
```
</details>

---

