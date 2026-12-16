---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 17:58:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 9 |
| Allocations | 51 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 8 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (2 unique values: 46-64 cores)</summary>

```
1797461523 46
1797461528 46
1797461533 46
1797461538 46
1797461543 46
1797461548 46
1797461553 46
1797461558 64
1797461563 64
1797461568 64
1797461573 64
1797461578 64
1797461583 64
1797461588 64
1797461593 64
1797461598 64
1797461603 64
1797461608 64
1797461613 64
1797461618 64
```
</details>

---

