---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 00:03:41 EST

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
| CPU Cores (start) | 94 |
| CPU Cores (end) | 91 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 10 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 89-94 cores)</summary>

```
1797915583 94
1797915588 89
1797915593 89
1797915598 89
1797915603 89
1797915608 91
1797915613 91
1797915618 91
1797915623 91
1797915628 91
1797915633 91
1797915638 91
1797915643 91
1797915648 91
1797915653 91
1797915658 91
1797915663 91
1797915668 91
1797915673 91
1797915678 91
```
</details>

---

