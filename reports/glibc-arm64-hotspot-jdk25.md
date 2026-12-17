---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 20:04:11 EST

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
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 29 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1797469271 64
1797469276 64
1797469281 64
1797469286 64
1797469291 64
1797469296 64
1797469301 64
1797469306 64
1797469311 64
1797469316 64
1797469321 64
1797469326 64
1797469331 64
1797469336 64
1797469341 64
1797469346 64
1797469351 64
1797469356 64
1797469361 59
1797469366 59
```
</details>

---

