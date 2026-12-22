---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 11:25:46 EST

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
| CPU Cores (start) | 60 |
| CPU Cores (end) | 12 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 88 |
| Sample Rate | 1.47/sec |
| Health Score | 92% |
| Threads | 8 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 7 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (3 unique values: 12-60 cores)</summary>

```
1797956352 60
1797956357 60
1797956362 60
1797956367 60
1797956372 60
1797956377 60
1797956382 60
1797956387 60
1797956392 40
1797956397 40
1797956402 40
1797956407 40
1797956412 40
1797956417 40
1797956422 40
1797956427 40
1797956432 40
1797956437 40
1797956442 40
1797956447 40
```
</details>

---

