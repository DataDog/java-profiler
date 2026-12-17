---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 23:04:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 70 |
| Sample Rate | 1.17/sec |
| Health Score | 73% |
| Threads | 9 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (2 unique values: 62-64 cores)</summary>

```
1797479925 64
1797479930 62
1797479935 62
1797479940 62
1797479945 62
1797479950 62
1797479955 62
1797479960 62
1797479965 62
1797479970 64
1797479975 64
1797479980 64
1797479985 64
1797479990 64
1797479995 64
1797480000 64
1797480005 64
1797480010 64
1797480015 64
1797480020 64
```
</details>

---

