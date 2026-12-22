---
layout: default
title: musl-arm64-hotspot-jdk8
---

## musl-arm64-hotspot-jdk8 - ❌ FAIL

**Date:** 2026-12-22 11:25:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 27 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 10 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 1 |
| Sample Rate | 0.02/sec |
| Health Score | 1% |
| Threads | 1 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 27-46 cores)</summary>

```
1797956372 27
1797956377 27
1797956382 27
1797956387 27
1797956392 27
1797956397 41
1797956402 41
1797956407 41
1797956412 41
1797956417 46
1797956422 46
1797956427 36
1797956432 36
1797956437 36
1797956442 36
1797956447 36
1797956452 36
1797956457 36
1797956462 36
1797956467 36
```
</details>

---

