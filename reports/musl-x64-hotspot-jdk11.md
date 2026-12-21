---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 08:27:25 EST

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
| CPU Cores (start) | 91 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 153 |
| Sample Rate | 2.55/sec |
| Health Score | 159% |
| Threads | 12 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 7 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 62-91 cores)</summary>

```
1797859344 91
1797859349 91
1797859354 91
1797859359 91
1797859364 91
1797859369 89
1797859374 89
1797859379 89
1797859384 83
1797859389 83
1797859394 83
1797859399 83
1797859404 83
1797859409 83
1797859414 83
1797859419 83
1797859424 83
1797859429 83
1797859434 83
1797859439 83
```
</details>

---

