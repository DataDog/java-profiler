---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 13:31:07 EST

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
| CPU Cores (start) | 62 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 7 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 48-62 cores)</summary>

```
1797877436 62
1797877441 62
1797877446 53
1797877451 53
1797877456 53
1797877461 53
1797877466 53
1797877471 53
1797877476 53
1797877481 53
1797877486 53
1797877491 53
1797877496 53
1797877501 53
1797877506 53
1797877511 53
1797877516 55
1797877521 55
1797877526 55
1797877531 48
```
</details>

---

