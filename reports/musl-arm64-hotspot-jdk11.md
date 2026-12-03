---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-03 05:54:07 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 11 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 38 |
| Sample Rate | 0.63/sec |
| Health Score | 39% |
| Threads | 10 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796294943 64
1796294948 64
1796294953 64
1796294958 64
1796294963 59
1796294968 59
1796294973 59
1796294978 59
1796294983 59
1796294988 59
1796294993 59
1796294998 59
1796295003 59
1796295008 59
1796295013 59
1796295018 59
1796295023 59
1796295028 59
1796295033 59
1796295038 59
```
</details>

---

