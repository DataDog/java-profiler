---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 13:04:08 EST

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
| CPU Cores (start) | 49 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 10 |
| Allocations | 79 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 49-77 cores)</summary>

```
1797357543 49
1797357548 49
1797357553 49
1797357558 49
1797357563 49
1797357568 49
1797357573 49
1797357578 49
1797357583 49
1797357588 49
1797357593 49
1797357598 49
1797357603 68
1797357608 68
1797357613 68
1797357618 77
1797357623 77
1797357628 68
1797357633 68
1797357638 68
```
</details>

---

