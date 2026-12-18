---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 12:39:42 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 9 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 9 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1797615342 59
1797615347 54
1797615352 54
1797615357 54
1797615362 54
1797615367 54
1797615372 54
1797615377 54
1797615382 54
1797615387 54
1797615392 54
1797615397 54
1797615402 59
1797615407 59
1797615412 59
1797615417 59
1797615422 59
1797615427 59
1797615432 59
1797615437 59
```
</details>

---

