---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 08:40:17 EST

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
| CPU Cores (start) | 76 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 11 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 8 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (5 unique values: 66-76 cores)</summary>

```
1796909640 76
1796909645 76
1796909650 76
1796909655 76
1796909660 76
1796909665 76
1796909670 76
1796909675 71
1796909680 71
1796909685 73
1796909690 73
1796909695 73
1796909700 73
1796909705 73
1796909710 73
1796909715 73
1796909720 73
1796909725 68
1796909730 68
1796909735 68
```
</details>

---

