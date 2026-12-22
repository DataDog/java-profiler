---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 06:24:22 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 53 |
| Sample Rate | 0.88/sec |
| Health Score | 55% |
| Threads | 11 |
| Allocations | 41 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 7 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 42-48 cores)</summary>

```
1797938414 42
1797938419 42
1797938424 44
1797938429 44
1797938434 44
1797938439 46
1797938444 46
1797938449 46
1797938454 46
1797938459 46
1797938464 46
1797938469 48
1797938474 48
1797938479 48
1797938484 48
1797938489 48
1797938494 48
1797938499 48
1797938504 48
1797938509 48
```
</details>

---

