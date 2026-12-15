---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 21:02:42 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 11 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (3 unique values: 41-58 cores)</summary>

```
1797299925 41
1797299930 41
1797299935 41
1797299940 43
1797299945 43
1797299950 58
1797299955 58
1797299960 58
1797299965 58
1797299970 58
1797299975 58
1797299980 58
1797299985 58
1797299990 58
1797299995 58
1797300000 58
1797300005 58
1797300010 58
1797300015 58
1797300020 58
```
</details>

---

