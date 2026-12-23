---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-23 00:06:50 EST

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
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 10 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 35 |
| Sample Rate | 0.58/sec |
| Health Score | 36% |
| Threads | 10 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 23-68 cores)</summary>

```
1798002161 23
1798002166 23
1798002171 23
1798002176 23
1798002181 23
1798002186 23
1798002191 23
1798002196 23
1798002201 23
1798002206 23
1798002211 23
1798002216 23
1798002221 23
1798002226 23
1798002231 23
1798002236 23
1798002241 23
1798002246 23
1798002251 32
1798002256 32
```
</details>

---

