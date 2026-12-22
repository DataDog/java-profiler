---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 06:24:18 EST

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
| CPU Cores (start) | 48 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 9 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 16-48 cores)</summary>

```
1797938423 48
1797938428 48
1797938433 48
1797938438 48
1797938443 48
1797938448 48
1797938453 48
1797938458 48
1797938463 48
1797938468 48
1797938473 16
1797938478 16
1797938483 16
1797938488 16
1797938493 16
1797938498 16
1797938503 16
1797938508 16
1797938513 16
1797938518 16
```
</details>

---

