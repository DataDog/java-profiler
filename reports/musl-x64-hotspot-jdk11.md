---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 06:27:06 EST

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
| CPU Cores (start) | 63 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 657 |
| Sample Rate | 10.95/sec |
| Health Score | 684% |
| Threads | 8 |
| Allocations | 438 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 842 |
| Sample Rate | 14.03/sec |
| Health Score | 877% |
| Threads | 9 |
| Allocations | 535 |

<details>
<summary>CPU Timeline (5 unique values: 51-80 cores)</summary>

```
1796642540 63
1796642545 63
1796642550 65
1796642555 65
1796642560 65
1796642565 65
1796642570 65
1796642575 65
1796642580 65
1796642585 65
1796642590 65
1796642595 65
1796642600 65
1796642605 65
1796642610 65
1796642615 65
1796642620 65
1796642625 51
1796642630 51
1796642635 51
```
</details>

---

