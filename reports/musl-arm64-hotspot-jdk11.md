---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 05:53:38 EST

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
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 38 |
| Sample Rate | 0.63/sec |
| Health Score | 39% |
| Threads | 12 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1797590979 64
1797590984 64
1797590989 64
1797590994 64
1797590999 64
1797591004 64
1797591009 59
1797591014 59
1797591019 54
1797591024 54
1797591029 54
1797591034 54
1797591039 54
1797591044 54
1797591049 54
1797591054 54
1797591059 54
1797591064 54
1797591069 54
1797591074 54
```
</details>

---

