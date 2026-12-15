---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 10:45:33 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 11 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 11 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (2 unique values: 66-68 cores)</summary>

```
1797349247 66
1797349252 66
1797349257 66
1797349262 66
1797349267 66
1797349272 66
1797349277 66
1797349282 66
1797349287 68
1797349292 68
1797349297 68
1797349302 68
1797349307 68
1797349312 68
1797349317 68
1797349322 68
1797349327 68
1797349332 68
1797349337 68
1797349342 68
```
</details>

---

