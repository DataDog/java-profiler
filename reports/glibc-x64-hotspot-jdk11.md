---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 08:40:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 67 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 143 |
| Sample Rate | 2.38/sec |
| Health Score | 149% |
| Threads | 11 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 11 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 67-76 cores)</summary>

```
1796909675 67
1796909680 67
1796909685 67
1796909690 67
1796909695 67
1796909700 67
1796909705 67
1796909710 67
1796909715 67
1796909720 67
1796909725 76
1796909730 76
1796909735 76
1796909740 76
1796909745 76
1796909750 76
1796909755 76
1796909760 76
1796909765 76
1796909770 76
```
</details>

---

