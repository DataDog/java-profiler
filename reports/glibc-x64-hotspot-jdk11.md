---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 07:17:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 82 |
| CPU Cores (end) | 91 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1481 |
| Sample Rate | 24.68/sec |
| Health Score | 1542% |
| Threads | 14 |
| Allocations | 800 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1657 |
| Sample Rate | 27.62/sec |
| Health Score | 1726% |
| Threads | 18 |
| Allocations | 773 |

<details>
<summary>CPU Timeline (3 unique values: 80-91 cores)</summary>

```
1796818375 82
1796818380 82
1796818385 82
1796818390 82
1796818395 80
1796818400 80
1796818405 80
1796818410 80
1796818415 80
1796818420 80
1796818425 82
1796818430 82
1796818435 82
1796818440 82
1796818445 82
1796818450 82
1796818455 82
1796818460 91
1796818465 91
1796818470 91
```
</details>

---

