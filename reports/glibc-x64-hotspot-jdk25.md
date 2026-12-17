---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 23:05:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (6 unique values: 47-65 cores)</summary>

```
1797480087 47
1797480092 47
1797480097 47
1797480102 47
1797480107 47
1797480112 49
1797480117 49
1797480122 51
1797480127 51
1797480132 51
1797480137 51
1797480142 51
1797480147 51
1797480152 51
1797480157 51
1797480162 61
1797480167 61
1797480172 61
1797480177 61
1797480182 61
```
</details>

---

