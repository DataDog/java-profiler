---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 07:22:02 EST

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
| CPU Cores (start) | 25 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 10 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 25-30 cores)</summary>

```
1797509860 25
1797509865 25
1797509870 25
1797509875 25
1797509880 30
1797509885 30
1797509890 30
1797509895 30
1797509900 30
1797509905 30
1797509910 30
1797509915 30
1797509920 28
1797509925 28
1797509930 28
1797509935 28
1797509940 28
1797509945 28
1797509950 28
1797509956 28
```
</details>

---

