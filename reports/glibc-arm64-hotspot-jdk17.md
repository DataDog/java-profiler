---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 10:34:06 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 49-64 cores)</summary>

```
1797348636 54
1797348641 54
1797348646 54
1797348651 59
1797348656 59
1797348661 59
1797348666 54
1797348671 54
1797348676 54
1797348681 54
1797348686 54
1797348691 54
1797348696 54
1797348702 49
1797348707 49
1797348712 49
1797348717 54
1797348722 54
1797348727 54
1797348732 54
```
</details>

---

