---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 14:50:26 EST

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
| CPU Cores (start) | 83 |
| CPU Cores (end) | 94 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 9 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 10 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 83-94 cores)</summary>

```
1796759165 83
1796759170 83
1796759175 83
1796759180 83
1796759185 83
1796759190 83
1796759195 83
1796759200 83
1796759205 83
1796759210 83
1796759215 94
1796759220 94
1796759225 94
1796759230 92
1796759235 92
1796759240 92
1796759245 94
1796759250 94
1796759255 94
1796759260 94
```
</details>

---

