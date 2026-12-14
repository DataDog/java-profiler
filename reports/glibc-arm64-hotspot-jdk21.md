---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 12:01:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 58 |
| CPU Cores (end) | 53 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 94 |
| Sample Rate | 1.57/sec |
| Health Score | 98% |
| Threads | 11 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 36 |
| Sample Rate | 0.60/sec |
| Health Score | 37% |
| Threads | 9 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (3 unique values: 53-64 cores)</summary>

```
1797267424 58
1797267429 58
1797267434 58
1797267439 58
1797267444 58
1797267449 58
1797267454 58
1797267459 58
1797267464 58
1797267469 58
1797267474 58
1797267479 58
1797267484 58
1797267489 58
1797267494 58
1797267499 64
1797267504 64
1797267509 64
1797267514 64
1797267519 64
```
</details>

---

