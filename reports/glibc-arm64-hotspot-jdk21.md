---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 06:24:18 EST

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
| Threads | 12 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 9 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (4 unique values: 42-48 cores)</summary>

```
1797938408 42
1797938413 42
1797938418 42
1797938423 42
1797938428 44
1797938433 44
1797938438 46
1797938443 46
1797938448 46
1797938453 46
1797938458 46
1797938463 46
1797938468 48
1797938473 48
1797938478 48
1797938483 48
1797938488 48
1797938493 48
1797938498 48
1797938503 48
```
</details>

---

