---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 10:30:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 18 |
| CPU Cores (end) | 20 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1496 |
| Sample Rate | 24.93/sec |
| Health Score | 1558% |
| Threads | 14 |
| Allocations | 716 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1607 |
| Sample Rate | 26.78/sec |
| Health Score | 1674% |
| Threads | 16 |
| Allocations | 747 |

<details>
<summary>CPU Timeline (2 unique values: 18-20 cores)</summary>

```
1796743525 18
1796743530 18
1796743535 18
1796743540 18
1796743545 18
1796743550 18
1796743555 18
1796743560 18
1796743565 18
1796743570 18
1796743575 18
1796743580 18
1796743585 18
1796743590 18
1796743595 18
1796743600 20
1796743605 20
1796743610 20
1796743615 20
1796743620 20
```
</details>

---

