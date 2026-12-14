---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 09:43:00 EST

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
| CPU Cores (start) | 45 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 5 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (4 unique values: 44-66 cores)</summary>

```
1797258979 45
1797258984 45
1797258989 45
1797258994 45
1797258999 66
1797259004 66
1797259009 46
1797259014 46
1797259019 46
1797259024 46
1797259029 46
1797259034 46
1797259039 46
1797259044 46
1797259049 46
1797259054 46
1797259059 46
1797259064 46
1797259069 46
1797259074 46
```
</details>

---

