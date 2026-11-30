---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-11-30 09:17:43 EST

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
| CPU Cores (start) | 73 |
| CPU Cores (end) | 55 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 143 |
| Sample Rate | 2.38/sec |
| Health Score | 149% |
| Threads | 11 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 45 |
| Sample Rate | 0.75/sec |
| Health Score | 47% |
| Threads | 11 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (2 unique values: 72-73 cores)</summary>

```
1796047937 73
1796047942 73
1796047947 73
1796047952 73
1796047957 73
1796047962 73
1796047967 73
1796047972 73
1796047977 73
1796047982 73
1796047987 73
1796047992 73
1796047997 73
1796048002 73
1796048007 73
1796048012 72
1796048017 72
1796048022 72
1796048027 72
1796048032 72
```
</details>

---

