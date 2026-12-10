---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 05:56:53 EST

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
| CPU Cores (start) | 28 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 12 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (2 unique values: 28-59 cores)</summary>

```
1796899947 28
1796899952 28
1796899957 28
1796899962 28
1796899967 28
1796899972 28
1796899977 28
1796899982 28
1796899987 28
1796899992 28
1796899997 28
1796900002 28
1796900007 28
1796900012 28
1796900017 28
1796900022 28
1796900027 59
1796900032 59
1796900037 59
1796900042 59
```
</details>

---

