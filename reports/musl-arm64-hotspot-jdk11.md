---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 21:39:51 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 10 |
| Allocations | 80 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 9 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1797561348 30
1797561353 30
1797561358 30
1797561363 30
1797561368 30
1797561373 30
1797561378 30
1797561383 30
1797561388 30
1797561393 30
1797561398 30
1797561403 30
1797561408 30
1797561413 30
1797561418 30
1797561423 30
1797561428 30
1797561433 30
1797561438 25
1797561443 25
```
</details>

---

