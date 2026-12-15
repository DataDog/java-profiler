---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 21:02:42 EST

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
| CPU Cores (start) | 63 |
| CPU Cores (end) | 61 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 11 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 8 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 59-63 cores)</summary>

```
1797299954 63
1797299959 63
1797299964 63
1797299969 61
1797299974 61
1797299979 61
1797299984 61
1797299989 61
1797299994 61
1797299999 63
1797300004 63
1797300009 63
1797300014 59
1797300019 59
1797300024 59
1797300029 59
1797300034 59
1797300039 59
1797300044 59
1797300049 59
```
</details>

---

