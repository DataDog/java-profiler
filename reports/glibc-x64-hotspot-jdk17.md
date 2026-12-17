---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-17 07:27:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 84 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 10 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 84-88 cores)</summary>

```
1797510195 84
1797510200 84
1797510205 84
1797510210 86
1797510215 86
1797510220 86
1797510225 86
1797510230 86
1797510235 86
1797510240 86
1797510245 86
1797510250 86
1797510255 86
1797510260 86
1797510265 86
1797510270 88
1797510275 88
1797510280 88
1797510285 88
1797510290 88
```
</details>

---

