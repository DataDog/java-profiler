---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 11:24:20 EST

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
| CPU Cores (start) | 69 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (2 unique values: 68-69 cores)</summary>

```
1797610830 69
1797610835 69
1797610840 69
1797610845 68
1797610850 68
1797610855 68
1797610860 68
1797610865 68
1797610870 68
1797610875 68
1797610880 68
1797610885 68
1797610890 68
1797610895 68
1797610900 68
1797610905 68
1797610910 68
1797610915 68
1797610920 68
1797610925 68
```
</details>

---

