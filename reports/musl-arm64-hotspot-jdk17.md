---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-21 08:53:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 10 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797860951 32
1797860956 32
1797860961 32
1797860966 32
1797860971 32
1797860976 32
1797860981 32
1797860986 32
1797860991 32
1797860996 32
1797861001 32
1797861006 32
1797861011 32
1797861016 32
1797861021 32
1797861026 32
1797861031 32
1797861036 32
1797861041 32
1797861046 32
```
</details>

---

