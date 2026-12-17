---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 19:59:40 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 7 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 6 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (4 unique values: 49-64 cores)</summary>

```
1797468967 54
1797468972 54
1797468977 49
1797468982 49
1797468987 49
1797468992 49
1797468997 49
1797469002 54
1797469007 54
1797469012 54
1797469018 54
1797469023 59
1797469028 59
1797469033 59
1797469038 59
1797469043 64
1797469048 64
1797469053 64
1797469058 64
1797469063 64
```
</details>

---

