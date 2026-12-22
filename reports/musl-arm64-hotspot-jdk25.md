---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 12:00:16 EST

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
| CPU Cores (start) | 24 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 9 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 47 |
| Sample Rate | 0.78/sec |
| Health Score | 49% |
| Threads | 12 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (2 unique values: 24-32 cores)</summary>

```
1797958495 24
1797958500 24
1797958505 24
1797958510 24
1797958515 24
1797958520 24
1797958525 24
1797958530 24
1797958535 24
1797958540 24
1797958545 24
1797958550 24
1797958555 24
1797958560 24
1797958565 24
1797958570 24
1797958575 24
1797958580 24
1797958585 32
1797958590 32
```
</details>

---

