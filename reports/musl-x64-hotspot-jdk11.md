---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-03 05:54:07 EST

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
| CPU Cores (start) | 66 |
| CPU Cores (end) | 89 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 10 |
| Allocations | 36 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 9 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (5 unique values: 64-89 cores)</summary>

```
1796294933 66
1796294938 64
1796294943 64
1796294948 85
1796294953 85
1796294958 85
1796294963 85
1796294968 85
1796294973 85
1796294978 87
1796294983 87
1796294988 89
1796294993 89
1796294998 89
1796295003 89
1796295008 89
1796295013 89
1796295018 89
1796295023 89
1796295028 89
```
</details>

---

