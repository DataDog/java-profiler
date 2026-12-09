---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ❌ FAIL

**Date:** 2026-12-09 13:39:54 EST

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
| CPU Cores (start) | 76 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 8 |
| Allocations | 43 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 2 |
| Sample Rate | 0.03/sec |
| Health Score | 2% |
| Threads | 2 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 76-83 cores)</summary>

```
1796841319 76
1796841324 76
1796841329 76
1796841334 76
1796841339 78
1796841344 78
1796841349 78
1796841354 78
1796841359 78
1796841364 78
1796841369 76
1796841374 76
1796841379 76
1796841384 83
1796841389 83
1796841394 83
1796841399 83
1796841404 83
1796841409 83
1796841414 83
```
</details>

---

