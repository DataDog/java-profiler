---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 11:18:36 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 132 |
| Sample Rate | 2.20/sec |
| Health Score | 138% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 5 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 32-40 cores)</summary>

```
1797610461 32
1797610466 32
1797610471 32
1797610476 32
1797610481 32
1797610486 32
1797610491 32
1797610496 35
1797610501 35
1797610506 37
1797610511 37
1797610516 37
1797610521 37
1797610526 37
1797610531 37
1797610536 37
1797610541 37
1797610546 37
1797610551 37
1797610556 37
```
</details>

---

