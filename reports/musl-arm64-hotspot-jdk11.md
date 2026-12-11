---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 08:03:44 EST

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
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 10 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796993871 64
1796993876 64
1796993881 64
1796993886 64
1796993891 64
1796993896 64
1796993901 64
1796993906 64
1796993911 64
1796993916 64
1796993921 64
1796993926 64
1796993931 64
1796993936 64
1796993941 64
1796993946 64
1796993951 64
1796993956 64
1796993961 64
1796993966 64
```
</details>

---

