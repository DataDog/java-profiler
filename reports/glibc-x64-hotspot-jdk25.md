---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-11-30 09:17:42 EST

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
| CPU Cores (start) | 65 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 63 |
| Sample Rate | 1.05/sec |
| Health Score | 66% |
| Threads | 9 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (4 unique values: 59-87 cores)</summary>

```
1796047992 65
1796047997 65
1796048002 65
1796048007 65
1796048012 65
1796048017 65
1796048022 65
1796048027 65
1796048032 65
1796048037 65
1796048042 65
1796048047 65
1796048052 65
1796048057 65
1796048062 87
1796048067 87
1796048072 59
1796048077 59
1796048082 68
1796048087 68
```
</details>

---

