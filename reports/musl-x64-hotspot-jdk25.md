---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 11:25:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 28 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 71 |
| Sample Rate | 1.18/sec |
| Health Score | 74% |
| Threads | 11 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 9 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 22-35 cores)</summary>

```
1797956347 28
1797956352 28
1797956357 22
1797956362 22
1797956367 22
1797956372 22
1797956377 22
1797956382 22
1797956387 33
1797956392 33
1797956397 33
1797956402 33
1797956407 33
1797956412 33
1797956417 33
1797956422 33
1797956427 35
1797956432 35
1797956437 35
1797956442 35
```
</details>

---

