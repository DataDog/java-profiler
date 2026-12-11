---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 04:35:43 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 10 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 7 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 41-64 cores)</summary>

```
1796981465 64
1796981470 64
1796981475 64
1796981480 64
1796981485 64
1796981490 64
1796981495 64
1796981500 64
1796981505 64
1796981510 64
1796981515 64
1796981520 64
1796981525 64
1796981530 64
1796981535 64
1796981540 46
1796981545 46
1796981550 46
1796981555 46
1796981560 46
```
</details>

---

