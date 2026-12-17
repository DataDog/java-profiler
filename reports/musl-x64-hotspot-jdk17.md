---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-17 07:09:28 EST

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
| CPU Cores (start) | 63 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 11 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (6 unique values: 63-73 cores)</summary>

```
1797509125 63
1797509130 65
1797509135 65
1797509140 67
1797509145 67
1797509150 67
1797509155 67
1797509160 67
1797509165 71
1797509170 71
1797509175 71
1797509180 71
1797509185 73
1797509190 73
1797509195 73
1797509200 73
1797509205 64
1797509210 64
1797509215 64
1797509220 64
```
</details>

---

