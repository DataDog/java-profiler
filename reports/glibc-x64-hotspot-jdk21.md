---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 23:05:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 76 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 11 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (2 unique values: 76-87 cores)</summary>

```
1797480087 76
1797480092 76
1797480097 76
1797480102 76
1797480107 76
1797480112 76
1797480117 76
1797480122 76
1797480127 76
1797480132 76
1797480137 76
1797480142 87
1797480147 87
1797480152 87
1797480157 87
1797480162 87
1797480167 87
1797480172 87
1797480177 87
1797480182 87
```
</details>

---

