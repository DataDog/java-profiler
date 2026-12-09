---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 11:30:06 EST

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
| CPU Cores (start) | 83 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 11 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 7 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 80-85 cores)</summary>

```
1796833339 83
1796833344 83
1796833349 83
1796833354 85
1796833359 85
1796833364 85
1796833369 85
1796833374 85
1796833379 85
1796833384 85
1796833389 85
1796833394 85
1796833399 85
1796833404 85
1796833409 85
1796833414 85
1796833419 85
1796833424 85
1796833429 81
1796833434 81
```
</details>

---

