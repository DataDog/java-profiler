---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 17:49:51 EST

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
| CPU Cores (start) | 34 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 11 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 11 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (5 unique values: 26-55 cores)</summary>

```
1796856360 34
1796856365 34
1796856370 34
1796856375 34
1796856380 26
1796856385 26
1796856390 26
1796856395 26
1796856400 26
1796856405 26
1796856410 26
1796856415 26
1796856420 35
1796856425 35
1796856430 35
1796856435 35
1796856440 35
1796856445 35
1796856450 55
1796856455 55
```
</details>

---

