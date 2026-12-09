---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 11:26:13 EST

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
| CPU Cores (start) | 74 |
| CPU Cores (end) | 94 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 137 |
| Sample Rate | 2.28/sec |
| Health Score | 142% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (5 unique values: 72-89 cores)</summary>

```
1796833187 74
1796833192 74
1796833197 74
1796833202 74
1796833207 74
1796833212 72
1796833217 72
1796833222 83
1796833227 83
1796833232 83
1796833237 80
1796833242 80
1796833247 89
1796833252 89
1796833257 89
1796833262 89
1796833267 89
1796833272 89
1796833277 89
1796833282 89
```
</details>

---

