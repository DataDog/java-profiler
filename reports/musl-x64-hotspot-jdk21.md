---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 10:24:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 67 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 9 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 67-75 cores)</summary>

```
1797261568 67
1797261573 67
1797261578 67
1797261583 67
1797261588 67
1797261593 67
1797261598 67
1797261603 67
1797261608 67
1797261613 67
1797261618 67
1797261623 67
1797261628 67
1797261633 67
1797261638 67
1797261643 67
1797261648 73
1797261653 73
1797261658 73
1797261664 73
```
</details>

---

