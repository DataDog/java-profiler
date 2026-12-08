---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 14:50:26 EST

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
| CPU Cores (start) | 89 |
| CPU Cores (end) | 89 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 11 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 89-92 cores)</summary>

```
1796759165 89
1796759170 92
1796759175 92
1796759180 92
1796759185 92
1796759190 92
1796759195 91
1796759200 91
1796759205 91
1796759210 91
1796759215 91
1796759220 89
1796759225 89
1796759230 89
1796759235 89
1796759240 89
1796759245 89
1796759250 89
1796759255 89
1796759260 89
```
</details>

---

