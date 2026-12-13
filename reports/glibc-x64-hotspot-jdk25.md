---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-13 00:03:42 EST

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
| CPU Cores (start) | 37 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 10 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 9 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 37-39 cores)</summary>

```
1797137969 37
1797137974 37
1797137979 37
1797137984 37
1797137989 39
1797137994 39
1797137999 39
1797138004 39
1797138009 39
1797138014 39
1797138019 39
1797138024 39
1797138029 39
1797138034 39
1797138039 39
1797138044 39
1797138049 39
1797138054 39
1797138059 39
1797138064 39
```
</details>

---

