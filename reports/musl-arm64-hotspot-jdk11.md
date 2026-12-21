---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 08:27:25 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 97 |
| Sample Rate | 1.62/sec |
| Health Score | 101% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 7 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797859351 32
1797859356 32
1797859361 32
1797859366 32
1797859371 32
1797859376 32
1797859381 32
1797859386 32
1797859391 32
1797859396 32
1797859401 32
1797859406 32
1797859411 32
1797859416 32
1797859421 32
1797859426 32
1797859431 32
1797859436 32
1797859441 32
1797859446 32
```
</details>

---

