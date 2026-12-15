---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 10:45:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 31 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 9 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 7 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (5 unique values: 31-64 cores)</summary>

```
1797349327 64
1797349332 46
1797349337 46
1797349342 46
1797349347 46
1797349352 46
1797349357 46
1797349362 46
1797349367 46
1797349372 46
1797349377 46
1797349382 46
1797349387 46
1797349392 46
1797349397 46
1797349402 41
1797349407 41
1797349412 41
1797349417 41
1797349422 36
```
</details>

---

