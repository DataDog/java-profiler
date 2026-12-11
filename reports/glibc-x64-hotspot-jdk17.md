---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 05:09:33 EST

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
| CPU Cores (start) | 18 |
| CPU Cores (end) | 24 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 12 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 10 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 16-24 cores)</summary>

```
1796983513 18
1796983518 18
1796983523 18
1796983528 18
1796983533 16
1796983538 16
1796983543 16
1796983548 16
1796983553 24
1796983558 24
1796983563 24
1796983568 24
1796983573 24
1796983578 24
1796983583 24
1796983588 24
1796983593 24
1796983598 24
1796983603 24
1796983608 24
```
</details>

---

