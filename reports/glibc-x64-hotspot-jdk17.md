---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 05:38:06 EST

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
| CPU Cores (start) | 51 |
| CPU Cores (end) | 26 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 132 |
| Sample Rate | 2.20/sec |
| Health Score | 138% |
| Threads | 11 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 7 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 23-51 cores)</summary>

```
1797589968 51
1797589973 51
1797589978 51
1797589983 51
1797589988 23
1797589993 23
1797589998 23
1797590003 23
1797590008 23
1797590013 23
1797590018 23
1797590023 23
1797590028 23
1797590033 23
1797590038 23
1797590043 28
1797590048 28
1797590053 28
1797590058 28
1797590063 28
```
</details>

---

