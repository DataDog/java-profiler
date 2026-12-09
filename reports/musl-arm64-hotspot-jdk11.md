---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 17:09:40 EST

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
| CPU Cores (start) | 56 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 102 |
| Sample Rate | 1.70/sec |
| Health Score | 106% |
| Threads | 8 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 10 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (4 unique values: 42-56 cores)</summary>

```
1796853902 56
1796853907 56
1796853912 52
1796853917 52
1796853922 52
1796853927 52
1796853932 42
1796853937 42
1796853942 42
1796853947 42
1796853952 42
1796853957 42
1796853962 42
1796853967 42
1796853972 42
1796853977 42
1796853982 42
1796853987 42
1796853992 42
1796853997 42
```
</details>

---

