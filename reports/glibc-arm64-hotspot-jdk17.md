---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-22 12:00:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797958505 32
1797958510 32
1797958515 32
1797958520 32
1797958525 32
1797958530 32
1797958535 32
1797958540 32
1797958545 32
1797958550 32
1797958555 32
1797958560 32
1797958565 32
1797958570 32
1797958575 32
1797958580 32
1797958585 32
1797958590 32
1797958595 32
1797958600 32
```
</details>

---

