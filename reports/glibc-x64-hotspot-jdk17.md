---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 10:49:40 EST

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
| CPU Cores (start) | 80 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1396 |
| Sample Rate | 23.27/sec |
| Health Score | 1454% |
| Threads | 15 |
| Allocations | 824 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1618 |
| Sample Rate | 26.97/sec |
| Health Score | 1686% |
| Threads | 19 |
| Allocations | 726 |

<details>
<summary>CPU Timeline (2 unique values: 80-82 cores)</summary>

```
1796831115 80
1796831120 80
1796831125 80
1796831130 80
1796831135 80
1796831140 80
1796831145 80
1796831150 80
1796831155 80
1796831160 80
1796831165 80
1796831170 80
1796831176 80
1796831181 80
1796831186 80
1796831191 80
1796831196 80
1796831201 80
1796831206 82
1796831211 82
```
</details>

---

