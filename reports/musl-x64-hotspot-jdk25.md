---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 12:00:17 EST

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
| CPU Cores (start) | 45 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 11 |
| Allocations | 35 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (4 unique values: 45-66 cores)</summary>

```
1797958470 45
1797958475 45
1797958480 45
1797958485 45
1797958490 45
1797958495 45
1797958500 47
1797958505 47
1797958510 47
1797958515 45
1797958520 45
1797958525 66
1797958530 66
1797958535 59
1797958540 59
1797958545 59
1797958550 59
1797958555 59
1797958560 59
1797958565 59
```
</details>

---

