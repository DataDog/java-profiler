---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 19:50:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 76 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 49-76 cores)</summary>

```
1797468289 76
1797468294 49
1797468299 49
1797468304 69
1797468309 69
1797468314 69
1797468319 69
1797468324 69
1797468329 69
1797468334 69
1797468339 69
1797468344 69
1797468349 69
1797468354 69
1797468359 69
1797468364 69
1797468369 69
1797468374 69
1797468379 69
1797468384 69
```
</details>

---

