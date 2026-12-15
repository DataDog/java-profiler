---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 14:54:15 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 56 |
| Sample Rate | 0.93/sec |
| Health Score | 58% |
| Threads | 13 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 9 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (5 unique values: 37-59 cores)</summary>

```
1797364231 44
1797364236 44
1797364241 44
1797364246 59
1797364251 59
1797364256 59
1797364261 59
1797364266 59
1797364271 59
1797364276 59
1797364281 59
1797364286 57
1797364291 57
1797364296 57
1797364301 57
1797364306 57
1797364311 57
1797364316 42
1797364321 42
1797364326 37
```
</details>

---

