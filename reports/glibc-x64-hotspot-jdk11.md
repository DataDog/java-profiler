---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:33:20 EST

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
| CPU Cores (start) | 81 |
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 153 |
| Sample Rate | 2.55/sec |
| Health Score | 159% |
| Threads | 12 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 36 |
| Sample Rate | 0.60/sec |
| Health Score | 37% |
| Threads | 9 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 79-85 cores)</summary>

```
1796833700 81
1796833705 81
1796833710 79
1796833715 79
1796833720 79
1796833725 79
1796833730 79
1796833735 79
1796833740 79
1796833745 81
1796833750 81
1796833755 83
1796833760 83
1796833765 83
1796833770 83
1796833775 83
1796833780 85
1796833785 85
1796833790 83
1796833795 83
```
</details>

---

