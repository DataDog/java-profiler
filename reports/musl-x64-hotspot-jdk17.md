---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 13:19:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 23 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 11 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (5 unique values: 23-56 cores)</summary>

```
1796840140 23
1796840145 23
1796840150 23
1796840155 23
1796840160 23
1796840165 23
1796840170 23
1796840175 23
1796840180 26
1796840185 26
1796840190 35
1796840195 35
1796840200 35
1796840205 35
1796840210 35
1796840215 35
1796840220 35
1796840225 35
1796840230 35
1796840235 35
```
</details>

---

