---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-18 11:18:35 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 16 |
| CPU Cores (end) | 16 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 11 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 10 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (1 unique values: 16-16 cores)</summary>

```
1797610488 16
1797610493 16
1797610498 16
1797610503 16
1797610508 16
1797610513 16
1797610518 16
1797610523 16
1797610528 16
1797610533 16
1797610538 16
1797610543 16
1797610548 16
1797610553 16
1797610558 16
1797610563 16
1797610568 16
1797610573 16
1797610578 16
1797610583 16
```
</details>

---

