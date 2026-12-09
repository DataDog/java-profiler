---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 12:48:59 EST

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
| CPU Cores (start) | 37 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 63 |
| Sample Rate | 1.05/sec |
| Health Score | 66% |
| Threads | 11 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 9 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 36-42 cores)</summary>

```
1796838333 37
1796838338 37
1796838343 37
1796838348 37
1796838353 37
1796838358 42
1796838363 42
1796838368 42
1796838373 42
1796838378 42
1796838383 42
1796838388 42
1796838393 42
1796838398 42
1796838403 42
1796838408 42
1796838413 42
1796838418 42
1796838423 42
1796838428 42
```
</details>

---

